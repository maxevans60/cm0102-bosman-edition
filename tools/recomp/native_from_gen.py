"""native_from_gen.py: writes a native function n_XXXXXXXX (native.h) from the generated C of the recompiled one
(build/recomp/gen/fn_*.c), for the native team selection (docs/research/2026-12-06-nm-teamsel.md).

The integer code stays as the recompiler wrote it, instruction by instruction, so the native function writes the
same bytes (the stack below esp too) and keeps the same registers. Three things change:
- x87. The generated code keeps the x87 registers in the global fpu (fpush, fpop, ST(i), fcompare, fstatus). Here
  the depth of the x87 stack is known at each instruction (the script follows the jumps), so each register is a local
  double x<depth>. The locals start from the physical registers and go back to them before each call and at the
  return, with the top and the status word, so the x87 state is the same as the original's, stale registers too.
- _ftol 0x945640. Each call is inline: the same stack words (return address, ebp, the two control words, the 64-bit
  integer), eax and edx, as ftol_host of crt.c.
- The entry and the return follow the calling rule of native.h: n_XXXXXXXX(sp, ra, ecx, a1, ..., ak) writes ra and
  the arguments at [sp] (a native caller passes them as C arguments), and gives eax. An unwinding through a call
  stops the program (native_fatal).

Usage: native_from_gen.py <fn_*.c> <hex address> <argument count> <out.c> [float callee hex ...]
A float callee leaves one value on the x87 stack (st0 result)."""
import re
import sys

src, addr, nargs, out = sys.argv[1], sys.argv[2].lower().rjust(8, "0"), int(sys.argv[3]), sys.argv[4]
float_callees = {a.lower().rjust(8, "0") for a in sys.argv[5:]}
FTOL = "00945640"
# The native set (native.h): a callee in it is called through c_XXXXXXXX (its native version when there is one).
nset = {}
for l in open(__import__("os").path.join(__import__("os").path.dirname(__file__), "../../src/recomp_rt/win/native_set.h")):
    m = re.match(r"NFN\(([0-9a-f]{8}), (\d+), ([01]), (U32|F64), ([012])\)", l)
    if m:
        nset[m.group(1)] = (int(m.group(2)), int(m.group(3)), m.group(4))

text = open(src).read().split("\n")
start = next(i for i, l in enumerate(text) if l.startswith(f"void o_{addr}(void)"))
end = next(i for i in range(start, len(text)) if text[i] == "}")
body = text[start + 9:end]         # after the declarations: "L_<addr>:" is the first line
assert body[0] == f"L_{addr.lstrip('0')}:", body[0]

# ---- depth of the x87 stack at each line ----
label_re = re.compile(r"^(L_[0-9a-f]+):$")
goto_re = re.compile(r"goto (L_[0-9a-f]+);")
call_re = re.compile(r"SYNC\(\); f_([0-9a-f]{8})\(\); LOAD\(\); RT_AFTER_CALL\(\);")


def x87_delta(line):
    """The change of depth by a line, and the most it pops before it pushes (for a check)."""
    d = 0
    lo = 0
    for m in re.finditer(r"fpush\(|fpop\(\)|ST\((\d)\)", line):
        if m.group(0) == "fpush(":
            d += 1
        elif m.group(0) == "fpop()":
            d -= 1
        else:
            lo = min(lo, d - 1 - int(m.group(1)))
        lo = min(lo, d)
    c = call_re.search(line)
    if c:
        if c.group(1) == FTOL:
            d -= 1
        elif c.group(1) in float_callees:
            d += 1
    return d, lo


