#!/usr/bin/env python3
"""Box report (speed track H1): collects every fault line of any set of run folders and writes one Markdown table.

Usage:
    python3 tests/seasons/box_report.py <folder or log>... --out <report.md> [--title <text>]
        [--faults <faults.tsv>] [--new-rows <draft.tsv>] [<triage.tsv>...]

A run folder is any folder of soak runs, fan-out runs or bench runs. The script walks it and reads every log file
(.txt, .log, .out or no extension) for five kinds of line, all anchored at the start of the line:

    box     "recomp: message box from 0x<address>: <title>: <text>" (waits.c, RECOMP_SCREEN_LOG), the text may run
            over several lines, "recomp: message box stack: ..." follows (soak_run.BOX)
    net     "recomp: season change net: ..." (season_playoffs.c, O288; soak_run.NET)
    fatal   a line of rt_fatal (src/recomp_rt/rt.c): "recomp: call to 0, which is not a recompiled function
            (from 0x51f968)", "recomp: unhandled exception ..." and the others in FATAL below
    check   "recomp: check failed: <name>: <detail>" (the daily checks of track H4, RECOMP_CHECKS=1)
    failed  "recomp: <module>: <file> <year>: FAILED (<why>), ..." (a draw that the game could not make, F387;
            rules_report_check.FAILED_LINE). The address column holds the module.

The events are grouped by kind, address and text. The address is the one in the line (the caller of a box or of a
call to 0), or the check name for a check. In the text of a group, numbers are replaced by # for net, check and
failed lines, so that "entry 4 waits" and "entry 9 waits" are one group. The table has one row for each group, the
largest first: count, first run (the oldest log file), season, date, stack (of the sample), the sample log and
line, and the triage mark when a triage.tsv (box_triage.py) lies in the scanned folders.

The date is the game date as day/year with the date it names. It comes from the "recomp: state at <ms> ms, date
<day>/<year>" line that follows the box (exact) or, when there is none, from the last date line before it, shown
with a ~ (the date line of the start of the leg, "recomp: game date <day>/<year> at a human turn", or a state line).
The season is the one that starts in July of that date.

The fault register docs/faults/faults.tsv (or --faults) marks each group in the column Register: the id and status of
the known fault ("F012 (fixed)") or NEW. A row matches when the event's address is in its box_address cell and its
box_text is in the event's text (an empty box_text matches by address). A failed line matches a row whose box_text
holds its text, with the years left out. --new-rows writes draft rows for the NEW
groups in the register's columns: id, cause and fix blank, how_found from the run folder.

The ctest box_report plays no game: tests/seasons/box_report_test.py runs the functions of this file.
"""
import datetime
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
import soak_run as sr  # noqa: E402

BOX = sr.BOX
NET = sr.NET
CHECK = "recomp: check failed: "
STACK = "recomp: message box stack:"
# The lines of rt_fatal (src/recomp_rt/rt.c and the runtime files): "recomp: " and one of these.
FATAL = re.compile(
    r"^recomp: (call to |jump to |instruction at |execution reached |jump table at |import \S+ has no replacement|"
    r".* method at vtable offset |divide error at |heap full|free of |unhandled exception|RtlUnwind|exception 0x|"
    r"out of host memory|runtime memory full|too many |the memory of the player search is full|"
    r"cannot reserve 4 GB|cannot open |cannot read )")
STATE = re.compile(r"^recomp: state at \d+ ms, date (-?\d+)/(\d+):")
GAME_DATE = re.compile(r"^recomp: game date (-?\d+)/(\d+) at a human turn")
HEX = re.compile(r"0x[0-9a-fA-F]+")
LOG_EXT = {".txt", ".log", ".out", ""}
SKIP_DIRS = {"user", "home", "shots", ".git", "build", "tmp"}
MAX_LOG = 1 << 30            # a log over 1 GB is not read
LOOK_AHEAD = 6               # lines after a box that may hold its state line


def date_of(day, year):
    """The calendar date of a game date as day of the year (from 0) and year, or None for a day out of range."""
    try:
        return datetime.date(year, 1, 1) + datetime.timedelta(days=day)
    except (ValueError, OverflowError):
        return None


def season_of(day, year):
    """The season that holds the date, as "2026/27": a season starts in July (day 181 of the year, from 0)."""
    first = year if day >= 181 else year - 1
    return f"{first}/{(first + 1) % 100:02d}"


