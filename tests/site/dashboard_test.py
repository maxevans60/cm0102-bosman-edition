"""Site fault page (tools/site/make_dashboard.py, tools/site/sweep_summary.py) without a game.

1. A fixture register gives the expected status.json, and no private column of the register reaches the JSON or
   the page: run folders, paths, addresses, box texts, causes, fixes, tests and checks.
2. A public_summary with a path or an address, or a row with no public_summary, stops the script.
3. sweep_summary.py counts the events of a made-up fan-out keep folder per leg, and a second call adds nothing.
4. The committed site/status.json and site/status.html match the committed register and site/sweeps.json.
"""
import json
import os
import pathlib
import subprocess
import sys
import tempfile

REPO = pathlib.Path(__file__).resolve().parents[2]
MAKE = REPO / "tools" / "site" / "make_dashboard.py"
SWEEP = REPO / "tools" / "site" / "sweep_summary.py"
HEAD = ["id", "found", "version", "how_found", "box_text", "box_address", "cause", "fix", "guard_test",
        "daily_check", "status", "fixed_in", "issues", "public_summary", "kind"]
SECRET = ["/Users/someone/run-logs/night-run9", "Cup.cpp 1187", "0x4cbd20", "club +0xd7 holds staff 1222",
          "Commit 74041d50", "tests/seasons/x_run.py", "squad_twice", "lead-notes"]
ROWS = [
    ["F001", "2026-10-02", "0.6.0 gate", "test game, /Users/someone/run-logs/night-run9", "Cup.cpp 1187",
     "0x4cbd20 MATCH_MAN::pick_team", "club +0xd7 holds staff 1222", "Commit 74041d50", "tests/seasons/x_run.py",
     "squad_twice", "fixed", "0.7.0", "#41", "A cup match showed an error box.", "game"],
    ["F002", "", "0.7.2", "lead-notes item", "", "", "not recorded", "not recorded", "", "", "fixed (claude/fix-x)",
     "", "", "A table showed the wrong points.", "game"],
    ["F003", "2026-12-01", "0.8.0 (night-all)", "", "stall: league", "", "", "", "", "", "open", "", "#7 #3",
     "The league stopped in May.", "game"],
    ["F010", "2026-11-05", "0.7.0", "", "", "", "", "", "", "", "turbo only", "", "",
     "A box came only in a fast test run.", "game"],
    ["F011", "2026-11-06", "0.7.x", "", "", "", "", "", "", "", "fixed", "0.6.1", "",
     "Dates in the calendar were one day out.", "game"],
    ["F012", "2026-11-07", "0.8.0", "", "none (check only: stage_index: current stage 7 of 6 stages)",
     "checks_core.c check_comps, stage_index (bound +0x2c)", "", "", "", "", "fixed", "0.8.1", "",
     "The test check reported a stage error, but the game was right.", "test tool"],
]
SWEEPS = {"sweeps": [
    {"date": "2026-12-04", "kind": "full", "first": 2001, "last": 2001, "passed": 1, "failed": 0, "boxes": 0,
     "checks": 0, "years": [{"start": 2001, "season": "2001/02", "result": "pass", "boxes": 0, "checks": 0}]},
    {"date": "2026-12-05", "kind": "turbo", "first": 2001, "last": 2002, "passed": 1, "failed": 1, "boxes": 2,
     "checks": 0, "note": "/Users/someone/run-logs/x",
     "years": [{"start": 2001, "season": "2001/02", "result": "pass", "boxes": 0, "checks": 0},
               {"start": 2002, "season": "2002/03", "result": "fail", "boxes": 2, "checks": 0, "log": "/Users/x"}]},
    {"date": "2026-12-03", "kind": "turbo", "first": 2001, "last": 2001, "passed": 1, "failed": 0, "boxes": 0,
     "checks": 0, "years": []},
]}
EXPECTED = {
    "updated": "2026-12-05",
    "totals": {"found": 5, "fixed": 3, "open": 1, "turbo_only": 1, "test_tool": 1},
    "fixed_per_release": [{"release": "0.6.1", "fixed": 1}, {"release": "0.7.0", "fixed": 1},
                          {"release": "not recorded", "fixed": 1}],
    "faults": [
        {"id": "F001", "found": "2026-10-02", "version": "0.6.0", "summary": "A cup match showed an error box.",
         "status": "fixed", "fixed_in": "0.7.0", "issues": [41], "kind": "game"},
        {"id": "F002", "found": "", "version": "0.7.2", "summary": "A table showed the wrong points.",
         "status": "fixed", "fixed_in": "", "issues": [], "kind": "game"},
        {"id": "F003", "found": "2026-12-01", "version": "0.8.0", "summary": "The league stopped in May.",
         "status": "open", "fixed_in": "", "issues": [3, 7], "kind": "game"},
        {"id": "F010", "found": "2026-11-05", "version": "0.7.0", "summary": "A box came only in a fast test run.",
         "status": "turbo only", "fixed_in": "", "issues": [], "kind": "game"},
        {"id": "F011", "found": "2026-11-06", "version": "0.7.x", "summary": "Dates in the calendar were one day out.",
         "status": "fixed", "fixed_in": "0.6.1", "issues": [], "kind": "game"},
        {"id": "F012", "found": "2026-11-07", "version": "0.8.0",
         "summary": "The test check reported a stage error, but the game was right.", "status": "fixed",
         "fixed_in": "0.8.1", "issues": [], "kind": "test tool"},
    ],
    "sweeps": [
        {"date": "2026-12-04", "kind": "full", "first": 2001, "last": 2001, "passed": 1, "failed": 0, "boxes": 0,
         "checks": 0, "known_check_faults": 0,
         "years": [{"start": 2001, "season": "2001/02", "result": "pass", "boxes": 0, "checks": 0,
                    "known_check_faults": 0}]},
        {"date": "2026-12-05", "kind": "turbo", "first": 2001, "last": 2002, "passed": 1, "failed": 1, "boxes": 2,
         "checks": 0, "known_check_faults": 0,
         "years": [{"start": 2001, "season": "2001/02", "result": "pass", "boxes": 0, "checks": 0,
                    "known_check_faults": 0},
                   {"start": 2002, "season": "2002/03", "result": "fail", "boxes": 2, "checks": 0,
                    "known_check_faults": 0}]},
    ],
}
FAILS = []


