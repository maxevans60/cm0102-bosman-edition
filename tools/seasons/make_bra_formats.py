#!/usr/bin/env python3
"""The table of the Brazilian state championship forms (0.7.4 slice 21c; all 24 states from 0.8.3): docs/research/bra-states to
src/recomp_rt/win/season_bra_form_table.c (the interface: season_bra_form.h).

Usage: make_bra_formats.py [--check]
--check: exit 1 when the table file is not the one that the rows give. A row that the checker refuses stops the run. A row
that the engine does not play (not_played below) is left out, so the game plays the form of 0.7.3: the script lists them.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import check_bra_states as rows  # noqa: E402

OUT = os.path.join(HERE, "..", "..", "src", "recomp_rt", "win", "season_bra_form_table.c")
PLAY_PART = True            # the rows of status part play their form (Max, 2 December); never counted as done
NOT_EXACT = os.path.join(rows.FOLDER, "not-exact-rows.txt")
PAIR = {"listed": "BRA_PAIR_LISTED", "best": "BRA_PAIR_BEST"}
HOME = {h: f"BRA_HOME_{h.upper()}" for h in rows.HOME}
LEVEL = {v: "BRA_LV_" + v.upper().replace("-", "_") for v in rows.LEVEL}


def ref(text, index):
    m = rows.REF.match(text)
    if "+" in m.group(1):
        mask_of = sum(1 << index[x] for x in m.group(1).split("+"))
        what = f"BRA_PLACE, {int(m.group(6))}" if m.group(6) else f"BRA_LAST, {int(m.group(11) or 1)}"
        return f"{{BRA_SUM, {what}, {mask_of}}}"
    stage = {"*": "BRA_ALL", "@": "BRA_FIELD"}.get(m.group(1), None) or str(index[m.group(1)])
    if m.group(2):
        what = ("BRA_WIN" if m.group(2) == "w" else "BRA_LOSE", int(m.group(3)), 0)
    elif m.group(4):
        what = ("BRA_GROUP", ord(m.group(4)) - 97, int(m.group(5)))
    elif m.group(6):
        what = ("BRA_PLACE", int(m.group(6)), 0)
    elif m.group(7):
        what = ("BRA_RANKED", int(m.group(7)), int(m.group(8)))
    elif m.group(9):
        what = ("BRA_NEXT", 0, 0)
    else:
        what = ("BRA_LAST", int(m.group(11) or 1), 0)
    return f"{{{stage}, {what[0]}, {what[1]}, {what[2]}}}"


def mask(text, index):
    if text.endswith("^"):
        return f"BRA_RANK_PLACE | {1 << index[text[:-1]]}"
    return 0 if text in ("-", "*", "") else sum(1 << index[x] for x in text.split("+"))


def sum_too_late(row, stages):
    names = [s["stage"] for s in stages]
    for text in [s["from"] for s in stages if s["from"] != "all"] + [row["champion"], row["down"]]:
        for x in re.findall(r"[A-Z0-9]+(?:\+[A-Z0-9]+)+", text):
            if any(names.index(y) > 7 for y in x.split("+")):
                return True
    return False


def not_played(row, stages):
    """Why the engine does not play a row that the checker accepts, or None."""
    if sum_too_late(row, stages):
        return "a sum of a stage after the 8th"
    for s in stages:
        if s["carry"] != "-" or s["bonus"] != "-":
            return f"{s['stage']}: carry and bonus points"
        if s["level"] == "et-better":
            return f"{s['stage']}: level {s['level']}"
        if s["kind"] == "ties" and s["legs"] == "2" and s["level"] in ("better", "away-better") and s["home"] != "better":
            return f"{s['stage']}: the better ranked club through with the second leg away"
    if row["down"] != "-" and len(rows.expand(row["down"])) > 8:
        return "more than 8 clubs down"
    return None


def stage_text(s, index):
    f = [f'.name = "{s["stage"]}"', f".kind = BRA_{s['kind'].upper()}"]
    if s["from"] == "all":
        f.append(".all = 1")
    else:
        r = rows.expand(s["from"])
        f += [f".from_count = {len(r)}", ".from = {" + ", ".join(ref(x, index) for x in r) + "}"]
    if s["when"] != "-":
        op = "!=" if "!=" in s["when"] else "=="
        a, b = s["when"].split(op)
        f += [f".when = {1 if op == '!=' else 2}", f".when_a = {ref(a, index)}", f".when_b = {ref(b, index)}"]
    if s["kind"] == "table":
        g = rows.group_sizes(s["groups"])
        f += [f".groups = {len(g)}", ".size = {" + ", ".join(map(str, g)) + "}", f".in = {s['in']}", f".out = {s['out']}"]
    else:
        f += [f".legs = {s['legs']}", f".pair = {PAIR[s['pair']]}", f".home = {HOME[s['home']]}",
              f".level = {LEVEL[s['level']]}", f".rank = {mask(s['rank'], index)}"]
    if s.get("named"):
        f.append(f'.named = "{s["named"]}"')
    return "{" + ", ".join(f) + "}"


def named_text(lines, size):
    """The .named text of a first stage (season_bra_form.h): the name keys of each group, ';' within and '|' between."""
    by = {g["group"]: [rows.name_key(x) for x in g["clubs"].split(";")] for g in lines}
    return "|".join(";".join(by.get(chr(97 + i), [])) for i in range(size))


WORD2 = {"better": 0x804, "pens": 5, "et-pens": 7, "away-pens": 1, "away-better": 0, "usual": 3}     # season_bra_champ.c make_ties
WORD1 = {"better": 0xa00, "pens": 0x201, "et-pens": 0x203, "usual": 0x203}


def shape(stages):
    """The text of the piece form: of the edition (season_bra_champ.c note_shape): a table's clubs and matches, a round's
    ties, legs and level word. A stage with a condition is there or not: the keys of both, joined by "/"."""
    out = [""]
    for s in stages:
        n = s["n"]
        if s["kind"] == "ties":
            w = (WORD2 if s["legs"] == "2" else WORD1)[s["level"]]
            piece = f"t{n // 2}x{s['legs']}w{w:x}"
        else:
            g = rows.group_sizes(s["groups"])
            m = sum(x * (x - 1) // 2 for x in g) * int(s["in"])
            m += sum(g[i] * g[j] for i in range(len(g)) for j in range(i)) * int(s["out"])
            piece = f"g{n}m{m}"
        more = [f"{x}-{piece}" if x else piece for x in out]
        out = more + out if s["when"] != "-" else more
    return "/".join(out)


def played_rows():
    """(uf, row, stages) of each row that the game plays; and the rows left out."""
    good, left = [], []
    for uf in rows.ALL_STATES:
        got, faults = rows.check_state(uf)
        if faults:
            sys.exit("\n".join(faults))
        all_stages = rows.read(os.path.join(rows.FOLDER, f"{uf}-stages.tsv"), rows.STAGE_COLUMNS)
        named = rows.groups_of(uf)
        for r in got:
            if r["status"] == "open":
                continue
            st = [dict(s) for s in all_stages if s["year"] == r["year"]]
            for s in st:
                s["n"] = int(r["clubs"]) if s["from"] == "all" else len(rows.expand(s["from"]))
            if named.get(r["year"]):
                st[0]["named"] = named_text(named[r["year"]], len(rows.group_sizes(st[0]["groups"])))
            why = "status part is off" if r["status"] == "part" and not PLAY_PART else not_played(r, st)
            (left.append((uf, r, why)) if why else good.append((uf, r, st)))
    return good, left


FIELD_CUPS = os.path.join(rows.FOLDER, "field-cups.tsv")


def field_cups(good):
    """{row id: (cup, clubs)} of field-cups.tsv (F391): the rows whose first places of the field ("@.1" up) were the
    clubs of a cup, as the real exemption named them. A line must name a row that the game plays, with its state and
    year, and as many clubs as the row's stages take from "@.1" up."""
    out = {}
    played = {r["row"]: (uf, r, st) for uf, r, st in good}
    for line in rows.read(FIELD_CUPS, ["row", "uf", "year", "cup", "clubs", "note"]):
        got = played.get(line["row"])
        if not got or got[0] != line["uf"] or got[1]["year"] != line["year"]:
            sys.exit(f"field-cups.tsv: {line['row']} is not a played row of {line['uf']} {line['year']}")
        n = int(line["clubs"])
        named = {x for s in got[2] for x in rows.expand(s["from"]) if s["from"] != "all" and x.startswith("@.")}
        if any(f"@.{k}" not in named for k in range(1, n + 1)):
            sys.exit(f"field-cups.tsv: {line['row']}: the stages do not take @.1 to @.{n}")
        out[line["row"]] = (line["cup"], n)
    return out


