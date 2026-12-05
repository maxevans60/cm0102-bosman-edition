"""order_file.py <merged.profdata> <out order file>: a linker order file (Apple ld -order_file) with the functions
the profile runs called, hottest first, so the hot code sits in few pages. Hotness is the sum of a function's
counters. Functions with no count are left out; the linker puts them after."""
import re, subprocess, sys
prof, out = sys.argv[1], sys.argv[2]
text = subprocess.run(["xcrun", "llvm-profdata", "show", "--all-functions", "--counts", prof],
                      capture_output=True, text=True, check=True).stdout
funcs, name = [], None
for line in text.splitlines():
    m = re.match(r"^  (\S.*):$", line)
    if m:
        name = m.group(1)
        continue
    m = re.match(r"^    Block counts: \[(.*)\]$", line)
    f = re.match(r"^    Function count: (\d+)$", line)
    if f and name:
        funcs.append([name, int(f.group(1))])
    elif m and name and funcs and funcs[-1][0] == name:
        funcs[-1][1] += sum(int(x) for x in m.group(1).split(",") if x.strip())
seen, rows = set(), []
for name, total in sorted(funcs, key=lambda x: -x[1]):
    sym = "_" + name.split(";")[-1].split(":")[-1]      # static functions show as file;name
    if total > 0 and sym not in seen:
        seen.add(sym)
        rows.append(sym)
with open(out, "w") as f:
    f.write("\n".join(rows) + "\n")
print(f"{out}: {len(rows)} of {len(funcs)} functions")
