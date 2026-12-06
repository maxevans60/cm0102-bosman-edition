#!/usr/bin/env python3
"""A club keeps its training up to its last match after its nation's end (GitHub issue 225, fault F340,
original-faults group close_season, src/recomp_rt/win/close_season.c).

Usage:
    python3 tests/seasons/close_season_run.py <cm0102_recomp> <game folder> --save <May save> --keep <folder>
        [--days N] [--keep-faults]
    python3 tests/seasons/close_season_run.py <cm0102_recomp> <game folder> --make <checkpoint> --days N
        --keep <folder>      (plays N days at RECOMP_TURBO=6 from the checkpoint and keeps the save)

key_nation_club_in_season 0x669bd0 gives the season of the club's nation only. Injury::update_player_fitness 0x62c680
then counts each day after the nation's end as a day without training (0x62c9ab), so the fitness of a club with a
European final or a play-off final after its nation's end falls until that match.

The save: night-run3 cp-2026.sav (a new game of 2026 with all nations, changing rules on) played 302 days at
RECOMP_TURBO=6 by the build before the fix: 9 May 2027 (run-logs/fix-082-b/may2027.sav, made with --make). The run
loads it and plays DAYS days with the turbo off,
then saves on 31 May. CLUBS are clubs of that game that play competitive matches after their nation's end (Croatia
14 May, Turkey 22 May, England and Poland 28 May) up to 31 May or later.

The check: the mean fitness (injury.dat, FITNESS_AT of each record) of each club's players on the last day is at
least its mean on the first day less SLACK. In the original the rest takes 55 a day from the nation's end.
--keep-faults runs with RECOMP_ORIGINAL_FAULTS=keep:close_season: it passes only when the check finds the fault.
"""
import os
import struct
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, "future"), os.path.join(os.path.dirname(HERE), "smoke")]
import history_check as hc  # noqa: E402
import rules_report_check as rrc  # noqa: E402
import soak_run  # noqa: E402

RECORD = 0x1F                       # injury.dat: one record per staff id (Injury::load 0x62ab00)
FITNESS_AT = 0x8                    # s16 fitness, 10000 full (0x62caf2 reads it with the condition at +0xa)
DAYS = 22                           # 9 May to the save of 31 May 2027
CLUBS = ["GNK Dinamo Zagreb", "NK Lokomotiva Zagreb", "Trabzonspor", "Manchester City", "Arsenal", "Lechia Gdansk",
         "Puszcza Niepolomice"]       # last match 31 May to 2 June 2027 (the fix's log lines of the first run)
SLACK = 30                          # the fixed run loses at most 5, the original 42 to 656


def options(program, game_dir):
    return {"program": program, "game": game_dir, "start": 2026, "last": 2028, "seed": 1, "nations": ["all"],
            "rules": "on", "timeout": 14400, "extra": [], "database": rrc.season_database(2026)}


def club_fitness(path, names):
    """{club name: (players, mean fitness)} of the clubs named, from staff.dat +0x39 and injury.dat."""
    sav = hc.LazySav(path)
    game = hc.Game(path)
    ids = {cid: n for cid, (n, _) in game.clubs.items() if n in names and cid not in game.sides}
    staff, injury = sav.read("staff.dat"), sav.read("injury.dat")
    found = {n: [] for n in names}
    for o in range(0, len(staff) - hc.STAFF + 1, hc.STAFF):
        club = hc.s32(staff, o + 0x39)
        sid = hc.s32(staff, o)
        r = RECORD * sid + FITNESS_AT
        if club in ids and 0 <= r <= len(injury) - 2:
            found[ids[club]].append(struct.unpack_from("<h", injury, r)[0])
    return {n: (len(v), sum(v) / len(v) if v else 0.0) for n, v in found.items()}


def main(argv):
    if len(argv) < 3 or "--keep" not in argv:
        print(__doc__)
        return 2
    program, game_dir = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    keep = os.path.abspath(argv[argv.index("--keep") + 1]) if "--keep" in argv else tempfile.mkdtemp()
    days = int(argv[argv.index("--days") + 1]) if "--days" in argv else DAYS
    o = options(program, game_dir)
    if "--make" in argv:
        os.environ["RECOMP_TURBO"] = "6"
        work = os.path.join(keep, "make")
        code, took, box = soak_run.load_leg(o, work, os.path.abspath(argv[argv.index("--make") + 1]), str(days))
        print(f"make: code {code}, {took:.0f} s, box {box}, save {os.path.join(work, 'user', 'samesave.sav')}")
        return 0 if code == 0 and not box else 1
    save = os.path.abspath(argv[argv.index("--save") + 1])
    keep_faults = "--keep-faults" in argv
    if keep_faults:
        os.environ["RECOMP_ORIGINAL_FAULTS"] = "keep:close_season"
    work = os.path.join(keep, "kept" if keep_faults else "fixed")
    code, took, box = soak_run.load_leg(o, work, save, str(days))
    out = os.path.join(work, "user", "samesave.sav")
    other, found = [], []
    if code != 0 or box or not os.path.exists(out):
        other.append(f"the leg ended with code {code}{', box ' + box if box else ''} ({work})")
    date = hc.save_date(hc.LazySav(out)) if os.path.exists(out) else "-"
    print(f"      leg of {days} days in {took:.0f} s, save date {date}")
    if os.path.exists(out):
        names = CLUBS
        before, after = club_fitness(save, names), club_fitness(out, names)
        for n in names:
            (pb, fb), (pa, fa) = before[n], after[n]
            line = f"{n}: {pb} players, mean fitness {fb:.0f} on the first day, {pa} players, {fa:.0f} on the last"
            print("      " + line)
            if not pa or fa < fb - SLACK:
                found.append(line)
    for t in found + other:
        print("FAIL ", t)
    if keep_faults:
        ok = bool(found) and not other
        print("PASS: the check finds the fault" if ok else "FAIL: the check does not find the fault")
        return 0 if ok else 1
    print("PASS" if not found and not other else f"FAILED: {len(found) + len(other)}")
    return 0 if not found and not other else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
