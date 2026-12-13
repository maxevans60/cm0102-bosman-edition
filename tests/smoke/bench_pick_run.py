#!/usr/bin/env python3
"""The assistant's "Pick best team" with the bench of 15 (tools/recomp/bench_pick.py, win/picker.c).

Usage: python3 tests/smoke/bench_pick_run.py PROGRAM GAME SAVE OUTPUT [--ref REFERENCE] [--modes classic]
                                             [--layout engine,screen,selection,cap=15] [--named 15]

Each run loads SAVE (build/bench-15-reference/start.sav: Arsenal, 14.7.01), opens the club's squad screen
(1-squad.bmp), chooses Assistant > Pick best team (2-picked.bmp) and quits, in each mode:

- on: RECOMP_TEST_BENCH_LAYOUT=<--layout>, RECOMP_TEST_BENCH_UI_NAMED=<--named> (the squad screen's fixture names that
  many substitutes, win/bench_ui.c) and RECOMP_BENCH_PICK_LOG=1 (win/bench_pick.c logs the club's record of
  the selection store each time the strip is built). After the pick the store must hold 11 + named players
  (26 slots), the strip must have 26 cells with none grey up to 11 + named, and the assistant must report
  11 + named players picked.
- off: no switch. With --ref the same steps run in the reference program (the build from before the bench
  work) and both dumps must be the same, pixel for pixel: with the layouts off the pick is the original one.

The dumps, a PNG copy of each and stderr.txt go to OUTPUT/<mode>-<run>/. Exit code 0 when every check passes.
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'fixtures'))
import fixtures  # noqa: E402
import smoke_run  # noqa: E402

TOUR = [
    "2500 click 45 165",                    # the manager's menu
    "4000 click 150 156 | 199 203",         # Arsenal Squad
    "wait screen:0x454900",
    "2500 dump {d}/1-squad.bmp",
    "3000 click 592 135",                   # Assistant
    "4500 click 540 159 | 928 205",         # Pick best team
    "6500 dump {d}/2-picked.bmp",
    "7000 quit",
]
DUMPS = ("1-squad.bmp", "2-picked.bmp")
STORE = re.compile(r'bench pick: club (\d+) store slots (\d+) named (\d+) grey from (\d+) ids ([-\d ]+)')
PICKED = re.compile(r'assistant picked (\d+) players \(kind 1\)')


def run(program, game, save, mode, out, env_extra):
    out.mkdir(parents=True, exist_ok=True)
    for f in out.glob('*.bmp'):
        f.unlink()
    with tempfile.TemporaryDirectory(prefix='cm0102-bench-pick-') as work:
        user = Path(work) / 'user'
        user.mkdir()
        shutil.copyfile(save, user / 'start.sav')
        fixtures.write_settings(str(user), mode, [('online_play', 'off')])
        steps = smoke_run.scaled_steps(mode, str(out), fixtures.LOAD_STEPS + TOUR)
        for key in ('RECOMP_TEST_BENCH_LAYOUT', 'RECOMP_TEST_BENCH_UI_NAMED', 'RECOMP_TEST_FIXTURE_BENCH',
                    'RECOMP_BENCH_PICK_LOG'):
            os.environ.pop(key, None)
        try:
            r, _ = fixtures.run(str(program), str(game), mode, str(user), steps, dict(env_extra), 300)
        except subprocess.TimeoutExpired:
            return 1, 'timed out', ''
    (out / 'stderr.txt').write_text(r.stderr)
    for name in DUMPS:
        bmp = out / name
        if bmp.exists() and shutil.which('sips'):
            subprocess.run(['sips', '-s', 'format', 'png', str(bmp), '--out', str(bmp.with_suffix('.png'))],
                           capture_output=True)
    missing = [n for n in DUMPS if not (out / n).exists()]
    if r.returncode or missing:
        return 1, f'code {r.returncode}, missing {missing}; see {out / "stderr.txt"}', r.stderr
    return 0, '', r.stderr


def check_on(stderr, named):
    """The store and the strip after the pick, from the log lines of win/bench_pick.c and win/assistant.c."""
    want = 11 + named
    picked = PICKED.findall(stderr)
    if not picked:
        return 'the assistant did not pick'
    tail = stderr[stderr.rfind('assistant picked'):]
    stores = STORE.findall(tail)
    if not stores:
        return 'no store log after the pick (RECOMP_BENCH_PICK_LOG)'
    club, slots, held, grey, ids = stores[-1]
    ids = [int(x) for x in ids.split()]
    filled = [s for s, x in enumerate(ids) if x >= 0]
    print(f'      store of club {club}: {slots} slots, {held} named, grey from {grey}; '
          f'assistant picked {picked[-1]}; filled slots {filled}')
    if int(slots) != 26:
        return f'the store has {slots} slots, not 26'
    if int(grey) != want:
        return f'the strip greys from cell {grey}, not {want} (the fixture does not name {named})'
    if int(picked[-1]) != want or filled != list(range(want)):
        return f'the assistant named {len(filled)} players ({picked[-1]} reported), not {want}'
    if len(set(x for x in ids if x >= 0)) != len(filled):
        return 'a player is in two slots'
    return ''


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('program')
    ap.add_argument('game')
    ap.add_argument('save')
    ap.add_argument('output')
    ap.add_argument('--ref')
    ap.add_argument('--modes', default='classic')
    ap.add_argument('--layout', default='engine,screen,selection,cap=15')
    ap.add_argument('--named', default='15')
    a = ap.parse_args()
    program, game, save, output = (Path(p).resolve() for p in (a.program, a.game, a.save, a.output))
    failed = 0
    for mode in a.modes.split(','):
        runs = [('off', program, {})]
        if a.ref:
            runs.append(('ref', Path(a.ref).resolve(), {}))
        runs.append(('on', program, {'RECOMP_TEST_BENCH_LAYOUT': a.layout, 'RECOMP_TEST_BENCH_UI_NAMED': a.named,
                                     'RECOMP_BENCH_PICK_LOG': '1'}))
        for name, prog, env in runs:
            code, why, stderr = run(prog, game, save, mode, output / f'{mode}-{name}', env)
            if not code and name == 'on':
                why = check_on(stderr, int(a.named))
                code = 1 if why else 0
            print(f"{'ok  ' if not code else 'FAIL'}  {mode} {name} {why}")
            failed |= code
        if a.ref:
            for dump in DUMPS:
                x, y = output / f'{mode}-off' / dump, output / f'{mode}-ref' / dump
                same = x.exists() and y.exists() and smoke_run.read_bmp(x) == smoke_run.read_bmp(y)
                print(f"{'ok  ' if same else 'FAIL'}  {mode} {dump}: "
                      f"{'the same as' if same else 'differs from (or is missing in)'} the reference")
                failed |= not same
    print('PASS' if not failed else 'FAIL')
    return failed


if __name__ == '__main__':
    raise SystemExit(main())
