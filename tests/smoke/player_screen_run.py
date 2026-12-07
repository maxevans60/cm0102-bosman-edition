#!/usr/bin/env python3
"""Player screen check (0.8.4): issues 231 (show_ability), 232 (hidden_attributes = column) and 235 (the rule option
no_attribute_masking), from start.sav.

Usage:
    python3 tests/smoke/player_screen_run.py <cm0102_recomp> <game folder> [--mode classic|widescreen]
        [--shots <folder>] [--keep <folder>]

Runs in parallel, each with RECOMP_COLOUR_LOG=1 (the runtime logs each name and value label of the profile's table,
columns.c, and the ability numbers, ability.c):
    off       every option at its default
    on        show_ability = on, hidden_attributes = column (attribute_groups on, the default)
    original  attribute_groups = off, hidden_attributes = column                       (classic only)
    unmasked  every option at its default, from a copy of start.sav with the rule option no_attribute_masking on
              (the part bosman_rules.dat, rules.c), as a game started with the rule has it    (classic only)
Each run opens the profiles of Seaman (a goalkeeper) and Vieira from the Arsenal squad and dumps them. In classic it
then opens the Player & Staff Search (full_player_search = on in every run) and the profile of the second player it
lists, Ben Abbey of Woking, whom the manager does not know, and dumps it. Then it goes on holiday and saves after 2 game days.

Checks:
    - the saves of off and on are the same (in classic they may differ: 13 rows, as attribute_groups_run.py)
    - the saves of off and unmasked are the same except the part bosman_rules.dat: the rule changes no decision
    - on logs current and potential ability for each profile, off logs none
    - on shows the eleven hidden attributes of the fourth column with the heading Hidden on the outfield profile,
      original shows them with no heading, off shows none of them, and no run shows the button of the page
    - off shows "-" for values of the searched player, unmasked shows no "-" and as many values as off
    - box (classic): the clicks on the Squads tab of the options box set hidden_attributes = column and show_ability = on
The dumps go to the shots folder as <mode>-<run>-gk.png, -outfield.png and -other.png, and box.png and box-on.png.
"""
import concurrent.futures
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
FIXTURES = os.path.join(HERE, "..", "fixtures", "fixtures.py")
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools", "save"))
import smoke_run  # noqa: E402
import savfile  # noqa: E402

# Steps after the load (times count from the last wait): manager menu, Arsenal Squad, Seaman, Back, Vieira (the clicks of attribute_groups_run.py);
# in classic the Player & Staff Search and its first row; then manager menu, Go on Holiday, Yes.
STEPS = {
    "classic": ["1000 click 45 165", "2500 click 150 156", "6000 click 210 234", "9000 dump {d}/gk.bmp",
                "9500 click 358 573", "12000 click 210 369", "15000 dump {d}/outfield.bmp",
                "16000 click 45 165", "18000 click 190 302", "wait screen:0x808690", "3000 click 250 269",
                "6000 dump {d}/other.bmp",
                "7000 click 45 165", "10500 click 150 427", "13500 click 705 572"],
    "widescreen": ["1000 click 72 220", "2500 click 199 203", "6000 click 336 312", "9000 dump {d}/gk.bmp",
                   "9500 click 573 764", "12000 click 336 492", "15000 dump {d}/outfield.bmp",
                   "17000 click 72 220", "20500 click 199 474", "23500 click 1128 763"],
}
# full_player_search = on (a same-save option, smoke_run.py) in every run: the search then lists Ben Abbey of Woking,
# whom the manager does not know (player_search_run.py), in its second row.
SEARCH = [("full_player_search", "on")]
RUNS = {
    "off": SEARCH,
    "on": SEARCH + [("show_ability", "on"), ("hidden_attributes", "column")],
    "original": SEARCH + [("attribute_groups", "off"), ("hidden_attributes", "column")],
    "unmasked": SEARCH,
    "box": [],
}
MODE_RUNS = {"classic": ["off", "on", "original", "unmasked", "box"], "widescreen": ["off", "on"]}
# The run box (classic): the Bosman Edition Options box from the side bar drop-down Game Options, its Squads tab, then
# Hidden attributes: Column (row 4, the third of three choices) and Ability: On (row 7). Rows: y = 192 + 35 * row.
BOX_STEPS = ["1000 click 45 344", "2500 click 175 417", "4500 click 375 155", "6000 dump {d}/box.bmp",
             "7000 click 520 332", "8500 click 386 437", "10000 dump {d}/box-on.bmp", "11000 click 444 524",
             "13000 quit"]
