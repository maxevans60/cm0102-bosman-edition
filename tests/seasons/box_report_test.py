#!/usr/bin/env python3
"""ctest of tests/seasons/box_report.py and box_triage.py without a game: the reader of the log lines, the groups,
the fault register marks, the draft rows and the triage decisions.

Usage:
    python3 -I tests/seasons/box_report_test.py
"""
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import box_report as br  # noqa: E402
import box_triage as bt  # noqa: E402

LOG_A = """recomp: game date 191/2026 at a human turn
recomp: loan keepers: something
recomp: message box from 0x556551: Error: v3.9.68 discipline..cpp 608
recomp: message box stack: 0x556551 0x8c638b 0x8e1f5c
recomp: state at 5000 ms, date 198/2026: screen 0x1, popup 0
recomp: season change net: entry 4 waits for Eng Prem, not complete on its update day 12
recomp: check failed: squad_dup: club 17 player 4401 twice
recomp: message box from 0x58e96e: Disk I/O Error: Unable to access data
Debug Info: file_llist..CPP 177
Unable to access required
recomp: message box stack: 0x58e96e 0x570815
recomp: call to 0, which is not a recompiled function (from 0x51f968)
"""
LOG_B = """recomp: game date 10/2017 at a human turn
recomp: message box from 0x556551: Error: v3.9.68 discipline..cpp 608
recomp: message box stack: 0x556551 0x1
recomp: season change net: entry 9 waits for Eng Prem, not complete on its update day 30
recomp: check failed: squad_dup: club 99 player 12 twice
"""
REGISTER = ("id\tfound\tversion\thow_found\tbox_text\tbox_address\tcause\tfix\tguard_test\tdaily_check\tstatus\n"
            "F001\t2026-12-01\t0.8.0\tsoak\tdiscipline..cpp 608\t0x556551 discipline assert\tc\tf\tt\td\tfixed\n"
            "F002\t2026-12-02\t0.8.0\tsoak\t\t0x51f968 stage call\tc\tf\tt\td\topen\n"
            "F003\t2026-12-02\t0.8.0\tsoak\tsquad_dup\t\tc\tf\tt\td\tfixed\n")


