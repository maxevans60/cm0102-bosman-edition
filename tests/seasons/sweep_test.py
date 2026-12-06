#!/usr/bin/env python3
"""ctest of tests/seasons/sweep.py without a game: the plan reader, the years of a shard, the legs and their order,
the coverage of the plan in the repo, and the readers of findings.

Usage:
    python3 -I tests/seasons/sweep_test.py
"""
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import sweep as sw  # noqa: E402


def main():
    bad = []

    def check(name, got, want):
        if got != want:
            bad.append(f"{name}: got {got!r}, want {want!r}")

    def raises(name, fn):
        try:
            fn()
        except ValueError as e:
            return str(e)
        bad.append(f"{name}: no ValueError")
        return ""

    check("years range", sw.years_of("2016-2019"), [2016, 2017, 2018, 2019])
    check("years mix", sw.years_of("2020,2016-2017"), [2016, 2017, 2020])

    with tempfile.TemporaryDirectory() as d:
        p = os.path.join(d, "plan.tsv")

        def write(rows):
            with open(p, "w") as f:
                f.write("# comment\nname\tnations\tyears\tformats\test_s\tfinds\n")
                f.write("".join("\t".join(r) + "\n" for r in rows))

        write([("a", "Italy,Spain", "each", "Italy,Spain,UEFA", "200", "formats"),
               ("b", "all", "every:4", "*", "600", "all"),
               ("c", "Brazil", "every:2+1", "Brazil", "150", "x"),
               ("d", "Japan", "2017,2019", "Japan", "100", "y")])
        shards = sw.read_plan(p)
        check("names", [s.name for s in shards], ["a", "b", "c", "d"])
        check("loaded a", shards[0].loaded(), ["England", "Italy", "Spain"])
        check("loaded all", len(shards[1].loaded()), 27)
        check("formats all", shards[1].formats, ["*"])
        years = list(range(2016, 2024))
        check("each", sw.shard_years(shards[0], years), years)
        check("every 4", sw.shard_years(shards[1], years), [2016, 2020])
        check("every 2+1", sw.shard_years(shards[2], years), [2017, 2019, 2021, 2023])
        check("list", sw.shard_years(shards[3], years), [2017, 2019])
        legs = sw.plan_legs(shards, years)
        check("leg count", len(legs), 8 + 2 + 4 + 2)
        check("longest first", [l.shard.name for l in legs[:3]], ["b", "b", "a"])
        check("all new without checkpoints", {l.kind for l in legs if l.shard.name == "b"}, {"new"})
        legs = sw.plan_legs(shards, years, "/ck", {"cp-2016.sav"})
        b = [l for l in legs if l.shard.name == "b"]
        check("all load from checkpoint", [(l.year, l.kind, l.src) for l in b],
              [(2016, "load", "/ck/cp-2016.sav"), (2020, "new", None)])
        legs = sw.plan_legs(shards, [2017], "/ck", {"a/cp-2017.sav", "cp-2017.sav"})
        check("shard checkpoint", [(l.shard.name, l.kind, l.src) for l in legs if l.shard.name in "ad"],
              [("a", "load", "/ck/a/cp-2017.sav"), ("d", "new", None)])
        ck = os.path.join(d, "ck")
        os.makedirs(os.path.join(ck, "a"))
        for f in ("cp-2017.sav", "a/cp-2018.sav", "a/other.sav"):
            open(os.path.join(ck, f), "w").close()
        check("have checkpoints", sw.have_checkpoints(ck), {"cp-2017.sav", "a/cp-2018.sav"})
        check("estimate 1 game", sw.estimate_wall(sw.plan_legs(shards, [2016]), 1), 600 + 200)
        check("estimate 2 games", sw.estimate_wall(sw.plan_legs(shards, [2016]), 2), 600)
        holes = sw.coverage(shards, [2016, 2017], {2016: {"Italy", "AFC"}, 2017: {"Italy", "Japan"}})
        check("holes 2017", [h for h in holes if h.startswith("2017: no leg loads")][:1] != [], True)
        check("no hole 2016 nations", [h for h in holes if h.startswith("2016: no leg loads")], [])
        check("no hole 2016 rows", [h for h in holes if h.startswith("2016: no leg checks")], [])
        check("hole 2017 rows", [h for h in holes if "format rows" in h and h.startswith("2017")], [])
        write([("a", "Italy", "each", "Italy", "1", "")])
        check("no all leg", any("no all-nations" in h for h in sw.coverage(sw.read_plan(p), [2016])), True)
        write([("a", "Itlay", "each", "Italy", "1", "")])
        check("bad nation", "Itlay" in raises("bad nation", lambda: sw.read_plan(p)), True)
        write([("a", "Italy", "each", "Italy", "1", ""), ("a", "Spain", "each", "Spain", "1", "")])
        check("twice", "twice" in raises("twice", lambda: sw.read_plan(p)), True)
        write([("a", "Italy", "weekly", "Italy", "1", "")])
        check("bad years", "years" in raises("bad years", lambda: sw.read_plan(p)), True)

        # The log reader: a box keyed by its address, a net line, a check line.
        log = os.path.join(d, "stderr.txt")
        with open(log, "w") as f:
            f.write("recomp: message box from 0x6dd421: Error\n"
                    "recomp: season change net: eng_prm 2020\n"
                    "recomp: check failed: squad_twice: club 5\n"
                    "recomp: other line\n")
        check("log findings", [(k, key) for k, key, _ in sw.log_findings(log)],
              [("box", "0x6dd421"), ("net", "eng_prm 2020"), ("check", "squad_twice")])
        fnd = os.path.join(d, "findings.tsv")
        with open(fnd, "w") as f:
            f.write("shard\tyear\tkind\tkey\ttext\na\t2016\tformat\t2016 ita_cup ita-1\tx\nb\t2017\tbox\t0x1\ty\n")
        check("compare keys", sw.compare_keys(fnd), {("format", 2016, "2016 ita_cup ita-1"), ("box", 2017, "0x1")})
        check("compare keys shard", sw.compare_keys(fnd, {"b"}), {("box", 2017, "0x1")})
    check("sets", sw.parse_sets("e=England;i=Italy;w=all"),
          [("e", ["England"]), ("i", ["England", "Italy"]), ("w", ["all"])])

    # The plan in the repo loads every nation each year and checks every row nation of the format table.
    shards = sw.read_plan(sw.PLAN)
    years = list(range(2016, 2027))
    holes = sw.coverage(shards, years, sw.format_row_nations(years))
    check("repo plan holes", holes, [])

    for b in bad:
        print(f"FAIL  {b}")
    print("PASS" if not bad else f"FAILED: {len(bad)}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
