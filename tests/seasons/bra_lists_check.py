#!/usr/bin/env python3
"""Brazilian club lists check (0.7.4 slice j1): the clubs of the Série A, B and C of each start (0.7.4 slice 21b).

Usage: python3 -I tests/seasons/bra_lists_check.py [--databases <folder>] [--print]

Each start holds the list of the rules row that its edition plays (season_clubs_list_season): 2001 and 2002 the row
2001, a later start the row of the season before (the real season of the start's year). The check finds each club of
the list in the start's database as season_clubs.c does it (but for the initials step, which is not here), with the exceptions of that file (NAME_EXCEPTIONS read from
its text), and asserts:
    - a list for each of the three divisions, with the club count of the rules row;
    - the clubs that the database lacks are exactly those of MISSING (the Série C table of
      docs/research/2026-12-02-brazil-serie-c.md); every other club is found;
    - no record stands for two clubs, and the records of OTHERS (a club of the same name) are in no list.
Without the databases the check prints SKIP and ends with code 77 (ctest skip).
"""
import csv
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(ROOT, "tools", "seasons"))
import club_ids_check  # noqa: E402
import make_clubs  # noqa: E402

FILES = {"Brazilian National First Division": "bra_nat_first", "Brazilian National Second Division": "bra_nat_second",
         "Brazilian National Third Division": "bra_nat_third"}
THIRD = "Brazilian National Third Division"
MISSING = {
    2001: {"CFZ de Brasília Sociedade Esportiva", "Palmeiras Nordeste Futebol Ltda.", "Sociedade Esportiva Santa Inês",
           "Sport Club Ulbra", "Tocantins Esporte Clube (Maranhão)"},
    2003: {"CFZ de Brasília Sociedade Esportiva", "Canoas Sport Club", "Centro de Futebol Amazônia",
           "Chapadinha Futebol Clube", "Clube Esportivo Rio Branco", "Cuiabá Esporte Clube", "Esporte Clube Taveirópolis",
           "Esporte Clube Viana", "Grêmio Esportivo Jaciara", "RS Futebol", "Sertãozinho Futebol Clube",
           "Sociedade Esportiva Santa Inês", "Sociedade Esportiva e Recreativa Chapadão"},
    2004: {"Associação Atlética Coruripe", "Associação Desportiva Limoeiro Futebol Clube", "Atlético de Ibirama",
           "CFZ de Brasília Sociedade Esportiva", "Cianorte Futebol Clube", "Clube Atlético Lages", "Cuiabá Esporte Clube",
           "Grêmio Atlético Coariense", "Itacuruba Sport Club", "Parnahyba Sport Club",
           "Sociedade Esportiva e Recreativa Chapadão", "Sport Club Ulbra", "Trem Desportivo Clube"},
    2005: {"Abaeté Futebol Clube", "Associação Atlética Coruripe", "Associação Desportiva Atlética do Paraná",
           "Associação Desportiva Recreativa Cultural Icasa", "Atlético de Ibirama", "Cianorte Futebol Clube",
           "Esporte Clube Ipitanga", "Grêmio Atlético Coariense", "Grêmio Esportivo Glória", "Luverdense Esporte Clube",
           "Mineiros Esporte Clube", "Nacional Atlético Clube (Patos, 2005)", "Paranoá Esporte Clube", "Parnahyba Sport Club", "Serrano Futebol Clube (PE)",
           "Sociedade Esportiva Vila Aurora", "Sport Clube Gaúcho"},
    2006: {"Associação Atlética Luziânia", "Associação Desportiva Senador Guiomard", "Coxim Atlético Clube",
           "Esporte Clube Ipitanga", "Olímpico Pirambu Futebol Clube", "Sociedade Esportiva e Recreativa Chapadão",
           "Sport Club Ulbra Ji-Paraná", "Vitória Futebol Clube (Espírito Santo)"},
    2007: {"Clube Esportivo Guará", "Linhares Futebol Clube"},
    2008: {"Linhares Futebol Clube"},
    2018: {"Atlético Acreano"},
}
MISSING[2002] = MISSING[2001]
# Records of a club that has the name of a listed club: (list row, id) and why.
OTHERS = {(2017, 10131): "Santa Cruz (RS); the list holds Santa Cruz of Recife (PE)",
          (2025, 3512): "Santa Cruz (RS); the list holds Santa Cruz of Recife (PE)",
          (2025, 6124): "Santa Cruz (RN); the list holds Santa Cruz of Recife (PE)",
          (2004, 7715): "Nacional of São Paulo; the list holds Nacional of Patos (PB)",
          (2004, 10359): "Serrano of Petrópolis (RJ); the list holds Serrano of Serra Talhada (PE)",
          (2005, 8306): "Operário of Campo Grande (MS); the list holds Operário of Várzea Grande (MT)"}


def source(name):
    with open(os.path.join(ROOT, "src", "recomp_rt", "win", name), encoding="utf-8") as f:
        return f.read()


def c_text(s):
    """A C string literal of Windows-1252 bytes ("\\xe7") as text."""
    return re.sub(r"\\x([0-9a-f]{2})", lambda m: chr(int(m.group(1), 16)), s)


def exceptions():
    """[(list name, record name, short name or None)] of NAME_EXCEPTIONS; adjacent literals are joined."""
    text = source("season_clubs.c")
    body = text[text.index("} NAME_EXCEPTIONS[] = {"):]
    body = re.sub(r"/\*.*?\*/", "", body[:body.index("\n};")], flags=re.S)
    out = []
    for row in re.findall(r'\{(\s*".*?)\},?\n', body + "\n", flags=re.S):
        fields = [c_text("".join(re.findall(r'"([^"]*)"', f))) for f in re.findall(r'((?:"[^"]*"\s*)+)', row)]
        out.append((fields[0], fields[1], fields[2] if len(fields) > 2 else None))
    return out


