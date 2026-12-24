#!/usr/bin/env python3
"""Proof runs of the club finance research (Bosman Editor slice GE3, docs/research/2026-12-23-club-finances.md).

Usage:
    python3 tools/research/ge3_finance_proof.py save <cm0102_recomp> <game folder> <save> --keep <folder>
        [--days 40] [--only base,blocks,...] [--jobs 2]
    python3 tools/research/ge3_finance_proof.py database <cm0102_recomp> <game folder> --keep <folder> [--jobs 2]

save: each case writes an edited copy of <save> (finance.dat or club.dat), loads it on holiday and plays --days game
days at RECOMP_TURBO=6 with seed 1 (tests/seasons/soak_run.py load_leg), then compares the end save with the end save
of the case base (the same save, not edited). The case base2 plays the base again: the result must repeat, or no
compare means anything. A case passes when its result is the expected one:
    same   every part of the end save but finance.dat is the same bytes as base's, and finance.dat differs only in
           the fields the case edited, or in last month's copy of an edited this month field (the month end copies
           this month to last month, 0x59cc02, and a season end this season to last season, 0x59cef7); the value feeds no decision. base2 and rewrite allow no difference
    differ some part other than finance.dat differs (the value feeds a decision)
The cases and what they edit, for every club row:
    rewrite      nothing: finance.dat written again with the same bytes (the edit itself changes nothing)
    blocks       every field of the four money blocks (last and this month, last and this season) but
                 this_season_players_bought and this_season_players_sold
    last_month, this_month, last_season, this_season: the same, one block at a time
    unknown_1c   777 (the transfer budget reads it, 0x598b7c)
    bought       this_season_players_bought 50,000,000 (Finance::get_transfer_budget 0x598800 takes off the
                 season's spending above 8,000,000)
    attendance   average, minimum and maximum attendance (club +0x73, +0x77, +0x7b) times 2
    crisis       crisis_state 1
    pressure     finance_pressure 60 (above 50 a club cuts its facilities, 0x59f16c)
    wage_bill    weekly_wage_bill times 2
    wage_bill_50 weekly_wage_bill times 50
    floor        max_wage_floor 0
    tickets      season_tickets_sold 0, season_ticket_ratio 0.5
    plc          the PLC byte (club +0x82) 1 for every club
    owns         owns_stadium (club +0x6d) 0 for every club
database: a new game of England from a copy of the 3.9.68 data (soak_run.py new_game_leg, start 2001, save after 1
game day), once from the copy as it is (base) and once with these club.dat edits (edit), then a table of the
finance and club values of the edited clubs in both saves (Finance::init_for_club 0x5961d0, Setup create_game
0x828110).
Each game waits for /Users/max/Projects/cm0102/check-slot.sh rules: the caller runs the script through it. The keep
folder holds one folder per case (user folder deleted after the compare, save kept), and result.txt.
"""
import concurrent.futures
import os
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tools", "save"))
sys.path.insert(0, os.path.join(REPO, "tests", "seasons"))
sys.path.insert(0, os.path.join(REPO, "tests", "smoke"))
sys.path.insert(0, os.path.join(REPO, "tests", "fixtures"))
import savfile  # noqa: E402

CLUB = 0x245
FIN = 0x167
BLOCKS = (0x20, 0x70, 0xC0, 0x110)
BLOCK_FIELDS = [(0x00, "<q"), (0x08, "<q")] + [(o, "<i") for o in range(0x10, 0x50, 4)]
SEASON_SPEND = (0x110, 0x118)   # this_season_players_bought, this_season_players_sold


def fin_rows(data):
    return [bytearray(data[i:i + FIN]) for i in range(0, len(data), FIN)]


def club_rows(data):
    return [bytearray(data[i:i + CLUB]) for i in range(0, len(data), CLUB)]


def scale(rec, off, fmt, k):
    struct.pack_into(fmt, rec, off, int(struct.unpack_from(fmt, rec, off)[0] * k))


def finance_field_names(starts):
    """The schema names of the finance fields that start at the given offsets."""
    import json
    schema = json.load(open(os.path.join(REPO, "packaging", "schema.json")))
    return {f["name"] for f in schema["records"]["finance"]["fields"] if f["offset"] in starts}


def block_starts(starts):
    return {b + o for b in starts for o, _ in BLOCK_FIELDS if b + o not in SEASON_SPEND}


