"""native_tr.py: native copies of chosen functions of the original, made from the recompiler's own C (issue 76, N2).

The recompiler (tools/recomp/recomp.py) writes one C statement group per x86 instruction, with the instruction as a
comment. That C is exact for memory, registers and flags, but it keeps the x87 stack in the global fpu (an array
with a moving top), syncs every register to the global cpu at each call and goes through the runtime wrapper of each
callee. This tool takes the C of each function of a list and writes a native copy of it:

- The x87 stack lives in host locals x0..x7. The depth before each instruction comes from a walk of the function's
  branches (it must be the same on every path), so ST(i) becomes the local at depth - 1 - i. fnstsw gives the
  original's top: the top at the root's entry, less the depth of the callers (vd) and the depth here.
- A call of another listed function is a direct C call of its copy (static, the compiler may inline it). A function
  that leaves one value on the x87 stack returns it as a double.
- A call of a function of the native set (native_set.h) goes through c_XXXXXXXX, so RECOMP_NATIVE_ONLY and _SKIP
  work. _ftol 0x945640 is the host _ftol of crt.c in line (the same stack bytes, registers and x87 state).
  utils_random 0x90cfc0 is N1's c_0090cfc0, with the two words its prologue pushes (ecx, esi) written as the
  original writes them.
- Any other call goes to the recompiled function as before. The local x87 stack is put in the global fpu first
  (values and top as the original has them) and taken back after.
- Everything else (memory, registers, flags, branches, jump tables) is the recompiler's C, unchanged.

So each copy writes the same bytes, gives the same registers and makes the same calls in the same order as the
recompiled function. RECOMP_NATIVE=check proves it per root (native_check.c).

Usage: native_tr.py --gen <build>/recomp/gen --set src/recomp_rt/win/native_set.h --list <list> --out <file.c>
The list: one function per line, "root <hex8>" (a function of the native set: the copy gets its n_ entry) or
"inline <hex8>" (a copy called only from other copies), or "x87 <hex8> <n>" (the x87 depth change of a callee
outside the list, when its C does not show it: checked at run time after each call). '#' starts a comment.
"""
import argparse, glob, os, re, sys

HDR = re.compile(r'^void ([fo])_([0-9a-f]{8})\(void\)$')
INS = re.compile(r'^    /\* ([0-9a-f]+): (.*) \*/$')
LBL = re.compile(r'^L_([0-9a-f]+):$')
CALL = re.compile(r'^    esp -= 4; W32\(esp, 0x([0-9a-f]+)u\); SYNC\(\); ([fo])_([0-9a-f]{8})\(\); LOAD\(\); RT_AFTER_CALL\(\);$')
TAIL = re.compile(r'^    SYNC\(\); ([fo])_([0-9a-f]{8})\(\); return;$')
RET = re.compile(r'^    esp \+= (\d+); SYNC\(\); return;$')
NFN = re.compile(r'NFN\(([0-9a-f]{8}), (\d), ([01]), (U32|F64), ([012])\)')
FTOL, RAND = '00945640', '0090cfc0'


def fail(msg):
    sys.exit('native_tr: ' + msg)


def load_gen(gen, want):
    """The C text of each wanted function: {hex: (prefix, [lines])}."""
    out = {}
    for path in sorted(glob.glob(os.path.join(gen, 'fn_*.c'))):
        cur = None
        for line in open(path, errors='replace'):
            line = line.rstrip('\n')
            if cur is None:
                m = HDR.match(line)
                if m and m.group(2) in want:
                    cur = (m.group(1), m.group(2), [])
                continue
            cur[2].append(line)
            if line == '}':
                out[cur[1]] = (cur[0], cur[2])
                cur = None
    return out


class Fn:
    """One function: prologue lines and one entry per instruction (address, text, labels before it, C lines)."""

    def __init__(self, hexa, lines):
        self.hex = hexa
        if lines[0] != '{' or lines[-1] != '}':
            fail(f'{hexa}: unexpected shape')
        body = lines[1:-1]
        self.pro, self.ins = [], []
        labels = []
        for line in body:
            m, l = INS.match(line), LBL.match(line)
            if l:
                labels.append(l.group(1))
            elif m:
                self.ins.append({'a': int(m.group(1), 16), 'asm': m.group(2), 'labels': labels, 'c': []})
                labels = []
            elif labels and 'rt_fell_off(' in line:        # the end of a function whose last call does not return
                self.ins.append({'a': int(labels[-1], 16), 'asm': 'end', 'labels': labels, 'c': [line]})
                labels = []
            elif not self.ins:
                self.pro.append(line)
            else:
                self.ins[-1]['c'].append(line)
        if labels:
            fail(f'{hexa}: label at the end')
        self.index = {i['a']: k for k, i in enumerate(self.ins)}


