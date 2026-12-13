#!/usr/bin/env python3
"""The Tactics selection store of a loaded game with the selection layout on (bench of 15).

Usage: python3 tests/smoke/bench_selection_play_run.py PROGRAM GAME SAVE OUTPUT

Three runs (src/recomp_rt/win/bench_selection_play_test.c), each with the selection layout on (the test switch
RECOMP_TEST_BENCH_LAYOUT; a game with bench_size above 9 turns it on by itself, win/bench_game.c):
1. load SAVE (no bench part): the store is expanded with IDs 20..25 empty; MATCH_MAN's copy keeps slot 25;
   a save without extra substitutes (bench-plain.sav), a player in slot 25, a save with him (bench-extra.sav).
   Both saves keep tactics.dat in the 3.9.68 format (0x91-byte records) with the same bytes; only
   bench-extra.sav has bosman_bench.dat, and it names the player in slot 25 of his club's record.
2. load bench-extra.sav: the store gives slot 25 back from bosman_bench.dat.
3. load bench-plain.sav: IDs 20..25 are empty.
"""
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / 'fixtures'))
sys.path.insert(0, str(HERE.parent.parent / 'tools' / 'save'))
import fixtures  # noqa: E402
import smoke_run  # noqa: E402
import savfile  # noqa: E402

FORMATION = 0x18e3
RECORD = 0x91
STATS = 0x28


def run(program, game, save, out, mode, layout='selection'):
    """Loads save with the test mode; its saves bench-*.sav go to out. The stderr of the run."""
    work = Path(tempfile.mkdtemp(prefix='cm0102-bench-sel-'))
    user = work / 'user'
    user.mkdir()
    shutil.copyfile(save, user / 'start.sav')
    fixtures.write_settings(str(user), 'classic', [('online_play', 'off')])
    steps = smoke_run.scaled_steps('classic', str(out), fixtures.LOAD_STEPS + ['400000 quit'])
    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RECOMP_NO_BOX='1',
               RECOMP_USER_DIR=str(user), RECOMP_SCRIPT='; '.join(steps), RECOMP_FIXED_CLOCK='1',
               RECOMP_BENCH_SELECTION_PLAY=mode, RECOMP_BENCH_SELECTION_LOG='1')
    for key in ('RECOMP_BENCH_SCREEN_TEST', 'RECOMP_BENCH_SELECTION_TEST', 'RECOMP_TEST_BENCH_LAYOUT'):
        env.pop(key, None)
    if layout:
        env['RECOMP_TEST_BENCH_LAYOUT'] = layout
    name = mode.split(':')[0]
    try:
        r = subprocess.run([str(program), '--game', str(game)], env=env, capture_output=True, text=True,
                           errors='replace', timeout=240)
        stderr, code = r.stderr, r.returncode
    except subprocess.TimeoutExpired as e:
        stderr = e.stderr.decode(errors='replace') if isinstance(e.stderr, bytes) else e.stderr or ''
        code = 'timeout'
    (out / f'{name}.stderr.txt').write_text(stderr)
    for made in user.glob('bench-*.sav'):
        shutil.copyfile(made, out / made.name)
    shutil.rmtree(work, ignore_errors=True)
    if code != 0 or f'bench selection play: {name} PASS' not in stderr:
        print(stderr[-4000:])
        raise SystemExit(f'FAIL: the {name} run ({code}); see {out / (name + ".stderr.txt")}')
    print(f'ok: {name} run')
    return stderr


def tactics_records(sav):
    """The record count and the records of tactics.dat, after a check of its whole 3.9.68 layout."""
    data = sav.read_member('tactics.dat')
    at = 0
    for _ in range(2):
        n = struct.unpack_from('<I', data, at)[0]
        at += 4 + n * FORMATION
    count = struct.unpack_from('<I', data, at)[0]
    records = data[at + 4:at + 4 + count * RECORD]
    at += 4 + count * RECORD
    n = struct.unpack_from('<I', data, at)[0]
    at += 4 + n * STATS + 40
    if at != len(data):
        raise SystemExit(f'FAIL: tactics.dat is {len(data)} bytes, the 3.9.68 layout gives {at}')
    return count, records, data


def main():
    program, game, save, out = (Path(p).resolve() for p in sys.argv[1:5])
    out.mkdir(parents=True, exist_ok=True)
    for old in out.glob('bench-*.sav'):
        old.unlink()
    stderr = run(program, game, save, out, 'save')
    m = re.search(r'save PASS index (\d+) club (\d+) staff (\d+)', stderr)
    index, row, staff = (int(x) for x in m.groups())
    plain, extra = savfile.Sav(out / 'bench-plain.sav'), savfile.Sav(out / 'bench-extra.sav')
    names = {m.name for m in plain.real_members()}
    if 'bosman_bench.dat' in names:
        raise SystemExit('FAIL: a save without extra substitutes has the bench part')
    count, _, plain_tactics = tactics_records(plain)
    count2, records, extra_tactics = tactics_records(extra)
    if plain_tactics != extra_tactics:
        raise SystemExit('FAIL: tactics.dat changed with a player in slot 25')
    part = extra.read_member('bosman_bench.dat')
    version, length, n = struct.unpack_from('<3I', part, 0)
    if version != 1 or length != len(part) or length != 12 + 24 * n or n != count2:
        raise SystemExit(f'FAIL: bench part version {version} length {length} records {n} (tactics.dat {count2})')
    ids = struct.unpack_from(f'<{6 * n}i', part, 12)
    held = [(r, s, ids[r * 6 + s]) for r in range(n) for s in range(6) if ids[r * 6 + s] != -1]
    if held != [(index, 5, staff)]:
        raise SystemExit(f'FAIL: the bench part holds {held[:8]}, expected {[(index, 5, staff)]}')
    if staff in struct.unpack_from('<20i', records, index * RECORD + 2):
        raise SystemExit('FAIL: the player of slot 25 is in a slot of tactics.dat')
    print(f'ok: tactics.dat keeps {count} records of 0x91 bytes; bosman_bench.dat only with the player in slot 25')
    run(program, game, out / 'bench-extra.sav', out, f'load:{row}:{staff}')
    run(program, game, out / 'bench-plain.sav', out, 'old')
    print('bench selection play: PASS')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
