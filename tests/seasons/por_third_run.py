#!/usr/bin/env python3
"""Portugal's third tier plays each season's real second stage (0.7.4 slices 12 and 12b; season_por_third.c).

Usage:
    python3 tests/seasons/por_third_run.py --logs <stderr.txt> [<stderr.txt> ...]
        reads the logs of format-row check runs (tests/seasons/rules_report_check.py --formats --keep) and checks the
        stages drawn in each season they hold against the real form of its source (REAL, a source a season)
    python3 tests/seasons/por_third_run.py <cm0102_recomp> <game folder> --save [--year 2013] [--keep <folder>]
        a season jump with Portugal and its extra division, changing rules on: leg 0 saves 14 days after the first
        phase of the second stage is drawn (RECOMP_TEST_POR_SAVE=group), leg 1 loads the save and plays the season out
    python3 tests/seasons/por_third_run.py --self-test

Each season of a log must show every stage of its form, with the real sizes, meetings and venues, and settle with the
second stage complete. A run ends with code 0 and shows no message box of the game.
"""
import os
import re
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

TAG = "recomp: por third: "

G = "drawn in slot"
WP = "https://en.wikipedia.org/wiki/"
# The real second stage of each season, read from its source (opened 2 December 2026), and not from the research note:
#   src     the page or document
#   groups  [(a kind of stage, how many, clubs in each, meetings)] as the source has them
#   ties    [(a kind of tie, how many, legs)]
#   start   the points taken into a relegation group: "half", "quarter", "place" (13 - place), "place6" (11 - place) or
#           "two" (11 - place and 1, 2 or 3 more from 15, 20 and 25 points; 0 with fewer than 10)
#   away    the away goals rule of the ties: "on" or "off" where a tie of the source shows it ("?" where none does)
# A season whose source does not give a fact holds None for it and that fact is not checked.
REAL = {
    2001: dict(src="docs/research/rules-0.6.0/por.tsv por-3 (RPO 402.02; the season page has no play-off table)",
               groups=[("play-out group", 1, 3, 1)], ties=[]),
    2005: dict(src=WP + "2005–06_Segunda_Divisão", ko=(4, 2, 1), away="off"),
    2006: dict(src=WP + "2006–07_Segunda_Divisão", ko=(4, 2, 1), away="?"),
    2007: dict(src=WP + "2007–08_Segunda_Divisão", ko=(4, 2, 1), away="off", start="half", promo=(4, 6), rel=(8, (3, 4))),
    2008: dict(src=WP + "2008–09_Segunda_Divisão", ko=(4, 2, 1), away="?", start="half", promo=(4, 6), rel=(4, (5, 6))),
    2009: dict(src=WP + "2009–10_Segunda_Divisão", groups=[("group of the zone winners", 1, 3, 2)]),
    2010: dict(src=WP + "2010–11_Segunda_Divisão", groups=[("group of the zone winners", 1, 3, 2)]),
    2011: dict(src=WP + "2011–12_Segunda_Divisão", groups=[("group of the zone winners", 1, 3, 2)]),
    2013: dict(src=WP + "2013–14_Campeonato_Nacional_de_Seniores", promo=(2, 8), rel=(8, (8, 8)), start="half", south=1,
               ns=True, away="?"),
    2014: dict(src=WP + "2014–15_Campeonato_Nacional_de_Seniores", promo=(2, 8), rel=(8, (8, 8)), start="half", south=0,
               ns=True, away="?"),
    2015: dict(src=WP + "2015–16_Campeonato_de_Portugal", promo=(2, 8), rel=(8, (8, 8)), start="half", south=1, ns=True,
               rounds=2, away="?"),
    2016: dict(src=WP + "2016–17_Campeonato_de_Portugal ; " + WP + "Template:2016–17_LigaPro_Relegation_play-offs",
               promo=(2, 8), rel=(8, (8, 8)), start="quarter", ns=True, rounds=2, cross=(1, 0), away="?"),
    2017: dict(src=WP + "2017–18_Campeonato_de_Portugal", ko8=True, away="on"),
    2018: dict(src=WP + "2018–19_Campeonato_de_Portugal", ko8=True, away="on"),
    2019: dict(src=WP + "2019–20_Campeonato_de_Portugal", l22=True),
    2020: dict(src=WP + "2020–21_Campeonato_de_Portugal", promo=(2, 4), qualify=(8, 4, 22)),
    2021: dict(src=WP + "2021–22_Liga_3_(Portugal) ; " + WP + "2021–22_Liga_Portugal_2", liga3=2, start="place",
               cross=(0,), away="?"),
    2022: dict(src=WP + "2022–23_Liga_3_(Portugal) ; " + WP + "2022–23_Liga_Portugal_2", liga3=2, start="place",
               cross=(0,), away="?"),
    2023: dict(src="https://futalgarve.agr-tc.pt/2024/Formatos/LIGA%203_FORMATO_23-24.pdf ; " + WP +
               "2023–24_Liga_Portugal_2", liga3=1, start="place6", cross=(0,), away="?"),
    2024: dict(src=WP + "2024–25_Liga_3_(Portugal) ; https://pt.wikipedia.org/wiki/Liga_3_de_2024–25 ; " + WP +
               "2024–25_Liga_Portugal_2", liga3=1, start="two", cross=(0,), away="off"),
    2025: dict(src=WP + "2025–26_Liga_3_(Portugal) ; " + WP + "2025–26_Liga_Portugal_2", liga3=1, start="two", cross=(1,),
               away="?"),
    # 2026/27 and 2027/28: no source of the second stage yet. The stages are checked, the start points and the home side
    # are not.
    2026: dict(src="none found", liga3=1),
    2027: dict(src="none found", liga3=1),
}
REAL[2002] = dict(REAL[2001], src=WP + "2002–03_Segunda_Divisão_B ; por.tsv por-12", sizes=[20, 19, 20])
REAL[2003] = dict(REAL[2001], src=WP + "2003–04_Segunda_Divisão_B ; por.tsv por-21", sizes=[19, 20, 20])
REAL[2004] = dict(src=WP + "2004–05_Segunda_Divisão_B", sizes=[20, 19, 20])
REAL[2012] = dict(src=WP + "2012–13_Segunda_Divisão", sizes=[16, 16, 16])
# The clubs of each real series or zone (the tables of the season's source). A season of a game that starts in it may
# lack a club only when its database has no club of that name (L28); such a season is listed in the research note.
for _y, _s in ((2005, [14, 14, 14, 16]), (2006, [14] * 4), (2007, [14, 13, 14, 14]), (2008, [12, 12, 11, 12]),
               (2009, [15, 16, 16]), (2010, [16] * 3), (2011, [16] * 3), (2013, [10] * 8), (2014, [10] * 8),
               (2015, [10] * 8), (2016, [10] * 8), (2017, [16] * 5), (2018, [18] * 4), (2019, [18] * 4), (2020, [12] * 8),
               (2021, [12] * 2), (2022, [12] * 2), (2023, [10] * 2), (2024, [10] * 2), (2025, [10] * 2)):
    REAL[_y]["sizes"] = _s
