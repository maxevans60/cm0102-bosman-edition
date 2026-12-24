#!/usr/bin/env python3
"""The named records of the schema file read the values that the game shows (Bosman Editor full spec, slice G1).

Usage:
    python3 tests/schema/named_check.py <Data folder of 3.9.68> [<schema.json>]

Reads the 3.9.68 database through the last named record of each record (named_records, tools/schema/make_schema.c)
and compares values with what the game's screens show for them in a game from start.sav (Arsenal, 14.7.01).
docs/research/2026-12-15-named-bytes.md lists the screens. A wrong offset or type of a named field fails here.
Exit code 0 when all agree, 1 when one differs, 77 (skip) when the folder has no 3.9.68 data.
"""
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))
FMT = {"s8": "b", "u8": "B", "s16": "h", "u16": "H", "s32": "i", "u32": "I", "f64": "d", "link": "i"}


def reader(schema, data):
    def layout(base):
        names = schema.get("named_records", {}).get(base)
        return schema["records"][names[-1] if names else base]

    def read(fname, base, start=0, count=None):
        rec = layout(base)
        b = open(os.path.join(data, fname), "rb").read()
        end = len(b) if count is None else start + count * rec["size"]
        rows = []
        for i in range(start, end - rec["size"] + 1, rec["size"]):
            row = {}
            for f in rec["fields"]:
                at = i + f["offset"]
                if f["type"] == "text":
                    row[f["name"]] = b[at:at + f["size"]].split(b"\0")[0].decode("cp1252")
                elif f["type"] == "date":
                    row[f["name"]] = struct.unpack_from("<hH", b, at)
                else:
                    v = struct.unpack_from("<%d%s" % (f["count"], FMT[f["type"]]), b, at)
                    row[f["name"]] = v[0] if f["count"] == 1 else list(v)
            rows.append(row)
        return rows
    return read