def season_start(day, year):
    """The first year of the season that holds the date."""
    return year if day >= 181 else year - 1


def date_text(day, year, exact):
    d = date_of(day, year)
    shown = f"{d.day:02d}.{d.month:02d}.{d.year} (day {day}/{year})" if d else f"day {day}/{year}"
    return shown if exact else "~" + shown


def number_free(text):
    """The text of a group: numbers replaced by #, white space made one space."""
    return re.sub(r"\s+", " ", re.sub(r"\d+", "#", text)).strip()


def one_line(text):
    return re.sub(r"\s+", " ", text).strip()


def fatal_address(text):
    """The address of a fatal line: the one after from, at or called from, else the first one, else none."""
    m = re.search(r"(?:from|at|called from) (0x[0-9a-fA-F]+)", text) or HEX.search(text)
    return (m.group(1) if m.lastindex else m.group(0)) if m else "-"


def parse_log(path, run=None):
    """The events of one log file, in file order. Each is a dict: kind, addr, text, key (kind, addr, text of the
    group), stack (list of addresses), run, log, line (1-based), day, year, exact, season, season_year, mtime."""
    run = run or os.path.basename(os.path.dirname(os.path.abspath(path)))
    try:
        mtime = os.path.getmtime(path)
        with open(path, encoding="latin-1") as f:
            lines = f.read().split("\n")
    except OSError:
        return []
    events, last = [], None                      # last: (day, year) of the last date line
    i = 0
    while i < len(lines):
        line = lines[i]
        m = STATE.match(line) or GAME_DATE.match(line)
        if m:
            last = (int(m.group(1)), int(m.group(2)))
        ev = None
        if line.startswith(BOX):
            head = line[len("recomp: message box from "):]
            addr, _, text = head.partition(": ")
            j = i + 1
            while j < len(lines) and lines[j] and not lines[j].startswith("recomp: "):
                text += " " + lines[j]
                j += 1
            stack = []
            if j < len(lines) and lines[j].startswith(STACK):
                stack = HEX.findall(lines[j][len(STACK):])
                j += 1
            ev = dict(kind="box", addr=addr, text=one_line(text), stack=stack, end=j)
        elif line.startswith(NET):
            text = one_line(line[len(NET):])
            ev = dict(kind="net", addr="-", text=text, stack=[], end=i + 1)
        elif line.startswith(CHECK):
            name, _, detail = line[len(CHECK):].partition(": ")
            ev = dict(kind="check", addr=name.strip(), text=one_line(detail), stack=[], end=i + 1)
        elif sr.rrc.FAILED_LINE.match(line):
            m = sr.rrc.FAILED_LINE.match(line)
            ev = dict(kind="failed", addr=m.group(1), text=one_line(m.group(2)), stack=[], end=i + 1)
        elif FATAL.match(line):
            msg = line[len("recomp: "):]
            addr = fatal_address(msg)
            ev = dict(kind="fatal", addr=addr, text=one_line(msg.replace(addr, "@") if addr != "-" else msg),
                      stack=[], end=i + 1)
        if ev:
            when, exact = last, False
            for k in range(ev["end"], min(len(lines), ev["end"] + LOOK_AHEAD)):
                s = STATE.match(lines[k])
                if s:
                    when, exact = (int(s.group(1)), int(s.group(2))), True
                    break
            day, year = when if when else (None, None)
            if kind_numbers(ev["kind"]):
                key_text = number_free(ev["text"])
            else:
                key_text = ev["text"]
            events.append(dict(kind=ev["kind"], addr=ev["addr"], text=ev["text"], key=(ev["kind"], ev["addr"], key_text),
                               stack=ev["stack"], run=run, log=os.path.abspath(path), line=i + 1,
                               day=day, year=year, exact=exact,
                               season=season_of(day, year) if when else "?",
                               season_year=season_start(day, year) if when else None, mtime=mtime))
            i = ev["end"]
            continue
        i += 1
    return events


def kind_numbers(kind):
    """The kinds whose numbers are not part of the group (the rows, clubs and days of a net or check line)."""
    return kind in ("net", "check", "failed")