depth_at = {}
line_depth = [None] * len(body)
changed = True
while changed:
    changed = False
    cur = 0
    in_switch = False
    for i, l in enumerate(body):
        s = l.strip()
        m = label_re.match(s)
        if m:
            lab = m.group(1)
            if cur is None:
                cur = depth_at.get(lab)
            elif lab in depth_at:
                assert depth_at[lab] == cur, (lab, depth_at[lab], cur)
            else:
                depth_at[lab] = cur
                changed = True
            line_depth[i] = cur
            continue
        line_depth[i] = cur
        if cur is None:
            continue
        d, lo = x87_delta(s)
        assert cur + lo >= 0 or "ST(" not in s, (i, s, cur)
        if s.startswith("switch"):
            in_switch = True
        for g in goto_re.findall(s):
            if g not in depth_at:
                depth_at[g] = cur + d
                changed = True
            else:
                assert depth_at[g] == cur + d, (g, depth_at[g], cur + d, s)
        if in_switch and s == "}":
            in_switch = False
            cur = None
            continue
        if s.startswith("goto ") or s.endswith("return;"):
            cur = None
            continue
        cur += d
        assert cur >= 0, (i, s)

maxd = max(d for d in depth_at.values() if d is not None)
for i, l in enumerate(body):
    if line_depth[i] is not None:
        maxd = max(maxd, line_depth[i] + x87_delta(l.strip())[0])
maxd = max(maxd, 1)

# ---- rewrite ----


TOK = re.compile(r"fpush\(|fpop\(\);?|ST\((\d)\)|fstatus\(\)|fcompare\(")


def match_paren(s, j):
    """The index after the parenthesis that closes the one at s[j - 1]."""
    n = 1
    while n:
        n += {"(": 1, ")": -1}.get(s[j], 0)
        j += 1
    return j


def rewrite(line, d):
    s = line
    out = []
    j = 0
    while j < len(s):
        m = TOK.search(s, j)
        if not m:
            out.append(s[j:])
            break
        out.append(s[j:m.start()])
        t = m.group(0)
        if t == "fpush(":
            k = match_paren(s, m.end())
            inner, _ = rewrite(s[m.end():k - 1], d)
            out.append(f"x{d} = ({inner})")
            d += 1
            j = k
        elif t.startswith("fpop()"):
            d -= 1
            out.append("(void)0;" if t.endswith(";") else "(void)0")
            j = m.end()
        elif t.startswith("ST("):
            out.append(f"x{d - 1 - int(m.group(1))}")
            j = m.end()
        elif t == "fstatus()":
            out.append(f"((uint32_t)(fsw & ~0x3800u) | (((top0 - {d}u) & 7u) << 11))")
            j = m.end()
        else:
            out.append("fcmp(&fsw, ")
            j = m.end()
    return "".join(out), d


def rewrite_line(line, d):
    r, _ = rewrite(line, d)
    return r


res = []
ind = "    "
for i, l in enumerate(body):
    d = line_depth[i]
    s = l.strip()
    c = call_re.search(s)
    if d is None and not label_re.match(s) and s and not s.startswith("/*"):
        res.append(l)              # unreachable in the depth walk (cannot happen for generated code)
        continue
    if c:
        pre = s[:c.start()]
        callee = c.group(1)
        if callee == FTOL:
            # esp -= 4; W32(esp, ra); then ftol_host of crt.c on x<d-1>
            res.append(f"{ind}{pre}{{ int64_t v_ = n_ftol64(x{d - 1}); uint16_t cw_ = fpu.cw; "
                       f"W32(esp - 4u, ebp); W16(esp - 6u, cw_); W16(esp - 8u, cw_ | 0x0c00u); "
                       f"W64(esp - 16u, (uint64_t)v_); eax = (uint32_t)(uint64_t)v_; "
                       f"edx = (uint32_t)((uint64_t)v_ >> 32); esp += 4; }}")
        elif callee in nset and nset[callee][2] == "U32":
            k, pops = nset[callee][0], nset[callee][1]
            av = "".join(f", R32(esp + {4 * (q + 1)}u)" for q in range(k))
            res.append(f"{ind}{pre}X87_OUT({d}); SYNC(); eax = c_{callee}(esp, R32(esp), ecx{av}); ecx = cpu.ecx; "
                       f"edx = cpu.edx; esp += {4 + (4 * k if pops else 0)}u; X87_IN({d}); "
                       f"if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x{addr}u, \"an unwinding passed native "
                       f"code\");")
        else:
            after = d + (1 if callee in float_callees else 0)
            res.append(f"{ind}{pre}X87_OUT({d}); SYNC(); f_{callee}(); LOAD(); X87_IN({after}); "
                       f"if (__builtin_expect(rt_unwinding, 0)) native_fatal(0x{addr}u, \"an unwinding passed native "
                       f"code\");")
        continue
    if s.endswith("SYNC(); return;"):
        res.append(f"{ind}{s[:-len('SYNC(); return;')]}X87_OUT({d}); SYNC(); return eax;")
        continue
    if "rt_bad_jump" in s:
        res.append(l.replace("rt_bad_jump(", "native_fatal(").replace(", R32(ad));", ", \"a bad jump\");"))
        continue
    res.append(rewrite_line(l, d) if d is not None else l)

