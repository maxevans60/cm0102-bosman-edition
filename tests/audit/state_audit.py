#!/usr/bin/env python3
"""State audit (test framework layer L4, track H6b): finds silent data faults in the state dumps of the game
(RECOMP_STATE_DUMP, src/recomp_rt/win/state_dump.c), for example the wrong clubs in a division at a start, ages or
history years one year off, contracts that ended before the game date.

Usage:
    python3 tests/audit/state_audit.py --dump <dump folder> [--report <report.tsv>] [--rules <rules.tsv>]
        [--clubs <clubs.tsv>] [--reference <folder>] [--base <start-2001 folder>] [--real <real_players.tsv>]
        [--out <audit.md>] [--checks <checks.txt>]
    python3 tests/audit/state_audit.py --runs <state_run.py keep folder> --years 2001-2026 [--rules ..] [...]
        (one audit per y<year>/dump; writes y<year>/audit.md, y<year>/checks.txt and all.md in the keep folder)

A dump folder holds the phase folders load, start-<Y> and end-<Y>. Audits:

start   (start-<Y>) the clubs of each division against the reference lists of season Y: <reference>/top_divisions.tsv
        (track H6a; columns season, division, club and optional club_id) when it exists, else the research club lists
        of the build (seasons/clubs.tsv next to the rules table: season, division, club_id, club, real). The size of
        each division against <reference>/league_sizes.tsv (season, division, clubs) or the rules table (rules.tsv:
        season, comp_file, clubs; the run's rules report gives the division name of each comp_file).
date    (start-<Y>, end-<Y>) the game date in the season; the age that the game shows against the birth date and the
        game date; the birth years against two references of real dates (the people of a 2001 start, the 3.9.68 data
        with real birth dates, matched by names and birth day; and the real players list, matched by names and
        birth day): a whole database one or more years off shows as the mode of the differences; the history rows
        (a label year after the season, two rows of one competition in one year next to a year with none, a row off
        the cycle of its competition: the World Cup in years 4k+2, the European Championship in 4k, and any other
        competition whose rows keep one step of 2 or 4 years); contracts that end before the game date or more than
        6 years after it, a joined date after the game date.
database (load) the same checks on the data as loaded, before the game's year shifts. Year checks there are
        relative (a row off the cycle of the other rows of its competition, a birth year mode that is not one whole
        shift). Each finding of start and date gets an origin: "data" when the database already holds the fault
        (the same club in the same wrong division at the load, the same history row off its cycle at the load), else
        "code" (the game made it: club moves, year shifts, history fill or play).

Output: a Markdown report and lines "recomp: check failed: state-<check>: <detail>" (one per finding, at most
MAX_LINES per check and phase), which tests/seasons/box_report.py collects from a .txt file.

The ctest state_audit runs tests/audit/state_audit_test.py on the fixtures in tests/audit/fixtures; it plays no game.
"""
import collections
import csv
import datetime
import os
import re
import sys
import unicodedata

HERE = os.path.dirname(os.path.abspath(__file__))
ENC = "cp1252"
MAX_LINES = 40
CONTRACT_YEARS = 6          # season_dates.c: no contract end lies more than 6 years after the start
PLAYER_JOBS = {11, 12, 13, 15}

csv.field_size_limit(1 << 24)


# ---- reading ----

def read_tsv(path, skip_hash=True, enc=ENC):
    """Rows of a TSV file with a header line; lines that start with # before the header are left out. The game's
    files are Windows-1252, the reference tables of tests/reference UTF-8."""
    with open(path, encoding=enc, errors="replace", newline="") as f:
        lines = [ln.rstrip("\r\n") for ln in f]
    while skip_hash and lines and lines[0].startswith("#"):
        lines.pop(0)
    if not lines:
        return []
    head = lines[0].split("\t")
    return [dict(zip(head, ln.split("\t"))) for ln in lines[1:] if ln]


def num(v, default=None):
    try:
        return int(v)
    except (TypeError, ValueError):
        return default


