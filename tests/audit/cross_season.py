#!/usr/bin/env python3
"""Cross-season audit of the players (test framework layer L4): compares the new games of consecutive start years.

A player in the game of start year Y and in the game of start year Y + 1 should be one year older there, keep every
career row of Y, and keep his joined date when he stays at his club. A database made from the data of an earlier
season shows here: the same age in both games, careers that end a year early, recent moves shown as just signed.

Usage:
    python3 tests/audit/cross_season.py --runs <state_run.py keep folder> --years 2005-2008 [--out <audit.md>]
        [--rows <rows.tsv>] [--examples 12]

Each y<year>/dump needs the phases load (the data as the files hold it), create (after the year shifts of
season_dates.c, with careers.tsv) and start-<year> (the first turn: the shown age and the joined date). A dump made
before the create phase existed has no careers: the history check then says "no careers".

Matching: players (staff with player data) by first name, second name, common name and the day of birth in the year
(born_day). The birth year is left out of the key, because a wrong birth year is one of the faults. A key held by two
people in either game is left out.

Checks of each pair (Y, Y + 1), per matched player:
    age        the shown age at the start rises by 1 (counts of 0, 1 and other)
    born       the birth year after the shift is the same (the raw years of the files and the shifts are given too)
    history    no career row (year, club) of Y is missing in Y + 1; the newest career year moves on
    joined     at the same club in both games: the joined year stays (the years at the club move on); a joined year of
               Y or Y + 1 in the game of Y + 1 while the game of Y has an earlier one is "shown as just signed"
    position   the best position rating (goalkeeper to attacker) or the set of positions rated 15 or more changes

Origin: for each fault the raw rows of the files are compared too. A fault whose raw rows agree in both databases
(the same raw birth year, the same raw career) while the shifts differ by 1 is the data of the later database: it
holds the earlier season's rows. A fault whose raw rows differ by the shift difference but whose shifted rows are
wrong is our code.
"""
import collections
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from state_audit import read_tsv, num, plain  # noqa: E402

POS_NAMES = ["GK", "SW", "D", "DM", "M", "AM", "FC", "WB", "R", "L", "C"]
SHIFT_LINE = re.compile(r"recomp: season dates: (.+?) \(data (\d+)\) in (\d+): birth ([+-]\d+), joined ([+-]\d+).*?"
                        r"careers ([+-]\d+) \(kept ([+-]\d+)\)")


def years_of(text):
    out = []
    for part in text.split(","):
        a, _, b = part.partition("-")
        out += list(range(int(a), int(b or a) + 1))
    return out


def key_of(s):
    return (plain(s.get("first")), plain(s.get("second")), plain(s.get("common")), num(s.get("born_day")))


class Game:
    """One start year's dump: the players at the start, with their raw and shifted rows."""

    def __init__(self, run, year):
        self.year = year
        dump = os.path.join(run, f"y{year}", "dump")
        self.ok = os.path.isfile(os.path.join(dump, f"start-{year}", "done.txt"))
        self.shift = self.read_shift(os.path.join(run, f"y{year}", "stderr.txt"))
        if not self.ok:
            return
        start = read_tsv(os.path.join(dump, f"start-{year}", "staff.tsv"))
        load_path = os.path.join(dump, "load")
        create_path = os.path.join(dump, "create")
        # The staff rows of the load and of the creation are not the rows of the start (the game drops and moves
        # rows when it makes the game): they are found by names and a day of birth within one day (a shift from
        # or into a leap year moves the day).
        load = by_names(read_tsv(os.path.join(load_path, "staff.tsv"))) if os.path.isdir(load_path) else {}
        create_rows = read_tsv(os.path.join(create_path, "staff.tsv")) \
            if os.path.isfile(os.path.join(create_path, "staff.tsv")) else []
        create = by_names(create_rows)
        self.has_careers = os.path.isfile(os.path.join(create_path, "careers.tsv"))
        careers = collections.defaultdict(list)
        raw = collections.defaultdict(list)
        if self.has_careers:
            for c in read_tsv(os.path.join(create_path, "careers.tsv")):
                careers[c["staff_row"]].append((num(c["year"]), c["club"], c["row"], num(c["apps"]), num(c["goals"])))
        if os.path.isfile(os.path.join(load_path, "careers.tsv")):
            for c in read_tsv(os.path.join(load_path, "careers.tsv")):
                raw[c["staff_row"]].append((num(c["year"]), c["club"], c["row"], num(c["apps"]), num(c["goals"])))
        seen = collections.Counter(key_of(s) for s in start if s.get("player") == "1")
        self.players = {}
        for s in start:
            if s.get("player") != "1" or num(s.get("born_day")) is None:
                continue
            k = key_of(s)
            if seen[k] != 1 or not k[1]:
                continue
            l, c = find(load, s), find(create, s)
            self.players[k] = dict(
                row=s["row"], id=s["id"], name=" ".join(x for x in (s["first"], s["second"]) if x)
                + (f" ({s['common']})" if s.get("common") else ""),
                age=num(s["age"]), born=num(s["born_year"]), raw_born=num(l.get("born_year")),
                club=s["club"], joined=num(s["joined_year"]), raw_joined=num(l.get("joined_year")),
                positions=c.get("positions") or s.get("positions") or "",
                careers=sorted(careers.get(c.get("row"), [])), raw_careers=sorted(raw.get(l.get("row"), [])))

    @staticmethod
    def read_shift(path):
        if not os.path.isfile(path):
            return None
        with open(path, encoding="cp1252", errors="replace") as f:
            for line in f:
                m = SHIFT_LINE.search(line)
                if m:
                    return dict(db=m.group(1), data=int(m.group(2)), birth=int(m.group(4)),
                                joined=int(m.group(5)), careers=int(m.group(6)), kept=int(m.group(7)))
        return dict(db="(no shift line)", data=0, birth=0, joined=0, careers=0, kept=0)


