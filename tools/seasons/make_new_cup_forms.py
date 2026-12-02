#!/usr/bin/env python3
"""The forms of the new league and regional cups (0.7.4 slice 26): tools/seasons/new_cup_forms.tsv to
src/recomp_rt/win/season_cup_forms_rows.c. The language of a form: season_cup_forms.h. The columns: file (the cup),
from (the first edition of the form), shift (edition E is in the rules row of season E - shift), form ("-": not
played), late (the form of a game that starts after the first rounds of the edition, "-": the form), sources (the
pages read, for a reader; docs/research/2026-12-02-new-cups.md).

The real clubs of the editions (L33): new_cup_clubs.tsv (a club and its names in the season databases, ";" between them)
and new_cup_entrants.tsv (the clubs of an edition and a label by their numbers, the count of the clubs on the page, the
page) give src/recomp_rt/win/season_cup_forms_clubs.c.

new_cup_totals.tsv: the clubs of Argentina and of Australia in the database of each start year (club.dat, nation +0x53,
without the second teams of season_cup_forms_game.c second_team): the count that a short field must hold (short_ok).

    make_new_cup_forms.py          writes the file
    make_new_cup_forms.py --check  fails when the file is not that of the table (ctest season_cup_forms_table)
"""
import csv
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
TABLE = ROOT / "tools/seasons/new_cup_forms.tsv"
OUT = ROOT / "src/recomp_rt/win/season_cup_forms_rows.c"
CLUBS = ROOT / "tools/seasons/new_cup_clubs.tsv"
ENTRANTS = ROOT / "tools/seasons/new_cup_entrants.tsv"
OUT_CLUBS = ROOT / "src/recomp_rt/win/season_cup_forms_clubs.c"
NATIONS = {"Argentina": "A", "Australia": "U", "Brazil": "B", "Finland": "F"}
# The rows of the rules table of each cup: (nation, comp), as new_keys of season_cups_more.c.
KEYS = {
    "new_arg_cup": ("Argentina", "cup"),
    "new_arg_lge_cup": ("Argentina", "league cup"),
    "new_aus_cup": ("Australia", "Australia Cup"),
    "new_bra_nordeste": ("Brazil", "Copa do Nordeste"),
    "new_bra_verde": ("Brazil", "Copa Verde"),
    "new_bra_norte": ("Brazil", "Copa Norte"),
    "new_bra_centro": ("Brazil", "Copa Centro-Oeste"),
    "new_bra_sul": ("Brazil", "Copa Sul-Sudeste"),
    "new_bra_liga": ("Brazil", "Primeira Liga"),
    "new_por_lge_cup": ("Portugal", "Taça da Liga"),
    "new_fin_lge_cup": ("Finland", "Finnish League Cup"),
}
HEAD = """/* Made by tools/seasons/make_new_cup_forms.py from tools/seasons/new_cup_forms.tsv. Do not edit. */
#include "season_cup_forms.h"

const CupFormRow season_cup_form_rows[] = {
"""
TAIL = """};
const int season_cup_form_row_count = (int)(sizeof season_cup_form_rows / sizeof season_cup_form_rows[0]);
"""


def rows():
    out = []
    with open(TABLE, newline="", encoding="utf-8") as f:
        for r in csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE):
            if r["file"] not in KEYS:
                raise SystemExit(f"make_new_cup_forms: unknown file {r['file']}")
            out.append((r["file"], int(r["from"]), int(r["shift"]), None if r["form"] == "-" else r["form"],
                        None if r["late"] == "-" else r["late"]))
    for a, b in zip(out, out[1:]):
        if a[0] == b[0] and a[1] >= b[1]:
            raise SystemExit(f"make_new_cup_forms: the rows of {a[0]} are not in order")
    return out


def step_key(step):
    """The key of a step, as season_cup_form_step_key."""
    words = step.split()
    first = words[0] + next((w for w in words[1:] if re.match(r"^n\d+$", w)), "")
    if first[0] == "K":
        legs = next(len(w[1:].split(",")) for w in words if w[0] == "@")
        level = next((w for w in words if w in ("P", "E", "A", "AE", "B")), "E")
        pair = next((w[1] for w in words if re.match(r"^p[sdorwqtfgn]$", w)), "")
        return f"{first}l{legs}{level}{pair}"
    meetings = 2 if "m2" in words else 1
    return f"{first}m{meetings}"