class Phase:
    """One phase folder of a dump: meta, clubs, staff, history."""

    def __init__(self, path):
        self.path = path
        self.name = os.path.basename(path.rstrip("/"))
        self.meta = {r["key"]: r["value"] for r in read_tsv(os.path.join(path, "meta.tsv"))}
        self.complete = os.path.exists(os.path.join(path, "done.txt"))
        self.clubs = read_tsv(os.path.join(path, "clubs.tsv"))
        self.staff = read_tsv(os.path.join(path, "staff.tsv")) if os.path.exists(os.path.join(path, "staff.tsv")) else []
        self.history = read_tsv(os.path.join(path, "history.tsv"))
        self.kind = self.name.split("-")[0]
        self.season = num(self.meta.get("season"), -1)
        self.start_year = num(self.meta.get("start_year"), -1)
        self.day = num(self.meta.get("game_day"), 0)
        self.year = num(self.meta.get("game_year"), 0)

    def divisions(self):
        """{division name: {club id: club name}}."""
        out = collections.defaultdict(dict)
        for c in self.clubs:
            if c.get("division"):
                out[c["division"]][num(c["id"])] = c["name"]
        return out


def phases(dump):
    """The phase folders of a dump folder: (load or None, [start and end phases in season order])."""
    names = sorted(n for n in os.listdir(dump) if os.path.isfile(os.path.join(dump, n, "meta.tsv")))
    load = Phase(os.path.join(dump, "load")) if "load" in names else None
    rest = [Phase(os.path.join(dump, n)) for n in names if n not in ("load", "create")]   # create: cross_season.py
    rest.sort(key=lambda p: (p.season, p.kind != "start"))
    return load, rest


# ---- helpers ----

def plain(s):
    """A name for matching: no accents, lower case, letters and digits only."""
    s = unicodedata.normalize("NFKD", s or "")
    s = "".join(c for c in s if not unicodedata.combining(c)).lower()
    return re.sub(r"[^a-z0-9]+", " ", s).strip()


def date_of(year, day):
    """The calendar date of a game date (day of the year from 0), or None."""
    if not year or year <= 1900 or day is None or day < 0 or day > 365:
        return None
    try:
        return datetime.date(year, 1, 1) + datetime.timedelta(days=day)
    except (ValueError, OverflowError):
        return None


def before(y1, d1, y2, d2):
    return (y1, d1) < (y2, d2)


class Findings:
    def __init__(self):
        self.rows = []

    def add(self, audit, check, phase, obj, detail, origin="-"):
        self.rows.append(dict(audit=audit, check=check, phase=phase, object=obj, detail=detail, origin=origin))

    def by_check(self):
        out = collections.OrderedDict()
        for r in self.rows:
            out.setdefault((r["audit"], r["check"], r["phase"]), []).append(r)
        return out


# ---- references ----

_cache = {}


def cached_tsv(path, enc=ENC):
    if path not in _cache:
        _cache[path] = read_tsv(path, enc=enc)
    return _cache[path]


def reference_lists(reference, clubs_tsv, season):
    """{division: [(club id or None, club name)]} of season, and the name of the source. The division is a name of
    the game's data (clubs.tsv, fixtures) or, for track H6a's top_divisions.tsv, the name of the rules table with its
    comp_file from league_sizes.tsv: "<comp_file>|<name>". A club id is the record id of the season's database."""
    out = collections.defaultdict(list)
    top = os.path.join(reference, "top_divisions.tsv") if reference else None
    if top and os.path.exists(top):
        files = {}
        sizes = os.path.join(reference, "league_sizes.tsv")
        if os.path.exists(sizes):
            for r in cached_tsv(sizes, "utf-8"):
                files[(r["season"], r.get("nation", ""), r["division"])] = r.get("comp_file", "")
        for r in cached_tsv(top, "utf-8"):
            if num(r.get("season")) != season:
                continue
            cid = num(r.get("db_club_id", r.get("club_id")))
            name = r.get("db_club") or r.get("club", "")
            f = files.get((r["season"], r.get("nation", ""), r["division"]), "")
            out[f"{f}|{r['division']}" if f else r["division"]].append((cid, name))
        return out, "top_divisions.tsv"
    if clubs_tsv and os.path.exists(clubs_tsv):
        for r in cached_tsv(clubs_tsv):
            if num(r.get("season")) == season:
                cid = num(r.get("club_id"))
                out[r["division"]].append((cid if cid is not None and cid >= 0 else None, r.get("club", "")))
        return out, "clubs.tsv"
    return out, None


