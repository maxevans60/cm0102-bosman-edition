#!/usr/bin/env python3
"""Makes the real players list (issue 208, 0.8.0 slice 31) from the index of index.py.

Usage: nice python3 -I tools/real_players/make_list.py <index folder> [--out <folder>]

Writes real_players.tsv and real_player_clubs.tsv to docs/research/real-players-0.8.0 (or --out) and, to the
index folder, hand_check.txt (CA 160 or more), evidence.tsv (the CA of each season), namesakes.txt and merged.txt.
The same index and overrides give the same files. Format and rules: the research notes.
"""
import argparse
import collections
import csv
import datetime
import difflib
import gc
import os
import pickle
import re
import statistics
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
OUT = os.path.join(ROOT, "docs", "research", "real-players-0.8.0")
sys.path[:0] = [HERE, os.path.join(HERE, "..", "seasons", "own_db")]
from cmdb import norm  # noqa: E402
from people_index import People, day_of, leap, to_date  # noqa: E402

CA_MIN, PA_MIN, PA_AGE, PA_FROM = 140, 170, 21, 2022        # the rule of the spec
HAND_CA = 160
BORN_FROM = 1980        # a person of 22 or more in 2001 is not a new player
YOUNGEST = 16
NOT_A_TEAM = ("Pays Basque",)
# The nations of the list that the 3.9.68 data lacks: the nation to take when the start database lacks them too.
OTHER_NATION = {"Serbia": "Yugoslavia", "Montenegro": "Yugoslavia", "Kosovo": "Yugoslavia", "China": "China PR",
                "North Macedonia": "FYR of Macedonia", "Curaçao": "Netherlands Antilles", "Aruba": "Netherlands Antilles",
                "Guadeloupe": "France", "Martinique": "France", "Réunion": "France", "French Guiana": "France",
                "Comoros": "France", "South Sudan": "Sudan", "eSwatini": "Swaziland"}
# The game renames a nation on the way (season_intl int-world-13 and int-world-61), so
# a list nation that maps to the first name also needs the later names (0.8.10).
RENAMED = {"Yugoslavia": ("Serbia and Montenegro", "Serbia")}
COLUMNS = ("id entry first second common born nation nation2 club club_nation entry_ca pa attr_ca max_ca "
           "positions attributes mental").split()
SECOND_SIDE = re.compile(r"^Jong |^Reserv|^Juvenil A|( (B|C|II|III|U\d\d|Reserves?|Reserva|Youth|Amateure|Castilla|\((A|R|Am\.?)\)))$| II(?= )")


class Clubs:
    """One identity for a club over all databases: (database, club id) to a cluster, and its names."""

    def __init__(self, data):
        self.dbs, self.clubs, self.of, self.names = data["dbs"], data["clubs"], {}, []
        by_id, by_long, by_short = {}, {}, {}
        for d in self.dbs:
            table = self.clubs[d["name"]]
            short_count = collections.Counter((c[1], c[2]) for c in table.values())
            taken = set()
            for pas in (0, 1, 2):
                for i, (long_, short, nation) in sorted(table.items()):
                    if (d["name"], i) in self.of:
                        continue
                    c = None
                    if pas == 0:
                        last = by_id.get(i)
                        if last and last[1][2] == nation and (last[1][0] == long_ or last[1][1] == short):
                            c = last[0]
                    elif pas == 1:
                        c = by_long.get((long_, nation))
                        if c is None and short_count[short, nation] == 1:
                            c = by_short.get((short, nation))
                        if c is None and i in by_id and by_id[i][1][2] == nation and self.alike(by_id[i][1][0], long_):
                            c = by_id[i][0]
                    else:
                        c = len(self.names)
                        self.names.append(collections.OrderedDict())
                    if c is None or c in taken:
                        continue
                    taken.add(c)
                    self.of[d["name"], i] = c
                    self.names[c].setdefault((long_, nation), []).append(d["name"])
            by_short = {k: v for k, v in by_short.items()}
            for i, (long_, short, nation) in table.items():
                c = self.of[d["name"], i]
                by_id[i] = (c, (long_, short, nation))
                by_long[long_, nation] = by_short[short, nation] = c
        self.first_team = {}

    @staticmethod
    def alike(a, b):
        wa, wb = ({w for w in norm(x).split() if len(w) > 3} for x in (a, b))
        return bool(wa & wb) and difflib.SequenceMatcher(None, norm(a), norm(b)).ratio() > 0.6

    def parent(self, db, i):
        """The first team of a second or youth side of the same database, the club itself when it is none, or None."""
        table = self.clubs[db]
        long_, short, nation = table[i]
        if not SECOND_SIDE.search(long_) and not SECOND_SIDE.search(short):
            return i
        cut = [w for w in (SECOND_SIDE.sub("", long_).strip(), SECOND_SIDE.sub("", short).strip()) if w]
        for at in (1, 0):
            hit = [j for j, c in sorted(table.items()) if c[2] == nation and c[at] in cut and j != i]
            if len(hit) == 1:
                return hit[0]
        for want in cut:
            w = set(norm(want).split())
            hit = [j for j, c in sorted(table.items()) if c[2] == nation and j != i and w and w <= set(norm(c[0] + " " + c[1]).split())
                   and not SECOND_SIDE.search(c[0]) and not SECOND_SIDE.search(c[1])]
            if len(hit) == 1:
                return hit[0]
        return None


