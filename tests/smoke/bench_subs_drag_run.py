#!/usr/bin/env python3
"""More than 9 substitutions in a watched match (docs/specs/2026-12-13-bench-15-spec.md).

Usage: python3 tests/smoke/bench_subs_drag_run.py <cm0102_recomp> <game folder> <out folder> --dir <fixtures folder>

Both legs load prematch15s.sav (fixtures.py make-prematch --set bench_size=15 --set substitutes_used=15 --out
prematch15s.sav: Arsenal on the morning of Arsenal v W.B.A., 18.8.01, a fixture that names 15 and allows 15), name
15 substitutes as tests/smoke/bench_drag_run.py does and play the match at the fastest speed, Arsenal's tactics
opened 4 s after kick off. RECOMP_BENCH_ROWS_LOG prints the rows of the watched match's live record at each fill (the
record with the most lines) and the readers after the match.
- drag (no switch): the first visit drags bench rows 26, 25, .. 17 (substitutes 15 to 6) onto rows 2..11. The tactics
  screen queues at most 9 a visit (the drag test 0x89cdf5..0x89ce09 also needs fewer than 9 queued, bench_engine.py), so
  the 10th drag does nothing. Ok, then each substitution box (0x591b70) Yes. The second visit drags row 17 onto row
  11 again: now allowed, the fixture allows 15. Passes when Arsenal's side (side 0) has 9 who came on and no more
  until the second visit, then 10, one of them in an extension row, and the match reaches full time.
- fog (RECOMP_TEST_SUBS_FORCE=5): no drag. fog_of_war_reveal_match_players 0x5afe00 shows a human manager the players
  of the other side: pass 0 takes the away club (fixture +0x20) with the rows of side 0, pass 1 the home club
  (+0x1c) with side 1, only for a club a human runs and who is not on holiday (0x600a50 with ignore_holiday 0,
  0x5afe2b). So the runs on holiday never reach it; here W.B.A. (side 1) bring on more than 9 and the reader must
  take a player of theirs from an extension row.
Both: exit code 0, no message box. Dumps and stderr stay in <out folder>/<leg>, with a .png of each dump.
Widescreen only, as bench_drag_run.py and the match check of smoke_run.py: the match plays in real time, so in
classic the clicks come at other minutes and it is another match. In a classic run of 2026-11-28 the drags acted as
here (9 in the first visit, the 10th in the second, row 20), but an injury of Arsenal's at 46 opened Arsenal Tactics
(paused) and the steps cannot answer a screen that only some matches show.
"""
import collections
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
import bench_drag_run as drag  # noqa: E402
import fixtures  # noqa: E402
import smoke_run  # noqa: E402

SAVE = "prematch15s.sav"
# prematch15s.sav is saved on 16.8.01 on return from holiday: about 70 news items, then on 18.8.01 the squad numbers
# screen (Noble has no number) and the box of the players away on international duty, whose Ok is where the Proceed
# to the match? No of bench_drag_run.TO_MATCH_DAY is.
MATCH_DAY = ["wait continue 3000", "300 press space"] * 90 + [
    "wait screen:0x475520",
    "1500 click 592 154",                   # Auto
    "3000 click 705 573",                   # Submit
    "5000 click 705 573",                   # Submit new squad number changes? Yes
] + drag.TO_MATCH_DAY[-3:]
FIRST = [(26 - i, 2 + i) for i in range(10)]   # (bench row, row of the player who goes off): 26->2 .. 17->11
SECOND = [(17, 11)]
SIDE = re.compile(r"recomp: bench rows: record ([0-9a-f]{8}) fixture word [0-9a-f]{4} side (\d): (\d+) came on, "
                  r"rows([ \d]*)")
FOG = re.compile(r"recomp: bench rows: fog of war row (\d+) staff (-?\d+): came on (\d+)")


