#!/usr/bin/env python3
"""The bench layouts change no decision of the game (docs/specs/2026-12-13-bench-15-spec.md).

Usage: python3 tests/smoke/bench_trace_run.py <cm0102_recomp> <game folder> <out folder> [--layout engine,screen,selection]
       [--days n]

Plays the same new game twice with the same-save steps of smoke_run.py (two runs each, normal and again): once with
every bench layout off and once with the layouts of --layout on (RECOMP_TEST_BENCH_LAYOUT). Fixtures use default rules. The
runtime writes every call of the game's random function 0x90cfc0 (caller, n, result) to a trace
(RECOMP_RANDOM_TRACE), with native code off in both. Compression keeps the trace files small. The check passes when both games save and the
traces are the same call for call. The saves
themselves are not compared: an expanded layout leaves other bytes in freed memory, and the original saves some
bytes that it never sets, so a few parts differ in those bytes only.
"""
import gzip
import os
from pathlib import Path
import shutil
import subprocess
import sys


def play(program, game, out, layout, days):
    out.mkdir(parents=True, exist_ok=True)
    for old in out.glob('trace.*'):
        old.unlink()
    # Both games run recompiled (RECOMP_NATIVE=off): native code calls the random function natively, outside the
    # traced wrap, and a game with the engine layout runs the engine recompiled (native_hold_bench), so with native
    # code on the two traces would hold different calls of the same game.
    env = dict(os.environ, RECOMP_RANDOM_TRACE=str(out / 'trace'), RECOMP_NATIVE='off')
    env.pop('RECOMP_TEST_BENCH_LAYOUT', None)
    if layout:
        env['RECOMP_TEST_BENCH_LAYOUT'] = layout
    here = Path(__file__).resolve().parent
    result = subprocess.run([sys.executable, str(here / 'smoke_run.py'), str(program), str(game), '--same-save',
                             '--days', str(days), '--runs', 'normal,again'],
                            env=env, capture_output=True, text=True, errors='replace')
    (out / 'smoke.log').write_text(result.stdout + result.stderr)
    traces = sorted(out.glob('trace.*'))
    if result.returncode or len(traces) != 2:
        print(f'FAIL: {layout or "no layout"}: the runs did not save (see {out / "smoke.log"})')
        return None
    compressed = []
    for trace in traces:
        packed = trace.with_name(trace.name + '.gz')
        with trace.open('rb') as src, gzip.open(packed, 'wb', compresslevel=1) as dst:
            shutil.copyfileobj(src, dst)
        trace.unlink()
        compressed.append(packed)
    return compressed[0]


def first_difference(a, b):
    with gzip.open(a, 'rb') as x, gzip.open(b, 'rb') as y:
        for n, (p, q) in enumerate(zip(x, y), 1):
            if p != q:
                return n, p.decode().strip(), q.decode().strip()
        rest_a, rest_b = x.readline(), y.readline()
        if rest_a or rest_b:
            return 'end', rest_a.decode().strip(), rest_b.decode().strip()
    return None


def main():
    args = sys.argv[1:]
    layout, days = 'engine', 2
    if '--layout' in args:
        layout = args.pop(args.index('--layout') + 1); args.remove('--layout')
    if '--days' in args:
        days = int(args.pop(args.index('--days') + 1)); args.remove('--days')
    program, game, out = (Path(p).resolve() for p in args[:3])
    off = play(program, game, out / 'off', '', days)
    on = play(program, game, out / 'on', layout, days)
    if not off or not on:
        return 1
    diff = first_difference(off, on)
    if diff:
        print(f'FAIL: the random calls differ with layout {layout} at line {diff[0]}: off "{diff[1]}", on "{diff[2]}"')
        return 1
    with gzip.open(off, 'rb') as trace:
        calls = sum(1 for _ in trace)
    print(f'ok: layout {layout} makes the same {calls} random calls in {days} game days')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