def mode(values, key=None):
    """The most common value; of equals the one that comes last."""
    c = collections.Counter(values)
    best = max(c.values())
    return next(v for v in reversed(values) if c[v] == best)


def born_of(P, xs):
    """The real birth date: the databases that count 29 February (from October 2019) first, then those where the
    stored year has no 29 February, then all."""
    good = [(P.row(x)[5], day_of(P.dbs[x[0]], P.row(x)[4], P.row(x)[5]), x) for x in xs if P.row(x)[5]]
    sets = ([g for g in good if P.dbs[g[2][0]]["season"] >= 2019],
            [g for g in good if not leap(g[0] - P.dbs[g[2][0]]["birth"])], good)
    for s in sets:
        if s:
            year, day = mode([(g[0], g[1]) for g in s])
            return to_date(day, year)
    return None


def persons(P):
    targets = []
    for at, (k, xs) in enumerate(P.info):
        if not k[1]:
            continue
        rs = [(P.dbs[x[0]]["season"], P.row(x)) for x in xs]
        if max(r[9] for _, r in rs) >= CA_MIN or any(s >= PA_FROM and r[10] >= PA_MIN and s - k[1] <= PA_AGE for s, r in rs):
            targets.append(at)
    owner, out = {}, []
    for at in sorted(targets, key=lambda a: (-P.best(a), P.info[a][0])):
        if at in owner:
            continue
        keys, links, dropped = P.person(at)
        for k in keys:
            owner.setdefault(k, len(out))
        out.append([at, set(keys), links, dropped])
    return out