def shapes(forms=None):
    """{(nation, comp): [(edition, shift, "rounds:N cupgroups:G form:...")]} for the format table."""
    out = {}
    for file, first, shift, form, late in rows() if forms is None else forms:
        text = None
        if form and late:               # the game notes the one that it plays
            text = "form:1of:" + "|".join(",".join(step_key(s) for s in x.split("|")) for x in (form, late))
        elif form:
            steps = form.split("|")
            ko = sum(s.split()[0][0] == "K" for s in steps)
            groups = sum(int(re.match(r"^[GCZS](\d+)", s.split()[0]).group(1)) for s in steps
                         if s.split()[0][0] != "K")
            text = (f"rounds:{ko}" + (f" cupgroups:{groups}" if groups else "") +
                    " form:" + ",".join(step_key(s) for s in steps))
        out.setdefault(KEYS[file], []).append((first, shift, text))
    return out


def shape_of(nation, comp, season):
    """The pieces of the cup's row of a season, or None."""
    best = None
    for first, shift, text in shapes().get((nation, comp), []):
        if first - shift <= season:
            best = text
    return best


def read_form(form):
    """[(kind, the first word's clubs, the real clubs, sources)] of a form; a source: (kind, step from 0 or None, clubs,
    label)."""
    out = []
    for i, step in enumerate(form.split("|")):
        words = step.split()
        clubs = int(re.match(r"^[A-Z](\d+)", words[0]).group(1)) if words[0][0] == "K" else None
        real = next((int(w[1:]) for w in words[1:] if re.match(r"^n\d+$", w)), clubs)
        src = []
        for w in (w[1:] for w in words if w[0] == "<"):
            m = re.match(r"^F(\d+)(?:\.\d)?(?::([a-z]))?$", w)
            if m:
                src.append(("F", None, int(m.group(1)), m.group(2)))
            elif re.match(r"^[wl]\d*$", w):
                src.append((w[0], int(w[1:]) - 1 if w[1:] else i - 1, 0, None))
            else:
                src.append((w[0], None, 0, None))
        out.append((words[0][0], clubs, real, src or [("w", i - 1, 0, None)]))
    return out


def carried(steps, counts):
    """The clubs that each step gets from the steps before it, when the steps hold `counts` clubs (season_cup_form_plan),
    and the steps that are played. None for a form with another kind of step or source."""
    won, lost, carry, played = [], [], [], []
    for i, (kind, clubs, _, src) in enumerate(steps):
        if kind != "K" or any(k not in "wlFDOTUR" for k, *_ in src):
            return None
        carry.append(sum((won if k == "w" else lost)[at] for k, at, *_ in src if k in "wl"))
        n = counts[i]
        played.append(n > clubs // 2)
        ties = clubs // 2 if n >= clubs else max(1, n - clubs // 2)
        won.append(n - ties if played[i] else n)
        lost.append(ties if played[i] else 0)
    return carry, played


TOTALS = ROOT / "tools/seasons/new_cup_totals.tsv"
# A-League clubs of New Zealand are not clubs of the nation, and an A-League club can be out of the places of the cup.
TOTAL_MARGIN = {"Argentina": 0, "Australia": 2}


def short_ok(nation, comp, season, game, start):
    """1 when the game's key of a cup of KEYS is a field that is short only because the database of the start holds no
    more clubs of the nation (L33): every step has the key of the form and a count, the new clubs of all steps are the
    nation's clubs of new_cup_totals.tsv, a step of the form is short of new clubs only when every step before it holds no
    more than its clubs by name (the fill goes from the last step to the first), and the rounds are those that these counts
    play. Anything else of the key must be the table's."""
    pieces = dict(p.partition(":")[::2] for p in game.split()[1:])
    steps_key = pieces.get("form", "").split(",")
    rows_ = [r for r in rows() if KEYS[r[0]] == (nation, comp) and r[1] - r[2] <= season]
    if game.split()[0] != "cup" or not rows_ or not any("/" in k for k in steps_key) or set(pieces) != {"rounds", "form"}:
        return False
    file, first, shift, form, late = rows_[-1]
    total = next((int(t["clubs"]) for t in table(TOTALS) if t["nation"] == nation and int(t["start"]) == start), None)
    names = {e["label"]: 0 if e["clubs"] == "-" else len(e["clubs"].split()) for e in table(ENTRANTS)
             if e["file"] == file and int(e["edition"]) == season + shift}
    for text_ in (form, late):
        if not text_ or total is None:
            continue
        steps, words = read_form(text_), text_.split("|")
        if len(steps) != len(steps_key) or any(k.split("/")[-1] != step_key(w) for k, w in zip(steps_key, words)):
            continue
        counts = [int(k.split("/")[0]) if "/" in k else s[2] for k, s in zip(steps_key, steps)]
        got, full = carried(steps, counts), carried(steps, [s[2] for s in steps])
        if not got or any(n > s[2] for n, s in zip(counts, steps)):
            continue
        new = [n - c for n, c in zip(counts, got[0])]
        want = [s[2] - c for s, c in zip(steps, full[0])]
        ok = min(new) >= 0 and abs(sum(new) - total) <= TOTAL_MARGIN[nation] and str(sum(got[1])) == pieces["rounds"]
        short = [i for i in range(len(steps)) if new[i] < want[i]]
        for i, step in enumerate(steps):
            f = [x for x in step[3] if x[0] == "F"]
            fixed = want[i] - sum(x[2] for x in f)          # the clubs of the divisions
            ok = ok and fixed <= new[i] <= want[i]
            if f and i < max(short, default=0):
                ok = ok and new[i] - fixed <= sum(names.get(x[3] or "-", 0) for x in f)
        if ok:
            return True
    return False


def text():
    lines = []
    for file, first, shift, form, late in rows():
        if form is None:
            lines.append(f'    {{"{file}", {first}, {shift}, NULL, NULL}},')
            continue
        lines.append(f'    {{"{file}", {first}, {shift},')
        for what in (form, late):
            steps = what.split("|") if what else []
            for i, s in enumerate(steps):
                end = "" if i + 1 < len(steps) else "," if what is form else "},"
                part = s + ("|" if i + 1 < len(steps) else "")
                while len(part) > 100:
                    cut = part.rfind(",", 0, 100) + 1 or part.rfind(" ", 0, 100) + 1 or 100
                    lines.append(f'     "{part[:cut]}"')
                    part = part[cut:]
                lines.append(f'     "{part}"{end}')
        if not late:
            lines.append("     NULL},")
    return HEAD + "\n".join(lines) + "\n" + TAIL


def c_string(s):
    """A C string of code page 1252; an octal escape has three digits, so nothing after it joins it."""
    out = ""
    for b in s.encode("cp1252"):
        out += chr(b) if 32 <= b < 127 and chr(b) not in '"\\?' else f"\\{b:03o}"
    return f'"{out}"'


def table(path):
    with open(path, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE))


