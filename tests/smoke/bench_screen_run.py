#!/usr/bin/env python3
"""Load an isolated save and test tactics construction or selected-player storage.
Usage: python3 tests/smoke/bench_screen_run.py PROGRAM GAME SAVE OUTPUT [classic|widescreen] [screen|selection]
This is a constructor/layout check, not a rendering or full-match check.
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
    mode = sys.argv[5] if len(sys.argv) > 5 else 'classic'
    kind = sys.argv[6] if len(sys.argv) > 6 else 'screen'
    switches = {'screen': 'RECOMP_BENCH_SCREEN_TEST', 'selection': 'RECOMP_BENCH_SELECTION_TEST'}
    if kind not in switches:
        raise SystemExit('choose screen or selection')
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='cm0102-bench-screen-') as work:
        user = Path(work) / 'user'
        user.mkdir()
        shutil.copyfile(save, user / 'start.sav')
        fixtures.write_settings(str(user), mode, [('online_play', 'off')])
        steps = smoke_run.scaled_steps(mode, str(output), fixtures.LOAD_STEPS + ['400000 quit'])
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RECOMP_NO_BOX='1',
                   RECOMP_USER_DIR=str(user),
                   RECOMP_SCRIPT='; '.join(steps), RECOMP_FIXED_CLOCK='1')
        for key in switches.values():
            env.pop(key, None)
        env[switches[kind]] = '1'
        try:
            result = subprocess.run([str(program), '--game', str(game)], env=env,
                                    capture_output=True, text=True, errors='replace', timeout=180)
        except subprocess.TimeoutExpired as error:
            # Preserve diagnostics when an original assertion opens a modal box.
            def decoded(value):
                return value.decode(errors='replace') if isinstance(value, bytes) else value or ''
            (output / 'stderr.txt').write_text(decoded(error.stderr))
            (output / 'stdout.txt').write_text(decoded(error.stdout))
            print(f'FAIL: {kind} probe timed out; see {output / "stderr.txt"}')
            return 1
        (output / 'stderr.txt').write_text(result.stderr)
        (output / 'stdout.txt').write_text(result.stdout)
    if result.returncode or f'bench {kind}: PASS' not in result.stderr:
        print(result.stderr[-6000:])
        return 1
    print(f'ok: {mode}, {kind} probe in both layouts')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