def drags(pairs, tag):
    """Drags in one visit of the tactics screen (times from its wait), then Ok."""
    steps, t = [], 1500
    for k, (src, dst) in enumerate(pairs):
        y0, y1 = drag.ROW_26(src), drag.ROW_26(dst)
        steps += [f"{t} down 123 {y0}", f"{t + 300} move 123 {(y0 + y1) // 2}", f"{t + 600} move 123 {y1 + 5}",
                  f"{t + 900} move 123 {y1}", f"{t + 1200} up 123 {y1}", f"{t + 2200} dump {{d}}/{tag}-{k + 1:02d}.bmp"]
        t += 3000
    return steps + [f"{t} dump {{d}}/{tag}-queued.bmp", f"{t + 500} click 705 573"]


def confirm(tag, most):
    """Each substitution box Yes (soft waits: the ones that do not come time out)."""
    out = []
    for k in range(most):
        out += ["wait screen:0x591b70 4000", f"500 dump {{d}}/{tag}-confirm-{k + 1:02d}.bmp", "1000 click 705 573"]
    return out


END = ["wait label:Re-start 600000", "1000 click 45 120",              # half time
       "wait label:Continue 600000",                                   # full time
       "1000 dump {d}/5-fulltime.bmp",
       "1500 click 359 97", "3000 dump {d}/6-stats.bmp",                # Match Stats
       "4000 click 45 120", "6000 quit"]
SECOND_VISIT = "second tactics visit"


def steps(leg):
    to_match = [t.replace("4000 click 45 210", "4000 click 45 165") for t in drag.TO_MATCH]
    to_match[to_match.index(smoke_run.SPEED_CLICKS["very-fast"])] = smoke_run.SPEED_CLICKS["fastest"]
    start = smoke_run.without_intro_click(smoke_run.load_steps(fixtures)) + MATCH_DAY + drag.NAME_15 + to_match
    if leg == "fog":
        return start + ["1500 click 705 573", "wait label:Resume 4000", "1000 click 45 120"] + END
    return (start + drags(FIRST, "a") + confirm("a", 10) + [
        "wait label:Resume 4000", "1000 dump {d}/a-resume.bmp", "1500 click 45 120",       # Resume
        "3000 click 45 165",                                              # Arsenal Tactics again
        "wait screen:0x899ea0", "1500 dump {d}/b-tactics.bmp"]
        + drags(SECOND, "b") + confirm("b", 2) + ["wait label:Resume 4000", "1500 click 45 120"] + END)


def play(program, game, folder, run, script, seed="1", switches=None, timeout=1200, settings=None, save=SAVE):
    """Plays SAVE (from folder) in widescreen with the steps script, in the folder run (user, home, shots), with the
    log switches and the test switches {name: value}; each dump also as a .png (sips). Shared with
    tests/smoke/bench_events_run.py. Returns (exit code or "timeout", stderr, shots folder)."""
    shutil.rmtree(run, ignore_errors=True)
    user, home, shots = (os.path.join(run, d) for d in ("user", "home", "shots"))
    for d in (user, home, shots):
        os.makedirs(d)
    shutil.copyfile(os.path.join(folder, save), os.path.join(user, save))
    fixtures.write_settings(user, "widescreen", settings or [("bench_size", "9")])
    env = dict(os.environ, HOME=home, SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", RECOMP_NO_BOX="1",
               RECOMP_SCREEN_LOG="1", RECOMP_USER_DIR=user, RECOMP_FIXED_CLOCK="1", RECOMP_SCRIPT_SOFT_WAIT="1",
               RECOMP_BENCH_RECORD_LOG="1", RECOMP_BENCH_ROWS_LOG="1",
               RECOMP_SCRIPT="; ".join(smoke_run.scaled_steps("widescreen", shots, script)))
    for key in ("RECOMP_TEST_BENCH_LAYOUT", "RECOMP_TEST_BENCH_UI_NAMED", "RECOMP_TEST_FIXTURE_BENCH", "RECOMP_TEST_SUBS_FORCE"):
        env.pop(key, None)
    env.update(switches or {})
    log = os.path.join(run, "stderr.txt")
    with open(log, "wb") as f:
        try:
            code = subprocess.run([program, "--game", game, "-seed", str(seed)], env=env, stdout=subprocess.DEVNULL,
                                  stderr=f, timeout=timeout).returncode
        except subprocess.TimeoutExpired:
            code = "timeout"
    err = open(log, encoding="latin-1").read()
    for f in sorted(os.listdir(shots)):
        if f.endswith(".bmp") and shutil.which("sips"):
            subprocess.run(["sips", "-s", "format", "png", os.path.join(shots, f), "--out",
                            os.path.join(shots, f[:-4] + ".png")], capture_output=True)
    return code, err, shots


