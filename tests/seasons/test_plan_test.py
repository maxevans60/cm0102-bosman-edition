#!/usr/bin/env python3
"""ctest of tests/seasons/test_plan.py without a game: the C reader, the reach from a changed function to its hooks
and patch entries, the patch table reader, the rules rows, the cover and the schedule, and a whole plan on a small
git repo made here.

Usage:
    python3 -I tests/seasons/test_plan_test.py
"""
import json
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import test_plan as tp  # noqa: E402

FAILS = []


def check(cond, what):
    if not cond:
        FAILS.append(what)
        print("FAIL:", what)


C_A = """/* a file */
#include "rt.h"
#define STEP 7      /* a macro */
static int counter;                     // data
static int helper(int x) { int counter = x; return counter + STEP; }
static int (*const table[])(int) = { helper };
int shared(int y)
{
    return table[0](y);
}
RT_WRAP(00842c00, add_to_shortlists)
{
    if (shared(1)) o_00842c00();
}
RT_REPLACE(00944e46, malloc) { counter++; }
int unused_fn(void) { return 3; }
int proto_only(int);
__attribute__((constructor)) static void at_start(void) { counter = 0; }
"""
C_B = """#include "rt.h"
void rt_prefetch_rows(uint32_t a)
{
    (void)a;
}
RT_IMPORT(GetTickCount) { rt_ret_stdcall(shared(2), 0); }
"""
PY_TABLE = '''"""A patch table."""
from x import y  # noqa

INSNS = {
    # a comment
    0x83FA25: ("lea eax, [ecx + ecx*2]", "rt_prefetch_rows(edx); eax = ecx;"),
    0x842D97: ("mov eax, dword ptr [ebp]",
               "eax = R32(ebp);"),
}
assert not set(INSNS) & set(y)
'''


def test_parse():
    nodes = tp.parse_c("a.c", C_A)
    by = {n.name: n for n in nodes}
    check(by["STEP"].kind == "macro", "macro node")
    check(by["counter"].kind == "data" and by["counter"].static, "static data node")
    check(by["helper"].kind == "func" and by["helper"].first == 5, "static function and its line")
    check("counter" not in by["helper"].idents, "a local of the same name is not a use of the data")
    check(by["table"].kind == "data" and "helper" in by["table"].idents, "a table names its functions")
    check(by["shared"].first == 7 and by["shared"].last == 10, "a function over several lines")
    check(by["f_00842c00"].kind == "hook" and by["f_00842c00"].hook == 0x842c00, "RT_WRAP hook")
    check(by["f_00944e46"].kind == "hook", "RT_REPLACE hook")
    check(by["proto_only"].kind == "proto", "prototype")
    check(tp.strip_c('a = "/* x */"; // y\n/* z\n*/b').count("\n") == 2, "strip_c keeps the lines")


def test_reach():
    idx = tp.CIndex({"win/a.c": C_A, "win/b.c": C_B})
    helper = [n for n in idx.nodes if n.name == "helper"]
    reach = {n.name for n in idx.closure(helper)}
    check({"table", "shared", "f_00842c00", "imp_GetTickCount"} <= reach, "helper reaches the hook and the import")
    check("f_00944e46" not in reach, "helper does not reach malloc's hook")
    step = [n for n in idx.nodes if n.name == "STEP"]
    check("f_00842c00" in {n.name for n in idx.closure(step)}, "a macro reaches its users")
    refs, loose = tp.patch_refs({"tools/recomp/p.py": PY_TABLE})
    check(refs.get("rt_prefetch_rows") == {0x83FA25}, "patch_refs names the C function of an entry")


def test_py_regions():
    entries, ignore = tp.py_regions(PY_TABLE)
    check((6, 6, 0x83FA25) in entries, "a one-line entry")
    check((7, 8, 0x842D97) in entries, "a two-line entry")
    check({1, 2, 5, 10} <= ignore, "docstring, import, comment and assert lines are ignored")


def test_rules_rows():
    old = "id\tseason\treal_season\tnation\tcomp_file\na-1\t2016\t2016-17\tPortugal\tpor_first\na-2\t2017\tx\tPortugal\tpor_first\n"
    new = old.replace("a-2\t2017\tx", "a-2\t2017\ty")
    seasons, rows = tp.rule_rows(old, new, "por.tsv")
    check(seasons == {2017} and rows[0]["nation"] == "Portugal", "a changed rules row gives its season and nation")
    clubs_old = "season\tdivision\tclub\n2016/17\tSerie C\tA\n"
    clubs_new = "season\tdivision\tclub\n2016/17\tSerie C\tB\n"
    seasons, rows = tp.rule_rows(clubs_old, clubs_new, "por-clubs.tsv")
    check(seasons == {2016}, "a club list row of 2016/17 is season 2016")
    check(tp.rule_rows("a\tb\n1\t2\n", "a\tb\n1\t3\n", "x.tsv") is None, "a table with no season column")


LEGS = [
    dict(name="fan2016", seconds=400, seasons=[2016], saves=True, nations=["all", "Portugal"], f=["83f3a0"], h=["842c00"]),
    dict(name="fan2017", seconds=450, seasons=[2017], saves=True, nations=["all"], f=["83f3a0", "500000"], h=[]),
    dict(name="eng2001", seconds=120, seasons=[2001], saves=False, nations=["England"], f=["500000"], h=["842c00"]),
]


