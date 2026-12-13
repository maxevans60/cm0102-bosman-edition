#!/usr/bin/env python3
"""The screens that show and pick the bench (tools/recomp/bench_ui.py), drawn from a loaded save.

Usage: python3 tests/smoke/bench_ui_run.py PROGRAM GAME SAVE OUTPUT [--ref REFERENCE] [--modes classic,widescreen]
                                           [--layout engine,screen,selection,cap=15] [--named 15]

Each run loads SAVE (build/bench-15-reference/start.sav: Arsenal, 14.7.01), opens the club's squad screen
(dump 1-squad.bmp), lets the assistant pick the team (2-picked.bmp), clicks the selection box of the third
player, which puts him in the first free slot (input 0x4671f0; 2b-box.bmp), and opens the tactics screen
(3-tactics.bmp), in each mode:

- off: no RECOMP_TEST_BENCH_LAYOUT. With --ref the same steps run in the reference program (the build from before
  the bench work) and every dump must be the same, pixel for pixel: with the layouts off the screens are
  the original ones.
- on: RECOMP_TEST_BENCH_LAYOUT=<--layout> and RECOMP_TEST_BENCH_UI_NAMED=<--named> (win/bench_ui.c: the test switch
  names that many substitutes in the fixture that the squad screen and the tactics screen read). Its dumps
  are for looking at; the run checks that the program did not stop and that the tactics list had 11 + named
  rows (the switch's log line).

The dumps and a PNG copy of each go to OUTPUT/<mode>-<run>/. Exit code 0 when every check passes.
"""
import argparse
import os
from pathlib import Path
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
    "7000 click 128 279",                   # the selection box of the third player (Luzhny)
    "8500 dump {d}/2b-box.bmp",
    "9000 press Escape",
    "10000 click 169 527",                  # Tactics
    "wait screen:0x899ea0",
    "3000 dump {d}/3-tactics.bmp",
    "3500 quit",
]
DUMPS = ("1-squad.bmp", "2-picked.bmp", "2b-box.bmp", "3-tactics.bmp")


def run(program, game, save, mode, out, env_extra):
    out.mkdir(parents=True, exist_ok=True)
    for f in out.glob('*.bmp'):
        f.unlink()
    with tempfile.TemporaryDirectory(prefix='cm0102-bench-ui-') as work:
        user = Path(work) / 'user'
        user.mkdir()
        shutil.copyfile(save, user / 'start.sav')
        fixtures.write_settings(str(user), mode, [('online_play', 'off')])
        steps = smoke_run.scaled_steps(mode, str(out), fixtures.LOAD_STEPS + TOUR)
        env = {k: v for k, v in env_extra.items()}
        for key in ('RECOMP_TEST_BENCH_LAYOUT', 'RECOMP_TEST_BENCH_UI_NAMED', 'RECOMP_TEST_FIXTURE_BENCH'):
            os.environ.pop(key, None)
        try:
            r, _ = fixtures.run(str(program), str(game), mode, str(user), steps, env, 300)
        except subprocess.TimeoutExpired:
            return 1, 'timed out'
    (out / 'stderr.txt').write_text(r.stderr)
    for name in DUMPS:
        bmp = out / name
        if bmp.exists() and shutil.which('sips'):
            subprocess.run(['sips', '-s', 'format', 'png', str(bmp), '--out', str(bmp.with_suffix('.png'))],
                           capture_output=True)
    missing = [n for n in DUMPS if not (out / n).exists()]
    if r.returncode or missing:
        return 1, f'code {r.returncode}, missing {missing}; see {out / "stderr.txt"}'
    named = env_extra.get('RECOMP_TEST_BENCH_UI_NAMED')
    if named and f'bench ui: tactics rows {11 + int(named)} ' not in r.stderr:
        return 1, f'no tactics list of {11 + int(named)} rows; see {out / "stderr.txt"}'
    return 0, ''


def same_pixels(a, b):
    wa, ha, pa, ra = smoke_run.read_bmp(a)
    wb, hb, pb, rb = smoke_run.read_bmp(b)
    if (wa, ha, pa) != (wb, hb, pb):
        return False
    return ra == rb


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('program')
    ap.add_argument('game')
    ap.add_argument('save')
    ap.add_argument('output')
    ap.add_argument('--ref')
    ap.add_argument('--modes', default='classic,widescreen')
    ap.add_argument('--layout', default='engine,screen,selection,cap=15')
    ap.add_argument('--named', default='15')
    ap.add_argument('--no-on', action='store_true', help='only the runs with the layouts off')
    a = ap.parse_args()
    program, game, save, output = (Path(p).resolve() for p in (a.program, a.game, a.save, a.output))
    failed = 0
    for mode in a.modes.split(','):
        runs = [('off', program, {})]
        if a.ref:
            runs.append(('ref', Path(a.ref).resolve(), {}))
        if not a.no_on:
            runs.append(('on', program, {'RECOMP_TEST_BENCH_LAYOUT': a.layout, 'RECOMP_TEST_BENCH_UI_NAMED': a.named}))
        for name, prog, env in runs:
            code, why = run(prog, game, save, mode, output / f'{mode}-{name}', env)
            print(f"{'ok  ' if not code else 'FAIL'}  {mode} {name} {why}")
            failed |= code
        if a.ref:
            for dump in DUMPS:
                x, y = output / f'{mode}-off' / dump, output / f'{mode}-ref' / dump
                if x.exists() and y.exists() and same_pixels(x, y):
                    print(f'ok    {mode} {dump}: the same as the reference')
                else:
                    print(f'FAIL  {mode} {dump}: differs from the reference (or is missing)')
                    failed = 1
    print('PASS' if not failed else 'FAIL')
    return failed


if __name__ == '__main__':
    raise SystemExit(main())
