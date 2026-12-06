#!/usr/bin/env python3
"""A saved game that holds one player in two slots of a club squad (fault F322): the load repair clears the second
slot. Original-faults group squad_twice, src/recomp_rt/win/original_faults.c (rt_squad_twice_repair, called by the
load wrap in src/recomp_rt/win/season.c).

Usage:
    python3 tests/seasons/squad_twice_run.py <cm0102_recomp> <game folder> [--save <file.sav>] [--keep <folder>]
        [--keep-faults]

Without --save the test makes a new game of 2001 saved one day after its first human turn (fanout_run.py
--new-checkpoints, as tests/seasons/config_loan_run.py --reload). It copies the save, writes the staff id of slot 0 of
the first club squad with 11 players or more into that squad's first empty slot (club.dat +0xd7, 50 slots of staff
ids, -1 empty; tools/save/savfile.py), loads the copy and plays one day with the daily checks on (RECOMP_CHECKS=1,
src/recomp_rt/win/checks.c). The run must log the repair ("recomp: load repair: club <id> ... slot <n> cleared") for
that club and show no squad_twice line and no message box.

--keep-faults runs with RECOMP_ORIGINAL_FAULTS=keep:squad_twice: it passes only when the checks show the squad_twice
line of that club and no repair line comes, which proves that the test finds the state.
"""
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..")
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
sys.path.insert(0, os.path.join(ROOT, "tools", "save"))
sys.path.insert(0, HERE)
import savfile  # noqa: E402

CLUB_SIZE = 0x245
SQUAD = 0xD7
TWICE = re.compile(r"recomp: check failed: squad_twice: day -?\d+ of \d+: club (\d+) ")
REPAIR = re.compile(r"recomp: load repair: club (\d+) .* slot (\d+) cleared")


def read(path):
    return open(path, errors="replace").read() if os.path.exists(path) else ""


def make_save(program, game, work):
    """A new game of 2001 saved one day after its first human turn; returns the save or None."""
    ckpt, mk = os.path.join(work, "ckpt"), os.path.join(work, "mk")
    made = subprocess.run([sys.executable, os.path.join(HERE, "fanout_run.py"), program, game, "--checkpoints", ckpt,
                           "--keep", mk, "--new-checkpoints", "2001", "--games", "1"],
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    save = os.path.join(ckpt, "cp-2001.sav")
    if made.returncode or not os.path.exists(save):
        print(made.stdout[-1500:])
        return None
    return save


def double_a_player(src, dst):
    """Copies src to dst with one player in two slots of one club squad; returns (club id, staff id, slot)."""
    sav = savfile.Sav(src)
    clubs = bytearray(sav.read_member("club.dat"))
    for c in range(len(clubs) // CLUB_SIZE):
        at = c * CLUB_SIZE + SQUAD
        slots = list(struct.unpack_from("<50i", clubs, at))
        if sum(s >= 0 for s in slots) >= 11 and slots[0] >= 0 and -1 in slots:
            free = slots.index(-1)
            struct.pack_into("<i", clubs, at + 4 * free, slots[0])
            sav.write_member("club.dat", bytes(clubs))
            sav.save(dst)
            if os.path.exists(src + ".shapes"):
                shutil.copyfile(src + ".shapes", dst + ".shapes")
            return c, slots[0], free
    raise SystemExit("squad_twice_run.py: no club squad with 11 players and a free slot in " + src)


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    import soak_run as sr
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    keep = os.path.abspath(argv[argv.index("--keep") + 1]) if "--keep" in argv else tempfile.mkdtemp(
        prefix="cm0102-squad-twice-")
    keep_faults = "--keep-faults" in argv
    os.makedirs(keep, exist_ok=True)
    save = os.path.abspath(argv[argv.index("--save") + 1]) if "--save" in argv else make_save(program, game, keep)
    if not save:
        print("FAIL  no save was made")
        return 1
    twice = os.path.join(keep, "twice.sav")
    club, staff, slot = double_a_player(save, twice)
    print(f"club {club} holds staff {staff} in slot 0 and slot {slot}")
    env = {"RECOMP_CHECKS": "1"}
    if keep_faults:
        env["RECOMP_ORIGINAL_FAULTS"] = "keep:squad_twice"
    sr.LEG_ENV.clear()
    sr.LEG_ENV.update(env)
    load = os.path.join(keep, "load")
    shutil.rmtree(load, ignore_errors=True)
    o = dict(program=program, game=game, start=2001, last=2300, seed=1, nations=["all"], database=None, rules="on",
             timeout=1800, extra=[])
    code, _, _ = sr.load_leg(o, load, twice, 1)
    shutil.rmtree(os.path.join(load, "user"), ignore_errors=True)
    text = read(os.path.join(load, "stderr.txt"))
    fails = []
    if code != 0:
        fails.append(f"the run ended with code {code} ({load})")
    if "recomp: message box from" in text:
        fails.append(f"the game showed a message box ({load})")
    doubled = {int(c) for c in TWICE.findall(text)}
    repaired = {(int(c), int(s)) for c, s in REPAIR.findall(text)}
    print(f"squad_twice lines for clubs {sorted(doubled)}, repairs {sorted(repaired)}")
    if keep_faults:
        if club not in doubled:
            fails.append(f"the fault is kept and no squad_twice line came for club {club}: the test does not find F322")
        if repaired:
            fails.append("the fault is kept and the load still repaired a squad")
    else:
        if (club, slot) not in repaired:
            fails.append(f"no load repair line for club {club} slot {slot}")
        if doubled:
            fails.append(f"squad_twice after the repair: clubs {sorted(doubled)}")
    for f in fails:
        print("FAIL  " + f)
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