def merge(P, people, log):
    """Two persons that are one: a key in common, or names that agree and dates up to 2 days apart (one person twice
    in a database). Twins do not agree (the first names differ)."""
    parent = list(range(len(people)))

    def find(i):
        while parent[i] != i:
            i = parent[i]
        return i
    at = collections.defaultdict(list)
    for i, p in enumerate(people):
        for k in p[1]:
            at[k].append(i)
    for i, p in enumerate(people):
        for k in sorted(p[1]):
            for c in sorted(P.candidates(k) | {k}):
                for j in at.get(c, ()):
                    if find(i) == find(j):
                        continue
                    s = 1 if c == k else P.link(k, c)
                    firsts = norm(P.detail(k)[1][0][0]).split()[:1], norm(P.detail(c)[1][0][0]).split()[:1]
                    if s in (1, 3) or (s == 2 and abs(P.info[k][0][1] - P.info[c][0][1]) <= 1 and firsts[0] == firsts[1]):
                        a, b = sorted((find(i), find(j)))
                        parent[b] = a
                        log.append(f"{s}\t{P.info[k][0]}\t{P.info[c][0]}")
    # the pairs that only a person can see (merges.tsv): two names of one person with one birth date
    with open(os.path.join(HERE, "merges.tsv"), newline="", encoding="utf-8") as f:
        pairs = list(csv.DictReader((x for x in f if not x.startswith("#")), delimiter="\t"))
    by_name = collections.defaultdict(list)
    for i, p in enumerate(people):
        born = born_of(P, sorted(x for k in p[1] for x in P.info[k][1]))
        for n in {norm(r[0] + " " + r[1]) for k in p[1] for r in P.detail(k)[1]}:
            by_name[n, born.isoformat() if born else ""].append(i)
    for m in pairs:
        ids = {find(i) for n in (m["name"], m["other_name"]) for i in by_name[norm(n), m["born"]]}
        if len(ids) != 2:
            raise SystemExit(f"merges.tsv: {m}: {len(ids)} persons")
        a, b = sorted(ids)
        parent[b] = a
        log.append(f"merges.tsv\t{m['name']}\t{m['other_name']}")
    out = {}
    for i, p in enumerate(people):
        r = find(i)
        if r in out:
            out[r][1] |= p[1]
        else:
            out[r] = [p[0], set(p[1]), p[2], p[3]]
    return list(out.values())


def in_2001(P, keys, born, log):
    """A person of the 3.9.68 data under another spelling or date."""
    if any(0 in P.detail(k)[2] for k in keys):
        return True
    if born.year > 1987:
        return False
    nat = set().union(*(P.detail(k)[0] for k in keys))
    names = {P.info[k][0][0] for k in keys}
    sids = {P.row(x)[0] for k in keys for x in P.info[k][1] if P.dbs[x[0]]["season"] <= 2007}
    main = P.info[max(keys, key=lambda k: (len(P.info[k][1]), P.info[k][0]))][0]
    hit = False
    for y in range(born.year - 1, born.year + 2):
        for d in (range(int(main[2]) - 2, int(main[2]) + 3) if y == born.year else (int(main[2]),)):
            for c in P.date_bucket.get((y, d), ()):
                if 0 in P.detail(c)[2] and P.detail(c)[0] & nat:
                    a, b = main[0], P.info[c][0][0]
                    sa, sb = a.split()[-1:], b.split()[-1:]
                    same = {P.row(x)[0] for x in P.info[c][1]} & sids
                    ratio = difflib.SequenceMatcher(None, a, b).ratio()
                    last = difflib.SequenceMatcher(None, *(x[0] if x else "" for x in (sa, sb))).ratio()
                    if ratio >= 0.8 or (last >= 0.75 and a[:1] == b[:1]) or (same and ratio >= 0.5):
                        log.append(f"in 2001\t{main}\t{P.info[c][0]}\t{ratio:.2f}")
                        hit = True
    for n in sorted(names):
        for c in P.name_bucket[n]:
            if 0 in P.detail(c)[2] and P.detail(c)[0] & nat and not P.info[c][0][1]:
                same = {P.row(x)[0] for x in P.info[c][1]} & sids
                log.append(f"{'in 2001' if same else 'in 2001 by name, no birth date'}\t{main}\t{P.info[c][0]}")
                hit = True
    for s in sorted(sids):
        for n in range(s - 5, s + 6):
            for c in P.sid_bucket.get(n, ()):
                k = P.info[c][0]
                if 0 in P.detail(c)[2] and P.detail(c)[0] & nat and abs(k[1] - born.year) <= 1 and \
                        difflib.SequenceMatcher(None, main[0], k[0]).ratio() >= 0.8 and main[0][:3] == k[0][:3]:
                    log.append(f"in 2001 near id\t{main}\t{k}")
                    hit = True
    return hit


def read_overrides():
    out = {}
    with open(os.path.join(HERE, "overrides.tsv"), newline="", encoding="utf-8") as f:
        for r in csv.DictReader((x for x in f if not x.startswith("#")), delimiter="\t"):
            out.setdefault((norm(r["name"]), r["born"]), {}).update({k: v for k, v in r.items() if v})
    return out


