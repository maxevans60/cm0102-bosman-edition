"""native_stubs.py: writes src/recomp_rt/win/native_stubs.c from native_set.h (the native AI transfer search,
native.h). Run it after a change of native_set.h. The RT_WRAP lines must be literal: recomp.py reads them."""
import re, os
W = os.path.join(os.path.dirname(__file__), "../../src/recomp_rt/win")
rows = []
for line in open(os.path.join(W, "native_set.h")):
    m = re.match(r"NFN\(([0-9a-f]{8}), (\d+), ([01]), (U32|F64), ([012])\)\s*/\*\s*([^,*]+)", line)
    if m:
        rows.append((m.group(1), int(m.group(2)), int(m.group(3)), m.group(4), int(m.group(5)), m.group(6).strip()))
out = ['/* Written by tools/recomp/native_stubs.py from native_set.h. Do not edit: change the table and run it again.',
       ' * For each function of the native set: the weak marks and stubs (a native version replaces them), the adapter',
       ' * a_ (recompiled caller to native function) and, for column 5 = 0, the wrapper that takes the native path. */',
       '#include "native.h"', '']
for a, k, pops, kind, wrapped, name in rows:
    args = "".join(f", rd32(g_mem, sp + {4 * (i + 1)}u)" for i in range(k))
    params = "".join(f", uint32_t a{i + 1}" for i in range(k))
    ret = "uint32_t" if kind == "U32" else "double"
    out.append(f"/* 0x{a.lstrip('0')} {name} */")
    out.append(f"__attribute__((weak)) const int n_has_{a} = 0;")
    out.append(f"__attribute__((weak)) {ret} n_{a}(uint32_t sp, uint32_t ra, uint32_t ecx{params})")
    out.append(f"{{ (void)sp; (void)ra; (void)ecx; native_fatal(0x{a}u, \"no native version\"); }}")
    out.append(f"void a_{a}(void)")
    out.append("{")
    out.append("    uint32_t sp = cpu.esp;")
    if kind == "U32":
        out.append(f"    uint32_t r = n_{a}(sp, rd32(g_mem, sp), cpu.ecx{args});")
        out.append("    cpu.eax = r;")
    else:
        out.append(f"    double r = n_{a}(sp, rd32(g_mem, sp), cpu.ecx{args});")
        out.append("    fpush(r);")
    out.append(f"    cpu.esp = sp + {4 + (4 * k if pops else 0)}u;")
    out.append("}")
    if wrapped == 0:
        out.append(f"RT_WRAP({a}, native_{a})")
        out.append("{")
        out.append(f"    NATIVE_OR({a});")
        out.append("}")
    out.append("")
out.append("const uint32_t native_addr[NI_COUNT] = {")
out += [f"    0x{a}u," for a, *_ in rows]
out.append("};")
out.append("const uint8_t native_wrapped[NI_COUNT] = {")
out += [f"    {r[4]}," for r in rows]
out.append("};")
out.append("const uint8_t native_float[NI_COUNT] = {")
out += [f"    {1 if r[3] == 'F64' else 0}," for r in rows]
out.append("};")
out.append("const int *const native_has[NI_COUNT] = {")
out += [f"    &n_has_{a}," for a, *_ in rows]
out.append("};")
open(os.path.join(W, "native_stubs.c"), "w").write("\n".join(out) + "\n")
print(len(rows), "functions")