# The finance fields a "same" case may change: the fields it edits (and last month's copy of this month).
ALLOWED = {
    "blocks": block_starts(BLOCKS),
    "last_month": block_starts((0x20,)),
    "this_month": block_starts((0x70, 0x20)),
    "last_season": block_starts((0xC0,)),
    "this_season": block_starts((0x110, 0xC0)),   # a nation's season end copies it to last season (0x59cef7)
}


def edit_finance(sav, fn):
    rows = fin_rows(sav.read_member("finance.dat"))
    for r in rows:
        fn(r)
    sav.write_member("finance.dat", b"".join(rows))


def edit_clubs(sav, fn):
    for part in ("club.dat", "nat_club.dat"):
        rows = club_rows(sav.read_member(part))
        for r in rows:
            fn(r)
        sav.write_member(part, b"".join(rows))


def blocks(r):
    for b in BLOCKS:
        for o, fmt in BLOCK_FIELDS:
            if b + o not in SEASON_SPEND:
                struct.pack_into(fmt, r, b + o, 123456)


def attendance(r):
    for o in (0x73, 0x77, 0x7B):
        scale(r, o, "<i", 2)


def tickets(r):
    struct.pack_into("<i", r, 0x18, 0)
    struct.pack_into("<f", r, 0x160, 0.5)


def one_block(start):
    def fn(r):
        for o, fmt in BLOCK_FIELDS:
            if start + o not in SEASON_SPEND:
                struct.pack_into(fmt, r, start + o, 123456)
    return fn


CASES = {
    "base": ("same", None),
    "base2": ("same", None),
    "rewrite": ("same", lambda s: edit_finance(s, lambda r: None)),
    "blocks": ("same", lambda s: edit_finance(s, blocks)),
    "last_month": ("same", lambda s: edit_finance(s, one_block(0x20))),
    "this_month": ("same", lambda s: edit_finance(s, one_block(0x70))),
    "last_season": ("same", lambda s: edit_finance(s, one_block(0xC0))),
    "this_season": ("same", lambda s: edit_finance(s, one_block(0x110))),
    "unknown_1c": ("differ", lambda s: edit_finance(s, lambda r: struct.pack_into("<I", r, 0x1C, 777))),
    "bought": ("differ", lambda s: edit_finance(s, lambda r: struct.pack_into("<q", r, 0x110, 50000000))),
    "attendance": ("differ", lambda s: edit_clubs(s, attendance)),
    "crisis": ("differ", lambda s: edit_finance(s, lambda r: struct.pack_into("<B", r, 0x165, 1))),
    "pressure": ("differ", lambda s: edit_finance(s, lambda r: struct.pack_into("<b", r, 0x166, 60))),
    "wage_bill": ("differ", lambda s: edit_finance(s, lambda r: scale(r, 0x0C, "<i", 2))),
    "wage_bill_50": ("differ", lambda s: edit_finance(s, lambda r: scale(r, 0x0C, "<i", 50))),
    "floor": ("differ", lambda s: edit_finance(s, lambda r: struct.pack_into("<i", r, 0x14, 0))),
    "tickets": ("differ", lambda s: edit_finance(s, tickets)),
    "plc": ("differ", lambda s: edit_clubs(s, lambda r: struct.pack_into("<B", r, 0x82, 1))),
    "owns": ("differ", lambda s: edit_clubs(s, lambda r: struct.pack_into("<B", r, 0x6D, 0))),
}


def opts(program, game, keep, **kw):
    o = {"program": os.path.abspath(program), "game": os.path.abspath(game), "keep": keep, "start": 2001,
         "last": 2040, "seed": 1, "nations": ["England"], "database": None, "rules": "on", "days": 40,
         "timeout": 5400, "extra": [], "checkpoints": 0}
    o.update(kw)
    return o


def run_case(o, name, src, days):
    import soak_run
    work = os.path.join(o["keep"], name)
    if os.path.isdir(work):
        shutil.rmtree(work)
    os.makedirs(work)
    save = os.path.join(work, "start.sav")
    sav = savfile.Sav(src)
    if CASES[name][1]:
        CASES[name][1](sav)
        sav.save(save)
    else:
        shutil.copyfile(src, save)
    if os.path.exists(src + ".shapes"):
        shutil.copyfile(src + ".shapes", save + ".shapes")
    code, secs, box = soak_run.load_leg(o, work, save, days)
    end = os.path.join(work, "user", "samesave.sav")
    out = os.path.join(work, "end.sav")
    if os.path.exists(end):
        shutil.move(end, out)
    shutil.rmtree(os.path.join(work, "user"), ignore_errors=True)
    os.remove(save)
    return name, code, secs, box, out if os.path.exists(out) else None