def find_override(overrides, used, rows, born):
    for r in {(r[1], r[2], r[3]) for _, r in rows}:
        for n in (r[0] + " " + r[1], r[2]):
            k = (norm(n), born.isoformat())
            if k in overrides:
                used.add(k)
                return overrides[k]
    return {}


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("index")
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args(argv)
    gc.disable()
    with open(os.path.join(a.index, "rows.pkl"), "rb") as f:
        data = pickle.load(f)
    P, clubs = People(data), Clubs(data)
    overrides, used = read_overrides(), set()
    merged, names_log, spikes = [], [], []
    people = merge(P, persons(P), merged)

    made = []
    for _, keys, links, dropped in people:
        xs = sorted(x for k in keys for x in P.info[k][1])
        rows = [(P.dbs[x[0]], P.row(x)) for x in xs]
        born = born_of(P, xs)
        if born is None:
            continue
        ov = find_override(overrides, used, rows, born)
        if ov.get("list") == "drop":
            continue
        first_db = rows[0][0]["season"]
        best = max(r[9] for _, r in rows)
        line = [r[9] for _, r in rows]
        n = line.index(best)
        if 0 < n < len(line) - 1 and best - max(line[:n] + line[n + 1:]) >= 30:      # a typing error in one database
            spikes.append(f"{rows[0][1][1]} {rows[0][1][2]} {born} {best} {line[n - 1]} {line[n + 1]}")
            best = max(line[:n] + line[n + 1:])
        if first_db < PA_FROM or best >= CA_MIN:
            if best < CA_MIN:
                continue
        if born.year < BORN_FROM or (in_2001(P, keys, born, names_log) and ov.get("list") != "keep"):
            continue
        made.append((keys, xs, rows, born, best, ov))

    # the growth of CA by age, from the season databases (players of the list)
    grow = collections.defaultdict(list)
    for _, _, rows, born, _, _ in made:
        ca = {d["season"]: r[9] for d, r in rows if d["role"] == "season database" and r[9] > 0}
        for s in ca:
            if s + 1 in ca:
                grow[s + 1 - born.year].append(ca[s + 1] - ca[s])
    growth = {age: max(0, statistics.median(v)) for age, v in grow.items() if len(v) >= 20 and age <= 27}

    # the CA that three of four listed players have at most at an age: the cap of a CA that the data does not give
    at_age = collections.defaultdict(list)
    for _, _, rows, born, _, _ in made:
        for d, r in rows:
            if d["role"] == "season database" and r[9] > 0:
                at_age[d["season"] - born.year].append(r[9])
    cap = {age: statistics.quantiles(v, n=4)[2] for age, v in at_age.items() if len(v) >= 20}

    out, stats = [], collections.Counter()
    for keys, xs, rows, born, best, ov in made:
        db0, r0 = rows[0]
        last = [r for _, r in rows][-12:]
        first, second = mode([(r[1], r[2]) for r in last])
        common = mode([r[3] for r in last if (r[1], r[2]) == (first, second)])
        nation = mode([r[6] for r in last])
        nation2 = mode([r[7] for r in last if r[6] == nation])
        if ov:
            stats["overridden"] += 1
        # the career: the first database with clean careers that has him
        career = []
        for x in xs:
            d = P.dbs[x[0]]
            rowsc = data["careers"][d["name"]].get(P.row(x)[0])
            if rowsc:
                career = sorted((y, -apps, c) for y, c, loan, apps in rowsc if not loan and y >= born.year + 15
                                and (d["name"], c) in clubs.of)
                career = [(y, d["name"], c) for y, _, c in career]
                if career:
                    break
        youngest = max(2002, born.year + YOUNGEST)
        entry, source = max(youngest, db0["season"]), "database"
        at = next(((d, r) for d, r in rows if d["season"] >= entry and r[9] > 0 and d["role"] == "season database"), None) or \
            next(((d, r) for d, r in rows if d["season"] >= entry and r[9] > 0), None) or \
            [(d, r) for d, r in rows if r[9] > 0][-1]
        found = [(d["name"], r[8]) for d, r in rows if d["season"] >= at[0]["season"]] + [(d["name"], r[8]) for d, r in rows]
        if career and career[0][0] < entry and entry > youngest:
            entry, source = max(youngest, career[0][0]), "career"
            found = [c[1:] for c in career] + found
        # the first club that the game can use: it has a nation, and a second or youth side gives its first team
        club = None
        for f in found:
            if f in clubs.of and clubs.clubs[f[0]][f[1]][2] and not club:
                up = clubs.parent(*f)
                if up is not None:
                    club = (f[0], up)
        ca = at[1][9]
        for age in range(entry - born.year + 1, at[0]["season"] - born.year + 1):
            ca -= growth.get(age, 0)
        if entry < at[0]["season"]:
            ca = min(ca, cap.get(entry - born.year, ca))
        # the attributes: the youngest row from the entry on with at most 6 unknown (0), else the fullest; the 8
        # mental bytes do not move with the CA, so they come from the first row with the fewest unknown
        def zeros(r):
            return sum(1 for b in r[12][12:] if b == 0)
        later = [(d, r) for d, r in rows if r[9] > 0 and d["season"] >= at[0]["season"]] or [at]
        need = min(zeros(r) for _, r in later)
        attr = next((d, r) for d, r in later if zeros(r) <= max(need, 6))
        mental = min((r[11] for _, r in rows), key=lambda m: m.count(0))
        grown = [min(r[9], best) for d, r in rows if d["season"] - born.year >= 24 and r[9] > 0]
        pas = [r[10] for d, r in rows if d["season"] - born.year >= 22 and r[10] > 0]
        pa = max(grown) if grown else pas[-1] if pas else max(max(r[10] for _, r in rows), best)
        if "entry" in ov:
            entry, source = int(ov["entry"]), "override"
        if "ca" in ov:
            ca = int(ov["ca"])
        pa = int(ov.get("pa", pa))
        pa = min(200, max(pa, best if not grown else 0))
        ca = int(min(max(30, round(ca)), pa))
        if club:
            c = clubs.of[club]
            cname = clubs.clubs[club[0]][club[1]]
            club_name, club_nation = cname[0], cname[2]
        else:
            c, club_name, club_nation = None, "", ""
        if "club" in ov:
            club_name, club_nation = ov["club"], ov["club_nation"]
            c = next((clubs.of[d["name"], i] for d in data["dbs"] for i, v in sorted(clubs.clubs[d["name"]].items())
                      if (v[0], v[2]) == (club_name, club_nation)), None)
            if c is None:
                raise SystemExit(f"override {ov['name']}: no club {club_name!r} of {club_nation!r}")
        stats[source] += 1
        nation2 = "" if nation2 in NOT_A_TEAM else nation2
        if nation in NOT_A_TEAM:
            nation, nation2 = nation2 or (club_nation if club_nation in ("Spain", "France") else "Spain"), ""
        first, second, common = first.strip(), second.strip(), common.strip()
        if not second:
            first, second = "", first
        if nation2 == nation:
            nation2 = ""
        row = dict(entry=entry, first=first, second=second, common=common, born=born.isoformat(), nation=nation,
                   nation2=nation2, club=club_name, club_nation=club_nation, entry_ca=ca, pa=pa, attr_ca=attr[1][9],
                   max_ca=best, positions=attr[1][12][:12].hex(), attributes=attr[1][12][12:].hex(), mental=mental.hex(),
                   cluster=c, source=source, first_db=db0["season"])
        row["seasons"] = [(d["season"], d["role"][0], r[9], r[10], clubs.clubs[d["name"]].get(r[8], ("-",))[0]) for d, r in rows]
        out.append(row)
    for k in sorted(set(overrides) - used):
        print("override not used:", *k)
    out.sort(key=lambda r: (r["entry"], r["born"], norm(r["second"]), norm(r["first"]), r["nation"], r["attributes"]))
    os.makedirs(a.out, exist_ok=True)
    with open(os.path.join(a.out, "real_players.tsv"), "w", encoding="latin-1", newline="\n") as f:
        f.write(f"#bosman-real-players\t1\t{len(out)}\n" + "\t".join(COLUMNS) + "\n")
        for i, r in enumerate(out):
            r["id"] = i
            f.write("\t".join(str(r[c]) for c in COLUMNS) + "\n")
    with open(os.path.join(a.out, "real_player_nations.tsv"), "w", encoding="latin-1", newline="\n") as f:
        base = {r[6] for r in data["rows"]["3.9.68"]} | {c[2] for c in data["clubs"]["3.9.68"].values()}
        lack = sorted({r[c] for r in out for c in ("nation", "nation2", "club_nation") if r[c]} - base)
        f.write(f"#bosman-real-player-nations\t1\t{sum(1 + len(RENAMED.get(OTHER_NATION[n], ())) for n in lack)}\nnation\tother_name\n")
        for n in lack:
            f.write(f"{n}\t{OTHER_NATION[n]}\n")        # a nation with no line here stops the tool
            for later in RENAMED.get(OTHER_NATION[n], ()):
                f.write(f"{n}\t{later}\n")
    use = {(r["club"], r["club_nation"]): r["cluster"] for r in out if r["club"]}
    missing = []
    with open(os.path.join(a.out, "real_player_clubs.tsv"), "w", encoding="latin-1", newline="\n") as f:
        f.write(f"#bosman-real-player-clubs\t1\t{len(use)}\nclub\tclub_nation\tother_names\n")
        for (n, nat), c in sorted(use.items()):
            others = sorted({m for m, _ in clubs.names[c]} - {n})
            f.write(f"{n}\t{nat}\t{'|'.join(others)}\n")
            if not any("3.9.68" in v for v in clubs.names[c].values()):
                missing.append((n, nat))
    with open(os.path.join(a.index, "hand_check.txt"), "w", encoding="utf-8") as f:
        for r in sorted(out, key=lambda r: -r["max_ca"]):
            if r["max_ca"] >= HAND_CA:
                ca = {}
                for s, role, v, p, cl in r["seasons"]:
                    ca.setdefault(s, v)
                f.write(f"{r['common'] or r['first'] + ' ' + r['second']}|{r['born']}|{r['nation']}|{r['entry']}{r['source'][0]} "
                        f"db{r['first_db']}|{r['club']}|ca{r['entry_ca']} pa{r['pa']}|{' '.join(f'{s % 100:02d}:{v}' for s, v in sorted(ca.items()))}\n")
    with open(os.path.join(a.index, "evidence.tsv"), "w", encoding="utf-8") as f:
        for r in out:
            f.write(f"{r['id']}\t{r['first']} {r['second']}\t{r['born']}\t{r['source']}\t{r['seasons']}\n")
    with open(os.path.join(a.index, "merged.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(merged) + "\n")
    with open(os.path.join(a.index, "namesakes.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(sorted(set(names_log))) + "\n")
    print(len(out), "players;", dict(stats), ";", sum(1 for r in out if r["max_ca"] >= HAND_CA), "with CA", HAND_CA, "or more")
    with open(os.path.join(a.index, "spikes.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(spikes) + "\n")
    print("cap", {k: round(cap[k]) for k in sorted(cap) if 16 <= k <= 24})
    print("growth", {k: growth[k] for k in sorted(growth)})
    print("clubs not in 3.9.68:", len(missing), "of", len(use), ", players:", sum(1 for r in out if (r["club"], r["club_nation"]) in missing),
          "; no club:", sum(1 for r in out if not r["club"]))
    print("entry", sorted(collections.Counter(r["entry"] for r in out).items()))
    print("entry age", sorted(collections.Counter(r["entry"] - int(r["born"][:4]) for r in out).items()))
    print("only or first in 2003/2005 data:", sum(1 for r in out if r["first_db"] in (2003, 2005)))


if __name__ == "__main__":
    main(sys.argv[1:])
