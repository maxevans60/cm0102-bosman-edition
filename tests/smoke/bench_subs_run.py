#!/usr/bin/env python3
"""Up to 15 substitutes used (docs/specs/2026-12-13-bench-15-spec.md, docs/research/2026-11-27-more-than-9-substitutions.md).

Usage: python3 tests/smoke/bench_subs_run.py <cm0102_recomp> <game folder> <out folder> [--days n] [--force n]
       [--quit-ms n] [--mode classic|widescreen]

Plays the new game of the same-save check twice (runs normal and again of smoke_run.py) with `bench_size = 15` and
`substitutes_used = 15` in settings.txt, for --days game days (default 14: 14.7.01 to 28.7.01, pre-season friendlies).
The test switch RECOMP_TEST_SUBS_FORCE=n (default 5, src/recomp_rt/win/bench_engine.c) makes the computer bring on up to
n unused substitutes at each call of make_substitutions 0x6e1090, for every club. RECOMP_BENCH_ROWS_LOG prints, for each
match record with more than 9 named substitutes, the rows of the players who came on (bench_record.c; 20 and above
are extension rows). It passes when:
- the program says the bench of 15 is on (win/bench_game.c);
- some match has 12 or more substitutes who came on in a side, and the fixture allows more than 9 (+0x4d bits 4..7);
- some player who came on is in an extension row (row 20 or more);
- no message box of the game shows (stderr), and the days are played to the end (the same-save steps save the game);
- both games save the same game (repeatable);
- the readers after a match take players who came on from extension rows (RECOMP_BENCH_ROWS_LOG lines of
  bench_record.c): PlayerStats::record_match counts an appearance as substitute and the rating of some, and the
  appearance clauses count them as played. The cards (+0x2c yellow, +0x2d red) that record_match counts and the
  lines of the discipline reader (the ruling body's booking slot) are counted and printed, not required: a sent-off
  substitute keeps a row of 20, and a friendly passes only some offences to the ruling body (in 14 days
  none in rows 20.. has a card; --days 40 reaches league matches where booked ones do);
- more readers after a match take players who came on from extension rows: the club records, the board
  and the competition totals (all reached by friendlies); no reader takes an unused substitute (came on 255) from
  one. The month ratings, the team of the week, the fog of war (game option), the national teams, fines and scouts
  are counted and printed, not required (friendlies do not reach them). The competition stats
  (Comp_Stats::record_match_result 0x49f570) and the reaction news (0x6b79a0) are required too (14 days reach both);
- the events of players in extension rows are logged at the fill (code, side, slot, row, staff), and some
  exist. The event readers (the name helper, Match Overview, Latest Scores) and the commentary's slot map log the
  names they take from rows 20.. and the slots they map to another row; the days play without these screens, so
  they are counted, not required, but a name whose side, row and staff no logged event has, or a slot mapped to
  the row of another player, fails. No event of a type the record logs (goal, own goal, penalty, missed penalty,
  sent off, injured, shoot-out kick; fill_match_record 0x729ff0) may be in an extension row: with more than 9 who
  came on, those with one keep rows 11..19 (that needs more than 9 of a side with one to fail, none in friendlies).
--quit-ms moves the same-save steps' quit (400000 ms after the start) for a long run, for example a season:
--days 330 --quit-ms 2400000. --mode is the display mode of the runs (smoke_run.py, default classic). The work folder
stays in <out folder>.
"""
import os
from pathlib import Path
import re
import shutil
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import smoke_run  # noqa: E402

LINE = re.compile(r'recomp: bench rows: record ([0-9a-f]{8}) fixture word ([0-9a-f]{4}) side (\d): (\d+) came on, rows([ \d]*)')


STATS = re.compile(r'recomp: bench rows: stats row (\d+) staff (-?\d+): appearances (\d+) as substitute (\d+), '
                   r'rating (\d+) total (\d+), \+0x2c (\d+) total (\d+), \+0x2d (\d+) total (\d+)')
CLAUSES = re.compile(r'recomp: bench rows: appearance clauses row (\d+) staff (-?\d+): played')
DISCIPLINE = re.compile(r'recomp: bench rows: discipline row (\d+) staff (-?\d+): booking slot, \+0x2c (\d+) \+0x2d (\d+)')