def parts(path):
    """The stored bytes of each part (a merged part's files by their own bytes), and the save."""
    s = savfile.Sav(path)
    return {m.name: (m.data if m.merged_in else m.raw) for m in s.members}, s


def finance_fields_changed(a, b):
    """The finance offsets (field starts) whose bytes differ in any row."""
    import json
    schema = json.load(open(os.path.join(REPO, "packaging", "schema.json")))
    fields = schema["records"]["finance"]["fields"]
    out = set()
    for i in range(0, min(len(a), len(b)), FIN):
        ra, rb = a[i:i + FIN], b[i:i + FIN]
        if ra != rb:
            for f in fields:
                if ra[f["offset"]:f["offset"] + f["size"]] != rb[f["offset"]:f["offset"] + f["size"]]:
                    out.add(f["name"])
    return out


def compare(base, other):
    (pa, sa), (pb, sb) = parts(base), parts(other)
    diff = sorted(n for n in set(pa) | set(pb) if pa.get(n) != pb.get(n) and not n.lower().endswith(".parts"))
    fin = finance_fields_changed(sa.read_member("finance.dat"), sb.read_member("finance.dat")) \
        if "finance.dat" in diff else set()
    return diff, fin


def save_mode(argv):
    program, game, src = argv[0], argv[1], os.path.abspath(argv[2])
    keep = os.path.abspath(argv[argv.index("--keep") + 1])
    days = int(argv[argv.index("--days") + 1]) if "--days" in argv else 40
    jobs = int(argv[argv.index("--jobs") + 1]) if "--jobs" in argv else 2
    names = argv[argv.index("--only") + 1].split(",") if "--only" in argv else list(CASES)
    if "base" not in names:
        names.insert(0, "base")
    import soak_run
    soak_run.LEG_ENV["RECOMP_TURBO"] = "6"
    os.makedirs(keep, exist_ok=True)
    o = opts(program, game, keep)
    results = {}
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for r in ex.map(lambda n: run_case(o, n, src, days), names):
            results[r[0]] = r
            print(f"{r[0]}: code {r[1]}, {r[2]:.0f} s, box {r[3]}", flush=True)
    lines, ok = [], True
    base = results["base"][4]
    for n in names:
        name, code, secs, box, end = results[n]
        if n == "base":
            lines.append(f"base: code {code}, {secs:.0f} s")
            ok &= end is not None
            continue
        if not end or not base:
            lines.append(f"{n}: FAIL no end save (code {code}, box {box})")
            ok = False
            continue
        diff, fin = compare(base, end)
        other = [d for d in diff if d != "finance.dat"]
        got = "same" if not other else "differ"
        want = CASES[n][0]
        extra = sorted(fin - finance_field_names(ALLOWED.get(n, set())))
        good = got == want and not (want == "same" and extra)
        lines.append(f"{n}: {'pass' if good else 'FAIL'} want {want}, got {got}; parts that differ: "
                     f"{', '.join(diff) or 'none'}; finance fields that differ: {', '.join(sorted(fin)) or 'none'}"
                     + (f"; not edited: {', '.join(extra)}" if want == "same" and extra else ""))
        ok &= good
    text = "\n".join(lines)
    print(text)
    with open(os.path.join(keep, "result.txt"), "w") as f:
        f.write(text + "\n")
    return 0 if ok else 1


# database mode: (club name, field offset, struct format, new value)
DB_EDITS = [
    ("Arsenal", 0x65, "<i", 3000000),            # cash below 1.5 x reputation^2: the balance is cash +- cash/10
    ("Yeovil Town", 0x65, "<i", 5000000),        # the same at a small club (1.5 x 2000^2 = 6,000,000)
    ("Leeds United", 0x65, "<i", 900000000),     # cash above 1.5 x reputation^2: the reputation table decides
    ("Arsenal", 0x73, "<i", 0),                  # attendance 0: create_game sets it from the reputation
    ("Arsenal", 0x77, "<i", 0),
    ("Arsenal", 0x7B, "<i", 0),
    ("Yeovil Town", 0x73, "<i", 9999),           # kept
    ("Arsenal", 0x82, "<B", 255),                # PLC: max_wage_floor at the new game
    ("Chelsea", 0x6D, "<B", 1),                  # owns_stadium in the data: create_game sets it again
    ("Brighton and Hove Albion", 0x6D, "<B", 1),
]
DB_SHOW = ["Arsenal", "Yeovil Town", "Leeds United", "Chelsea", "Brighton and Hove Albion"]


