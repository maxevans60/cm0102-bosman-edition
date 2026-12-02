"""Joins the rows of the index (index.py) to persons for make_list.py (0.8.0 slice 31).

A key is a full name without accents and a real birth date. A target is a key that can pass the rule of the list.
Only the persons of targets are joined: each target takes the keys that are the same person (links), and so on
until nothing new joins. Two keys of one person may not be in one database at the same time, except the exact
name with dates up to 2 days apart (a person listed twice). The links, strongest first:
  1 the full name, dates up to 2 days apart, a nation in common or no nation known; up to 1 day, any nation
  2 the same staff id in both, names that agree (own_db/people.py), birth years up to 3 apart
  3 names that agree, dates up to 2 days apart, a nation in common
  4 the full name, a nation in common, birth dates up to 800 days apart
  5 a surname or common name word in common, dates up to 2 days apart, a nation in common, and (near) first names
    that look alike, a word that few keys have, or CA 125 or more in both
  6 the full name, the same day and month of birth, birth years up to 10 apart, a nation in common
"""
import collections
import datetime
import difflib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "seasons", "own_db"))
from cmdb import norm, swords  # noqa: E402
from people import PARTICLES, names_agree  # noqa: E402

CUM = [0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334]
# Nations of 2001 that split or changed their name: one nation for the links.
SAME_NATION = {"Serbia": "Yugoslavia", "Montenegro": "Yugoslavia", "Kosovo": "Yugoslavia", "China": "China PR",
               "North Macedonia": "FYR of Macedonia", "eSwatini": "Swaziland", "Curaçao": "Netherlands Antilles"}
LEAP_AWARE_FROM = 2019      # from October 2019 the day of the year counts 29 February of the stored year (measured)


def leap(y):
    return y % 4 == 0 and (y % 100 != 0 or y % 400 == 0)


def day_of(db, day, year):
    """The day of the year of the common-year table, as float .5 for 29 February, of a row of a database."""
    if db["season"] >= LEAP_AWARE_FROM and leap(year - db["birth"]) and day >= 59:
        return 58.5 if day == 59 else day - 1
    return day


def to_date(day, year):
    """The date of a common-table day; 29 February only in a real leap year, else 1 March."""
    if day == 58.5:
        return datetime.date(year, 2, 29) if leap(year) else datetime.date(year, 3, 1)
    day = max(0, min(int(day), 364))
    m = max(i for i in range(12) if CUM[i] <= day)
    return datetime.date(year, m + 1, day - CUM[m] + 1)


class People:
    def __init__(self, data):
        self.dbs, self.rows = data["dbs"], data["rows"]
        self.keys, self.info = {}, []
        for i, db in enumerate(self.dbs):
            for n, r in enumerate(self.rows[db["name"]]):
                if r[4] < 0 or r[4] > 366 or r[5] > 2100:
                    r = r[:4] + (0, 0) + r[6:]
                k = (norm(r[1] + " " + r[2]) or norm(r[3]), r[5], day_of(db, r[4], r[5]) if r[5] else 0)
                at = self.keys.get(k)
                if at is None:
                    at = self.keys[k] = len(self.info)
                    self.info.append((k, []))
                self.info[at][1].append((i, n))
        self.date_bucket = collections.defaultdict(list)
        self.name_bucket = collections.defaultdict(list)
        self.sid_bucket = collections.defaultdict(list)
        for at, (k, rs) in enumerate(self.info):
            self.name_bucket[k[0]].append(at)
            if k[1]:
                self.date_bucket[k[1], int(k[2])].append(at)
            for s in {self.row(x)[0] for x in rs}:
                self.sid_bucket[s].append(at)
        self.memo = {}
        self.words = collections.Counter(w for k, _ in self.info for w in set(k[0].split()))

    def row(self, x):
        return self.rows[self.dbs[x[0]]["name"]][x[1]]

    def detail(self, at):
        """(nations, {(first, second, common)}, database set, words) of a key."""
        if at not in self.memo:
            rs = [self.row(x) for x in self.info[at][1]]
            nat = {SAME_NATION.get(n, n) for r in rs for n in (r[6], r[7]) if n}
            names = sorted({(r[1], r[2], r[3]) for r in rs})
            w = set().union(*(swords(n[1], n[2]) for n in names)) - PARTICLES - {"junior", "dos", "silva", "santos"}
            self.memo[at] = (nat, names, {x[0] for x in self.info[at][1]}, w)
        return self.memo[at]

    def agree(self, a, b):
        return any(names_agree(*x, *y) for x in self.detail(a)[1] for y in self.detail(b)[1])

    def near(self, a, b):
        A, B = self.detail(a), self.detail(b)
        if min(self.best(a), self.best(b)) >= 125 or any(self.words[w] <= 60 for w in A[3] & B[3]):
            return True
        fa, fb = norm(A[1][0][0]), norm(B[1][0][0])
        return bool(fa and fb) and (fa[:2] == fb[:2] or difflib.SequenceMatcher(None, fa, fb).ratio() >= 0.6)

    def best(self, at):
        return max(self.row(x)[9] for x in self.info[at][1])

    def candidates(self, at):
        (name, year, day), _ = self.info[at]
        out = set(self.name_bucket[name])
        if year:
            for d in range(-2, 3):
                out.update(self.date_bucket.get((year, int(day) + d), ()))
        for s in {self.row(x)[0] for x in self.info[at][1]}:
            out.update(self.sid_bucket[s])
        out.discard(at)
        return out

    def link(self, a, b):
        """The strength of the link of two keys (1 best), or 0."""
        (na, ya, da), (nb, yb, db) = self.info[a][0], self.info[b][0]
        if not ya or not yb:
            return 0
        A, B = self.detail(a), self.detail(b)
        days = abs((ya - yb) * 365 + da - db)
        nation = bool(A[0] & B[0])
        if na == nb and days <= 1 and " " in na:
            return 1
        if na == nb and days <= 2 and (nation or not A[0] or not B[0]):
            return 1
        if abs(ya - yb) <= 3 and {self.row(x)[0] for x in self.info[a][1]} & {self.row(x)[0] for x in self.info[b][1]} \
                and nation and self.agree(a, b):
            return 2
        if days <= 2 and nation and self.agree(a, b):
            return 3
        if na == nb and nation and days <= 800:
            return 4
        if days <= 2 and nation and A[3] & B[3] and self.near(a, b):
            return 5
        if na == nb and nation and abs(da - db) <= 1 and abs(ya - yb) <= 10 and len(self.name_bucket[na]) <= 4:
            return 6
        return 0

    def person(self, start):
        """The set of keys that are the person of a key, with the links used."""
        got, dbs, links, dropped = {start}, set(self.detail(start)[2]), [], []
        pool = {c: self.link(start, c) for c in self.candidates(start)}
        while True:
            ok = []
            for c, s in pool.items():
                if not s or c in got:
                    continue
                if self.detail(c)[2] & dbs and s != 1:
                    continue
                ok.append((s, -len(self.info[c][1]), self.info[c][0], c))
            if not ok:
                break
            s, _, _, c = min(ok)
            got.add(c)
            dbs |= self.detail(c)[2]
            links.append((s, self.info[c][0]))
            for d in self.candidates(c):
                t = self.link(c, d)
                if t and (not pool.get(d) or t < pool[d]):
                    pool[d] = t
        return got, links, sorted((s, self.info[c][0]) for c, s in pool.items() if s and c not in got)