START_DAYS = os.path.join(rows.FOLDER, "start-days.tsv")


def start_days(good):
    """{row id: day of the year, 0 = 1 January} of start-days.tsv (F392): the real first match day of the edition. A
    line must name a row that the game plays, with its state and year, and a date d.m of January to March."""
    import datetime
    out = {}
    played = {r["row"]: (uf, r) for uf, r, st in good}
    for line in rows.read(START_DAYS, ["row", "uf", "year", "start", "source"]):
        got = played.get(line["row"])
        if not got or got[0] != line["uf"] or got[1]["year"] != line["year"]:
            sys.exit(f"start-days.tsv: {line['row']} is not a played row of {line['uf']} {line['year']}")
        d, m = (int(x) for x in line["start"].split("."))
        if m not in (1, 2, 3) or not line["source"].strip():
            sys.exit(f"start-days.tsv: {line['row']}: a start {line['start']} or no source")
        y = int(line["year"])
        out[line["row"]] = (datetime.date(y, m, d) - datetime.date(y, 1, 1)).days
    return out


def text():
    good, left = played_rows()
    cups = field_cups(good)
    starts = start_days(good)
    out = ["/* Made by tools/seasons/make_bra_formats.py from docs/research/bra-states: do not edit by hand. */",
           '#include "season_bra_form.h"', "", "#include <string.h>", "", "const BraForm season_bra_forms[] = {"]
    for uf, r, st in good:
        index = {s["stage"]: i for i, s in enumerate(st)}
        champ = rows.expand(r["champion"])
        down = rows.expand(r["down"]) if r["down"] != "-" else []
        f = [f'.uf = "{uf}"', f".season = {int(r['year']) - 1}", f".clubs = {r['clubs']}", f".stages = {len(st)}",
             f".champions = {len(champ)}", ".champion = {" + ", ".join(ref(x, index) for x in champ) + "}"]
        if down:
            f += [f".downs = {len(down)}", ".down = {" + ", ".join(ref(x, index) for x in down) + "}"]
        if any(s["level"] == "usual" for s in st):
            f.append(".usual = 1")
        if r["row"] in starts:
            f.append(f".start_day = {starts[r['row']]}")
        if r["row"] in cups:
            f += [f'.field_cup = "{cups[r["row"]][0]}"', f".field_cup_clubs = {cups[r['row']][1]}"]
        out += ["    {" + ", ".join(f) + ",", "     .stage = {"]
        out += [f"         {stage_text(s, index)}," for s in st]
        out.append("     }},")
    if not good:
        out.append('    {.uf = "", .season = 0},')
    out += ["};", f"const int season_bra_form_count = {len(good)};", "",
            "const BraForm *season_bra_form_find(const char *uf, int season)", "{",
            "    for (int i = 0; i < season_bra_form_count; i++)",
            "        if (season_bra_forms[i].season == season && !strcmp(season_bra_forms[i].uf, uf)) return &season_bra_forms[i];",
            "    return NULL;", "}", ""]
    return "\n".join(out), left, len(good)