def by_names(rows):
    out = collections.defaultdict(list)
    for r in rows:
        out[key_of(r)[:3]].append(r)
    return out


def find(index, s):
    """The one row of index with the names of s and a day of birth within one day, else {}."""
    day = num(s.get("born_day"))
    hits = [r for r in index.get(key_of(s)[:3], []) if num(r.get("born_day")) is not None
            and abs(num(r.get("born_day")) - day) <= 1]
    return hits[0] if len(hits) == 1 else {}


def ratings(text):
    try:
        v = [int(x) for x in text.split(".")]
    except ValueError:
        return None
    return v if len(v) == 11 else None


def main_position(r):
    best = max(r[:7])
    return "/".join(POS_NAMES[i] for i in range(7) if r[i] == best)


def strong(r):
    return frozenset(POS_NAMES[i] for i in range(7) if r[i] >= 15)


def compare(a, b, n_examples):
    """The counts and examples of the pair (a = start year Y, b = Y + 1)."""
    keys = sorted(set(a.players) & set(b.players))
    c = collections.Counter()
    ex = collections.defaultdict(list)
    rows = []
    for k in keys:
        p, q = a.players[k], b.players[k]
        c["matched"] += 1
        d_age = q["age"] - p["age"]
        c["age +1" if d_age == 1 else "age same" if d_age == 0 else "age other"] += 1
        if d_age != 1:
            raw_same = p["raw_born"] == q["raw_born"]
            c["age fault, raw birth year equal"] += raw_same
            c["age fault, raw birth year differs"] += not raw_same
            if len(ex["age"]) < n_examples:
                ex["age"].append(f"{p['name']}: age {p['age']} in {a.year}, {q['age']} in {b.year}; born {p['born']} "
                                 f"/ {q['born']} (files {p['raw_born']} / {q['raw_born']})")
            rows.append((a.year, "age", p["name"], p["age"], q["age"], p["raw_born"], q["raw_born"]))
        if p["born"] != q["born"]:
            c["born differs"] += 1
        same_club = p["club"] == q["club"] and p["club"]
        if same_club:
            c["same club"] += 1
            if q["joined"] != p["joined"]:
                c["same club, joined differs"] += 1
                if q["joined"] is not None and p["joined"] is not None and q["joined"] > p["joined"]:
                    c["same club, joined later"] += 1
                    if q["joined"] >= b.year and p["joined"] < a.year:
                        c["same club, shown as just signed"] += 1
                        if len(ex["joined"]) < n_examples:
                            ex["joined"].append(f"{p['name']} ({p['club']}): joined {p['joined']} in the {a.year} "
                                                f"game, {q['joined']} in the {b.year} game (files {p['raw_joined']} / "
                                                f"{q['raw_joined']})")
                        rows.append((a.year, "joined", p["name"], p["joined"], q["joined"], p["raw_joined"],
                                     q["raw_joined"]))
            else:
                c["same club, joined kept"] += 1
        if a.has_careers and b.has_careers:
            old = {(y, cl) for y, cl, *_ in p["careers"]}
            new = {(y, cl) for y, cl, *_ in q["careers"]}
            # The label offset of the seasons both games hold (club, appearances, goals; rows with appearances):
            # 0 is right, +1 means the game of Y + 1 shows the same seasons a year later (a career the later
            # database did not update, moved by its larger shift).
            qs = {(y, cl, ap, gl) for y, cl, _, ap, gl in q["careers"] if ap}
            seen = {o: sum((y + o, cl, ap, gl) in qs for y, cl, _, ap, gl in p["careers"] if ap) for o in range(-2, 3)}
            o, hits = max(seen.items(), key=lambda kv: (kv[1], -abs(kv[0])))
            if hits >= 2:
                c["career offset measured"] += 1
                c[f"career offset {o:+d}"] += 1
                if o != 0 and len(ex["offset"]) < n_examples:
                    ex["offset"].append(f"{p['name']} ({q['club']}): {a.year} game {fmt(p['careers'])}; {b.year} game "
                                        f"{fmt(q['careers'])}; files {fmt(p['raw_careers'])} / {fmt(q['raw_careers'])}")
                if o != 0:
                    rows.append((a.year, f"career offset {o:+d}", p["name"], fmt(p["careers"]), fmt(q["careers"]),
                                 fmt(p["raw_careers"]), fmt(q["raw_careers"])))
            if old:
                c["with careers in Y"] += 1
                lost = old - new
                if lost:
                    c["history rows lost"] += 1
                    if not new:
                        c["history empty in Y+1"] += 1
                    raw_old = {(y, cl) for y, cl, *_ in p["raw_careers"]}
                    raw_new = {(y, cl) for y, cl, *_ in q["raw_careers"]}
                    if raw_old and raw_old == raw_new:
                        c["history lost, raw careers equal"] += 1
                    if len(ex["history"]) < n_examples:
                        ex["history"].append(f"{p['name']}: {a.year} game {fmt(p['careers'])}; {b.year} game "
                                             f"{fmt(q['careers'])}; files {fmt(p['raw_careers'])} / "
                                             f"{fmt(q['raw_careers'])}")
                    rows.append((a.year, "history", p["name"], fmt(p["careers"]), fmt(q["careers"]),
                                 fmt(p["raw_careers"]), fmt(q["raw_careers"])))
                if new and max(y for y, _ in new) <= max(y for y, _ in old):
                    c["newest career year not later"] += 1
        ra, rb = ratings(p["positions"]), ratings(q["positions"])
        if ra and rb:
            c["with positions"] += 1
            if main_position(ra) != main_position(rb):
                c["best position changes"] += 1
                if len(ex["position"]) < n_examples:
                    ex["position"].append(f"{p['name']}: {main_position(ra)} ({p['positions']}) in {a.year}, "
                                          f"{main_position(rb)} ({q['positions']}) in {b.year}")
            if strong(ra) != strong(rb):
                c["positions 15+ change"] += 1
            if ra == rb:
                c["positions identical"] += 1
    return c, ex, rows


