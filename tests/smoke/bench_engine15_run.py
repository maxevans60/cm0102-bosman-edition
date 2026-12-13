#!/usr/bin/env python3
"""Load an isolated save and run init_match with a fixture naming 15 substitutes (src/recomp_rt/win/bench_engine15_test.c).
Usage: python3 tests/smoke/bench_engine15_run.py PROGRAM GAME SAVE OUTPUT
Runs with RECOMP_TEST_BENCH_LAYOUT=engine,selection,cap=15 and RECOMP_BENCH_ENGINE15_WORLD=1; the test runs at the first
human turn and ends the program. It does not play a match.
"""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / 'fixtures'))
import fixtures
import smoke_run


def main():
    program, game, save, output = (Path(p).resolve() for p in sys.argv[1:5])
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='cm0102-bench-engine15-') as work:
        user = Path(work) / 'user'
        user.mkdir()
        shutil.copyfile(save, user / 'start.sav')
        fixtures.write_settings(str(user), 'classic', [('online_play', 'off')])
        steps = smoke_run.scaled_steps('classic', str(output), fixtures.LOAD_STEPS + ['400000 quit'])
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RECOMP_NO_BOX='1',
                   RECOMP_USER_DIR=str(user), RECOMP_SCRIPT='; '.join(steps), RECOMP_FIXED_CLOCK='1',
                   RECOMP_TEST_BENCH_LAYOUT='engine,selection,cap=15', RECOMP_BENCH_ENGINE15_WORLD='1')
        try:
            result = subprocess.run([str(program), '--game', str(game)], env=env, capture_output=True, text=True,
                                    errors='replace', timeout=300)
        except subprocess.TimeoutExpired as error:
            text = error.stderr.decode(errors='replace') if isinstance(error.stderr, bytes) else error.stderr or ''
            (output / 'stderr.txt').write_text(text)
            print(f'FAIL: timed out; see {output / "stderr.txt"}')
            return 1
        (output / 'stderr.txt').write_text(result.stderr)
    if result.returncode or 'bench engine15: PASS' not in result.stderr or 'message box' in result.stderr:
        print(result.stderr[-6000:])
        return 1
    print('ok: init_match with a fixture naming 15, human and computer clubs')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