def log_files(root):
    """The log files under a folder, sorted, or the file itself."""
    if os.path.isfile(root):
        yield root
        return
    for base, dirs, files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if d not in SKIP_DIRS)
        for name in sorted(files):
            if os.path.splitext(name)[1] in LOG_EXT:
                path = os.path.join(base, name)
                try:
                    if os.path.getsize(path) <= MAX_LOG and not os.path.islink(path):
                        yield path
                except OSError:
                    pass


def scan(roots):
    """All events of the logs under roots. The run of a log is the path of its folder from the parent of the root
    that held it. Returns (events, number of logs read)."""
    events, n, seen = [], 0, set()
    for root in roots:
        root = os.path.abspath(root)
        parent = os.path.dirname(root.rstrip("/"))
        for path in log_files(root):
            real = os.path.realpath(path)
            if real in seen:
                continue
            seen.add(real)
            n += 1
            events += parse_log(path, os.path.relpath(os.path.dirname(path), parent))
    return events, n


def group(events):
    """The groups of events with one key: a list of dicts (key, count, runs, first, events), the largest first. The
    first event is the oldest by file time, then by path and line."""
    groups = {}
    for e in events:
        groups.setdefault(e["key"], []).append(e)
    rows = []
    for key, evs in groups.items():
        evs = sorted(evs, key=lambda e: (e["mtime"], e["log"], e["line"]))
        rows.append(dict(key=key, count=len(evs), runs=len({e["run"] for e in evs}), first=evs[0], events=evs))
    rows.sort(key=lambda r: (-r["count"], r["key"]))
    return rows


def read_triage(roots):
    """The triage.tsv files (box_triage.py) under roots, or named as roots: {(log path, line): (verdict, note)}."""
    marks, files_to_read = {}, []
    for root in roots:
        root = os.path.abspath(root)
        if os.path.isfile(root):
            if os.path.basename(root) == "triage.tsv":
                files_to_read.append(root)
            continue
        for base, dirs, files in os.walk(root):
            dirs[:] = [d for d in dirs if d not in SKIP_DIRS]
            if "triage.tsv" in files:
                files_to_read.append(os.path.join(base, "triage.tsv"))
    for path in files_to_read:
        with open(path, encoding="utf-8") as f:
            head = f.readline().rstrip("\n").split("\t")
            for line in f:
                r = dict(zip(head, line.rstrip("\n").split("\t")))
                if r.get("log") and r.get("line", "").isdigit():
                    marks[(r["log"], int(r["line"]))] = (r.get("verdict", ""), r.get("note", ""))
    return marks


REGISTER = os.path.join(HERE, "..", "..", "docs", "faults", "faults.tsv")
# The header of docs/faults/faults.tsv (docs/faults/README.md).
REGISTER_COLUMNS = ["id", "found", "version", "how_found", "box_text", "box_address", "cause", "fix", "guard_test",
                    "daily_check", "status", "fixed_in", "issues", "public_summary", "kind"]


def read_register(path):
    """The rows of the fault register (docs/faults/faults.tsv, track H4) as a list of dicts keyed by the header
    names. A missing file gives an empty list."""
    try:
        with open(path, encoding="utf-8") as f:
            head = f.readline().rstrip("\n").split("\t")
            return [dict(zip(head, line.rstrip("\n").split("\t"))) for line in f if line.strip()]
    except OSError:
        return []


def known_fault(event, register):
    """The register row of a known fault for an event, or None. A row matches when the event's address is in the
    row's box_address cell (hex compared in lower case) and, when the row has a box_text, the text of the
    event holds it (or the row holds the text), compared in lower case with white space made one space. A check or
    net event matches by its name or text in the box_text cell."""
    addr = event["addr"].lower()
    text = one_line(event["text"]).lower()
    for row in register:
        if event["kind"] == "failed":           # no address: the row quotes the line, of any year
            if number_free(text) in number_free(one_line(row.get("box_text", "")).lower()):
                return row
            continue
        where = row.get("box_address", "").lower()
        want = one_line(row.get("box_text", "")).lower()
        addr_ok = addr != "-" and bool(re.search(re.escape(addr) + r"(?![0-9a-f])", where))
        text_ok = bool(want) and (want in text or (len(text) > 8 and text in want) or
                                  (event["kind"] in ("check", "net") and addr != "-" and addr in want))
        if (addr_ok and (not want or text_ok)) or (not addr_ok and event["kind"] in ("net", "check") and text_ok):
            return row
    return None


