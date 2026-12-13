#!/usr/bin/env python3
"""The match record with more than 9 named substitutes (src/recomp_rt/win/bench_record.c).

Usage: python3 tests/smoke/bench_record_run.py <cm0102_recomp> <game folder> <out folder> [--days n]

1. tests/smoke/bench_option_run.py with bench_size = 15 for --days days (default 14), runs normal and again, with
   RECOMP_BENCH_RECORD_LOG and RECOMP_BENCH_RECORD_CHECK. It passes when bench_option_run passes and:
   - the check compared rows and none differs: the C row of bench_record.c (the extension rows) gives the bytes
     that fill_match_record 0x729ff0 writes for each row it fills;
   - some record got extension rows, and some slot of match_stats_matches.tmp kept them;
   - the save holds the part bosman_match_rows.dat, its entries are well formed, each has rows, and both runs
     saved the same part (the repeatable check of bench_option_run compares the whole save too).
2. The save of step 1 loaded and played for one day (bench_option_run --save, runs normal and again: the two saves
   are the same): the load takes every entry of the part, and the part of the new save keeps each entry of the
   first part whose slot the day did not write again.
3. bench_size = 9 (the layouts off) for 2 days: the save has no part bosman_match_rows.dat.
4. The save of step 1 loaded with bench_size = 15 in classic and widescreen; the holiday goes on to 19.8.01 (Arsenal
   2-1 Blackburn on 18.8.01, 15 named a side), then the club's squad tab (out/4-shots-<mode>/squad.png: the marks
   SB10..SB15 come from extension rows) and its Last Match details. Passes when the Player Ratings and both
   Team Stats tabs drew 26 players per side and both historical tactics screens opened.
"""
import os
from pathlib import Path
import re
import struct
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
sys.path.insert(0, str(HERE.parent.parent / 'tools' / 'save'))
import bench_option_run  # noqa: E402
import savfile  # noqa: E402
import shutil  # noqa: E402
import subprocess  # noqa: E402
sys.path.insert(0, str(HERE.parent / 'fixtures'))
import fixtures  # noqa: E402
import smoke_run  # noqa: E402

PART = 'bosman_match_rows.dat'
ROW = 0x49
MAP = 2 * 28


def part_entries(sav):
    """{slot: (check, n0, n1, rows, slot map)} of the part in the save (version 2), or None when it has none."""
    s = savfile.Sav(str(sav))
    member = next((m for m in s.members if m.name == PART), None)
    if member is None:
        return None
    data = s.read_member(member.name)
    version, length, count = struct.unpack_from('<III', data, 0)
    assert version == 2 and length == len(data), (version, length, len(data))
    at, entries, order = 12, {}, []
    for _ in range(count):
        slot, check, n0, n1 = struct.unpack_from('<IIBB', data, at)
        assert n0 <= 6 and n1 <= 6 and n0 + n1 > 0, (slot, n0, n1)
        rows = data[at + 12:at + 12 + (n0 + n1) * ROW]
        entries[slot] = (check, n0, n1, rows)
        order.append(slot)
        at += 12 + (n0 + n1) * ROW
    for slot in order:                  # version 2: the slot map of each entry (28 engine slots a side)
        entries[slot] += (data[at:at + MAP],)
        at += MAP
    assert at == length, (at, length)
    return entries


def leg(out, args):
    os.environ['RECOMP_BENCH_RECORD_LOG'] = '1'
    os.environ['RECOMP_BENCH_RECORD_CHECK'] = '1'
    saved = sys.argv
    sys.argv = ['bench_option_run.py'] + args
    try:
        code = bench_option_run.main()
    finally:
        sys.argv = saved
    logs = sorted(Path(out).rglob('stderr.txt'))
    saves = sorted(Path(out).rglob('samesave.sav'))
    return code, logs, saves


PICTURES = [
    "wait loaded",
    "wait day:19.8.01",           # the holiday goes on after the load: Arsenal plays Blackburn on 18.8.01 (15 named)
    "1000 click 45 165",          # Return from holiday?
    "4500 click 704 572",         # Yes
    "wait continue",
    "2000 click 45 165",          # the manager's menu
    "4000 click 150 156",         # Arsenal Squad
    "wait screen:0x454900",
    "2500 dump {d}/squad.bmp",
    "3000 click 445 527",         # Last Match: the match details, Player Ratings (0x71b630)
    "wait screen:0x71b630",
    "3000 dump {d}/details.bmp",
    "4000 click 215 527 | 344 704",    # Home Team Stats
    "6000 dump {d}/home-team-stats.bmp",
    "7000 click 678 527 | 1080 704",   # Away Team Stats
    "9000 dump {d}/away-team-stats.bmp",
    "10000 click 181 43 | 290 57",   # Home tactics, from the team header
    "wait screen:0x899ea0 15000",
    "1000 dump {d}/home-tactics.bmp",
    "2000 click 350 573",            # Back to Last Match
    "wait screen:0x71b630 15000",
    "1000 click 565 43 | 904 57",    # Away tactics
    "wait screen:0x899ea0 15000",
    "1000 dump {d}/away-tactics.bmp",
    "2000 quit",
]