class Finder:
    def __init__(self, database, rows, exceptions_):
        self.clubs = {i: c for i, c in database.clubs.items() if c[2] == "Brazil"}
        self.rows, self.exc = rows, exceptions_
        self.by_long = {}
        for i, c in sorted(self.clubs.items()):
            self.by_long.setdefault(c[0], []).append(i)

    def by_exception(self, name, with_short):
        for listed, record, short in self.exc:
            if listed != name or (short is not None) != with_short:
                continue
            hits = [i for i in self.by_long.get(record, []) if short is None or self.clubs[i][1] == short]
            if len(hits) == 1:
                return hits[0]
        return None

    def find(self, row, season):
        """The record id of a list row, or None: the steps of move_clubs in their order."""
        _, _, cid, name, real = row
        if cid >= 0 and cid in self.clubs and self.clubs[cid][0] == name:
            return cid
        if name in self.by_long:
            return self.by_long[name][0]
        k = self.by_exception(name, True)
        if k is not None:
            return k
        hits = [i for i, c in self.clubs.items() if make_clubs.plain_name(c[0]) == make_clubs.plain_name(name) != ""]
        if len(hits) == 1:
            return hits[0]
        hits = [i for i in hits if make_clubs.word_prefix(make_clubs.plain_name(self.clubs[i][0], False),
                                                          make_clubs.plain_name(name, False))]
        if len(hits) == 1:
            return hits[0]
        k = self.by_exception(name, False)
        if k is not None:
            return k
        if row[0] != season:
            for other in sorted((r for r in self.rows if r[4] == real), key=lambda r: abs(r[0] - season)):
                if other[3] in self.by_long:
                    return self.by_long[other[3]][0]
        return None


def game_text(text):
    """A name of the table as the database reader gives it (Latin-1 of the bytes)."""
    return make_clubs.game_bytes(text).decode("latin-1")


def main(argv):
    root = argv[argv.index("--databases") + 1] if "--databases" in argv else club_ids_check.DEFAULT_DB
    if not os.path.isdir(root):
        print(f"SKIP  no database folder {root}")
        return 77
    folders, base, gone = club_ids_check.database_folders(root)
    if not base or 2005 not in folders:
        print(f"SKIP  the databases are not in {root}")
        return 77
    out, _, _ = make_clubs.build()
    rows = [(r[0], r[1], r[2], game_text(r[3]), game_text(r[4])) for r in out if r[1] in FILES]
    size = {}
    with open(os.path.join(ROOT, "docs", "research", "rules-0.6.0", "bra.tsv"), newline="", encoding="utf-8") as f:
        for r in csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE):
            if r["comp_file"] in FILES.values():
                size[(int(r["season"][:4]), r["comp_file"])] = int(re.match(r"\d+", r["clubs"]).group())
    exc = exceptions()
    bad = 0
    for start in range(2001, 2027):
        folder = folders.get(start, base if start == 2001 else None)
        if start in gone or not folder:
            print(f"note  {start}: no database")
            continue
        finder = Finder(club_ids_check.Database(folder), rows, exc)
        row = start if start == 2001 else start - 1
        taken, missing = {}, {}
        for division, file in FILES.items():
            lists = [r for r in rows if r[0] == row and r[1] == division]
            if len(lists) != size[(row, file)]:
                print(f"FAIL  {start}: {division}: {len(lists)} clubs in the list of {row}, the rules row has "
                      f"{size[(row, file)]}")
                bad += 1
            for r in lists:
                k = finder.find(r, start)
                if k is None:
                    missing.setdefault(division, set()).add(r[4])
                    continue
                if k in taken:
                    print(f"FAIL  {start}: record {k} {finder.clubs[k][0]!r} for {taken[k]!r} and {r[4]!r}")
                    bad += 1
                taken[k] = r[4]
                if (row, k) in OTHERS:
                    print(f"FAIL  {start}: {r[4]!r} takes record {k}: {OTHERS[(row, k)]}")
                    bad += 1
        want = {THIRD: MISSING[start]} if MISSING.get(start) else {}
        for division in sorted(set(want) | set(missing)):
            a, b = missing.get(division, set()), want.get(division, set())
            if "--print" in argv or a != b:
                print(f"{'FAIL' if a != b else 'ok'}  {start}: {division}: not in the database {len(a)}: "
                      f"{sorted(a - b)}; in it and listed as missing: {sorted(b - a)}")
            bad += a != b
    # The old bases hold clubs under other ids: a listed club is found by each name that a list gives to it.
    for name in ("Original 3.9.60", "Original 3.9.65"):
        path = next((os.path.join(root, d) for d in sorted(os.listdir(root)) if d.startswith(name)), None)
        if not path:
            print(f"note  no database {name}")
            continue
        finder = Finder(club_ids_check.Database(path), rows, exc)
        names = {}
        for r in rows:
            names.setdefault(r[4], set()).add(r[3])
        for start in range(2002, 2027):
            for r in rows:
                if r[0] == start - 1 and names[r[4]] & set(finder.by_long) and finder.find(r, start) is None:
                    print(f"FAIL  {name}, {start}: {r[4]!r} is in the data and not found")
                    bad += 1
    print("PASS" if not bad else f"FAILED: {bad}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