def register_text(g, register):
    """"F012 (fixed)" for a known fault, "NEW" otherwise. Without a register file the column says "no register"."""
    if not register:
        return "no register"
    row = known_fault(g["first"], register)
    return f"{row.get('id') or '?'} ({row.get('status') or '?'})" if row else "NEW"


def new_rows(groups, register, today=None):
    """Draft register rows for the NEW groups: id blank, how found from the first run, cause and fix blank."""
    today = today or datetime.date.today().isoformat()
    rows = []
    for g in groups:
        if known_fault(g["first"], register):
            continue
        e = g["first"]
        rows.append({"id": "", "found": today, "version": "",
                     "how_found": f"box_report: {e['run']} ({e['log']}:{e['line']}), {g['count']} seen, {e['season']}",
                     "box_text": e["text"],
                     "box_address": e["addr"], "cause": "", "fix": "", "guard_test": "",
                     "daily_check": "", "status": "open", "fixed_in": "", "issues": "", "public_summary": "",
                     "kind": ""})
    return rows


def write_new_rows(path, rows):
    with open(path, "w", encoding="utf-8") as f:
        f.write("\t".join(REGISTER_COLUMNS) + "\n")
        for r in rows:
            f.write("\t".join(r[c].replace("\t", " ").replace("\n", " ") for c in REGISTER_COLUMNS) + "\n")


def cell(text):
    return text.replace("|", "\\|").replace("\n", " ")


def stack_text(stack, most=10):
    if not stack:
        return "-"
    return " ".join(stack[:most]) + (f" +{len(stack) - most}" if len(stack) > most else "")


def triage_text(g, marks):
    """The triage marks of the events of a group, as "real 2, turbo only 1", or "-"."""
    counts = {}
    for e in g["events"]:
        m = marks.get((e["log"], e["line"]))
        if m:
            counts[m[0]] = counts.get(m[0], 0) + 1
    return ", ".join(f"{v} {k}" for k, v in sorted(counts.items())) or "-"


def render(groups, n_logs, roots, marks=None, title="Box report", register=None):
    """The Markdown report."""
    marks = marks or {}
    total = sum(g["count"] for g in groups)
    out = [f"# {title}", "",
           f"Scanned {n_logs} log files under: " + ", ".join(f"`{r}`" for r in roots) + ".",
           f"Found {total} events in {len(groups)} groups.", ""]
    if not groups:
        out.append("No message box, season change net line, fatal line, failed check or FAILED line in these logs.")
        return "\n".join(out) + "\n"
    out += ["| Kind | Address | Text | Count | Runs | First run | Season | Date | Stack | Sample | Triage | Register |",
            "|---|---|---|---|---|---|---|---|---|---|---|---|"]
    for g in groups:
        e = g["first"]
        when = date_text(e["day"], e["year"], e["exact"]) if e["day"] is not None else "?"
        text = e["text"] if len(e["text"]) <= 140 else e["text"][:137] + "..."
        out.append("| " + " | ".join(cell(c) for c in (
            e["kind"], e["addr"], text, str(g["count"]), str(g["runs"]), e["run"], e["season"], when,
            stack_text(e["stack"]), f"{e['log']}:{e['line']}", triage_text(g, marks), register_text(g, register or []))) + " |")
    return "\n".join(out) + "\n"


def main(argv):
    out = sr.arg(argv, "--out")
    skip = {argv.index(f) + 1 for f in ("--out", "--title", "--faults", "--new-rows") if f in argv}
    roots = [a for i, a in enumerate(argv[1:], 1) if not a.startswith("--") and i not in skip]
    if not roots or not out:
        print(__doc__)
        return 2
    events, n = scan(roots)
    reg_path = os.path.abspath(sr.arg(argv, "--faults", REGISTER))
    register = read_register(reg_path)
    groups = group(events)
    text = render(groups, n, [os.path.abspath(r) for r in roots], read_triage(roots + [os.path.abspath(a) for a in argv if a.endswith("triage.tsv")]),
                  sr.arg(argv, "--title", "Box report"), register)
    if "--new-rows" in argv:
        rows = new_rows(groups, register)
        write_new_rows(os.path.abspath(sr.arg(argv, "--new-rows")), rows)
        print(f"{len(rows)} draft register rows -> {sr.arg(argv, '--new-rows')}")
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(out, "w", encoding="utf-8") as f:
        f.write(text)
    print(f"{len(events)} events in {len(group(events))} groups from {n} logs -> {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
