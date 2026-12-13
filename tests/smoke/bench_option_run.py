#!/usr/bin/env python3
"""The bench of 15 through the rule option bench_size (docs/specs/2026-12-13-bench-15-spec.md).

Usage: python3 tests/smoke/bench_option_run.py <cm0102_recomp> <game folder> <out folder> [--days n] [--option line]
       [--save <file.sav>] [--quit-ms n] [--check-friendlies]

Plays the new game of the same-save check twice (runs normal and again of smoke_run.py) with one more line in
settings.txt, by default `bench_size = 15`, for --days game days (default 14). It passes when:
- the program says the bench of 15 is on (main.c), so the option, not a test switch, turned the layouts on;
- some match of the days starts with more than 9 named substitutes on a side (RECOMP_BENCH_ENGINE_LOG,
  src/recomp_rt/win/bench_engine.c);
- no message box of the game shows (stderr);
- both games save the same game (repeatable).
With --save the runs load that saved game instead of making a new game (smoke_run.py --save), so
a run can start from a later save. --quit-ms moves the same-save steps' quit (400000 ms after the
holiday starts) and the runs' time limit, for a season on holiday in one run. The work folder stays in <out folder>.
--check-friendlies checks that the new game's friendly fixture builder stores the manual bench count.
"""
import os
from pathlib import Path
import re
import shutil
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import smoke_run  # noqa: E402


def main():
    args = sys.argv[1:]
    days, option = '14', 'bench_size = 15'
    check_friendlies = '--check-friendlies' in args
    if check_friendlies:
        args.remove('--check-friendlies')
    if '--days' in args:
        days = args.pop(args.index('--days') + 1); args.remove('--days')
    if '--option' in args:
        option = args.pop(args.index('--option') + 1); args.remove('--option')
    quit_ms = None
    if '--quit-ms' in args:
        quit_ms = int(args.pop(args.index('--quit-ms') + 1)); args.remove('--quit-ms')
    save = None
    if '--save' in args:
        save = os.path.abspath(args.pop(args.index('--save') + 1)); args.remove('--save')
    program, game, out = (str(Path(p).resolve()) for p in args[:3])
    key, value = (part.strip() for part in option.split('=', 1))
    if check_friendlies and (save or key != 'bench_size' or not value.isdecimal()):
        raise SystemExit('--check-friendlies requires a new game with a manual bench_size')
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    for env in ('RECOMP_TEST_BENCH_LAYOUT', 'RECOMP_TEST_FIXTURE_BENCH', 'RECOMP_TEST_BENCH_UI_NAMED'):
        os.environ.pop(env, None)                 # only the option may turn the bench of 15 on
    os.environ['RECOMP_BENCH_ENGINE_LOG'] = '1'
    if check_friendlies:
        os.environ['RECOMP_SEASON_SUBS_LOG'] = '1'
    smoke_run.KEEP_FAILED = out                   # read at import: set the module's copy
    for i, (name, opts) in enumerate(smoke_run.SAME_SAVE_RUNS):
        if name in ('normal', 'again'):
            smoke_run.SAME_SAVE_RUNS[i] = (name, dict(opts, **{key: value}))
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
        extra = []
        if save:
            sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'fixtures'))
            import fixtures                       # smoke_run imports it inside same_save
            fixtures.DEFAULT_DIR = os.path.dirname(save)
            extra = ['--save', os.path.basename(save)]
        code = smoke_run.main(['smoke_run.py', program, game, '--same-save', '--days', days,
                               '--runs', 'normal,again'] + extra)
    finally:
        shutil.rmtree = rmtree
    logs = sorted(Path(out).rglob('stderr.txt'))
    ok = code == 0 and len(logs) == 2
    for log in logs:
        text = log.read_text(errors='replace')
        named = [max(int(a), int(b)) for a, b in
                 re.findall(r'bench engine: match with (\d+) and (\d+) named substitutes', text)]
        boxes = text.count('message box from')
        on = 'bench of 15 on' in text
        print(f'{log.parent.name}: bench of 15 on {on}, matches over 9 named {sum(n > 9 for n in named)} '
              f'of {len(named)}, message boxes {boxes}')
        ok = ok and on and any(n > 9 for n in named) and not boxes
        if check_friendlies:
            fixtures = [int(word, 16) & 0xff for word in
                        re.findall(r'season subs: friendly [^\n]*word ([0-9a-f]{4})', text)]
            bench = int(value)
            expected = (min(9, bench) << 4) | bench
            matching = fixtures.count(expected)
            print(f'{log.parent.name}: friendlies with rules {expected:02x}: {matching} of {len(fixtures)}')
            ok = ok and matching > 0 and matching == len(fixtures)
    print('PASS' if ok else 'FAIL')
    return 0 if ok else 1


if __name__ == '__main__':
    raise SystemExit(main())