# The sizes at a new game of the season: the real clubs that its season database holds (docs/research/rules-0.6.0/
# por-clubs.tsv; the missing clubs by name in docs/research/2026-12-02-portugal-third-tier.md, L28). Only the first season
# of a log may play them.
SHORT = {2003: [19, 19, 19], 2004: [19, 17, 20], 2005: [13, 12, 11, 15], 2006: [13, 13, 12, 12], 2007: [14, 11, 10, 12],
         2008: [12, 10, 8, 10], 2009: [12, 12, 12], 2010: [14, 11, 15], 2011: [15, 16, 16],
         2013: [10, 9, 10, 9, 8, 10, 10, 8], 2015: [10, 9, 10, 10, 10, 10, 10, 9], 2018: [16, 18, 16, 17],
         2020: [10, 10, 12, 11, 11, 12, 8, 12], 2021: [12, 11]}
# The clubs that leave the tier at the end of each season (the rows of docs/research/rules-0.6.0/por.tsv, which name their
# pages: direct places, play-out and second stage; 2020/21: all but the 22 that stay and the 2 that go up). The change of the
# next season logs the count.
DOWN = {2001: 14, 2002: 12, 2003: 12, 2004: 11, 2005: 14, 2006: 12, 2007: 19, 2008: 12, 2009: 14, 2010: 14, 2011: 14, 2012: 6,
        2013: 20, 2014: 20, 2015: 22, 2016: 22, 2017: 30, 2018: 20, 2019: 0, 2020: 72, 2021: 4, 2022: 8, 2023: 4, 2024: 4,
        2025: 4}