def x87_delta_of_text(lines):
    t = '\n'.join(lines)
    return t.count('fpush(') - t.count('fpop()')


def succs(fn, k):
    i = fn.ins[k]
    text = '\n'.join(i['c'])
    out = [int(g, 16) for g in re.findall(r'goto L_([0-9a-f]+);', text)]
    mn = i['asm'].split()[0]
    end = mn in ('jmp', 'ret') or re.search(r'return;\s*$', text) or 'rt_bad_jump' in text and mn == 'jmp'
    if not end and k + 1 < len(fn.ins):
        out.append(fn.ins[k + 1]['a'])
    return out


class Tr:
    def __init__(self, gen, setfile, listfile):
        self.set = {}
        for line in open(setfile):
            m = NFN.search(line)
            if m and not line.lstrip().startswith('/*'):
                self.set[m.group(1)] = (int(m.group(2)), int(m.group(3)), m.group(4))
        self.roots, self.inl = [], []
        self.fixed = {}          # x87 delta of a callee outside the list, from the list ("x87 <hex8> <n>")
        for line in open(listfile):
            line = line.split('#')[0].split()
            if not line:
                continue
            if line[0] == 'root':
                if line[1] not in self.set:
                    fail(f'root {line[1]} is not in native_set.h')
                self.roots.append(line[1])
            elif line[0] == 'inline':
                self.inl.append(line[1])
            elif line[0] == 'x87':
                self.fixed[line[1]] = int(line[2])
            else:
                fail(f'list: {line}')
        self.mine = set(self.roots) | set(self.inl)
        self.gen = gen
        self.fns = {}
        self.delta = {}          # x87 delta of a function (its depth at ret), for calls
        self.callees = set()

    def load(self):
        text = load_gen(self.gen, self.mine)
        for h in self.mine:
            if h not in text:
                fail(f'{h}: not found in the generated C')
            self.fns[h] = Fn(h, text[h][1])
        # the callees outside the list: their x87 delta from their own C, one level (a guess checked at run time)
        outside = set()
        for fn in self.fns.values():
            for i in fn.ins:
                for line in i['c']:
                    m = CALL.match(line) or TAIL.match(line)
                    if m:
                        outside.add(m.groups()[-1])
        outside -= self.mine
        other = load_gen(self.gen, outside)
        for h in outside:
            if h in (FTOL, RAND):
                continue
            if h in other:
                f = Fn(h, other[h][1])
                try:
                    self.delta[h] = self.depths(f, strict=False)
                except SystemExit:
                    self.delta[h] = None
            else:
                self.delta[h] = None
        # a function of the native set leaves what its row says
        self.delta.update({h: int(row[2] == 'F64') for h, row in self.set.items() if h in outside})
        self.delta.update(self.fixed)
        self.delta[FTOL] = -1
        self.delta[RAND] = 0
        # the listed functions: their depths, callees first
        done, busy = set(), set()

        def visit(h):
            if h in done:
                return
            if h in busy:
                fail(f'{h}: recursion among the listed functions')
            busy.add(h)
            for i in self.fns[h].ins:
                for line in i['c']:
                    m = CALL.match(line) or TAIL.match(line)
                    if m and m.groups()[-1] in self.mine:
                        visit(m.groups()[-1])
            self.fns[h].depth_at_ret = self.depths(self.fns[h], strict=True)
            self.delta[h] = self.fns[h].depth_at_ret
            busy.discard(h)
            done.add(h)

        for h in sorted(self.mine):
            visit(h)

    def call_delta(self, h, where, strict):
        d = self.delta.get(h)
        if d is None:
            if strict:
                return 0       # unknown: checked at run time after the call
            raise SystemExit(f'{h} unknown')
        return d

    def depths(self, fn, strict):
        """The x87 depth before each instruction; the same on every path. Gives the depth at ret."""
        depth = {fn.ins[0]['a']: 0}
        work = [0]
        at_ret = set()
        while work:
            k = work.pop()
            i = fn.ins[k]
            d = depth[i['a']]
            d2 = d + x87_delta_of_text(i['c'])
            for line in i['c']:
                m = CALL.match(line) or TAIL.match(line)
                if m:
                    d2 += self.call_delta(m.groups()[-1], i['a'], strict)
            if d2 < 0 and strict:
                fail(f'{fn.hex}: x87 depth below 0 at 0x{i["a"]:x}')
            text = '\n'.join(i['c'])
            if re.search(r'return;\s*$', text):
                at_ret.add(d2)
            for s in succs(fn, k):
                if s not in fn.index:
                    fail(f'{fn.hex}: branch to 0x{s:x} outside the function')
                if s in depth:
                    if depth[s] != d2:
                        fail(f'{fn.hex}: x87 depth {depth[s]} and {d2} at 0x{s:x}')
                else:
                    depth[s] = d2
                    work.append(fn.index[s])
        fn.depth = depth
        if len(at_ret) > 1:
            fail(f'{fn.hex}: x87 depths {sorted(at_ret)} at ret')
        return at_ret.pop() if at_ret else 0

    # ---- the C of one instruction at depth d ----
    def xform(self, fn, text, d):
        """ST(i), fpush, fpop and fstatus at depth d. Gives (text, depth after)."""
        out, k = [], 0
        while k < len(text):
            if text.startswith('ST(', k):
                j = text.index(')', k)
                n = int(text[k + 3:j])
                if d - 1 - n < 0:
                    fail(f'{fn.hex}: ST({n}) at depth {d}')
                out.append(f'x{d - 1 - n}')
                k = j + 1
            elif text.startswith('fpush(', k):
                j, lvl = k + 6, 1
                while lvl:
                    lvl += {'(': 1, ')': -1}.get(text[j], 0)
                    j += 1
                inner, _ = self.xform(fn, text[k + 6:j - 1], d)
                if d >= 8:
                    fail(f'{fn.hex}: x87 depth above 8')
                out.append(f'x{d} = ({inner})')
                d += 1
                k = j
            elif text.startswith('fpop()', k):
                out.append('(void)0')
                d -= 1
                k += 6
            elif text.startswith('fstatus()', k):
                out.append(f'nt_fstatus(vd + {d}u)')
                k += 9
            else:
                out.append(text[k])
                k += 1
        return ''.join(out), d

    def spill(self, d):
        """Put the local x87 stack into the global fpu as the original has it; keep the old top."""
        s = ['nt_top = fpu.top;', f'fpu.top = (nt_top - vd - {d}u) & 7u;']
        s += [f'fpu.st[(fpu.top + {d - 1 - j}u) & 7u] = x{j};' for j in range(d)]
        return ' '.join(s)

    def unspill(self, d2, ra):
        s = [f'if (fpu.top != ((nt_top - vd - {d2}u) & 7u)) native_fatal(0x{ra:x}u, "x87 depth after a call");']
        s += [f'x{j} = fpu.st[(fpu.top + {d2 - 1 - j}u) & 7u];' for j in range(d2)]
        s.append('fpu.top = nt_top;')
        return ' '.join(s)

    def call_c(self, fn, line, d, where):
        """The C of a call line at depth d. Gives (lines, depth after)."""
        m = CALL.match(line)
        ra, h = int(m.group(1), 16), m.group(3)
        self.callees.add(h)
        pre = f'    esp -= 4; W32(esp, 0x{ra:x}u);'
        if h == FTOL:
            if d < 1:
                fail(f'{fn.hex}: _ftol at depth 0 (0x{where:x})')
            return [pre + f' nt_ftol(&esp, ebp, &eax, &edx, x{d - 1});'], d - 1
        if h == RAND:
            return [pre + ' SYNC(); eax = nt_random(esp, ecx, esi, &edx); esp += 4;'], d
        if h in self.mine:
            dd = self.delta[h]
            if h in self.roots:
                pass    # through c_ below: ONLY and SKIP apply
            else:
                call = f't_{h}(vd + {d}u)'
                if dd == 1:
                    return [pre + f' SYNC(); x{d} = {call}; LOAD();'], d + 1
                if dd == 0:
                    return [pre + f' SYNC(); {call}; LOAD();'], d
                fail(f'{fn.hex}: call of {h} with x87 delta {dd}')
        if h in self.set:
            k, pops, kind = self.set[h]
            args = ''.join(f', R32(esp + {4 * (j + 1)}u)' for j in range(k))
            if kind == 'F64':
                if d >= 7:
                    fail(f'{fn.hex}: depth')
                body = (f'SYNC(); nt_sp = esp; x{d} = c_{h}(esp, 0x{ra:x}u, ecx{args}); LOAD(); '
                        f'esp = nt_sp + {4 + (4 * k if pops else 0)}u; NT_AFTER(0x{ra:x}u);')
                return [pre + ' ' + self.spill(d) + ' ' + body + ' ' + self.unspill(d, ra)], d + 1
            # A native callee gives eax as its result and may leave cpu.eax and cpu.esp as they were (A1's n_):
            # take eax from the result and set esp as the original's ret does.
            body = (f'SYNC(); nt_sp = esp; nt_r = c_{h}(esp, 0x{ra:x}u, ecx{args}); LOAD(); eax = nt_r; '
                    f'esp = nt_sp + {4 + (4 * k if pops else 0)}u; NT_AFTER(0x{ra:x}u);')
            if d:
                return [pre + ' ' + self.spill(d) + ' ' + body + ' ' + self.unspill(d, ra)], d
            return [pre + ' ' + f'nt_top = fpu.top; fpu.top = (nt_top - vd) & 7u; {body} fpu.top = nt_top;'], d
        dd = self.delta.get(h)
        known = dd is not None
        d2 = d + (dd if known else 0)
        body = f'SYNC(); f_{h}(); LOAD(); NT_AFTER(0x{ra:x}u);'
        if not known and d:
            fail(f'{fn.hex}: call of {h} (x87 effect unknown) at depth {d}')
        return [pre + ' ' + self.spill(d) + ' ' + body + ' ' + self.unspill(d2, ra)], d2

    def emit_fn(self, h):
        fn = self.fns[h]
        dret = fn.depth_at_ret
        if dret not in (0, 1):
            fail(f'{h}: depth {dret} at ret')
        rtype = 'double' if dret == 1 else 'void'
        out = [f'/* 0x{h.lstrip("0")}: the recompiled C of the original, x87 in locals (tools/native/native_tr.py). */',
               f'static {"inline " if h not in self.roots else ""}{rtype} t_{h}(uint32_t vd)', '{']
        for line in fn.pro:
            out.append(line)
        out.append('    double x0 = 0, x1 = 0, x2 = 0, x3 = 0, x4 = 0, x5 = 0, x6 = 0, x7 = 0; uint32_t nt_top = 0, nt_r = 0, nt_sp = 0;')
        out.append('    (void)x0; (void)x1; (void)x2; (void)x3; (void)x4; (void)x5; (void)x6; (void)x7; (void)nt_top; (void)nt_r; (void)nt_sp;')
        out.append('    (void)vd;')
        for k, i in enumerate(fn.ins):
            for l in i['labels']:
                out.append(f'L_{l}:')
            d = fn.depth.get(i['a'])
            out.append(f'    /* {i["a"]:x}: {i["asm"]} */')
            if d is None:
                out.append('    /* not reached */')
                out += [l for l in i['c']]
                continue
            for line in i['c']:
                if 'cpu.' in line or 'fpu.top' in line or 'rt_call(' in line:
                    fail(f'{h}: line at 0x{i["a"]:x} not covered: {line.strip()}')
                if CALL.match(line):
                    lines, d = self.call_c(fn, line, d, i['a'])
                    out += lines
                    continue
                m = TAIL.match(line)
                if m:
                    t = m.group(2)
                    if t not in self.mine or t in self.roots:
                        fail(f'{h}: tail jump to {t}')
                    dd = self.delta[t]
                    if dret == 1 and d + dd == 1:
                        out.append(f'    SYNC(); {"x%d = " % d if dd == 1 else ""}t_{t}(vd + {d}u); return x0;')
                    elif d + dd == 0:
                        out.append(f'    SYNC(); t_{t}(vd + {d}u); return;')
                    else:
                        fail(f'{h}: tail jump depth')
                    continue
                if RET.match(line):
                    if d != dret:
                        fail(f'{h}: depth {d} at a ret')
                    out.append(line.replace('return;', 'return x0;' if dret == 1 else 'return;'))
                    continue
                line = line.replace('RT_AFTER_CALL()', f'NT_AFTER(0x{i["a"]:x}u)')
                line, d = self.xform(fn, line, d)
                out.append(line)
        if dret == 1:
            out.append('    return x0;')
        out.append('}')
        return out

    def write(self, path):
        out = ['/* Written by tools/native/native_tr.py at build time from the recompiled C. Do not edit. */',
               '#include "native.h"', '#include "functions.h"', '', '#pragma STDC FP_CONTRACT OFF', '',
               'static inline uint32_t nt_fstatus(uint32_t depth)',
               '{',
               '    return (uint32_t)((fpu.sw & ~0x3800) | (((fpu.top - depth) & 7u) << 11));',
               '}',
               '#define NT_AFTER(ra) do { if (__builtin_expect(rt_unwinding, 0)) native_fatal((ra), "an unwinding passed '
               'native code"); } while (0)',
               '/* _ftol 0x945640 as ftol_host of crt.c: ST(0) cut to int64 in edx:eax and popped; push ebp, the control',
               ' * word, the changed control word and the integer below esp; ret. */',
               'static inline void nt_ftol(uint32_t *esp, uint32_t ebp, uint32_t *eax, uint32_t *edx, double v)',
               '{',
               '    uint32_t e = *esp;',
               '    uint16_t cw = fpu.cw, cut = (uint16_t)(cw | 0x0c00u);',
               '    win_work_tick();',
               '    wr32(g_mem, e - 4, ebp);',
               '    wr16(g_mem, e - 6, cw);',
               '    wr16(g_mem, e - 8, cut);',
               '    fpu.cw = cut;',
               '    int64_t r = fist64(v);',
               '    fpu.cw = cw;',
               '    wr64(g_mem, e - 16, (uint64_t)r);',
               '    *eax = (uint32_t)(uint64_t)r;',
               '    *edx = (uint32_t)((uint64_t)r >> 32);',
               '    *esp = e + 4;',
               '}',
               '/* utils_random 0x90cfc0 (cdecl, the range at [esp + 4]; esp points at the return address). The original',
               ' * pushes ecx and esi (0x90cfc0, 0x90cfc1) and keeps ecx. edx: the remainder (= eax) for a range within',
               ' * 0xffff, unchanged for 0; for a larger range only the recompiled path gives it (the callers of the list',
               ' * do not read it). */',
               'static inline uint32_t nt_random(uint32_t esp, uint32_t ecx, uint32_t esi, uint32_t *edx)',
               '{',
               '    uint32_t n = rd32(g_mem, esp + 4u);',
               '    wr32(g_mem, esp - 4u, ecx);',
               '    wr32(g_mem, esp - 8u, esi);',
               '    cpu.ecx = ecx;',
               '    cpu.esi = esi;',
               '    cpu.edx = *edx;',
               f'    uint32_t r = c_{RAND}(esp, rd32(g_mem, esp), ecx, n);',
               f'    if (!native_direct[NI_{RAND}])',
               '        *edx = cpu.edx;',
               '    else if (n && (int32_t)n <= 0xffff && (int32_t)n >= -0xffff)',
               '        *edx = r;',
               '    else if (n)',
               '        *edx = 0xbad0ed0u;',
               '    return r;',
               '}', '']
        for h in sorted(self.mine):
            fn = self.fns[h]
            rtype = 'double' if fn.depth_at_ret == 1 else 'void'
            out.append(f'static {"inline " if h not in self.roots else ""}{rtype} t_{h}(uint32_t vd);')
        out.append('')
        for h in sorted(self.mine, key=lambda x: (x in self.roots, x)):
            out += self.emit_fn(h)
            out.append('')
        for h in self.roots:
            k, pops, kind = self.set[h]
            fl = kind == 'F64'
            if self.fns[h].depth_at_ret != (1 if fl else 0):
                fail(f'{h}: the x87 depth at ret does not fit {kind}')
            params = ''.join(f', uint32_t a{j + 1}' for j in range(k))
            out += [f'NATIVE_IMPL({h});', f'{"double" if fl else "uint32_t"} n_{h}(uint32_t sp, uint32_t ra, uint32_t ecx{params})',
                    '{', '    (void)ra;'] + [f'    (void)a{j + 1};' for j in range(k)] + [
                    '    cpu.esp = sp;', '    cpu.ecx = ecx;',
                    f'    return t_{h}(0);' if fl else f'    t_{h}(0);', '' if fl else '    return cpu.eax;', '}', '']
        os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
        tmp = path + '.tmp'
        open(tmp, 'w').write('\n'.join(out) + '\n')
        os.replace(tmp, path)
        print(f'native_tr: {len(self.roots)} roots, {len(self.inl)} inline copies -> {path}')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--gen', required=True)
    ap.add_argument('--set', required=True)
    ap.add_argument('--list', required=True)
    ap.add_argument('--out', required=True)
    a = ap.parse_args()
    t = Tr(a.gen, a.set, a.list)
    t.load()
    t.write(a.out)


if __name__ == '__main__':
    main()
