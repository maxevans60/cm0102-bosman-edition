#!/usr/bin/env python3
"""right_click_menu (issue 263): a right-click on a name opens the profile with its Action menu open.

Usage:
    python3 tests/smoke/right_click_run.py <cm0102_recomp> <game folder> --keep <folder>

Each run loads start.sav of the test fixtures (Arsenal, 14.7.01), opens the squad screen and right-clicks the name of
Luzhny (the third row). The runs and what must hold:
    on   the log has "right click on a name" and then "right click: the Action menu": the runtime clicked the Action
         button only once the profile of that player (slot 0 of the screen node, the staff record of the link) was
         the screen, with a button that opens a popup at that place (keys.c keys_action_button). The screen is the
         profile (build 0x870700).
    off  neither line, and the squad screen stays. The original does nothing on a right-click on a name: no widget of
         the squad screen has flag 0x100, the only widgets that react to the right button (0x560490, 0x561210), and
         no screen sets the right-click value of the Display (+0x12f503, only the constructor 0x55ef50 writes it).
No run may show a message box (RECOMP_SCREEN_LOG=1) and each ends with code 0.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
FIXTURES = os.path.join(HERE, "..", "fixtures", "fixtures.py")

STEPS = [
    "2500 click 45 165",                    # the manager's menu
    "4000 click 150 156",                   # Arsenal Squad
    "wait screen:0x454900",
    "3500 rclick 220 280",                  # Luzhny, O
    "3600 rup 220 280",
    "6500 dump {d}/after.bmp",
    "9000 quit",
]


def play(program, game, keep, name):
    out = os.path.join(keep, name)
    os.makedirs(out, exist_ok=True)
    steps = os.path.join(out, "steps.txt")
    with open(steps, "w") as f:
        f.write("\n".join(STEPS) + "\n")
    env = dict(os.environ, RECOMP_SCREEN_LOG="1")
    r = subprocess.run([sys.executable, FIXTURES, "play", program, game, "start.sav", steps, out,
                        "--set", f"right_click_menu={name}"], env=env, capture_output=True, text=True)
    err = os.path.join(out, "stderr.txt")
    return r.returncode, open(err, errors="replace").read() if os.path.exists(err) else ""


def last_screen(log):
    screen = None
    for line in log.splitlines():
        if line.startswith("recomp: state at") and "screen 0x" in line:
            screen = line.split("screen ")[1].split(",")[0]
    return screen


def main(argv):
    if len(argv) < 3 or "--keep" not in argv:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    keep = os.path.abspath(argv[argv.index("--keep") + 1])
    fails = []
    for name in ("on", "off"):
        code, log = play(program, game, keep, name)
        if code != 0:
            fails.append(f"{name}: the run ended with code {code}")
        if "recomp: message box from" in log:
            fails.append(f"{name}: a message box")
        name_line = "recomp: right click on a name" in log
        menu_line = "recomp: right click: the Action menu" in log
        screen = last_screen(log)
        print(f"{name}: name line {int(name_line)}, Action menu line {int(menu_line)}, last screen {screen}")
        if name == "on" and not (name_line and menu_line and screen == "0x870700"):
            fails.append("on: the right-click did not open the profile with its Action menu")
        if name == "off" and (name_line or menu_line or screen != "0x454900"):
            fails.append("off: the right-click did something")
    for text in fails:
        print("FAIL: " + text)
    print("PASS" if not fails else f"{len(fails)} failures")
    return 0 if not fails else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
