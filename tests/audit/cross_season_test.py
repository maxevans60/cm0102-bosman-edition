#!/usr/bin/env python3
"""ctest cross_season: tests/audit/cross_season.py on two small made-up games (start years 2006 and 2007) that the test
writes. Plays no game.

Each fault is planted once: a player who keeps his age, a player at the same club whose joined year moves to the
start (shown as just signed), a player whose career loses a row, a career shown a year later (the later database did
not update it, so its shift moves it), and a best position that changes. A clean player has none."""
import os
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cross_season as cs  # noqa: E402

STAFF_HEAD = ("row\tid\tfirst\tsecond\tcommon\tborn_year\tborn_day\tage_field\tage\tnation_id\tnation\tclub_id\tclub"
              "\tjob\tjoined_year\tjoined_day\tdata_end_year\tdata_end_day\tplayer\tkind\tcontract_club_id"
              "\tcontract_end_year\tcontract_end_day\tpositions")
CAREER_HEAD = "row\tstaff_row\tstaff_id\tyear\tclub_id\tclub\tloan\tapps\tgoals"
GK = "20.1.1.1.1.1.1.1.1.1.20"
MID = "1.1.1.1.20.1.1.1.1.1.20"


def staff(rows):
    out = [STAFF_HEAD]
    for i, (second, born, age, club, joined, pos) in enumerate(rows):
        out.append(f"{i}\t{i}\tTest\t{second}\t\t{born}\t100\t{age}\t{age}\t1\tLand\t1\t{club}\t11\t{joined}\t180\t"
                   f"2010\t150\t1\t0\t1\t2010\t150\t{pos}")
    return out


def careers(rows):
    out = [CAREER_HEAD]
    for k, (staff_row, year, club, apps) in enumerate(rows):
        out.append(f"{k}\t{staff_row}\t{staff_row}\t{year}\t1\t{club}\t0\t{apps}\t{apps // 3}")
    return out


def game(root, year, people, career_rows, shift):
    dump = os.path.join(root, f"y{year}", "dump")
    for phase in ("load", "create", f"start-{year}"):
        d = os.path.join(dump, phase)
        os.makedirs(d)
        with open(os.path.join(d, "meta.tsv"), "w") as f:
            f.write(f"key\tvalue\nphase\t{phase}\nseason\t{year}\nstart_year\t{year}\n")
        with open(os.path.join(d, "staff.tsv"), "w") as f:
            f.write("\n".join(staff(people)) + "\n")
        with open(os.path.join(d, "done.txt"), "w") as f:
            f.write("done\n")
    for phase in ("load", "create"):
        with open(os.path.join(dump, phase, "careers.tsv"), "w") as f:
            f.write("\n".join(careers(career_rows)) + "\n")
    with open(os.path.join(root, f"y{year}", "stderr.txt"), "w") as f:
        f.write(f"recomp: season dates: Test {year} (data {year}) in {year}: birth +{shift}, joined +{shift}, contract "
                f"+{shift} (real ends +0), officials +0, careers +{shift} (kept +0), competition history +0\n")


def main():
    root = tempfile.mkdtemp(prefix="cross_season_")
    try:
        # second name, born, age, club, joined, positions
        y6 = [("Clean", 1980, 26, "A", 2003, MID), ("Young", 1980, 26, "A", 2003, MID), ("Signed", 1980, 26, "A", 2003, MID),
              ("Lost", 1980, 26, "A", 2003, MID), ("Late", 1980, 26, "A", 2003, MID), ("Moved", 1980, 26, "A", 2003, GK)]
        y7 = [("Clean", 1980, 27, "A", 2003, MID), ("Young", 1981, 26, "A", 2003, MID), ("Signed", 1980, 27, "A", 2007, MID),
              ("Lost", 1980, 27, "A", 2003, MID), ("Late", 1980, 27, "A", 2003, MID), ("Moved", 1980, 27, "A", 2003, MID)]
        c6 = [(0, 2004, "A", 30), (0, 2005, "A", 31), (3, 2004, "B", 30), (3, 2005, "A", 31),
              (4, 2004, "A", 30), (4, 2005, "A", 33)]
        c7 = [(0, 2004, "A", 30), (0, 2005, "A", 31), (0, 2006, "A", 32), (3, 2005, "A", 31), (3, 2006, "A", 34),
              (4, 2005, "A", 30), (4, 2006, "A", 33)]
        game(root, 2006, y6, c6, 5)
        game(root, 2007, y7, c7, 6)
        a, b = cs.Game(root, 2006), cs.Game(root, 2007)
        c, ex, rows = cs.compare(a, b, 5)
        want = {"matched": 6, "age +1": 5, "age same": 1, "same club, shown as just signed": 1, "history rows lost": 2,
                "career offset +1": 1, "career offset +0": 1, "best position changes": 1}
        fails = [f"{k}: {c[k]}, wanted {v}" for k, v in want.items() if c[k] != v]
        if not any(r[2] == "Test Late" and r[1] == "career offset +1" for r in rows):
            fails.append("the late career of Test Late is not in the rows")
        out = os.path.join(root, "cross.md")
        if cs.main(["cross_season.py", "--runs", root, "--years", "2006-2007", "--out", out,
                    "--rows", os.path.join(root, "rows.tsv")]) != 0 or "| 2006 to 2007 |" not in open(out).read():
            fails.append("main wrote no pair line")
        for f in fails:
            print("FAIL", f)
        print("PASS" if not fails else f"FAILED: {len(fails)}")
        return 1 if fails else 0
    finally:
        shutil.rmtree(root, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