def reference_sizes(reference, rules, report_names, season):
    """{division: clubs} of season from league_sizes.tsv (division "<comp_file>|<name>"), else from the rules table
    ({comp_file: division name} of the run's rules report gives the game's name)."""
    out = {}
    sizes = os.path.join(reference, "league_sizes.tsv") if reference else None
    if sizes and os.path.exists(sizes):
        for r in cached_tsv(sizes, "utf-8"):
            if num(r.get("season")) == season and num(r.get("clubs")):
                out[f"{r['comp_file']}|{r['division']}" if r.get("comp_file") else r["division"]] = num(r["clubs"])
        return out
    if rules and os.path.exists(rules) and report_names:
        for r in cached_tsv(rules, "utf-8"):
            if num(r.get("season")) == season and r.get("comp") == "league" and num(r.get("clubs")):
                name = report_names.get(r.get("comp_file"))
                if name:
                    out[name] = num(r["clubs"])
    return out


def report_division_names(report, season):
    """{comp_file: long name} of the league lines of the start report of season in a rules report."""
    out = {}
    if not report or not os.path.exists(report):
        return out
    with open(report, encoding=ENC, errors="replace") as f:
        for ln in f:
            p = ln.rstrip("\n").split("\t")
            if p[0] == "comp" and len(p) >= 23 and num(p[1]) == season and p[2] == "start" and p[7] == "league":
                out.setdefault(p[5], p[22])
    return out


def birth_key(first, second, common, day):
    return (plain(first), plain(second), plain(common), day)


def base_births(base_phase):
    """{(names, birth day): birth year} of the people of a start of the base data whose key is unique."""
    seen, out = collections.Counter(), {}
    for s in base_phase.staff:
        y, d = num(s["born_year"]), num(s["born_day"])
        if not y or y <= 1900:
            continue
        k = birth_key(s["first"], s["second"], s["common"], d)
        seen[k] += 1
        out[k] = y
    return {k: v for k, v in out.items() if seen[k] == 1}


def real_births(path):
    """{(first, second, month, day): year} of the real players list (unique keys)."""
    seen, out = collections.Counter(), {}
    if not path or not os.path.exists(path):
        return out
    for r in read_tsv(path):
        try:
            d = datetime.date.fromisoformat(r["born"])
        except (KeyError, ValueError):
            continue
        k = (plain(r["first"]), plain(r["second"]), d.month, d.day)
        seen[k] += 1
        out[k] = d.year
    return {k: v for k, v in out.items() if seen[k] == 1}


# ---- the start audit ----

def club_keys(ph):
    """{club id: (plain name, plain nation)} and {division id: division name} of a phase. The game renumbers the
    clubs at the creation of a game (a 2025 load holds 11787 clubs, its start 8571) and the season code renames the
    divisions ("Italian Serie A" becomes "Serie A"), so a club is known by its name and nation and a division by its
    record id, which stays."""
    keys, names = {}, {}
    for c in ph.clubs:
        keys[num(c["id"])] = (plain(c["name"]), plain(c["nation"]))
        if c.get("division_id"):
            names[num(c["division_id"])] = c["division"]
    return keys, names


def members(ph):
    """{division id: {(name, nation): club name}}."""
    out = collections.defaultdict(dict)
    for c in ph.clubs:
        if c.get("division_id"):
            out[num(c["division_id"])][(plain(c["name"]), plain(c["nation"]))] = c["name"]
    return out


REPORT_NAMES = {}       # {comp_file: the game's division name at the start}, set per run (audit_dump)


def division_id(name, *phases_):
    if "|" in name:
        name = REPORT_NAMES.get(name.split("|")[0], name.split("|")[1])
    for ph in phases_:
        if ph:
            for c in ph.clubs:
                if c.get("division") == name and c.get("division_id"):
                    return num(c["division_id"])
    return None


def ref_key(cid, name, load_keys):
    """The (name, nation) key of a reference club: by its database id in the load, else by its name alone."""
    if cid is not None and cid in load_keys:
        return load_keys[cid]
    return (plain(name), None)