params = "".join(f", uint32_t a{k + 1}" for k in range(nargs))
argw = " ".join(f"W32(sp + {4 * (k + 1)}u, a{k + 1});" for k in range(nargs))
xs = ", ".join(f"x{p} = fpu.st[(top0 - {p + 1}u) & 7u]" for p in range(maxd))
xout = " ".join(f"fpu.st[(top0 - {p + 1}u) & 7u] = x{p};" for p in range(maxd))
xin = " ".join(f"x{p} = fpu.st[(top0 - {p + 1}u) & 7u];" for p in range(maxd))
callees = sorted({c.group(1) for l in body for c in [call_re.search(l)] if c and c.group(1) != FTOL})
decls = "\n".join(f"void f_{c}(void);" for c in callees)
hdr = f"""/* Written by tools/recomp/native_from_gen.py from the generated C of 0x{addr.lstrip('0')}. Do not edit: run the
 * script again (docs/research/2026-12-06-nm-teamsel.md). The comments are the original's instructions. */
#include "native.h"

#pragma STDC FP_CONTRACT OFF

/* The x87 stack: x0 is the register at depth 1 below the top at the entry (top0), x1 at depth 2, and so on. */
#define X87_OUT(d) do {{ {xout} fpu.top = (top0 - (d)) & 7u; fpu.sw = fsw; }} while (0)
#define X87_IN(d) do {{ {xin} fsw = fpu.sw; if (__builtin_expect(fpu.top != ((top0 - (d)) & 7u), 0)) native_fatal(0x{addr}u, "the x87 depth after a call"); }} while (0)

static inline __attribute__((always_inline)) void fcmp(uint16_t *sw, double a, double b)
{{
    uint16_t c = 0;
    if (a != a || b != b) c = 0x4500;
    else if (a < b) c = 0x0100;
    else if (a == b) c = 0x4000;
    *sw = (uint16_t)((*sw & ~0x4700) | c);
}}

{decls}

NATIVE_IMPL({addr});

uint32_t n_{addr}(uint32_t sp, uint32_t ra, uint32_t ecx_in{params})
{{
    uint8_t *const M = g_mem;
    W32(sp, ra); {argw}
    uint32_t eax = cpu.eax, ecx = ecx_in, edx = cpu.edx, ebx = cpu.ebx;
    uint32_t esp = sp, ebp = cpu.ebp, esi = cpu.esi, edi = cpu.edi;
    uint32_t ad = 0, t0 = 0, t1 = 0, t2 = 0, t3 = 0; uint64_t q0 = 0; double d0 = 0;
    Flags F = {{K_RAW | SZ4, 0, 0, 2, 0}};
    const uint32_t top0 = fpu.top;
    uint16_t fsw = fpu.sw;
    double {xs};
    (void)ad; (void)t0; (void)t1; (void)t2; (void)t3; (void)q0; (void)d0; (void)M; (void)F;"""
open(out, "w").write(hdr + "\n" + "\n".join(res) + "\n}\n")
print(f"{out}: {len(body)} lines, x87 depth at most {maxd}, {len(depth_at)} labels")