def readers(text):
    """(stats lines, with a rating, with a card, appearance clause lines, discipline lines, with a card) of extension
    rows."""
    stats = [tuple(int(v) for v in m) for m in STATS.findall(text)]
    ok = [s for s in stats if s[0] >= 20 and s[2] >= 1 and s[3] >= 1]
    rated = sum(s[4] > 0 and s[5] >= s[4] for s in ok)
    carded = sum((s[6] > 0 and s[7] >= s[6]) or (s[8] > 0 and s[9] >= s[8]) for s in ok)
    discipline = DISCIPLINE.findall(text)
    booked = sum(int(a) > 0 or int(b) > 0 for _r, _s, a, b in discipline)
    return len(ok), rated, carded, len(CLAUSES.findall(text)), len(discipline), booked


MORE = re.compile(r'recomp: bench rows: ([a-z ]+) row (\d+) staff (-?\d+): came on (\d+), rating (\d+)')
REQUIRED = ('club records', 'board', 'competition totals', 'competition stats', 'reaction news')


def more_readers(text):
    """{reader: lines} of the readers after a match, and the lines that took a substitute who did not come on."""
    lines = MORE.findall(text)
    counts = {}
    for name, *_ in lines:
        counts[name] = counts.get(name, 0) + 1
    unused = sum(int(on) == 0xff or int(row) < 20 for _n, row, _s, on, _r in lines)
    return counts, unused


EVENT = re.compile(r'recomp: bench rows: event code ([0-9a-f]{4}) side (\d) slot (\d+) row (\d+) staff (-?\d+)')
EVENT_NAME = re.compile(r'recomp: bench rows: event name ([a-z -]+) side (\d) row (\d+) staff (-?\d+)')
COMMENTARY = re.compile(r'recomp: bench rows: commentary ([a-z ]+) side (\d) slot (\d+) row (\d+) staff (-?\d+), '
                        r'slot staff (-?\d+)')


# The engine event codes fill_match_record 0x729ff0 logs, by kind (research doc, "Event readers"; the C copy is
# logged_code in bench_engine.c). tests/smoke/bench_events_run.py uses them too.
KINDS = [("goal", 0x1fcc, 0x1fcc), ("goal", 0x2013, 0x201b), ("goal", 0x2114, 0x2114), ("own goal", 0x1fcd, 0x1fcd),
         ("missed penalty", 0x1fce, 0x1fce), ("penalty", 0x1fcf, 0x1fcf), ("sent off", 0x1ff5, 0x1ff8),
         ("injured", 0x1f56, 0x1f57), ("shoot-out", 0x2000, 0x2000), ("shoot-out", 0x2008, 0x2008)]


def kind(code):
    """The kind of a logged event code, None for a code the record does not log."""
    return next((name for name, low, high in KINDS if low <= code <= high), None)


def event_readers(text):
    """The event log: (events of players in extension rows, {site: names read from a row 20..}, names whose row and staff no
    event logged, {site: commentary slots mapped to another row}, mapped to a row of another player, logged events in
    extension rows)."""
    events = {(int(side), int(row), int(staff)) for _c, side, _slot, row, staff in EVENT.findall(text)}
    names, wrong = {}, 0
    for site, side, row, staff in EVENT_NAME.findall(text):
        names[site] = names.get(site, 0) + 1
        wrong += (int(side), int(row), int(staff)) not in events
    mapped, other = {}, 0
    for site, _side, _slot, _row, staff, slot_staff in COMMENTARY.findall(text):
        mapped[site] = mapped.get(site, 0) + 1
        other += slot_staff != '-1' and staff != slot_staff      # -1: a map from a loaded save (no staff)
    logged = len({e for e in EVENT.findall(text) if kind(int(e[0], 16))})
    return len(events), names, wrong, mapped, other, logged


def summary(text):
    """(sides, most came on in a side, sides with 12+, extension rows used, the largest allowed, rows used)."""
    sides = [(int(word, 16), int(count), [int(r) for r in rows.split()])
             for _record, word, _side, count, rows in LINE.findall(text)]
    most = max((c for _w, c, _r in sides), default=0)
    twelve = sum(c >= 12 for _w, c, _r in sides)
    extension = sum(r >= 20 for _w, _c, rows in sides for r in rows)
    allowed = max(((w >> 4) & 15 for w, _c, _r in sides), default=0)
    used = sorted({r for _w, _c, rows in sides for r in rows})
    return len(sides), most, twelve, extension, allowed, used