LEFT = re.compile(r"recomp: new divisions: por_second_b (\d+): (\d+) relegated")
# The play-outs, home first, by the series of the relegation groups (the tables and play-out matches of the source).
REAL[2013]["out"] = ["AH", "BG", "CF", "DE"]
REAL[2014]["out"] = ["DB", "AC", "FE", "HG"]
REAL[2015]["out"] = ["DG", "EH", "CB", "AF"]
REAL[2016]["out"] = ["EB", "FA", "CG", "DH"]
REAL[2015]["away"] = "off"      # Arões 1-1 and 0-0 Nogueirense went to penalties
KO4_HOME = {2005: "BA DC", 2006: "BA DC", 2007: "BA CD", 2008: "BA DC"}


def want(y, short=None):
    """The lines that the game must show for the source's facts."""
    r, w = REAL.get(y), []
    if not r:
        return w
    for kind, n, size, meetings in r.get("groups", []):
        w += [(f"{kind} of {size} {G}", n), (f"{meetings} meeting", n)]
        if kind == "play-out group":
            w.append(("at neutral grounds", n))
    if "ko" in r:
        w += [("play-off of the " + ("group" if "promo" in r else "zone") + " winners " + G, 1),
              ("final of one match at a neutral ground", 1)]
    if "ko" in r and "promo" in r:
        w += [(f"promotion group of {r['promo'][1]} {G}", 4), ("relegation group of", r["rel"][0])]
    if r.get("ns"):
        w += [(f"promotion group {x} of {r['promo'][1]} {G}", 1) for x in ("North", "South")]
        w += [("relegation group of " + ("" if short else "8"), 8), ("final of the group winners " + G, 1), ("at a neutral ground", 1),
              ("play-out " + G, 4)]
        w.append(("tie with the Segunda Liga " + G, 2) if "cross" in r else ("runners-up play-off " + G, 1))
        if r.get("rounds") == 2:
            w.append(("play-out, second round " + G, 2))
    if r.get("ko8"):
        w += [("quarter-final " + G, 4), ("semi-finals and final " + G, 1)]
    if r.get("l22"):
        w.append(("none down (L22)", 1))
    if "qualify" in r:
        w += [(f"promotion group {x} of {r['promo'][1]} {G}", 1) for x in ("North", "South")]
        w += [(f"Liga 3 qualification group of {r['qualify'][1]} {G}", r["qualify"][0]),
              ("final of the group winners " + G, 1)]
    if r.get("liga3") == 2:
        w += [(f"promotion series {x} of 4 {G}", 1) for x in "12"]
        w += [("relegation series of " if short else "relegation series of 4 " + G, 4), ("final of the series winners " + G, 1),
              ("runners-up play-off " + G, 1), ("tie with Liga Portugal 2's 16th " + G, 1)]
    if r.get("liga3") == 1:
        w += [("promotion series of 8 " + G, 1), ("relegation series A of 6 " + G, 1),
              ("relegation series B of 6 " + G, 1), ("tie with Liga Portugal 2's 16th " + G, 1)]
    return w


REL = re.compile(r"relegation group of (\d+) drawn")
STAY = re.compile(r"(\d+) clubs stay for Liga 3")
GROUP = re.compile(r"^\d+: (.*?) of \d+ drawn in slot \d+, .*? to the season change\): (.*?)(?:; start points (.*))?$")
TIE = re.compile(r"^\d+: (.*?) drawn in slot \d+: (.*?) v (.*?), 2 legs, away goals (on|off)")
KO = re.compile(r"semi-finals (.*?) v (.*?) and (.*?) v (.*?), two legs, away goals (on|off)")


def bonus(kind, place, points):
    if kind == "place":
        return 13 - place
    if kind == "place6":
        return 11 - place
    if points < 10:
        return 0
    return 11 - place + (3 if points >= 25 else 2 if points >= 20 else 1 if points >= 15 else 0)


def clubs(text):
    return [x.strip() for x in text.split(",")]