def main():
    bad = []

    def check(name, got, want):
        if got != want:
            bad.append(f"{name}: got {got!r}, want {want!r}")

    with tempfile.TemporaryDirectory() as d:
        os.makedirs(os.path.join(d, "runs", "soak", "leg01"))
        os.makedirs(os.path.join(d, "runs", "soak", "leg01", "user"))
        os.makedirs(os.path.join(d, "runs", "bench-x"))
        with open(os.path.join(d, "runs", "soak", "leg01", "stderr.txt"), "w") as f:
            f.write(LOG_A)
        with open(os.path.join(d, "runs", "soak", "leg01", "user", "stderr.txt"), "w") as f:   # skipped folder
            f.write(LOG_A)
        with open(os.path.join(d, "runs", "bench-x", "stderr.txt"), "w") as f:
            f.write(LOG_B)
        with open(os.path.join(d, "runs", "bench-x", "summary.md"), "w") as f:   # not a log
            f.write(LOG_A)
        runs = os.path.join(d, "runs")
        events, n = br.scan([runs])
        check("logs read", n, 2)
        check("events", len(events), 8)
        a = [e for e in events if e["log"].endswith("soak/leg01/stderr.txt")]
        check("kinds in order", [e["kind"] for e in a], ["box", "net", "check", "box", "fatal"])
        check("box addr", a[0]["addr"], "0x556551")
        check("box text", a[0]["text"], "Error: v3.9.68 discipline..cpp 608")
        check("box stack", a[0]["stack"], ["0x556551", "0x8c638b", "0x8e1f5c"])
        check("exact date", (a[0]["day"], a[0]["year"], a[0]["exact"]), (198, 2026, True))
        check("season", a[0]["season"], "2026/27")
        check("multiline box", a[3]["text"], "Disk I/O Error: Unable to access data Debug Info: file_llist..CPP 177 Unable to access required")
        check("date from before", (a[3]["day"], a[3]["year"], a[3]["exact"]), (198, 2026, False))
        check("fatal", (a[4]["addr"], a[4]["text"]), ("0x51f968", "call to 0, which is not a recompiled function (from @)"))
        check("check addr", (a[2]["addr"], a[2]["text"]), ("squad_dup", "club 17 player 4401 twice"))
        check("run name", a[0]["run"], "runs/soak/leg01")
        groups = br.group(events)
        by = {g["key"][0] + ":" + g["key"][1]: g for g in groups}
        check("box group count", by["box:0x556551"]["count"], 2)
        check("net grouped without numbers", by["net:-"]["count"], 2)
        check("check grouped by name", by["check:squad_dup"]["count"], 2)
        check("largest first", groups[0]["count"] >= groups[-1]["count"], True)
        check("date text", br.date_text(191, 2026, True), "11.07.2026 (day 191/2026)")
        check("season before July", br.season_of(100, 2018), "2017/18")
        # the register
        reg_path = os.path.join(d, "faults.tsv")
        with open(reg_path, "w") as f:
            f.write(REGISTER)
        reg = br.read_register(reg_path)
        check("register rows", len(reg), 3)
        check("missing register", br.read_register(os.path.join(d, "none.tsv")), [])
        marks = {k: br.register_text(g, reg) for k, g in by.items()}
        check("known fixed box", marks["box:0x556551"], "F001 (fixed)")
        check("known by address", marks["fatal:0x51f968"], "F002 (open)")
        check("known check by name", marks["check:squad_dup"], "F003 (fixed)")
        check("new box", marks["box:0x58e96e"], "NEW")
        check("new net", marks["net:-"], "NEW")
        check("no register", br.register_text(by["box:0x58e96e"], []), "no register")
        rows = br.new_rows(groups, reg, "2026-12-05")
        check("draft rows", sorted(r["box_address"] for r in rows), ["-", "0x58e96e"])
        r = [x for x in rows if x["box_address"] == "0x58e96e"][0]
        check("draft blank id, cause, fix", (r["id"], r["cause"], r["fix"], r["status"]), ("", "", "", "open"))
        check("draft how found", r["how_found"].startswith("box_report: runs/soak/leg01 ("), True)
        out = os.path.join(d, "draft.tsv")
        br.write_new_rows(out, rows)
        with open(out) as f:
            check("draft header", f.readline().rstrip("\n").split("\t"), br.REGISTER_COLUMNS)
        # the real register: its header is REGISTER_COLUMNS, and a known check line matches its row by those names
        with open(br.REGISTER, encoding="utf-8") as f:
            check("real register header", f.readline().rstrip("\n").split("\t"), br.REGISTER_COLUMNS)
        real = br.read_register(br.REGISTER)
        stage = dict(kind="check", addr="stage_index",
                     text="day 133 of 2007: Eerste Divisie record 23: current stage 7 of 6 stages")
        row = br.known_fault(stage, real) or {}
        check("real register: stage_index check", (row.get("id"), row.get("kind")), ("F124", "test tool"))
        m4 = br.known_fault(dict(kind="box", addr="0x6dd3c1", text="Error: v3.9.68 match_man..cpp 1225"), real) or {}
        check("real register: match_man box", m4.get("id"), "F001")
        text = br.render(groups, n, [runs], {}, "T", reg)
        check("report has table", ("| box | 0x556551 |" in text, "F001 (fixed)" in text, "NEW" in text), (True, True, True))
        check("empty report", "No message box" in br.render([], 0, [runs]), True)
        # the triage mark
        with open(os.path.join(runs, "triage.tsv"), "w") as f:
            f.write("log\tline\tkind\taddress\tverdict\tnote\n%s\t3\tbox\t0x556551\treal\t\n" % a[0]["log"])
        tm = br.read_triage([runs])
        check("triage read", tm.get((a[0]["log"], 3)), ("real", ""))
        check("triage text", br.triage_text(by["box:0x556551"], tm), "1 real")
        # triage decisions
        fault = a[0]
        other = dict(a[3])
        none = dict(events=[], finished=True)
        check("real", bt.decide(fault, dict(events=[dict(fault)], finished=True), none)[0], "real")
        check("turbo only", bt.decide(fault, none, dict(events=[dict(fault)], finished=True))[0], "turbo only")
        check("turbo only no control", bt.decide(fault, none)[0], "turbo only")
        check("not reproduced", bt.decide(fault, none, none)[0], "not reproduced")
        check("unfinished", bt.decide(fault, dict(events=[], finished=False), dict(events=[dict(fault)], finished=True))[0],
              "not reproduced")
        v, note = bt.decide(fault, dict(events=[other], finished=True), dict(events=[dict(fault)], finished=True))
        check("other fault is no real", (v, "another fault" in note), ("turbo only", True))
        # the replay length and the checkpoint
        check("days", bt.replay_days((191, 2026), fault), 198 - 191 + 3)
        check("days over a year", bt.replay_days((300, 2025), dict(day=10, year=2026)), 365 + 10 - 300 + 3)
        check("days unknown", (bt.replay_days(None, fault), bt.replay_days((191, 2026), dict(day=None, year=None)),
                               bt.replay_days((200, 2026), dict(day=100, year=2026))), (None, None, None))
        ck = os.path.join(d, "ck")
        os.makedirs(ck)
        open(os.path.join(ck, "cp-2018.sav"), "w").close()
        fo = os.path.join(d, "fan", "leg2018")
        os.makedirs(fo)
        check("fan-out checkpoint", bt.checkpoint_of(os.path.join(fo, "stderr.txt"), ck), os.path.join(ck, "cp-2018.sav"))
        so = os.path.join(d, "soak", "leg01")
        os.makedirs(os.path.join(d, "soak", "leg00", "user"))
        open(os.path.join(d, "soak", "leg00", "user", "samesave.sav"), "w").close()
        check("soak checkpoint", bt.checkpoint_of(os.path.join(so, "stderr.txt")),
              os.path.join(d, "soak", "leg00", "user", "samesave.sav"))
        check("explicit checkpoint", bt.checkpoint_of(os.path.join(so, "stderr.txt"), None, "/x.sav"), "/x.sav")
        check("no checkpoint", bt.checkpoint_of(os.path.join(d, "bench-x", "stderr.txt")), None)
        check("start date", bt.start_date(a[0]["log"]), (191, 2026))
    for line in bad:
        print("FAIL", line)
    print("PASS" if not bad else f"FAILED: {len(bad)}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