def keys():
    """{row id: (key, status, clubs)} of the rows that the game plays: done, or level (compared, never counted as done)."""
    return {r["row"]: ("table form:" + shape(st), r["status"], int(r["clubs"])) for uf, r, st in played_rows()[0]
            if r["status"] != "part"}


def not_exact_text():
    """The rows that the game plays and that are not exact: status part (the side stage left out) and status level (what is
    not proved)."""
    out = ["state\trow\tyear\tstatus\twhat"]
    for uf, r, st in played_rows()[0]:
        if r["status"] in ("part", "level"):
            what = [x.strip() for x in r["note"].split(";") if "not proved" in x or "left out:" in x]
            out.append(f"{uf}\t{r['row']}\t{r['year']}\t{r['status']}\t" + "; ".join(what))
    return "\n".join(out) + "\n"


def main():
    new, left, n = text()
    parts = not_exact_text()
    if "--check" in sys.argv:
        with open(OUT, encoding="utf-8") as f:
            if f.read() != new:
                sys.exit("season_bra_form_table.c is not made from the rows: run make_bra_formats.py")
        with open(NOT_EXACT, encoding="utf-8") as f:
            if f.read() != parts:
                sys.exit("not-exact-rows.txt is not made from the rows: run make_bra_formats.py")
        if left:
            sys.exit("a row that is not open is not played by the engine: " + ", ".join(f"{u} {r['year']}" for u, r, w in left))
        return
    with open(OUT, "w", encoding="utf-8") as f:
        f.write(new)
    with open(NOT_EXACT, "w", encoding="utf-8") as f:
        f.write(parts)
    for uf, r, why in left:
        print(f"{uf} {r['year']}: not played by the engine: {why}")
    print(f"{n} forms, {len(left)} rows that the engine does not play")


if __name__ == "__main__":
    main()