def detail(y, mine, short=None):
    """The faults of a season against its source beyond the counts of stages."""
    r, out = REAL.get(y, {}), []
    groups = [(m.group(1), clubs(m.group(2)), [int(x) for x in (m.group(3) or "").split()])
              for x in mine for m in [GROUP.match(x)] if m]
    ties = [m.groups() for x in mine for m in [TIE.match(x)] if m]
    rule = r.get("away")
    if rule in ("on", "off"):
        seen = {m.group(3 + 1) for x in mine for m in [TIE.match(x)] if m} | {m.group(5) for x in mine for m in [KO.search(x)]
                                                                         if m}
        if seen != {rule}:
            out.append(f"{y}: away goals {sorted(seen)}, the source has {rule}")
    series = {}
    for x in mine:
        m = re.match(r"^\d+: series ([A-H]): (.*)$", x)
        if m:
            series[m.group(1)] = [(c.rsplit("=", 1)[0].strip(), int(c.rsplit("=", 1)[1])) for c in m.group(2).split(",")]
    at = {}
    for s, l in series.items():
        for i, (c, p) in enumerate(l):
            at.setdefault(c, (s, i + 1, p))     # two records of one name: the better placed
    need = short or r.get("sizes")
    if series and need and [len(series[s]) for s in sorted(series)] != need:
        out.append(f"{y}: series of {[len(series[s]) for s in sorted(series)]}, want {need} (the source {r['sizes']})")
    if "sizes" in r and "src" in r and not series and (r.get("groups") or r.get("ko") or r.get("promo") or r.get("ko8")):
        out.append(f"{y}: no line of the series")

    def codes(name):
        return [sorted(f"{at.get(c, ('?', 0))[0]}{at.get(c, ('?', 0))[1]}" for c in g[1]) for g in groups
                if g[0].startswith(name)]
    if "qualify" in r:
        need = [sorted(x.split()) for x in ("A2 A3 B4 B5", "B2 B3 A4 A5", "C2 C3 D4 D5", "D2 D3 C4 C5", "E2 E3 F4 F5",
                                            "F2 F3 E4 E5", "G2 G3 H4 H5", "H2 H3 G4 G5")]
        if codes("Liga 3 qualification") != need:
            out.append(f"{y}: qualification groups {codes('Liga 3 qualification')}")
        if codes("promotion group") != [["A1", "B1", "C1", "D1"], ["E1", "F1", "G1", "H1"]]:
            out.append(f"{y}: promotion groups {codes('promotion group')}")
    if r.get("ns"):
        for x, l in (("North", "ABCD"), ("South", "EFGH")):
            if codes("promotion group " + x) != [sorted(s + p for s in l for p in "12")]:
                out.append(f"{y}: promotion group {x} {codes('promotion group ' + x)}")
        got = codes("relegation group")
        for i, s in enumerate("ABCDEFGH"):
            other = "BADCFEHG"[i] if y == 2016 else s
            need = sorted([f"{s}{p}" for p in range(3, 7)] + [f"{other}{p}" for p in range(7, 11)
                                                              if p <= len(series.get(other, [0] * 10))])
            if i >= len(got) or got[i] != need:
                out.append(f"{y}: relegation group {s} {got[i] if i < len(got) else None}, the source has {need}")
        rel = [set(g[1]) for g in groups if g[0].startswith("relegation group")]
        pairs = ["".join(next(("ABCDEFGH"[i] for i, g in enumerate(rel) if c in g), "?") for c in (t[1], t[2]))
                 for t in ties if t[0] == "play-out"]
        if pairs != r["out"]:
            out.append(f"{y}: play-outs {pairs}, the source has {r['out']}")
    if y in KO4_HOME:
        ko = [m.groups()[:4] for x in mine for m in [KO.search(x)] if m]
        winners = " ".join("".join(at.get(c, ("?",))[0] for c in k) for q in ko for k in (q[:2], q[2:]))
        if winners != KO4_HOME[y]:
            out.append(f"{y}: semi-finals {winners}, the source has {KO4_HOME[y]}")
    if r.get("start") in ("half", "quarter"):
        n = 2 if r["start"] == "half" else 4
        for name, cs, start in groups:
            if not name.startswith("relegation group") and not (name == "promotion group" and "ko" in r):
                continue
            need = [-(-at[c][2] // n) if c in at else None for c in cs]
            if start != need:
                out.append(f"{y}: {name}: start points {start}, the source gives {need}")
    if r.get("liga3") == 2:
        side = {c: i for i, g in enumerate(g for g in groups if g[0].startswith("promotion series")) for c in g[1]}
        for what, home, away, _ in ties:
            if what == "runners-up play-off" and side.get(home) != 0:
                out.append(f"{y}: runners-up play-off: {home} at home first, the source has series 1's club")
    if y == 2016:
        north = {c for g in groups if g[0] == "promotion group North" for c in g[1]}
        cross = [t for t in ties if t[0].startswith("tie with")]
        if len(cross) == 2 and not (cross[0][2] in north and cross[1][1] not in north):
            out.append(f"{y}: the 17th meets the North runner-up, the 18th the South runner-up: {cross}")
    if r.get("liga3") and len(series) != 2:
        out.append(f"{y}: no line of the two series")
    if r.get("liga3") and len(series) == 2:
        def places(name):
            return [[at.get(c, ("?", 0, 0)) for c in g[1]] for g in groups if g[0].startswith(name)]
        if r["liga3"] == 2:
            got = [sorted(f"{p}{s}" for s, p, _ in g) for g in places("promotion series")]
            if got != [sorted("1A 2B 3B 4A".split()), sorted("1B 2A 3A 4B".split())]:
                out.append(f"{y}: promotion series {got}")
            got = [sorted(p for _, p, _ in g) for g in places("relegation series")]
            sides = [{s for s, _, _ in g} for g in places("relegation series")]
            all4 = [[p for p in g if p <= n] for n in (need or [12, 12]) for g in ([5, 7, 9, 11], [6, 8, 10, 12])]
            if got != all4 or sides != [{"A"}, {"A"}, {"B"}, {"B"}]:
                out.append(f"{y}: relegation series {got} {sides}")
        if "start" in r:
            for name, cs, start in groups:
                if not name.startswith("relegation series"):
                    continue
                need = [bonus(r["start"], at[c][1], at[c][2]) if c in at else None for c in cs]
                if start != need:
                    out.append(f"{y}: {name}: start points {start}, the source gives {need}")
    if "south" in r:
        side = {c: g[0].split()[-1] for g in groups if g[0].startswith("promotion group ") for c in g[1]}
        for what, home, away, _ in ties:
            if what == "runners-up play-off" and side.get(home) != ("South" if r["south"] else "North"):
                out.append(f"{y}: runners-up play-off: {home} ({side.get(home)}) at home first")
    if "cross" in r:
        promo = {c for g in groups if g[0].startswith("promotion") for c in g[1]}
        cross = [t for t in ties if t[0].startswith("tie with")]
        for (what, home, away, _), upper in zip(cross, r["cross"]):
            if (home not in promo) != bool(upper) or (away in promo) != bool(upper):
                out.append(f"{y}: {what}: {home} at home first to {away}, the source has the "
                           f"{'upper' if upper else 'lower'} club first")
    return out


def starts_short(y, lines):
    """1 when season y of a log has the series of SHORT."""
    got = [x.count("=") for x in lines if re.match(rf"{y}: series [A-H]: ", x)]
    return y in SHORT and got == SHORT[y]


def faults(log):
    """What each season of a log lacks. Pure, so that --self-test can run it on made-up logs."""
    lines = [x.split(TAG, 1)[1] for x in log.splitlines() if TAG in x]
    seasons = sorted({int(m.group(1)) for x in lines for m in [re.match(r"(\d{4}) \(edition", x)] if m})
    out = []
    for m in LEFT.finditer(log):
        y, n = int(m.group(1)) - 1, int(m.group(2))
        if y in DOWN and n != DOWN[y] and not (seasons and y == seasons[0] and starts_short(y, lines)):
            out.append(f"{y}: {n} clubs left the tier, the source has {DOWN[y]}")
    for y in seasons:
        mine = [x for x in lines if x.startswith(f"{y}: ")]
        settled = [x for x in mine if "settled (" in x]
        if not settled:
            # the last season of a run ends before its second stage
            continue
        if not any("settled (the second stage is complete)" in x for x in settled):
            out.append(f"{y}: settled as {settled}")
        short = SHORT[y] if y == seasons[0] and starts_short(y, lines) else None
        for text, n in want(y, short):
            got = sum(text in x for x in mine)
            if n and got != n:
                out.append(f"{y}: {got} lines with {text!r}, want {n}")
        sizes = [int(m.group(1)) for x in mine for m in [REL.search(x)] if m]
        rel = REAL.get(y, {}).get("rel")
        if rel and any(not (2 if short else rel[1][0]) <= n <= rel[1][1] for n in sizes):
            out.append(f"{y}: relegation groups of {sorted(set(sizes))}, want {rel[1]}")
        if "qualify" in REAL.get(y, {}) and any("Liga 3 qualification" in x for x in mine):
            stay = [int(m.group(1)) for x in mine for m in [STAY.search(x)] if m]
            if stay != [REAL[y]["qualify"][2]]:
                out.append(f"{y}: clubs that stay for Liga 3 {stay}, want [{REAL[y]['qualify'][2]}]")
        out += detail(y, mine, short)
        out += [f"{y}: {x}" for x in mine if "not played" in x or "cannot end" in x]
    return out, seasons


def run_logs(paths):
    failed = 0
    for p in paths:
        log = open(p, encoding="latin-1").read()
        out, seasons = faults(log)
        print(f"{p}: seasons {seasons[0] if seasons else '-'} to {seasons[-1] if seasons else '-'}: "
              f"{'PASS' if not out else 'FAIL'}")
        for x in out:
            print("  " + x)
        failed |= bool(out)
    return 1 if failed else 0


def run_save(program, game, year, keep):
    import rules_report_check as rrc
    import smoke_run
    import soak_run
    import uefa_formats_run as ufr
    work = keep or tempfile.mkdtemp(prefix="por_third_")
    leg0, leg1 = os.path.join(work, "leg0"), os.path.join(work, "leg1")
    code, _ = rrc.run(program, game, year + 1, year, None, ["Portugal"], ["portugal"], leg0, 21600,
                      {"changing_rules": "on"}, {"RECOMP_TEST_POR_SAVE": "group"}, stop_on_box=True)
    save = os.path.join(leg0, "user", smoke_run.SAVE_NAME)
    if code != 0 or not os.path.exists(save):
        print(f"FAIL save: leg 0 ended with code {code}, save {os.path.exists(save)}")
        return 1
    log0 = open(os.path.join(leg0, "stderr.txt"), encoding="latin-1").read()
    o = {"program": program, "game": game, "rules": "on", "database": None, "nations": ["Portugal"],
         "extra": ["portugal"], "start": year, "last": year + 1, "seed": 1, "timeout": 21600}
    code, _took, box = soak_run.load_leg(o, leg1, save, 0)
    log1 = open(os.path.join(leg1, "stderr.txt"), encoding="latin-1").read()
    found, _ = ufr.boxes(leg1)
    fails = []
    if code != 0 or box or found:
        fails.append(f"leg 1 ended with code {code}, box {box} {found}")
    if not any(f"{TAG}{year}: " in x and "drawn in slot" in x for x in log0.splitlines()):
        fails.append(f"leg 0 drew no stage of {year}")
    done = [x for x in log1.splitlines() if f"{TAG}{year}: settled (the second stage is complete)" in x]
    if not done:
        fails.append(f"leg 1 did not play the second stage of {year} out")
    drawn = [x for x in log1.splitlines() if f"{TAG}{year}: " in x and "drawn in slot" in x]
    print(f"save {year}: leg 1 drew {len(drawn)} later stages; {done[0] if done else 'not settled'}")
    for x in fails:
        print("FAIL save: " + x)
    if not fails:
        print("PASS")
    return 1 if fails else 0


def self_test():
    good = "\n".join([
        f"{TAG}2001 (edition 2001): form 1, stage count 4",
        f"{TAG}2001: play-out group of 3 drawn in slot 2, 1 meeting at neutral grounds, 16 days (68 to the season "
        "change): a, b, c",
        f"{TAG}2001: settled (the second stage is complete): b down, c down",
        f"{TAG}2002 (edition 2002): form 1, stage count 4",
    ])
    out, seasons = faults(good)
    assert not out and seasons == [2001, 2002], (out, seasons)
    bad = good.replace("1 meeting at neutral grounds", "2 meetings")
    assert faults(bad)[0], "a play-out of two meetings fails"
    worse = good.replace("the second stage is complete", "the nearest form")
    assert faults(worse)[0], "a nearest form fails"
    # 2008/09: a wrong size, a wrong pair, wrong start points.
    real = dict(zip("ABCD", (12, 12, 11, 12)))
    lines = [f"{TAG}2008 (edition 2008): form 11, stage count 12"]
    for s, n in real.items():
        lines.append(f"{TAG}2008: series {s}: " + ", ".join(f"{s}{i}={40 - 2 * i}" for i in range(1, n + 1)))
    end = "2 meetings, 70 days (100 to the season change): "
    for s in real:
        lines.append(f"{TAG}2008: promotion group of 6 drawn in slot 3, " + end + ", ".join(f"{s}{i}" for i in range(1, 7)) +
                     "; start points 19 18 17 16 15 14")
    for s, n in real.items():
        lines.append(f"{TAG}2008: relegation group of {n - 6} drawn in slot 7, " + end +
                     ", ".join(f"{s}{i}" for i in range(7, n + 1)) + "; start points " +
                     " ".join(str(20 - i) for i in range(7, n + 1)))
    lines += [f"{TAG}2008: play-off of the group winners drawn in slot 11: semi-finals B1 v A1 and D1 v C1, two legs, away "
              "goals off; final of one match at a neutral ground",
              f"{TAG}2008: settled (the second stage is complete): A1 up, C1 up"]
    ok = "\n".join(lines)
    assert not faults(ok)[0], faults(ok)
    for x, y, why in ((", C11=18", "", "a series of 10"), ("B1 v A1", "A1 v B1", "the home side"),
                      ("points 19 18", "points 38 18", "whole points")):
        assert x in ok and faults(ok.replace(x, y))[0], why + " fails"
    # A start in 2008 lacks real clubs (SHORT): the sizes of the database pass in the first season of a log alone.
    few = "\n".join(x for x in ok.splitlines() if "relegation group" not in x)
    for s, n in zip("ABCD", SHORT[2008]):
        drop = [f", {s}{i}={40 - 2 * i}" for i in range(n + 1, 13)]
        for d in drop:
            few = few.replace(d, "", 1)
        few += f"\n{TAG}2008: relegation group of {n - 6} drawn in slot 7, " + end + \
               ", ".join(f"{s}{i}" for i in range(7, n + 1)) + "; start points " + \
               " ".join(str(20 - i) for i in range(7, n + 1))
    assert not faults(few)[0], faults(few)
    assert faults(f"{TAG}2007 (edition 2007): form 4, stage count 12\n" + few)[0], "a later season with the short sizes fails"
    # Liga 3 2024/25: the source's start points from place and points, the lower club at home first, away goals off.
    def names(s):
        return [f"{s}{i}" for i in range(1, 11)]
    pa, pb = [35, 33, 31, 30, 27, 26, 23, 19, 12, 8], [33, 29, 27, 26, 26, 24, 23, 22, 16, 13]
    l3 = [f"{TAG}2024 (edition 2024): form 8, stage count 6"]
    for s, pts in (("A", pa), ("B", pb)):
        l3.append(f"{TAG}2024: series {s}: " + ", ".join(f"{c}={p}" for c, p in zip(names(s), pts)))
    tail = "2 meetings, 98 days (120 to the season change): "
    l3.append(f"{TAG}2024: promotion series of 8 drawn in slot 1, " + tail + ", ".join(names("A")[:4] + names("B")[:4]))
    for s, sp in (("A", "9 8 6 4 2 0"), ("B", "9 7 6 5 3 1")):
        l3.append(f"{TAG}2024: relegation series {s} of 6 drawn in slot 2, " + tail + ", ".join(names(s)[4:]) +
                  f"; start points {sp}")
    l3 += [f"{TAG}2024: tie with Liga Portugal 2's 16th drawn in slot 4: A2 v Up, 2 legs, away goals off",
           f"{TAG}2024: settled (the second stage is complete): A1 up"]
    l3 = "\n".join(l3)
    assert not faults(l3)[0], faults(l3)
    for x, y, why in (("9 8 6 4 2 0", "6 5 4 3 2 1", "the points of 2023/24"), ("A2 v Up", "Up v A2", "the home side"),
                      ("away goals off", "away goals on", "the away goals")):
        assert faults(l3.replace(x, y))[0], why + " fail"
    print("self-test PASS")
    return 0


def main(argv):
    if "--self-test" in argv:
        return self_test()
    if argv[1:2] == ["--logs"]:
        return run_logs(argv[2:])
    if "--save" in argv:
        year = int(argv[argv.index("--year") + 1]) if "--year" in argv else 2013
        keep = argv[argv.index("--keep") + 1] if "--keep" in argv else None
        return run_save(argv[1], argv[2], year, keep)
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