OPTION_SET = re.compile(r"recomp: option (\w+) = (\w+) \(1\)")
COLUMN = ["Adaptability", "Big Matches", "Consistency", "Corners", "Dirtiness", "Injury Proneness", "Loyalty",
          "Natural Fitness", "One On Ones", "Penalties", "Versatility"]
DAYS = 2
NAME = re.compile(r'recomp: profile name "([^"]*)"')
VALUE = re.compile(r'recomp: profile value "([^"]*)" colour')
ABILITY = re.compile(r"recomp: profile ability (-?\d+) potential (-?\d+)")
RULES_PART = "bosman_rules.dat"
NO_MASKING_ID = 32            # rules_list.h


def unmasked_save(folder, work):
    """A copy of start.sav with the rule option no_attribute_masking on, in a fixtures folder of its own."""
    out = os.path.join(work, "fixtures")
    os.makedirs(out, exist_ok=True)
    sav = savfile.Sav(os.path.join(folder, "start.sav"))
    values = bytearray(128)
    values[NO_MASKING_ID] = 1
    sav.add_member(RULES_PART, struct.pack("<II", 1, 136) + bytes(values))
    sav.save(os.path.join(out, "start.sav"))
    return out


def run(program, game, mode, name, work, folder):
    out = os.path.join(work, name)
    steps = os.path.join(work, name + ".steps")
    with open(steps, "w") as f:
        f.write("\n".join(BOX_STEPS if name == "box" else STEPS[mode]) + "\n")
    sets = [a for k, v in RUNS[name] for a in ("--set", f"{k}={v}")]
    days = [] if name == "box" else ["--days", str(DAYS)]
    r = subprocess.run([sys.executable, FIXTURES, "play", program, game, "start.sav", steps, out, "--mode", mode,
                        "--dir", folder, *sets, *days], capture_output=True, text=True,
                       env=dict(os.environ, RECOMP_COLOUR_LOG="1"))
    return r, out


def log_of(folder):
    return open(os.path.join(folder, "stderr.txt"), errors="replace").read()


def names(log):
    return [" ".join(n.split()) for n in NAME.findall(log) if n.strip()]