def main(argv):
    if len(argv) < 2 or not os.path.exists(os.path.join(argv[1], "staff_history.dat")):
        print("skip: no 3.9.68 Data folder")
        return 77
    schema = json.load(open(argv[2] if len(argv) > 2 else os.path.join(REPO, "packaging", "schema.json")))
    read = reader(schema, argv[1])
    if os.path.getsize(os.path.join(argv[1], "staff_history.dat")) != 6559382:
        print("skip: the Data folder is not the 3.9.68 data")
        return 77
    problems = []

    def want(what, got, expected):
        if got != expected:
            problems.append(f"{what}: {got!r}, the screen shows {expected!r}")

    first = {r["id"]: r["name"] for r in read("first_names.dat", "name")}
    second = {r["id"]: r["name"] for r in read("second_names.dat", "name")}
    clubs = {r["id"]: r["name"] for r in read("club.dat", "club")}
    comps = {r["id"]: r["name"] for r in read("club_comp.dat", "club_comp")}
    awards = {r["id"]: r["name"] for r in read("staff_comp.dat", "staff_comp")}
    staff = {r["id"]: (first.get(r["first_name"]), second.get(r["second_name"]))
             for r in read("staff.dat", "staff_file")}

    # Player > History: Henry 2000/01 Arsenal 35 17; Upson 2000/01 Crystal Palace Loan 7 0, Nottm Forest Loan 1 0
    careers = {}
    for r in read("staff_history.dat", "staff_history"):
        careers[(staff.get(r["staff"]), r["year"], clubs.get(r["club"]))] = (r["on_loan"] != 0, r["apps"], r["goals"])
    want("Henry 2000 Arsenal", careers.get((("Thierry", "Henry"), 2000, "Arsenal")), (False, 35, 17))
    want("Henry 1998 Juventus", careers.get((("Thierry", "Henry"), 1998, "Juventus")), (False, 10, 3))
    want("Upson 2000 Crystal Palace", careers.get((("Matthew", "Upson"), 2000, "Crystal Palace")), (True, 7, 0))
    want("Upson 2000 Nottingham Forest", careers.get((("Matthew", "Upson"), 2000, "Nottingham Forest")), (True, 1, 0))
    want("Upson 2000 Arsenal", careers.get((("Matthew", "Upson"), 2000, "Arsenal")), (False, 2, 0))

    # Premier Division History: 2002 Arsenal, Liverpool; 2001 Man Utd, Arsenal
    history = {(comps.get(r["comp"]), r["year"]): [clubs.get(c) for c in r["clubs"][:2]]
               for r in read("club_comp_history.dat", "comp_history")}
    want("Premier 2002", history.get(("English Premier Division", 2002)), ["Arsenal", "Liverpool"])
    want("Premier 2001", history.get(("English Premier Division", 2001)), ["Manchester United", "Arsenal"])

    # Arsenal > Finances & Info: Highbury, 38420 all seater with under-soil heating
    highbury = [r for r in read("stadium.dat", "stadium") if r["name"] == "Highbury"][0]
    want("Highbury", (highbury["capacity"], highbury["seating_capacity"] == highbury["capacity"],
                      highbury["under_soil_heating"] != 0, highbury["retractable_roof"] != 0), (38420, True, True, False))

    # Premier Division > Referee Stats: Harshness Strict from 13, Fair from 6
    harsh = {}
    for r in read("officials.dat", "official"):
        d = r["discipline"]
        harsh[(first.get(r["first_name"]), second.get(r["second_name"]))] = \
            "Harsh" if d >= 19 else "Strict" if d >= 13 else "Fair" if d >= 6 else "Lenient"
    for name, shown in ((("David", "Elleray"), "Strict"), (("Paul", "Durkin"), "Strict"),
                        (("Roger", "Furnandiz"), "Strict"), (("Paul", "Alcock"), "Fair"), (("Alan", "Wiley"), "Fair"),
                        (("Dermot", "Gallagher"), "Fair")):
        want(" ".join(name), harsh.get(name), shown)

    # UEFA Coefficients 2001/2: Coef. is the sum of the first five seasons
    nations = {r["name"]: r for r in read("nation.dat", "nation")}
    for name, shown in (("Spain", "59.60"), ("Italy", "55.93"), ("Germany", "46.40"), ("France", "42.73"),
                        ("Portugal", "24.55"), ("Norway", "22.10"), ("Switzerland", "21.00")):
        want(name + " coefficient", "%.2f" % sum(nations[name]["uefa_coefficients"][:5]), shown)

    # Arsenal squad: non-EU names are violet (0x53d740 tests eu_membership 2 on either nation)
    eu = {r["id"]: r["eu_membership"] for r in nations.values()}
    for r in read("staff.dat", "staff_file"):
        name = staff[r["id"]]
        if clubs.get(r["club"]) != "Arsenal" or name[1] not in ("Luzhny", "Touré", "Henry", "Vieira", "Upson"):
            continue
        violet = 2 not in (eu.get(r["nation"]), eu.get(r["nation2"]))
        want(" ".join(x or "" for x in name) + " violet", violet, name[1] in ("Luzhny", "Touré"))

    # No screen shows staff_comp_history; the real votes of the 1956 European Footballer of the Year
    for r in read("staff_comp_history.dat", "staff_comp_history"):
        if r["year"] == 1956 and awards.get(r["award"]) == "European Footballer of the Year":
            want("1956 award", [(second.get(r[p + "_second_name"]), r[p + "_points"])
                                for p in ("winner", "runner_up", "third")],
                 [("Matthews", 47), (None, 44), ("Kopa", 33)])

    # club_names_1 (slice GE3, docs/research/2026-12-23-club-finances.md). Arsenal > Finances & Info: Status
    # Professional. The rest are the 3.9.68 values that the research's new game carries over: the starting balance
    # from cash, the attendances in the save's club.dat, Man Utd the one PLC of the Premier Division clubs below.
    club = {r["name"]: r for r in read("club.dat", "club")}
    arsenal, united = club["Arsenal"], club["Manchester United"]
    want("Arsenal status", {1: "Professional", 2: "Semi-Professional", 3: "Amateur"}.get(arsenal["professional_status"]),
         "Professional")
    want("Arsenal money and crowds", [arsenal[k] for k in ("cash", "average_attendance", "minimum_attendance",
                                                           "maximum_attendance", "plc")],
         [15000000, 48050, 22000, 70000, 0])
    want("Man Utd PLC and crowd", (united["plc"] != 0, united["average_attendance"]), (True, 67674))
    want("owns_stadium in the data", sorted({r["owns_stadium"] for r in club.values()}), [0])
    want("training facilities", sorted({r["training_facilities"] for r in club.values()}) == list(range(21)), True)
    # Non-player rows (slice GE1, docs/research/2026-12-23-non-player-attributes.md). The plain values reach the save
    # of a new game as they are: in start.sav Arsène Wenger's profile shows Level of Discipline 10 and Working With
    # Youngsters 20, and his row holds Preferred Formation 3 (4-4-2 on the profile, 0x87b90d). The relative values
    # are database ratings. Every field of three rows is checked, so a field at a wrong offset fails. The non-player
    # table is table id 9 of index.dat, format 2, inside staff.dat.
    idx = open(os.path.join(argv[1], "index.dat"), "rb").read()
    entries = [(idx[8 + 67 * k:8 + 67 * k + 51].split(b"\0")[0].decode(),)
               + struct.unpack_from("<iiii", idx, 8 + 67 * k + 51) for k in range(22)]
    tid9 = [e for e in entries if e[1] == 9][0]
    want("non-player table", (tid9[0], tid9[4]), ("staff.dat", 2))
    non_players = {r["id"]: r for r in read(tid9[0], "non_player", tid9[3], tid9[2])}
    rows = {r["id"]: r for r in read("staff.dat", "staff_file") if r["id"] in (92308, 40472, 877)}
    names = ("attacking", "business", "coaching_outfield", "coaching_goalkeepers", "coaching_style", "directness",
             "discipline", "unknown_15", "interference", "judging_ability", "judging_potential", "man_management",
             "marking", "motivating", "offside", "patience", "physiotherapy", "pressing", "resources",
             "tactical_knowledge", "working_with_youngsters", "preferred_formation")
    # No two fields hold the same value in all three rows, so a swap of two fields fails.
    for sid, who, values in ((92308, ("Ars\u00e8ne", "Wenger"), (17, 0, 16, 9, 10, 8, 10, 17, 0, 15, 17, 20, 4, 18, 15,
                                                                0, 1, 17, 0, 20, 20, 3)),
                             (40472, ("Alex", "Ferguson"), (20, 1, 17, 5, 17, 5, 19, 12, 1, 18, 20, 20, 6, 20, 4, 1, 1,
                                                            16, 1, 14, 20, 3)),
                             (877, ("Mark", "Williams"), (4, 5, 15, 19, 12, 13, 10, 9, 8, 10, 9, 11, 12, 16, 11, 13, 18,
                                                         8, 10, 11, 17, 3))):
        want(f"staff {sid}", staff.get(sid), who)
        np = non_players[rows[sid]["non_player"]]
        want(who[1] + " non-player", tuple(np.get(k) for k in names), values)

    for p in problems:
        print(f"FAIL  {p}")
    if problems:
        return 1
    print("PASS  the named records read what the game's screens show")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