def play_leg(program, game, folder, out, leg):
    # fog: seed 5. Seeds 1 to 4, 6 and 7 injure a player of Arsenal's, whose tactics the game then opens (paused) and
    # the steps cannot answer (2026-12-13).
    switches = {"RECOMP_TEST_SUBS_FORCE": "5"} if leg == "fog" else {}
    return play(program, game, folder, os.path.join(out, leg), steps(leg), seed="5" if leg == "fog" else "1",
                switches=switches)


def verdict(leg, code, err):
    """(checks, summary line) of a leg."""
    lines = err.splitlines()
    reached = [ln.split("reached ")[1].split(" after")[0] for ln in lines if "script reached" in ln]
    records = collections.Counter(m.group(1) for m in map(SIDE.match, lines) if m)
    live = records.most_common(1)[0][0] if records else None
    checks = {"full time": "label:Continue" in reached, "exit 0": code == 0,
              "no message box": "message box from" not in err}
    if leg == "drag":
        # The second wait for the tactics screen is the second visit; the live record's side 0 before and after it.
        tactics = [i for i, ln in enumerate(lines) if "script reached screen:0x899ea0" in ln]
        second = tactics[1] if len(tactics) > 1 else len(lines)
        counts = [(i, int(m.group(3)), [int(r) for r in m.group(4).split()]) for i, m in
                  ((i, SIDE.match(ln)) for i, ln in enumerate(lines)) if m and m.group(1) == live and m.group(2) == "0"]
        before = max((n for i, n, _r in counts if i < second), default=0)
        after = max((n for i, n, _r in counts if i > second), default=0)
        rows = max((max(r, default=0) for i, n, r in counts if i > second), default=0)
        checks.update({"9 in the first visit": before == 9, "10 after the second": after == 10,
                       "an extension row": rows >= 20})
        return checks, f"Arsenal came on: {before} before the second visit, {after} after, highest row {rows}"
    away = [(int(m.group(3)), [int(r) for r in m.group(4).split()]) for m in map(SIDE.match, lines)
            if m and m.group(1) == live and m.group(2) == "1"]
    most = max((n for n, _r in away), default=0)
    fog = FOG.findall(err)
    checks.update({"W.B.A. over 9": most > 9, "fog of war reader": bool(fog)})
    return checks, f"W.B.A. came on: {most}; fog of war lines {fog or 'none'}"


def main(argv):
    if len(argv) < 4 or "--dir" not in argv:
        print(__doc__)
        return 2
    program, game, out = (os.path.abspath(a) for a in argv[1:4])
    folder = argv[argv.index("--dir") + 1]
    if not os.path.exists(os.path.join(folder, SAVE)):
        print(f"FAIL: no saved test game {os.path.join(folder, SAVE)} (see the docstring)")
        return 1
    os.makedirs(out, exist_ok=True)
    failed = 0
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        legs = ("drag", "fog")
        for leg, (code, err, shots) in zip(legs, pool.map(lambda n: play_leg(program, game, folder, out, n), legs)):
            checks, summary = verdict(leg, code, err)
            bad = [k for k, ok in checks.items() if not ok]
            failed += bool(bad)
            print(f"{'ok  ' if not bad else 'FAIL'} {leg}: {summary}; failed {bad or 'nothing'}; dumps in {shots}")
    print("PASS" if not failed else "FAIL")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