def audit_start(ph, load, refs, sizes, source, f):
    """Clubs of each division against the reference lists; sizes against the reference sizes."""
    load_keys = club_keys(load)[0] if load else {}
    _, start_names = club_keys(ph)
    have_all, load_all = members(ph), members(load) if load else {}
    def where(key, groups):
        for d, cl in groups.items():
            if key in cl or (key[1] is None and any(k[0] == key[0] for k in cl)):
                return d
        return None
    def holds(cl, key):
        return key in cl or (key[1] is None and any(k[0] == key[0] for k in cl))
    checked = 0
    for div, want in sorted(refs.items()):
        # the division that holds most of the reference clubs at the start, when it holds half of them or more (a
        # name can belong to two divisions: zones, stages); else the division of the name
        ks = [ref_key(cid, n, load_keys) for cid, n in want]
        ds = collections.Counter(w for w in (where(k, have_all) for k in ks) if w is not None)
        did = ds.most_common(1)[0][0] if ds and ds.most_common(1)[0][1] * 2 >= len(want) else None
        if did is None:
            did = division_id(div, ph, load)
        if did is None:
            f.add("start", "no-division", ph.name, div, f"no club of the game is in a division of this name "
                  f"({source})", "code")
            continue
        label = f"{div} ({start_names.get(did, '-')})"
        have, at_load = have_all.get(did, {}), load_all.get(did, {})
        if not have:
            continue        # a division that the game does not play or has replaced (sizes check the played ones)
        checked += 1
        keys = [ref_key(cid, n, load_keys) for cid, n in want]
        for (cid, name), key in zip(want, keys):
            if holds(have, key):
                continue
            w = where(key, have_all)
            origin = "data" if not holds(at_load, key) and where(key, load_all) == w else "code"
            f.add("start", "missing-club", ph.name, label, f"{name} is in {start_names.get(w, 'no division')}, the "
                  f"reference ({source}) has it here", origin)
        for key, name in sorted(have.items()):
            if any(holds({key: 1}, k) for k in keys):
                continue
            origin = "data" if key in at_load else "code"
            f.add("start", "extra-club", ph.name, label, f"{name} is here, the reference ({source}) has it elsewhere "
                  f"or not at all", origin)
    for div, n in sorted(sizes.items()):
        did = division_id(div, ph, load)
        if did is None:
            continue
        have = len(have_all.get(did, {}))
        if have != n:
            load_n = len(load_all.get(did, {}))
            f.add("start", "division-size", ph.name, f"{div} ({start_names.get(did, '-')})", f"{have} clubs, the "
                  f"reference has {n} (data at the load: {load_n})", "data" if load_n == have else "code")
    return checked


# ---- the date audit ----

def cycle_of(name):
    """(step, residue) of a competition whose editions keep a fixed cycle by name, else None."""
    n = plain(name)
    youth = re.search(r"\b(u ?\d\d|under|youth|women|junior|olympic)\b", n)
    if youth:
        return None
    if re.search(r"\bworld cup\b", n) and "club" not in n and "qualif" not in n:
        return 4, 2
    if re.search(r"\beuropean championships?\b", n) and "club" not in n and "qualif" not in n:
        return 4, 0
    return None


# Tournaments whose cycle changed in the years the game holds (Africa Cup of Nations to odd years in 2013, Copa
# America and the Confederations Cup with irregular editions, Asian and Oceania cups moved by a year): no own cycle.
IRREGULAR = re.compile(r"copa america|confederations cup|africa cup|african nations|asian cup|ofc nations|"
                       r"oceania nations")


def history_groups(history):
    g = collections.defaultdict(list)
    for r in history:
        g[(r["kind"], r["comp"])].append(r)
    return g


def majority(years, step):
    """The residue mod step of most of the years."""
    return collections.Counter(y % step for y in years).most_common(1)[0][0]