def test_cover():
    fmap = tp.prepare(dict(legs=[dict(x) for x in LEGS]))
    legs = fmap["legs"]
    chosen, missing = tp.cover(legs, ["f:83f3a0", "h:842c00"])
    check([lg["name"] for lg in chosen] == ["fan2016"], "one leg covers both items")
    chosen, missing = tp.cover(legs, ["h:842c00", "f:500000"])
    check([lg["name"] for lg in chosen] == ["eng2001"], "the cheapest leg that covers both")
    chosen, missing = tp.cover(legs, ["r:2017:Portugal", "t:2017:Portugal", "f:999999"])
    check({lg["name"] for lg in chosen} == {"fan2016", "fan2017"} and missing == ["f:999999"],
          "season S needs leg S and the season change of leg S-1; an item no leg runs is missing")
    check(not tp.covers(legs[2], "r:2001:Portugal"), "a single-nation leg does not cover another nation")
    check(tp.wall_time([400, 450, 120], 3) == 450 and tp.wall_time([400, 450, 120], 1) == 970, "schedule")


def test_ranges():
    rs = tp.to_ranges([0x401000, 0x401003, 0x401008, 0x401100])
    check(rs == [[0x401000, 0x401017], [0x401100, 0x40110f]], "instruction ranges")
    fmap = {"functions": {"401000": rs}}
    check(tp.functions_at(fmap, 0x401005) == [0x401000] and tp.functions_at(fmap, 0x401050) == [],
          "an address in a function")


def git(repo, *a):
    subprocess.run(["git", "-C", repo] + list(a), check=True, capture_output=True)


def test_plan_on_repo():
    with tempfile.TemporaryDirectory() as d:
        git(d, "init", "-q")
        git(d, "config", "user.email", "t@t")
        git(d, "config", "user.name", "t")
        files = {"src/recomp_rt/win/a.c": C_A, "src/recomp_rt/win/b.c": C_B, "tools/recomp/p.py": PY_TABLE,
                 "src/recomp_rt/rt.h": "#define R32(a) rd32(a)\nvoid rt_x(void);\n", "README.md": "x\n",
                 "docs/research/rules-0.6.0/por.tsv": "id\tseason\treal_season\tnation\tcomp_file\npor-1\t2016\tx\tPortugal\tp\n"}
        for p, t in files.items():
            os.makedirs(os.path.dirname(os.path.join(d, p)) or d, exist_ok=True)
            open(os.path.join(d, p), "w").write(t)
        git(d, "add", "-A")
        git(d, "commit", "-qm", "base")
        fmap = tp.prepare(dict(legs=[dict(x) for x in LEGS],
                               functions={"83f3a0": [[0x83f3a0, 0x83fb00]], "842c00": [[0x842c00, 0x842e00]]}))

        def plan_after(path, text):
            git(d, "checkout", "-q", "-B", "t", "master" if "master" in subprocess.run(
                ["git", "-C", d, "branch"], capture_output=True, text=True).stdout else "main")
            open(os.path.join(d, path), "w").write(text)
            git(d, "add", "-A")
            git(d, "commit", "-qm", "change")
            p = tp.analyse(d, "HEAD~1", "HEAD", fmap)
            return p

        p = plan_after("src/recomp_rt/win/a.c", C_A.replace("/* a macro */", "/* a better macro */"))
        check(not p.items and not p.everything, "a comment change needs no leg")
        p = plan_after("src/recomp_rt/win/a.c", C_A.replace("counter + STEP", "counter + STEP + 1"))
        check("h:842c00" in p.items and any("imp_GetTickCount" in w for w in p.everything),
              "a helper change reaches its hook, and an import of the runtime runs everything")
        p = plan_after("src/recomp_rt/win/a.c", C_A.replace("counter++;", "counter += 2;"))
        check(set(p.items) == {"h:944e46"} and not p.everything, "a hook change is its own item")
        p = plan_after("src/recomp_rt/win/b.c", C_B.replace("(void)a;", "(void)a; a++;"))
        check(set(p.items) == {"f:83f3a0"}, "a function of a patch entry gives the patched function")
        p = plan_after("tools/recomp/p.py", PY_TABLE.replace("eax = R32(ebp);", "eax = R32(ebp + 0u);"))
        check(set(p.items) == {"f:842c00"}, "a patch entry change gives its function")
        p = plan_after("src/recomp_rt/rt.h", "#define R32(a) rd32((a))\nvoid rt_x(void);\n")
        check(bool(p.everything), "a macro of rt.h runs everything")
        p = plan_after("src/recomp_rt/rt.h", "#define R32(a) rd32(a)\nvoid rt_x(void);\nvoid rt_y(void);\n")
        check(not p.everything and not p.items, "a new prototype in rt.h needs no leg")
        p = plan_after("README.md", "y\n")
        check(not p.items and not p.everything, "a document needs no leg")
        p = plan_after("docs/research/rules-0.6.0/por.tsv",
                       "id\tseason\treal_season\tnation\tcomp_file\npor-1\t2016\ty\tPortugal\tp\n")
        check(set(p.items) == {"r:2016:Portugal", "t:2016:Portugal"}, "a rules row gives its season items")
        p = plan_after("tools/recomp/translate.py", "x = 1\n")
        check(bool(p.everything), "an unknown file of the recompiler runs everything")


def main():
    for t in (test_parse, test_reach, test_py_regions, test_rules_rows, test_cover, test_ranges, test_plan_on_repo):
        t()
    if FAILS:
        print(f"{len(FAILS)} checks failed")
        return 1
    print("test_plan: all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