def main():
    args = sys.argv[1:]
    days, force, quit_ms, mode = '14', '5', None, 'classic'
    if '--days' in args:
        days = args.pop(args.index('--days') + 1); args.remove('--days')
    if '--force' in args:
        force = args.pop(args.index('--force') + 1); args.remove('--force')
    if '--quit-ms' in args:
        quit_ms = int(args.pop(args.index('--quit-ms') + 1)); args.remove('--quit-ms')
    if '--mode' in args:
        mode = args.pop(args.index('--mode') + 1); args.remove('--mode')
    program, game, out = (str(Path(p).resolve()) for p in args[:3])
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    for env in ('RECOMP_TEST_BENCH_LAYOUT', 'RECOMP_TEST_FIXTURE_BENCH', 'RECOMP_TEST_BENCH_UI_NAMED'):
        os.environ.pop(env, None)                 # only the options turn the bench of 15 and the counts on
    os.environ.update(RECOMP_TEST_SUBS_FORCE=force, RECOMP_BENCH_ROWS_LOG='1', RECOMP_BENCH_ENGINE_LOG='1')
    smoke_run.KEEP_FAILED = out
    for i, (name, opts) in enumerate(smoke_run.SAME_SAVE_RUNS):
        if name in ('normal', 'again'):
            smoke_run.SAME_SAVE_RUNS[i] = (name, dict(opts, bench_size='15', substitutes_used='15'))
    if quit_ms:
        compare = smoke_run.compare_runs
        def longer(program_, game_, mode_, runs_, steps_, days_, *a, **k):
            steps_ = [f'{quit_ms} quit' if step == '400000 quit' else step for step in steps_]
            k['timeout'] = max(k.get('timeout', 600), quit_ms // 1000 + 300)
            return compare(program_, game_, mode_, runs_, steps_, days_, *a, **k)
        smoke_run.compare_runs = longer
    keep, rmtree = [], shutil.rmtree
    shutil.rmtree = lambda path, *a, **k: keep.append(path)   # keep the work folder on a pass too
    try:
        code = smoke_run.main(['smoke_run.py', program, game, '--same-save', '--days', days, '--runs', 'normal,again',
                               '--mode', mode])
    finally:
        shutil.rmtree = rmtree
    logs = sorted(Path(out).rglob('stderr.txt'))
    ok = code == 0 and len(logs) == 2
    print(f'same-save runs: exit {code}, logs {len(logs)}')
    for log in logs:
        text = log.read_text(errors='replace')
        sides, most, twelve, extension, allowed, used = summary(text)
        boxes = text.count('message box from')
        on = 'bench of 15 on' in text
        print(f'{log.parent.name}: bench of 15 on {on}, sides logged {sides}, most came on {most}, sides with 12+ '
              f'{twelve}, came on in extension rows {extension}, most allowed {allowed}, message boxes {boxes}')
        print(f'{log.parent.name}: rows of players who came on: {used}')
        counted, rated, carded, clauses, discipline, booked = readers(text)
        print(f'{log.parent.name}: extension rows read after a match: stats {counted} (with a rating {rated}, '
              f'with a card {carded}), appearance clauses {clauses}, discipline {discipline} (with a card {booked})')
        ok = ok and on and twelve > 0 and extension > 0 and allowed > 9 and not boxes
        ok = ok and counted > 0 and rated > 0 and clauses > 0
        counts, unused = more_readers(text)
        print(f'{log.parent.name}: more readers: ' + ', '.join(f'{k} {v}' for k, v in sorted(counts.items()))
              + f'; unused substitutes taken {unused}')
        ok = ok and all(counts.get(name, 0) > 0 for name in REQUIRED) and not unused
        events, names, wrong, mapped, other, logged = event_readers(text)
        print(f'{log.parent.name}: events of players in extension rows {events}; names from rows 20..: '
              + (', '.join(f'{k} {v}' for k, v in sorted(names.items())) or 'none') + f' ({wrong} not an event); '
              'commentary slots mapped: ' + (', '.join(f'{k} {v}' for k, v in sorted(mapped.items())) or 'none')
              + f' ({other} to another player); logged events in extension rows {logged}')
        ok = ok and events > 0 and not wrong and not other and not logged
    print('PASS' if ok else 'FAIL')
    return 0 if ok else 1


if __name__ == '__main__':
    raise SystemExit(main())