def own_cycle(years):
    """(step, residue) when the distinct years (5 or more) keep one step of 2 or 4 except for at most a fifth of them,
    else None."""
    ys = sorted(set(years))
    if len(ys) < 5:
        return None
    for step in (4, 2):
        res = collections.Counter(y % step for y in ys)
        r, n = res.most_common(1)[0]
        if n >= 0.8 * len(ys) and len(ys) - n <= max(1, len(ys) // 5):
            # a yearly competition is not a cycle: its years must leave out the other residues mostly
            span = ys[-1] - ys[0] + 1
            if n <= span / step + 1:
                return step, r
    return None


def history_checks(ph, f, audit, relative, load_rows=None):
    """The history rows of one phase. relative: only the checks that do not need real years (the load)."""
    groups = history_groups(ph.history)
    load_groups = history_groups(load_rows) if load_rows is not None else {}
    last_label = ph.year + 1 if ph.year else None       # a season Y/Y+1 has the label Y+1 at most
    for (kind, comp), rows in sorted(groups.items()):
        years = [num(r["year"]) for r in rows]
        fixed = cycle_of(comp)
        if fixed and relative:      # the load: the step of the competition, the residue of most of its rows
            fixed = (fixed[0], majority(years, fixed[0]))
        recent = [y for y in years if y >= max(years) - 40]    # early editions of many cups kept no cycle
        cyc = fixed or (None if IRREGULAR.search(plain(comp)) else own_cycle(recent))
        lrows = load_groups.get((kind, comp), [])
        lyears = [num(r["year"]) for r in lrows]
        lcyc = (cycle_of(comp)[0], majority(lyears, cycle_of(comp)[0])) if lrows and cycle_of(comp) else \
            own_cycle([y for y in lyears if y >= max(lyears) - 40]) if lrows else None
        lkeys = {(r["first"], r["second"]) for r in lrows}
        if cyc:
            step, res = cyc
            for r in rows:
                y = num(r["year"])
                if y % step == res or (not fixed and y < max(years) - 40):
                    continue
                # origin: the load holds the same row off its own cycle (data), else the game moved or made it
                origin = "code"
                if load_rows is not None and lcyc and lcyc[0] == step:
                    for lr in lrows:
                        if (lr["first"], lr["second"]) == (r["first"], r["second"]) and num(lr["year"]) % step != lcyc[1]:
                            origin = "data"
                f.add(audit, "history-off-cycle", ph.name, comp, f"{y} {r['first']} / {r['second']}: the "
                      f"{'editions' if fixed else 'other rows'} fall in years {step}k+{res}", origin if not relative else "data")
        if not relative and last_label:
            for r in rows:
                y = num(r["year"])
                if y > last_label:
                    origin = "data" if (r["first"], r["second"]) in lkeys and load_rows is not None else "code"
                    f.add(audit, "history-future", ph.name, comp, f"{y} {r['first']}: after the season "
                          f"{ph.year}/{(ph.year + 1) % 100:02d}", origin)
        # a year with two rows next to a year with none, in a yearly competition (no cycle)
        if cyc:
            continue
        count = collections.Counter(years)
        if len(count) < 5:
            continue
        doubles = [y for y, n in count.items() if n > 1]
        if len(doubles) > 0.3 * len(count):
            continue        # two rows a year by rule (Apertura and Clausura, groups, joint winners)
        lo, hi = min(count), max(count)
        for y in sorted(doubles):
            holes = [z for z in (y - 1, y + 1) if lo <= z <= hi and z not in count]
            if not holes:
                continue
            same = [r for r in rows if num(r["year"]) == y]
            if len({(r["first"], r["second"]) for r in same}) < 2:
                continue
            f.add(audit, "history-year-twice", ph.name, comp, f"{y} twice ({'; '.join(r['first'] for r in same)}), "
                  f"none in {', '.join(map(str, holes))}", "data" if relative else "-")


def birth_checks(ph, base, real, f, audit, load=None):
    """Mode of the birth year differences against the references; one finding per reference when the mode is not 0
    (start, end) or not one whole shift for everyone (load: the share off the mode)."""
    out = {}
    for label, ref, keyf in (("base data 3.9.68", base, lambda s, d: birth_key(s["first"], s["second"], s["common"],
                                                                                num(s["born_day"]))),
                             ("real players list", real, lambda s, d: (plain(s["first"]), plain(s["second"]),
                                                                       d.month, d.day) if d else None)):
        if not ref:
            continue
        diffs = collections.Counter()
        for s in ph.staff:
            y = num(s["born_year"])
            d = date_of(y, num(s["born_day"]))
            if not d:
                continue
            k = keyf(s, d)
            if k in ref:
                diffs[y - ref[k]] += 1
        n = sum(diffs.values())
        if n < 20:
            continue
        mode, m = diffs.most_common(1)[0]
        out[label] = (mode, m, n, diffs)
        if audit != "database" and mode != 0:
            f.add(audit, "birth-years", ph.name, label, f"birth years are {mode:+d} against the {label}: {m} of {n} "
                  f"matched people (differences {dict(diffs.most_common(4))})",
                  "code" if load is not None else "-")
        elif audit != "database" and n - m > max(5, 0.05 * n) and label == "base data 3.9.68":
            f.add(audit, "birth-years-mixed", ph.name, label, f"{n - m} of {n} matched people are off the mode "
                  f"{mode:+d} (differences {dict(diffs.most_common(4))})", "-")
    return out


def date_checks(ph, load, base, real, f):
    y, day = ph.year, ph.day
    today = date_of(y, day)
    # the game date in the season of the phase
    if ph.kind == "start" and y != ph.season:
        f.add("date", "game-date", ph.name, "game", f"the game date {ph.meta.get('game_date')} is not in "
              f"{ph.season}", "code")
    if ph.kind == "end" and y != ph.season + 1:
        f.add("date", "game-date", ph.name, "game", f"the game date {ph.meta.get('game_date')} is not in "
              f"{ph.season + 1}", "code")
    load_people = {birth_key(s["first"], s["second"], s["common"], num(s["born_day"])) for s in load.staff} \
        if load else set()
    for s in ph.staff:
        name = " ".join(x for x in (s["first"], s["second"]) if x) or s["common"]
        who = f"{name} ({s['id']}, {s['club'] or 'no club'})"
        by, bd = num(s["born_year"]), num(s["born_day"])
        job = num(s["job"], 14)
        if by and by > 1900:
            age = y - by - (1 if bd > day else 0)
            if num(s["age"]) != min(age, 127):
                f.add("date", "age-shown", ph.name, who, f"shows {s['age']}, born {date_of(by, bd)} gives {age} on "
                      f"{today}", "code")
            if s["player"] == "1" and job in PLAYER_JOBS and (age < 13 or age > 50):
                f.add("date", "player-age", ph.name, who, f"a player of {age} on {today} (born {date_of(by, bd)})",
                      "data" if birth_key(s["first"], s["second"], s["common"], bd) in load_people else "code")
        if by and by > 1900 and s["player"] != "1" and age > 95:
            f.add("date", "staff-age", ph.name, who, f"a staff member of {age} on {today} (born {date_of(by, bd)})",
                  "-")
        if not s["club_id"]:
            continue
        cy, cd = num(s["contract_end_year"]), num(s["contract_end_day"])
        if cy:
            if before(cy, cd, y, day):
                f.add("date", "contract-ended", ph.name, who, f"the contract with club {s['contract_club_id']} ends "
                      f"{date_of(cy, cd)}, before {today}", "code")
            elif cy > y + CONTRACT_YEARS + 1:
                f.add("date", "contract-far", ph.name, who, f"the contract ends {date_of(cy, cd)}, more than "
                      f"{CONTRACT_YEARS} years after {today}", "code")
        jy, jd = num(s["joined_year"]), num(s["joined_day"])
        if jy and jy > 1900 and before(y, day, jy, jd):
            f.add("date", "joined-later", ph.name, who, f"joined {s['club']} on {date_of(jy, jd)}, after {today}",
                  "code")
    birth_checks(ph, base, real, f, "date", load)
    history_checks(ph, f, "date", False, load.history if load else None)
    if load:
        shift_outliers(ph, load, f)


def unique_by(rows, keyf):
    seen, out = collections.Counter(), {}
    for r in rows:
        k = keyf(r)
        if k is None:
            continue
        seen[k] += 1
        out[k] = r
    return {k: r for k, r in out.items() if seen[k] == 1}


def shift_outliers(ph, load, f):
    """The year shift that the game gave each person and history row, against the shift of the others: a person
    whose birth year moved otherwise than the mode of all (matched by names, unique in both), and a history row
    (matched by competition, first and second, unique in both) whose year moved otherwise than the mode of its
    competition. The data was the same at the load, so such a row is the game's (code)."""
    def pkey(s):
        # names, club and the player flag: the game makes new people at the creation (youth players, staff), some
        # with the names of people of the data, so names alone match other people
        k = (plain(s["first"]), plain(s["second"]), plain(s["common"]), plain(s["club"]), s["player"])
        return k if (k[0] or k[1]) and k[3] and num(s["born_year"], 0) > 1900 else None
    a, b = unique_by(load.staff, pkey), unique_by(ph.staff, pkey)
    diffs = {k: num(b[k]["born_year"]) - num(a[k]["born_year"]) for k in a.keys() & b.keys()}
    if len(diffs) >= 20:
        mode, m = collections.Counter(diffs.values()).most_common(1)[0]
        for k, d in sorted(diffs.items()):
            r, l = b[k], a[k]
            if d != mode or (num(r["born_day"]) != num(l["born_day"]) and d == mode and
                             abs(num(r["born_day"]) - num(l["born_day"])) > 1):
                who = f"{' '.join(x for x in (r['first'], r['second'], r['common']) if x)} ({r['club'] or 'no club'})"
                f.add("date", "birth-shift-outlier", ph.name, who, f"born {date_of(num(r['born_year']), num(r['born_day']))}"
                      f", the data has {date_of(num(l['born_year']), num(l['born_day']))}: moved {d:+d} years, most "
                      f"people {mode:+d} ({m} of {len(diffs)})", "code")
    def hkey(r):
        return (r["kind"], r["comp_id"], r["first"], r["second"]) if r["first"] else None
    groups = collections.defaultdict(list)
    ha, hb = unique_by(load.history, hkey), unique_by(ph.history, hkey)
    for k in ha.keys() & hb.keys():
        groups[k[:2]].append((k, num(hb[k]["year"]) - num(ha[k]["year"])))
    for g, rows in sorted(groups.items()):
        if len(rows) < 3:
            continue
        mode, m = collections.Counter(d for _, d in rows).most_common(1)[0]
        off = collections.defaultdict(list)
        for k, d in sorted(rows):
            if d != mode:
                off[d].append(k)
        for d, ks in sorted(off.items()):
            ex = sorted((num(ha[k]["year"]), hb[k]["first"]) for k in ks)
            comp = hb[ks[0]]["comp"]
            f.add("date", "history-shift-outlier", ph.name, comp, f"{len(ks)} rows moved {d:+d} years, the other "
                  f"rows of the competition {mode:+d} ({m} of {len(rows)}); data years {ex[0][0]} to {ex[-1][0]}, "
                  f"for example {ex[0][0]} {ex[0][1]} shown in {ex[0][0] + d}", "code")


def database_checks(load, refs_db, source, base, real, f, start=None):
    """The load phase: club lists of the database's own season, relative year checks, birth year offset."""
    if refs_db:
        keys, _ = club_keys(load)
        groups = members(load)
        for div, want in sorted(refs_db.items()):
            did = division_id(div, start, load)
            if did is None:
                ks = [ref_key(cid, n, keys) for cid, n in want]
                ds = collections.Counter(d for d, cl in groups.items() for k in ks if k in cl)
                did = ds.most_common(1)[0][0] if ds else None
            have = groups.get(did, {})
            wk = {ref_key(cid, n, keys): n for cid, n in want}
            miss = [n for k, n in wk.items() if k not in have and not (k[1] is None and any(h[0] == k[0] for h in have))]
            extra = [n for k, n in have.items() if k not in wk and (k[0], None) not in wk]
            if miss or extra:
                f.add("database", "division-clubs", "load", div, f"the data differs from the reference ({source}): "
                      f"lacks {', '.join(miss[:8]) or 'none'}; holds {', '.join(extra[:8]) or 'none'}", "data")
    history_checks(load, f, "database", True)
    births = birth_checks(load, base, real, f, "database")
    for label, (mode, m, n, diffs) in births.items():
        if n - m > max(5, 0.05 * n) and label == "base data 3.9.68":
            f.add("database", "birth-shift-mixed", "load", label, f"{n - m} of {n} matched people are off the data's "
                  f"main offset {mode:+d} (differences {dict(diffs.most_common(4))})", "data")
    return births


# ---- output ----

def write(f, out_md, out_checks, title, notes):
    groups = f.by_check()
    with open(out_md, "w") as md:
        md.write(f"# {title}\n\n")
        for n in notes:
            md.write(f"- {n}\n")
        md.write(f"\n{len(f.rows)} findings.\n\n")
        if groups:
            md.write("| Audit | Check | Phase | Count | Origin | Examples |\n|---|---|---|---|---|---|\n")
            for (a, c, p), rows in groups.items():
                origins = collections.Counter(r["origin"] for r in rows)
                ex = "<br>".join(f"{r['object']}: {r['detail']}" for r in rows[:5]).replace("|", "/")
                md.write(f"| {a} | {c} | {p} | {len(rows)} | {', '.join(f'{k} {v}' for k, v in origins.items())} | "
                         f"{ex} |\n")
    with open(os.path.join(os.path.dirname(out_md), "findings.tsv"), "w") as ft:
        ft.write("audit\tcheck\tphase\torigin\tobject\tdetail\n")
        for r in f.rows:
            ft.write("\t".join(str(r[k]).replace("\t", " ") for k in ("audit", "check", "phase", "origin", "object",
                                                                       "detail")) + "\n")
    with open(out_checks, "w") as ck:
        for (a, c, p), rows in groups.items():
            for r in rows[:MAX_LINES]:
                ck.write(f"recomp: check failed: state-{c}: {p}: {r['object']}: {r['detail']} (origin {r['origin']})\n")
            if len(rows) > MAX_LINES:
                ck.write(f"recomp: check failed: state-{c}: {p}: {len(rows) - MAX_LINES} more\n")


def audit_dump(dump, o, base_phase=None):
    """Audits one dump folder. Returns (Findings, notes)."""
    f, notes = Findings(), []
    load, rest = phases(dump)
    base = base_births(base_phase) if base_phase else {}
    real = real_births(o.get("real"))
    for p in ([load] if load else []) + rest:
        if not p.complete:
            f.add("dump", "incomplete", p.name, dump, "no done.txt: the dump was cut short", "-")
    start_year = rest[0].start_year if rest else (load.start_year if load else -1)
    if load:
        refs_db, src = reference_lists(o.get("reference"), o.get("clubs"), start_year)
        REPORT_NAMES.clear()
        REPORT_NAMES.update(report_division_names(o.get("report"), start_year))
        births = database_checks(load, refs_db, src, base, real, f, rest[0] if rest else None)
        for label, (mode, m, n, _) in births.items():
            notes.append(f"load: birth years {mode:+d} against the {label} ({m} of {n} matched), before the shifts")
    for p in rest:
        if p.kind == "start":
            refs, src = reference_lists(o.get("reference"), o.get("clubs"), p.season)
            names = report_division_names(o.get("report"), p.season)
            REPORT_NAMES.clear()
            REPORT_NAMES.update(names)
            sizes = reference_sizes(o.get("reference"), o.get("rules"), names, p.season)
            n = audit_start(p, load, refs, sizes, src, f)
            notes.append(f"{p.name}: {n} division lists from {src or 'no reference'}, {len(sizes)} sizes; game date "
                         f"{p.meta.get('game_date')}; {len(p.clubs)} clubs, {len(p.staff)} staff, {len(p.history)} "
                         f"history rows")
        date_checks(p, load, base, real, f)
    return f, notes


def default_paths(o):
    if not o.get("reference") and os.path.isfile(os.path.join(HERE, "..", "reference", "top_divisions.tsv")):
        o["reference"] = os.path.normpath(os.path.join(HERE, "..", "reference"))
    if o.get("rules") and not o.get("clubs"):
        c = os.path.join(os.path.dirname(o["rules"]), "clubs.tsv")
        if os.path.exists(c):
            o["clubs"] = c
    if o.get("rules") and not o.get("real"):
        r = os.path.join(os.path.dirname(o["rules"]), "real_players.tsv")
        if os.path.exists(r):
            o["real"] = r


def arg(argv, name, default=None):
    return argv[argv.index(name) + 1] if name in argv else default


def years_of(text):
    out = []
    for part in text.split(","):
        a, _, b = part.partition("-")
        out += list(range(int(a), int(b or a) + 1))
    return out


def main(argv):
    o = {k: arg(argv, "--" + k) for k in ("rules", "clubs", "reference", "real", "report")}
    default_paths(o)
    if "--dump" in argv:
        dump = arg(argv, "--dump")
        base = Phase(arg(argv, "--base")) if "--base" in argv else None
        f, notes = audit_dump(dump, o, base)
        out = arg(argv, "--out", os.path.join(dump, "audit.md"))
        write(f, out, arg(argv, "--checks", os.path.join(os.path.dirname(out), "checks.txt")),
              f"State audit of {dump}", notes)
        print(f"{len(f.rows)} findings, {out}")
        return 1 if f.rows else 0
    if "--runs" in argv:
        keep = arg(argv, "--runs")
        years = years_of(arg(argv, "--years", "2001-2026"))
        bp = arg(argv, "--base") or os.path.join(keep, "y2001", "dump", "start-2001")
        base = Phase(bp) if os.path.isfile(os.path.join(bp, "meta.tsv")) else None
        total = []
        for y in years:
            dump = os.path.join(keep, f"y{y}", "dump")
            if not os.path.isdir(dump):
                total.append((y, None, ["no dump"]))
                continue
            oy = dict(o, report=os.path.join(keep, f"y{y}", "report.tsv"))
            f, notes = audit_dump(dump, oy, base)
            write(f, os.path.join(keep, f"y{y}", "audit.md"), os.path.join(keep, f"y{y}", "checks.txt"),
                  f"State audit, new game {y}", notes)
            total.append((y, f, notes))
            print(f"{y}: {len(f.rows)} findings", flush=True)
        with open(os.path.join(keep, "all.md"), "w") as md:
            md.write("# State audit of every start year\n\n| Start | Findings | By check (origin) |\n|---|---|---|\n")
            for y, f, notes in total:
                if not f:
                    md.write(f"| {y} | - | {notes[0]} |\n")
                    continue
                c = collections.Counter((r["check"], r["origin"]) for r in f.rows)
                md.write(f"| {y} | {len(f.rows)} | {', '.join(f'{k} ({g}) {v}' for (k, g), v in sorted(c.items()))} |\n")
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
