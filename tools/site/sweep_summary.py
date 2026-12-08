#!/usr/bin/env python3
"""Sweep summary for the site's fault page: adds one sweep to site/sweeps.json.

Usage:
    python3 tools/site/sweep_summary.py <fan-out keep folder>... [--out site/sweeps.json] [--date YYYY-MM-DD]
        [--kind turbo|full] [--keep 30] [--faults docs/faults/faults.tsv]

The keep folder is the --keep folder of tests/seasons/fanout_run.py. It holds fanout.tsv (one row a leg: leg,
season, result, ..., box) and one folder a leg (leg<year>) with its logs. The script reads:

    fanout.tsv      the start year, season and result of each leg
    the leg logs    the events of tests/seasons/box_report.py (box, fatal, net, check and FAILED lines), counted per leg
    run-info.json   the switches of the run: RECOMP_TURBO set and not 0 makes the sweep a turbo sweep

Several keep folders make one sweep (a sweep split over several runs): when two hold a leg, the folder with the
newer fanout.tsv gives that leg. A leg passes when its result is ok and its logs hold no box, fatal, net or FAILED line
and no failed check, except a failed check that matches a register row of kind "test tool" (a fault of the check,
for example the stage_index reports of F124): those count apart as known_check_faults. --kind overrides the kind.
--date is the date of the sweep (default: the date of the newest fanout.tsv). The entry holds no path, address
or log text: only the date, the kind, the start years and per year the season, pass or fail and the counts. sweeps.json keeps the newest --keep
entries; an entry with the same date, kind and years replaces the old one, so a second call adds nothing.

The night run script calls it after box_report.py, for example:
    python3 tools/site/sweep_summary.py "$KEEP/fan" --out site/sweeps.json
then tools/site/make_dashboard.py writes the page. The ctest site_dashboard runs it on a made-up keep folder.
"""
import datetime
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tests", "seasons"))
import box_report  # noqa: E402

LEG = re.compile(r"(?:^|[/\\])leg(\d{4})(?:[/\\]|$)")


def arg(argv, name, default=None):
    return argv[argv.index(name) + 1] if name in argv and argv.index(name) + 1 < len(argv) else default


def read_legs(folder):
    """The rows of fanout.tsv as dicts, in leg order."""
    path = os.path.join(folder, "fanout.tsv")
    with open(path, encoding="utf-8") as f:
        head = f.readline().rstrip("\n").split("\t")
        rows = [dict(zip(head, line.rstrip("\n").split("\t"))) for line in f if line.strip()]
    return sorted((r for r in rows if r.get("leg", "").isdigit()), key=lambda r: int(r["leg"]))


def sweep_kind(folder):
    """turbo when run-info.json sets RECOMP_TURBO to a value other than 0, else full."""
    try:
        with open(os.path.join(folder, "run-info.json"), encoding="utf-8") as f:
            env = json.load(f).get("env", {})
    except (OSError, ValueError):
        return "full"
    return "turbo" if str(env.get("RECOMP_TURBO", "0")).strip() not in ("", "0") else "full"


def test_tool_check(event, register):
    """True when a failed check line matches a register row of kind test tool (a fault of the check itself)."""
    if event["kind"] != "check":
        return False
    row = box_report.known_fault(event, register)
    return bool(row) and row.get("kind", "").strip() == "test tool"


def summarise(folders, date=None, kind=None, register=None):
    """One sweeps.json entry for the keep folders of one sweep. When two folders hold a leg, the folder with the
    newer fanout.tsv gives its row and its logs."""
    if isinstance(folders, str):
        folders = [folders]
    register = register or []
    folders = sorted(folders, key=lambda f: os.path.getmtime(os.path.join(f, "fanout.tsv")))
    legs = {}
    for folder in folders:
        for r in read_legs(folder):
            legs[int(r["leg"])] = (folder, r)
    boxes, checks, known = {}, {}, {}
    for folder in folders:
        events, _ = box_report.scan([folder])
        for e in events:
            m = LEG.search(os.path.relpath(e["log"], os.path.abspath(folder)))
            if not m or legs.get(int(m.group(1)), (None,))[0] != folder:
                continue
            year = int(m.group(1))
            target = known if test_tool_check(e, register) else checks if e["kind"] == "check" else boxes
            target[year] = target.get(year, 0) + 1
    years = []
    for y in sorted(legs):
        r = legs[y][1]
        b, c = boxes.get(y, 0), checks.get(y, 0)
        if r.get("box", "").strip() and not b:
            b = 1                                  # the runner saw a box that no log line names
        ok = r.get("result", "") == "ok" and b == 0 and c == 0
        years.append({"start": y, "season": r.get("season", ""), "result": "pass" if ok else "fail",
                      "boxes": b, "checks": c, "known_check_faults": known.get(y, 0)})
    if not date:
        newest = max(os.path.getmtime(os.path.join(f, "fanout.tsv")) for f in folders)
        date = datetime.date.fromtimestamp(newest).isoformat()
    kinds = {sweep_kind(f) for f in folders}
    return {"date": date, "kind": kind or ("turbo" if "turbo" in kinds else "full"),
            "first": years[0]["start"] if years else None, "last": years[-1]["start"] if years else None,
            "passed": sum(1 for y in years if y["result"] == "pass"),
            "failed": sum(1 for y in years if y["result"] == "fail"),
            "boxes": sum(y["boxes"] for y in years), "checks": sum(y["checks"] for y in years),
            "known_check_faults": sum(y["known_check_faults"] for y in years),
            "years": years}


def add(path, entry, keep=30):
    """Adds the entry to the sweeps file (replacing one of the same date, kind and years) and keeps the newest."""
    try:
        with open(path, encoding="utf-8") as f:
            sweeps = json.load(f).get("sweeps", [])
    except (OSError, ValueError):
        sweeps = []
    same = (entry["date"], entry["kind"], entry["first"], entry["last"])
    sweeps = [s for s in sweeps if (s.get("date"), s.get("kind"), s.get("first"), s.get("last")) != same]
    sweeps.append(entry)
    sweeps.sort(key=lambda s: (s.get("date", ""), s.get("kind", "")))
    sweeps = sweeps[-keep:]
    with open(path, "w", encoding="utf-8") as f:
        json.dump({"sweeps": sweeps}, f, indent=1, sort_keys=True)
        f.write("\n")
    return sweeps


def main(argv):
    folders = [a for i, a in enumerate(argv[1:], 1)
               if not a.startswith("--") and argv[i - 1] not in ("--out", "--date", "--kind", "--keep", "--faults")]
    if not folders:
        print(__doc__)
        return 2
    kind = arg(argv, "--kind")
    if kind not in (None, "turbo", "full"):
        print("--kind is turbo or full")
        return 2
    register = box_report.read_register(arg(argv, "--faults", os.path.join(REPO, "docs", "faults", "faults.tsv")))
    entry = summarise(folders, arg(argv, "--date"), kind, register)
    out = arg(argv, "--out", os.path.join(REPO, "site", "sweeps.json"))
    add(out, entry, int(arg(argv, "--keep", "30")))
    print(f"{entry['kind']} sweep {entry['date']}: {entry['passed']} passed, {entry['failed']} failed -> {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