def clubs_text():
    clubs, entries = table(CLUBS), table(ENTRANTS)
    out = ["/* Made by tools/seasons/make_new_cup_forms.py from tools/seasons/new_cup_clubs.tsv and new_cup_entrants.tsv. Do not",
           " * edit. */", '#include "season_cup_forms.h"', "", "const CupFormClub season_cup_form_clubs[] = {"]
    for i, c in enumerate(clubs):
        if int(c["club"]) != i:
            raise SystemExit(f"make_new_cup_forms: club {c['club']} is not in its place")
        out.append(f"    {{'{NATIONS[c['nation']]}', {c_string(c['group'])}, {c_string(c['names'])}}},")
    out += ["};", "const int season_cup_form_club_count = (int)(sizeof season_cup_form_clubs / sizeof season_cup_form_clubs[0]);", ""]
    rows_ = []
    for n, e in enumerate(entries):
        if e["file"] not in KEYS or (e["label"] != "-" and not re.fullmatch("[a-z]", e["label"])):
            raise SystemExit(f"make_new_cup_forms: entrants row {n + 2}: file or label")
        ids = [] if e["clubs"] == "-" else [int(x) for x in e["clubs"].split()]
        if any(x >= len(clubs) for x in ids) or len(set(ids)) != len(ids) or len(ids) > int(e["real"]):
            raise SystemExit(f"make_new_cup_forms: entrants row {n + 2}: clubs")
        name = "NULL"
        if ids:
            name = f"c{n}"
            out.append(f"static const int16_t {name}[] = {{")
            line = "   "
            for x in ids:
                if len(line) > 110:
                    out.append(line)
                    line = "   "
                line += f" {x},"
            out += [line, "};"]
        label = "0" if e["label"] == "-" else f"'{e['label']}'"
        rows_.append(f'    {{"{e["file"]}", {e["edition"]}, {label}, {e["real"]}, {len(ids)}, {name}}},')
    out += ["", "const CupFormEntry season_cup_form_entries[] = {"] + rows_ + ["};",
            "const int season_cup_form_entry_count = (int)(sizeof season_cup_form_entries / sizeof season_cup_form_entries[0]);"]
    return "\n".join(out) + "\n"


def main():
    want, clubs = text(), clubs_text()
    if "--check" in sys.argv[1:]:
        if OUT_CLUBS.read_text(encoding="utf-8") != clubs:
            print("season_cup_forms_clubs.c is not that of the tables: run tools/seasons/make_new_cup_forms.py")
            return 1
        if OUT.read_text(encoding="utf-8") != want:
            print("season_cup_forms_rows.c is not that of new_cup_forms.tsv: run tools/seasons/make_new_cup_forms.py")
            return 1
        print(f"{len(rows())} forms")
        return 0
    OUT.write_text(want, encoding="utf-8")
    OUT_CLUBS.write_text(clubs, encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