def differing_parts(a, b):
    pa, pb = smoke_run.save_parts(a), smoke_run.save_parts(b)
    return sorted(k for k in set(pa) | set(pb) if pa.get(k, (b"",))[0] != pb.get(k, (b"",))[0])


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    mode = argv[argv.index("--mode") + 1] if "--mode" in argv else "classic"
    shots = argv[argv.index("--shots") + 1] if "--shots" in argv else None
    keep = argv[argv.index("--keep") + 1] if "--keep" in argv else None
    if mode not in STEPS:
        print(f"unknown mode {mode}: use classic or widescreen")
        return 2
    fixtures_dir = os.path.join(HERE, "..", "fixtures")
    sys.path.insert(0, fixtures_dir)
    import fixtures  # noqa: E402
    folder = fixtures.DEFAULT_DIR
    with tempfile.TemporaryDirectory(prefix="cm0102-player-screen-") as work:
        folders = {n: folder for n in MODE_RUNS[mode]}
        if "unmasked" in folders:
            folders["unmasked"] = unmasked_save(folder, work)
        with concurrent.futures.ThreadPoolExecutor(4) as pool:        # at most 4 games at once
            jobs = {n: pool.submit(run, program, game, mode, n, work, folders[n]) for n in folders}
            results = {n: j.result() for n, j in jobs.items()}
        if keep:
            for n, (_, o) in results.items():
                shutil.copytree(o, os.path.join(keep, mode, n), dirs_exist_ok=True)
        failed = 0
        for n, (r, out) in results.items():
            if r.returncode != 0:
                print(r.stdout[-1500:])
                print(f"FAIL  {n}: the run failed")
                failed += 1
        if failed:
            print("FAIL")
            return 1
        out = {n: results[n][1] for n in results}
        logs = {n: log_of(out[n]) for n in out}
        save = {n: os.path.join(out[n], "samesave.sav") for n in out if n != "box"}

        differ = differing_parts(save["off"], save["on"])
        if not differ:
            print(f"ok    off and on: the saves after {DAYS} game days are the same")
        elif mode == "classic":
            print(f"ok    off and on: the saves differ in {', '.join(differ)} (accepted in classic: 13 rows)")
        else:
            print(f"FAIL  off and on: the saves differ in {', '.join(differ)}")
            failed += 1
        if "unmasked" in out:
            differ = differing_parts(save["off"], save["unmasked"])
            if differ in ([], [RULES_PART]):
                print(f"ok    off and unmasked: the saves differ only in {RULES_PART}")
            else:
                print(f"FAIL  off and unmasked: the saves differ in {', '.join(differ)}")
                failed += 1

        ability_on, ability_off = ABILITY.findall(logs["on"]), ABILITY.findall(logs["off"])
        if ability_on and not ability_off and all(0 < int(c) <= 200 and int(c) <= int(p) <= 200 or int(p) < 0
                                                  for c, p in ability_on):
            print(f"ok    show_ability: {len(ability_on)} profiles with ability {sorted(set(ability_on))}")
        else:
            print(f"FAIL  show_ability: on logs {ability_on}, off logs {ability_off}")
            failed += 1

        for n, heading in (("on", True), ("original", False)):
            if n not in logs:
                continue
            got = names(logs[n])
            problems = [c for c in COLUMN if c not in got]
            if heading != ("Hidden" in got):
                problems.append(f"heading Hidden {'missing' if heading else 'shown'}")
            if any(x.startswith("[button]") for x in got):
                problems.append("a button of the page")
            if heading == ("Technical" not in got):
                problems.append("the groups of attribute_groups do not follow the option")
            if problems:
                print(f"FAIL  column ({n}): {problems}")
                failed += 1
            else:
                print(f"ok    column ({n}): the eleven hidden attributes, heading {'shown' if heading else 'none'}")
        if set(COLUMN) & set(names(logs["off"])):
            print(f"FAIL  off shows hidden attributes: {sorted(set(COLUMN) & set(names(logs['off'])))}")
            failed += 1

        if "unmasked" in logs:
            off_values = [v.strip() for v in VALUE.findall(logs["off"])]
            un_values = [v.strip() for v in VALUE.findall(logs["unmasked"])]
            masked_off, masked_un = off_values.count("-"), un_values.count("-")
            if masked_off and not masked_un and len(off_values) == len(un_values):
                print(f"ok    no_attribute_masking: off shows {masked_off} values as -, unmasked none "
                      f"({len(un_values)} values each)")
            else:
                print(f"FAIL  no_attribute_masking: off {masked_off} of {len(off_values)} values as -, unmasked "
                      f"{masked_un} of {len(un_values)}")
                failed += 1

        if "box" in logs:
            got = dict(OPTION_SET.findall(logs["box"]))
            if got.get("hidden_attributes") == "column" and got.get("show_ability") == "on":
                print("ok    options box: the Squads tab sets hidden_attributes = column and show_ability = on")
            else:
                print(f"FAIL  options box: the clicks set {got}")
                failed += 1

        if shots:
            os.makedirs(shots, exist_ok=True)
            for n in out:
                for pic in ("gk", "outfield", "other", "box", "box-on"):
                    p = os.path.join(out[n], pic + ".png")
                    if os.path.exists(p):
                        shutil.copyfile(p, os.path.join(shots, f"{mode}-{n}-{pic}.png"))
        print("FAIL" if failed else "PASS")
        return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
