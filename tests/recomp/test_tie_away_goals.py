"""The original's tie result (Cup::decide_tie_winner 0x51f2f0) counts away goals of the 90 minutes only (0.8.3, F414).

Usage: python tests/recomp/test_tie_away_goals.py <cm0102.exe> [<work folder>]

The 2015 J1 championship final has "away goals, then extra time with no away goals, then penalties" (issue 188). The
tie result compares the second leg's away goals at +0x1f, the score of 90 minutes (the score after extra time is in
+0x22 and +0x23), against the first leg's away goals in +0x15 (0x51f4a0..0x51f4c2, 0x51f762). So a tie level on every
count after 90 minutes does not go to away goals when both sides score in extra time. This test builds the function
with tests/recomp/tie_driver.c, plays six made-up ties through it and checks the result. Exit code 1 on a difference.
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))

# flags l1a l1b l2b l2a x2b x2a pk_b pk_a  ->  result, +0x3d, +0x3e (see tie_driver.c)
CASES = [
    ("level after 90, both score in extra time, penalties for the side of +0x24", "3 1 1 1 1 2 2 4 3", (1, 4, 0)),
    ("the same, no penalties yet: undecided, not away goals", "3 1 1 1 1 2 2 0 0", (4, 0, 0)),
    ("the same, penalties for the other side", "3 1 1 1 1 2 2 3 4", (2, 0, 4)),
    ("one side scores in extra time: extra time decides", "3 1 1 1 1 2 1 0 0", (1, 3, 0)),
    ("level aggregate after 90 minutes, away goals decide", "3 2 1 1 0 255 255 0 0", (1, 6, 0)),
    ("level on everything, no extra time played: undecided", "3 1 1 1 1 255 255 0 0", (4, 0, 0)),
]


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    exe = os.path.abspath(argv[1])
    work = argv[2] if len(argv) > 2 else tempfile.mkdtemp(prefix="cm0102-tie-")
    out = os.path.join(work, "tie")
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "recomp", "recomp.py"), "--exe", exe, "--out", out,
                    "--functions", os.path.join(ROOT, "tools", "recomp", "functions.txt"), "--entries", "0x51f2f0",
                    "--runtime", os.path.join(ROOT, "tests", "recomp", "load_rt.c"), "--compile",
                    os.path.join(ROOT, "tests", "recomp", "tie_driver.c")], check=True, stdout=subprocess.DEVNULL)
    text = "".join(c[1] + "\n" for c in CASES)
    run = subprocess.run([os.path.join(out, "program"), exe], input=text, capture_output=True, text=True, check=True)
    lines = [l for l in run.stdout.splitlines() if l.startswith("result")]
    failed = 0
    if len(lines) != len(CASES):
        print(f"FAIL: {len(lines)} results for {len(CASES)} cases")
        return 1
    for (name, _, want), line in zip(CASES, lines):
        w = line.split()
        got = (int(w[1]), int(w[3]), int(w[5]))
        if got != want:
            failed += 1
            print(f"FAIL {name}: got {got}, want {want}")
    print("tie away goals: " + ("ok" if not failed else f"{failed} failed"))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