def check(ok, what):
    if not ok:
        FAILS.append(what)


def write_register(path, rows):
    with open(path, "w", encoding="utf-8") as f:
        f.write("\t".join(HEAD) + "\n")
        for r in rows:
            f.write("\t".join(r) + "\n")


def make(tmp, reg, sweeps):
    out_json, out_html = os.path.join(tmp, "status.json"), os.path.join(tmp, "status.html")
    r = subprocess.run([sys.executable, "-I", str(MAKE), "--faults", reg, "--sweeps", sweeps, "--json", out_json,
                        "--html", out_html], capture_output=True, text=True)
    return r, out_json, out_html


def test_fixture(tmp):
    reg, sw = os.path.join(tmp, "faults.tsv"), os.path.join(tmp, "sweeps.json")
    write_register(reg, ROWS)
    with open(sw, "w") as f:
        json.dump(SWEEPS, f)
    r, out_json, out_html = make(tmp, reg, sw)
    check(r.returncode == 0, f"fixture run failed: {r.stderr}")
    if r.returncode:
        return
    data = json.load(open(out_json, encoding="utf-8"))
    check(data == EXPECTED, f"status.json differs:\n{json.dumps(data, indent=1)}")
    for f in data.get("faults", []):
        check(set(f) == {"id", "found", "version", "summary", "status", "fixed_in", "issues", "kind"},
              f"{f.get('id')}: keys {sorted(f)}")
    page = open(out_html, encoding="utf-8").read()
    text = open(out_json, encoding="utf-8").read()
    for s in SECRET + ["/Users/x", "claude/fix-x", "night-all"]:
        check(s not in text, f"status.json holds {s!r}")
        check(s not in page, f"status.html holds {s!r}")
    for s in ["A cup match showed an error box.", 'href="https://github.com/maxevans60/cm0102-bosman-edition/issues/41"',
              "The league stopped in May.", "Turbo sweep", "Full-detail sweep", "5 December 2026",
              "Faults in the <em>test tools</em>", "The test check reported a stage error"]:
        check(s in page, f"status.html lacks {s!r}")


def test_refusals(tmp):
    for bad, kind, why in ((r"See /Users/max/run-logs/a.", "game", "path"), ("Box at 0x4cbd20.", "game", "address"),
                           ("", "game", "empty"), ("A box.", "", "no kind"), ("A box.", "tool", "a wrong kind")):
        rows = [ROWS[0][:13] + [bad, kind]]
        reg = os.path.join(tmp, "bad.tsv")
        write_register(reg, rows)
        r, _, _ = make(tmp, reg, os.path.join(tmp, "none.json"))
        check(r.returncode == 1, f"a row with {why} did not stop the script")