def pictures(program, game, save, out, mode):
    """Open the squad and match details and check the expanded rows in each view."""
    out = Path(out)
    shutil.rmtree(out, ignore_errors=True)
    user = out / 'user'
    user.mkdir(parents=True)
    shutil.copyfile(save, user / 'a.sav')
    fixtures.write_settings(str(user), mode, [('online_play', 'off'), ('bench_size', '15')])
    load = [s for s in fixtures.LOAD_STEPS if s != 'wait first-news']    # the holiday goes on: no news screen
    steps = smoke_run.scaled_steps(mode, str(out), load + [s.replace('{d}', str(out)) for s in PICTURES])
    r, _ = fixtures.run(program, game, mode, str(user), steps, {'RECOMP_BENCH_RECORD_LOG': '1'}, 400)
    (out / 'stderr.txt').write_text(r.stderr)
    for bmp in out.glob('*.bmp'):
        if shutil.which('sips'):
            subprocess.run(['sips', '-s', 'format', 'png', str(bmp), '--out', str(bmp.with_suffix('.png'))],
                           capture_output=True)
    rows = [max(int(a), int(b)) for a, b in
            re.findall(r'bench record: Player Ratings of \w+: (\d+) and (\d+) rows', r.stderr)]
    stats = set(re.findall(r'bench record: Team Stats side (\d): 26 rows', r.stderr))
    shots = (r.returncode == 0 and 'message box from' not in r.stderr and all((out / n).exists() for n in
             ('squad.bmp', 'details.bmp', 'home-team-stats.bmp', 'away-team-stats.bmp',
              'home-tactics.bmp', 'away-tactics.bmp')) and r.stderr.count('script reached screen:0x899ea0') == 2)
    return shots, max(rows, default=0), stats == {'0', '1'}


def main():
    args = sys.argv[1:]
    days = '14'
    if '--days' in args:
        days = args.pop(args.index('--days') + 1); args.remove('--days')
    program, game, out = (str(Path(p).resolve()) for p in args[:3])
    ok = True

    # 1. bench of 15 from the option
    first = os.path.join(out, '1-bench15')
    code, logs, saves = leg(first, [program, game, first, '--days', days])
    ok &= code == 0 and len(logs) == 2 and len(saves) == 2
    parts = []
    for log in logs:
        text = log.read_text(errors='replace')
        checks = re.findall(r'bench record: check: (\d+) rows, (\d+) differ', text)
        differ = text.count('bench record: check: side')
        records = len(re.findall(r'bench record: record \w+ has (\d+) and (\d+) extension rows', text))
        kept = len(re.findall(r'bench record: slot \d+ keeps', text))
        compared = int(checks[-1][0]) if checks else 0
        print(f'1 {log.parent.name}: rows checked {compared}, differ {differ}, records with extension rows '
              f'{records}, slots kept {kept}')
        ok &= compared > 0 and differ == 0 and records > 0 and kept > 0
    for sav in saves:
        entries = part_entries(sav)
        print(f'1 {sav.parent.parent.name}: part {PART}: {len(entries) if entries is not None else "none"} entries')
        ok &= bool(entries)
        parts.append(entries or {})
    ok &= len(parts) == 2 and parts[0] == parts[1]

    # 2. reload and one day
    if saves:
        second = os.path.join(out, '2-reload')
        code, logs, saves2 = leg(second, [program, game, second, '--days', '1', '--save', str(saves[0])])
        # one day may have no match over 9 named (bench_option_run's own verdict): the two saves must be the same
        ok &= len(logs) == 2 and len(saves2) == 2 and saves2[0].read_bytes() == saves2[1].read_bytes()
        written = set()
        for log in logs:
            text = log.read_text(errors='replace')
            given = re.findall(r'bench record: the save .* gives (\d+) slots with extension rows', text)
            written |= set(int(s) for s in re.findall(r'bench record: slot (\d+) (?:keeps|written)', text))
            print(f'2 {log.parent.name}: the load gives {given[-1] if given else "nothing"} slots '
                  f'(part {len(parts[0]) if parts else 0}), slots written in the day {len(written)}')
            ok &= bool(given) and parts and int(given[0]) == len(parts[0])
        for sav in saves2:
            entries = part_entries(sav) or {}
            kept = [s for s in parts[0] if s not in written]
            same = sum(entries.get(s) == parts[0][s] for s in kept)
            print(f'2 {sav.parent.parent.name}: part {PART}: {len(entries)} entries, {same} of {len(kept)} '
                  f'untouched slots the same')
            ok &= same == len(kept) and len(kept) > 0

    # 3. bench of 9: no part
    third = os.path.join(out, '3-bench9')
    saved = sys.argv
    sys.argv = ['bench_option_run.py', program, game, third, '--days', '2', '--option', 'bench_size = 9']
    try:
        bench_option_run.main()           # its own verdict wants more than 9 named: not asked here
    finally:
        sys.argv = saved
    saves3 = sorted(Path(third).rglob('samesave.sav'))
    for sav in saves3:
        entries = part_entries(sav)
        print(f'3 {sav.parent.parent.name}: part {PART}: {"none" if entries is None else len(entries)}')
        ok &= entries is None
    ok &= len(saves3) == 2

    # 4. pictures
    if saves:
        for mode in ('classic', 'widescreen'):
            shots, rows, stats = pictures(program, game, str(saves[0]), os.path.join(out, '4-shots-' + mode), mode)
            print(f'4 {mode}: pictures {"written" if shots else "missing"}, Player Ratings rows {rows} '
                  f'and both Team Stats tabs {"26 rows" if stats else "incomplete"} '
                  f'({os.path.join(out, "4-shots-" + mode)})')
            ok &= shots and rows == 26 and stats
    print('PASS' if ok else 'FAIL')
    return 0 if ok else 1


if __name__ == '__main__':
    raise SystemExit(main())