def club_index(data):
    out = {}
    for row, r in enumerate(club_rows(data)):
        out.setdefault(r[4:0x37].split(b"\0")[0].decode("latin-1"), row)
    return out


def database_mode(argv):
    import custom_database_run as cdr
    import soak_run
    program, game = argv[0], argv[1]
    keep = os.path.abspath(argv[argv.index("--keep") + 1])
    jobs = int(argv[argv.index("--jobs") + 1]) if "--jobs" in argv else 2
    os.makedirs(keep, exist_ok=True)
    dbs = {}
    for name in ("base", "edit"):
        folder = os.path.join(keep, "db-" + name, "ge3-" + name)
        shutil.rmtree(os.path.dirname(folder), ignore_errors=True)
        cdr.copy_data(os.path.join(os.path.abspath(game), "Data"), folder)
        if name == "edit":
            path = os.path.join(folder, "club.dat")
            data = bytearray(open(path, "rb").read())
            idx = club_index(data)
            for club, off, fmt, v in DB_EDITS:
                struct.pack_into(fmt, data, idx[club] * CLUB + off, v)
            open(path, "wb").write(data)
        dbs[name] = folder

    def one(name):
        work = os.path.join(keep, name)
        shutil.rmtree(work, ignore_errors=True)
        os.makedirs(work)
        o = opts(program, game, keep, database=dbs[name])
        code, secs, box = soak_run.new_game_leg(o, work, 1)
        end = os.path.join(work, "user", "samesave.sav")
        out = os.path.join(work, "end.sav")
        if os.path.exists(end):
            shutil.move(end, out)
        shutil.rmtree(os.path.join(work, "user"), ignore_errors=True)
        return name, code, secs, box, out if os.path.exists(out) else None

    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        res = {r[0]: r for r in ex.map(one, ("base", "edit"))}
    lines = []
    for name in ("base", "edit"):
        n, code, secs, box, end = res[name]
        lines.append(f"{name}: code {code}, {secs:.0f} s, box {box}")
    if not all(res[n][4] for n in res):
        print("\n".join(lines))
        return 1
    data = {}
    for name in ("base", "edit"):
        s = savfile.Sav(res[name][4])
        clubs = s.read_member("club.dat")
        fin = s.read_member("finance.dat")
        idx = club_index(clubs)
        for club in DB_SHOW:
            r = club_rows(clubs)[idx[club]]
            cid = struct.unpack_from("<i", r, 0)[0]
            f = fin[cid * FIN:(cid + 1) * FIN]
            data[(name, club)] = {
                "reputation": struct.unpack_from("<h", r, 0x80)[0], "status": r[0x64],
                "cash": struct.unpack_from("<i", r, 0x65)[0], "owns_stadium": r[0x6D],
                "average": struct.unpack_from("<i", r, 0x73)[0], "minimum": struct.unpack_from("<i", r, 0x77)[0],
                "maximum": struct.unpack_from("<i", r, 0x7B)[0], "plc": r[0x82],
                "balance": struct.unpack_from("<q", f, 0)[0], "max_wage_floor": struct.unpack_from("<i", f, 0x14)[0],
                "finance_pressure": struct.unpack_from("<b", f, 0x166)[0]}
        data[(name, "parts")] = {m.name: s.read_member(m.name) for m in s.real_members()}
    keys = list(data[("base", DB_SHOW[0])])
    lines.append("club | " + " | ".join(keys))
    for club in DB_SHOW:
        for name in ("base", "edit"):
            lines.append(f"{club} ({name}) | " + " | ".join(str(data[(name, club)][k]) for k in keys))
    pa, pb = data[("base", "parts")], data[("edit", "parts")]
    lines.append("parts that differ: " + ", ".join(sorted(n for n in set(pa) | set(pb) if pa.get(n) != pb.get(n))))
    text = "\n".join(lines)
    print(text)
    with open(os.path.join(keep, "result.txt"), "w") as f:
        f.write(text + "\n")
    for name in ("base", "edit"):
        shutil.rmtree(os.path.join(keep, "db-" + name), ignore_errors=True)
    return 0


def main(argv):
    if len(argv) < 2 or argv[1] not in ("save", "database") or "--keep" not in argv:
        print(__doc__)
        return 2
    return save_mode(argv[2:]) if argv[1] == "save" else database_mode(argv[2:])


if __name__ == "__main__":
    sys.exit(main(sys.argv))