def test_sweep_summary(tmp):
    keep = os.path.join(tmp, "fan")
    for y in (2001, 2002, 2003):
        os.makedirs(os.path.join(keep, f"leg{y}"))
    with open(os.path.join(keep, "fanout.tsv"), "w") as f:
        f.write("leg\tseason\tresult\tseconds\tstart_s\tend_s\tbox\tsave_md5\tmatches_next_checkpoint\n")
        f.write("2001\t2001/02\tok\t10\t0\t10\t\tx\tno\n")
        f.write("2002\t2002/03\tok\t10\t0\t10\t\tx\tno\n")
        f.write("2003\t2003/04\tbox\t10\t0\t10\tCup.cpp 1187\tx\tno\n")
    with open(os.path.join(keep, "leg2002", "stderr.txt"), "w") as f:
        f.write("recomp: check failed: squad_twice: day 13 of 2003: club 9 slot 2 and 5\n")
    with open(os.path.join(keep, "leg2001", "stderr.txt"), "w") as f:
        f.write("recomp: check failed: stage_index: day 133 of 2002: Eerste Divisie record 23: current stage 7 of 6 stages\n")
    reg = os.path.join(tmp, "faults.tsv")
    write_register(reg, ROWS)
    with open(os.path.join(keep, "run-info.json"), "w") as f:
        json.dump({"env": {"RECOMP_CHECKS": "1", "RECOMP_TURBO": "6"}}, f)
    out = os.path.join(tmp, "sweeps-out.json")
    for _ in range(2):
        r = subprocess.run([sys.executable, "-I", str(SWEEP), keep, "--out", out, "--date", "2026-12-06", "--faults", reg],
                           capture_output=True, text=True)
        check(r.returncode == 0, f"sweep_summary failed: {r.stderr}")
    got = json.load(open(out))["sweeps"]
    want = [{"date": "2026-12-06", "kind": "turbo", "first": 2001, "last": 2003, "passed": 1, "failed": 2,
             "boxes": 1, "checks": 1, "known_check_faults": 1,
             "years": [{"start": 2001, "season": "2001/02", "result": "pass", "boxes": 0, "checks": 0,
                        "known_check_faults": 1},
                       {"start": 2002, "season": "2002/03", "result": "fail", "boxes": 0, "checks": 1,
                        "known_check_faults": 0},
                       {"start": 2003, "season": "2003/04", "result": "fail", "boxes": 1, "checks": 0,
                        "known_check_faults": 0}]}]
    check(got == want, f"sweeps.json differs:\n{json.dumps(got, indent=1)}")
    check(tmp not in open(out).read(), "sweeps.json holds a path")
    # a sweep split over two keep folders: the newer fanout.tsv gives leg 2003, which passes there
    keep2 = os.path.join(tmp, "fan2")
    os.makedirs(os.path.join(keep2, "leg2003"))
    with open(os.path.join(keep2, "fanout.tsv"), "w") as f:
        f.write("leg\tseason\tresult\tseconds\tstart_s\tend_s\tbox\tsave_md5\tmatches_next_checkpoint\n")
        f.write("2003\t2003/04\tok\t10\t0\t10\t\tx\tno\n")
    old = os.path.getmtime(os.path.join(keep, "fanout.tsv"))
    os.utime(os.path.join(keep2, "fanout.tsv"), (old + 60, old + 60))
    out2 = os.path.join(tmp, "sweeps-two.json")
    r = subprocess.run([sys.executable, "-I", str(SWEEP), keep, keep2, "--out", out2, "--faults", reg],
                       capture_output=True, text=True)
    check(r.returncode == 0, f"sweep_summary of two folders failed: {r.stderr}")
    if r.returncode == 0:
        two = json.load(open(out2))["sweeps"][0]
        got2 = ([y["result"] for y in two["years"]], two["kind"], two["boxes"])
        check(got2 == (["pass", "fail", "pass"], "turbo", 0), f"two folders: {got2}")


def test_committed(tmp):
    r, out_json, out_html = make(tmp, str(REPO / "docs" / "faults" / "faults.tsv"), str(REPO / "site" / "sweeps.json"))
    check(r.returncode == 0, f"committed register: {r.stderr}")
    if r.returncode:
        return
    for name, made in (("status.json", out_json), ("status.html", out_html)):
        committed = REPO / "site" / name
        check(committed.exists() and committed.read_text(encoding="utf-8") == open(made, encoding="utf-8").read(),
              f"site/{name} is not up to date: run python3 tools/site/make_dashboard.py")


def main():
    with tempfile.TemporaryDirectory() as tmp:
        for t in (test_fixture, test_refusals, test_sweep_summary, test_committed):
            sub = os.path.join(tmp, t.__name__)
            os.makedirs(sub)
            t(sub)
    if FAILS:
        print("FAIL:\n" + "\n".join(FAILS))
        return 1
    print("site dashboard ok")
    return 0


if __name__ == "__main__":
    sys.exit(main())