def fmt(careers):
    return ", ".join(f"{y} {cl} ({ap}/{gl})" for y, cl, _, ap, gl in careers[-4:]) or "-"


def pct(n, d):
    return f"{n} ({100.0 * n / d:.1f} %)" if d else str(n)


def main(argv):
    if "--runs" not in argv:
        print(__doc__)
        return 2
    run = argv[argv.index("--runs") + 1]
    years = years_of(argv[argv.index("--years") + 1]) if "--years" in argv else list(range(2005, 2009))
    out = argv[argv.index("--out") + 1] if "--out" in argv else os.path.join(run, "cross_season.md")
    rows_out = argv[argv.index("--rows") + 1] if "--rows" in argv else os.path.join(run, "cross_season.tsv")
    n_ex = int(argv[argv.index("--examples") + 1]) if "--examples" in argv else 12
    games = {y: Game(run, y) for y in years}
    lines = ["# Cross-season audit of the players", "",
             "Pairs of new games of consecutive start years. Players matched by names and day of birth.", "",
             "| Pair | Databases (birth, careers shift) | Matched | Age +1 | Age same | Age other | Same club | "
             "Joined later (just signed) | Careers lost | Career a year late | Best position changes | Positions identical |",
             "|---|---|---|---|---|---|---|---|---|---|---|---|"]
    detail, all_rows = [], []
    for y in years:
        a, b = games.get(y), games.get(y + 1)
        if not a or not b or not a.ok or not b.ok:
            continue
        c, ex, rows = compare(a, b, n_ex)
        all_rows += rows
        m = c["matched"]
        sa, sb = a.shift, b.shift
        dbs = f"{sa['db']} ({sa['birth']:+d}, {sa['careers']:+d}) / {sb['db']} ({sb['birth']:+d}, {sb['careers']:+d})"
        hist = pct(c["history rows lost"], c["with careers in Y"]) if a.has_careers and b.has_careers else "no careers"
        lines.append(f"| {y} to {y + 1} | {dbs} | {m} | {pct(c['age +1'], m)} | {pct(c['age same'], m)} | "
                     f"{pct(c['age other'], m)} | {c['same club']} | {pct(c['same club, joined later'], c['same club'])} "
                     f"({c['same club, shown as just signed']}) | {hist} | {pct(c['career offset +1'], c['career offset measured'])} | {pct(c['best position changes'], c['with positions'])} | "
                     f"{pct(c['positions identical'], c['with positions'])} |")
        detail += ["", f"## {y} to {y + 1}", ""]
        detail += [f"- {k}: {v}" for k, v in sorted(c.items())]
        for kind in ("age", "joined", "history", "offset", "position"):
            if ex[kind]:
                detail += ["", f"Examples, {kind}:", ""] + [f"- {e}" for e in ex[kind]]
    text = "\n".join(lines + detail) + "\n"
    with open(out, "w", encoding="utf-8") as f:
        f.write(text)
    with open(rows_out, "w", encoding="utf-8") as f:
        f.write("pair_from\tcheck\tplayer\tin_Y\tin_Y+1\tfiles_Y\tfiles_Y+1\n")
        for r in all_rows:
            f.write("\t".join(str(x) for x in r) + "\n")
    print(text)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
