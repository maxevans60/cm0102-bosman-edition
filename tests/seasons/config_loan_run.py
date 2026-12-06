#!/usr/bin/env python3
"""The LOAN lines of player_setup.cfg at a new game: no loan to the player's own club (fault F117) and no loan of a
staff member who is not a player (fault F118). Original-faults group squad_loans, src/recomp_rt/win/original_faults.c
(rt_config_loan_refused, the wrap of 0x7a50f0).

Usage:
    python3 tests/seasons/config_loan_run.py <cm0102_recomp> <game folder> [--years 2017,2025] [--keep <folder>]
        [--keep-faults] [--reload]

Each year is a start-only run of rules_report_check.run (tests/seasons/rules_report_check.py), as
tests/audit/state_run.py plays it: a new game with all nations and changing rules on, on the season database of that
year (run_database), the first day, then the program ends; with the daily checks on (RECOMP_CHECKS=1,
src/recomp_rt/win/checks.c). The checks of the first human turn must hold no line of loan_own_club, squad_twice or
contract_no_club (squad_no_club too), and the runtime must log at least one LOAN line it left out ("recomp: config loan:"), so the run
proves that the lines are read. 2017 holds both faults: Emmanuel Hackman's loan to Portimonense, where staff.dat puts
him, and "Marius" "" "Wolf" "" "Eintracht Frankfurt", whose first row is a coach. 2025 holds both too.

A loan to a club with no nation (September 2011 ODB, Dawid Janczyk to "Alexandria") shows only after a save is
loaded (load_database 0x528540 clears the club then); --years 2011 --reload plays it: the new game saves one day after
its first human turn (RECOMP_SAVE_AFTER_DAYS=1, as fanout_run.py --new-checkpoints), and a second run loads that save
and plays one day with the checks on.

--keep-faults runs with RECOMP_ORIGINAL_FAULTS=keep:squad_loans: it passes only when each year shows a
loan_own_club and a contract_no_club line, which proves that the test finds the faults.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
sys.path.insert(0, HERE)
import rules_report_check as rrc  # noqa: E402

FAIL = re.compile(r"recomp: check failed: (loan_own_club|squad_twice|contract_no_club|squad_no_club): (.*)")


def start_only(program, game, year, env, work):
    """The new game of year to its first human turn; returns the exit code and the log text."""
    unpack = tempfile.mkdtemp(prefix="cm0102-config-loan-db-")
    try:
        database = rrc.run_database([], year, unpack)
        code, _ = rrc.run(program, game, year, year, database, ["all"], [], work, 900,
                          options_more={"changing_rules": "on", "sound": "off"}, env_more=env, start_only=True,
                          stop_on_box=True)
    finally:
        shutil.rmtree(unpack, ignore_errors=True)
        shutil.rmtree(os.path.join(work, "user"), ignore_errors=True)
    return code, read(os.path.join(work, "stderr.txt"))


def reload(program, game, year, env, work):
    """The new game of year saved one day after its first human turn (fanout_run.py --new-checkpoints), then that
    save loaded and one day played (soak_run.load_leg); returns the exit code and the text of both logs."""
    import soak_run as sr
    ckpt, mk, load = (os.path.join(work, n) for n in ("ckpt", "mk", "load"))
    args = [sys.executable, os.path.join(HERE, "fanout_run.py"), program, game, "--checkpoints", ckpt, "--keep", mk,
            "--new-checkpoints", str(year), "--games", "1"]
    for k, v in env.items():
        args += ["--env", f"{k}={v}"]
    made = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    save = os.path.join(ckpt, f"cp-{year}.sav")
    text = read(os.path.join(mk, f"leg{year}-new", "stderr.txt"))
    if made.returncode or not os.path.exists(save):
        print(made.stdout[-1500:])
        return made.returncode or 1, text
    sr.LEG_ENV.clear()
    sr.LEG_ENV.update(env)
    o = dict(program=program, game=game, start=2001, last=2300, seed=1, nations=["all"], database=None, rules="on",
             timeout=1800, extra=[])
    code, _, _ = sr.load_leg(o, load, save, 1)
    shutil.rmtree(os.path.join(load, "user"), ignore_errors=True)
    return code, text + read(os.path.join(load, "stderr.txt"))


def read(path):
    return open(path, errors="replace").read() if os.path.exists(path) else ""


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    years = [int(y) for y in (argv[argv.index("--years") + 1] if "--years" in argv else "2017,2025").split(",")]
    keep = os.path.abspath(argv[argv.index("--keep") + 1]) if "--keep" in argv else tempfile.mkdtemp(
        prefix="cm0102-config-loan-")
    keep_faults, again = "--keep-faults" in argv, "--reload" in argv
    env = {"RECOMP_CHECKS": "1"}
    if keep_faults:
        env["RECOMP_ORIGINAL_FAULTS"] = "keep:squad_loans"
    fails = []
    for year in years:
        work = os.path.join(keep, f"y{year}")
        shutil.rmtree(work, ignore_errors=True)
        code, text = (reload if again else start_only)(program, game, year, env, work)
        if code != 0:
            fails.append(f"{year}: a run ended with code {code} ({work})")
        if "recomp: message box from" in text:
            fails.append(f"{year}: the game showed a message box ({work})")
        found = sorted(set(FAIL.findall(text)))
        names = {name for name, _ in found}
        for name, detail in found:
            print(f"{year}: {name}: {detail}")
        if keep_faults:
            wanted = ("contract_no_club",) if again else ("loan_own_club", "contract_no_club")
            for name in wanted:
                if name not in names:
                    fails.append(f"{year}: the faults are kept and no {name} line came: the test does not find F117 "
                                 f"or F118")
        else:
            fails += [f"{year}: check failed: {name}: {detail}" for name, detail in found]
            left = text.count("recomp: config loan:")
            print(f"{year}: {left} LOAN lines left out")
            if not left:
                fails.append(f"{year}: no LOAN line was left out: the run does not reach the fix")
    for f in fails:
        print("FAIL  " + f)
    print("PASS" if not fails else f"FAILED: {len(fails)}")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
