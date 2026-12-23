#!/usr/bin/env python3
"""The format table of the format-row check (0.7.4 slice 1, L4 to L6; docs/research/2026-12-01-format-shapes.md).

Usage:
    python3 -I tools/seasons/make_format_table.py --out <tsv> [--nations <name,name,...>]
                                                           write the table (one line per format row)
    python3 -I tools/seasons/make_format_table.py --check  read the table and the items, write nothing
    python3 -I tools/seasons/make_format_table.py --open [--nations <name,...>] [--slice N]
                                                           list the open rows

The format rows are the rows of the rules table (tools/seasons/make_rules.py) other than the nation rules and the
rows with no competition (comp_file n/a): every league, play-off, split, stage, cup, continental and international
competition of every season. Each gets the shape key of its real form (season_shape.h gives the words):
    league row   (a numbered tier, a league file of tools/seasons/encode_leagues.py) the structure of the encoded split
                 (table, split:A+B, stages, zones, groups; "gap" when the encoder cannot read it), then a piece for
                 each play-off: ladder:N (the promotion play-off places of the division), playout:N (its relegation
                 play-off places), title, europe, tiebreak (po_other), transition (a calendar row of another length).
                 A play-off text that the encoder reads only in part (po_status not ok) gives "ladder" or "playout"
                 with no count: the check then compares only that the division has such places. A play-off that only
                 the up or down text names gives the word with no count (not in a split season, TEXT_PLAYOFF). A text
                 that the encoder cannot read (po_status gap) gives "unread": no play-off piece of the row is compared
    cup row      (tier cup or super cup, or a row whose comp_file has rows in the cup table: the Danish Cup rows
                 have the tier n/a, 0.7.4 slice 23) cup; in a season that an engine row of the cup table holds
                 (0.7.4 slice 5, tools/seasons/cup_formats/) cup rounds:N, N the row's knockout rounds, and with
                 group stages (0.7.4 slice 23) cup rounds:N cupgroups:G, G the groups of all of them
    other row    comp
    not held     not_held; a row that the game does not play by a decision (notes "not played in the game", Q336)
                 not_played
The items (docs/research/2026-12-01-format-items.tsv) are the 145 in-scope formats of the item list of 19 November
2026 that 0.7.4 brings (L1), and X01 on that the format-row check found: item, slice (the slices that do it),
status, comp_files, seasons, competition. An item covers the rows of its files in its seasons ("bra_reg_*" is a file
prefix; "new (X)" the rows of comp_file new whose comp is X, or whose nation and comp are X). An item with no row (a cup that the table does not hold yet) is a format row of its own, with
the shape "new". The status of a row is that of the item that covers it, else "check":
    open                         the slice has not brought it: the check lists the row and does not fail on it
    accepted: outside the game: <division>
                                 L5, a play-off against a division that the game does not hold: the check accepts a
                                 key without that play-off (accepts), and compares every other piece
    done                         the slice brought it: the check compares the row as any other
A slice that brings an item sets its status to done (or accepted under L5) in the items file, never in this tool.

Output columns: row, season, nation, comp_file, kind, shape, item, slice, status.
"""
import argparse
import csv
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
import make_rules  # noqa: E402
import make_bra_formats  # noqa: E402
import encode_leagues  # noqa: E402
import make_cups_table  # noqa: E402
import encode_rules  # noqa: E402
import make_new_cup_forms  # noqa: E402

CUP_ROWS = make_cups_table.engine_rows()      # {file: [(season, rounds, entry, groups)]} of the cup table

ITEMS = os.path.join(ROOT, "docs", "research", "2026-12-01-format-items.tsv")
ITEM_COLUMNS = ["item", "slice", "status", "comp_files", "seasons", "competition"]
FORMS = os.path.join(HERE, "play_off_forms.tsv")     # the form of a play-off by file and season (0.7.4 slice 19b)
OUT_COLUMNS = ["row", "season", "nation", "comp_file", "kind", "shape", "item", "slice", "status"]
NOT_PLAYED = "not played in the game"          # the notes mark of tests/seasons/rules_report_check.py not_played
STRUCTURES = {"table", "split", "cup", "comp", "stages", "zones", "groups", "gap", "not_held", "not_played", "new"}
PIECES = {"ladder", "playout", "europe", "group", "final", "title", "tiebreak", "transition", "rounds", "cupgroups",
          "unread", "form"}
# The play-off words: a row with "unread" (the encoder cannot read its play-off text) compares none of them.
PLAYOFF_WORDS = {"ladder", "playout", "europe", "group", "final", "title", "tiebreak", "unread", "form"}


def fail(text):
    raise SystemExit("make_format_table.py: " + text)


def seasons_of(text):
    """The start years of a seasons text: "2005/06 to 2018/19, 2020/21" gives 2005 to 2018 and 2020."""
    out = set()
    for part in text.split(","):
        part = part.strip()
        m = re.match(r"^(\d{4})/\d{2}(?: to (\d{4})/\d{2})?$", part)
        if not m:
            fail(f"seasons {text!r}: {part!r} is not Y/YY or Y/YY to Y/YY")
        a, b = int(m.group(1)), int(m.group(2) or m.group(1))
        if b < a:
            fail(f"seasons {text!r}: {part!r} goes backwards")
        out.update(range(a, b + 1))
    return out


def read_items(path=ITEMS):
    with open(path, newline="", encoding="utf-8") as f:
        lines = list(csv.reader(f, delimiter="\t", quoting=csv.QUOTE_NONE))
    if not lines or lines[0] != ITEM_COLUMNS:
        fail(f"{path}: the columns must be {', '.join(ITEM_COLUMNS)}")
    out, seen = [], set()
    for n, cells in enumerate(lines[1:], start=2):
        if len(cells) != len(ITEM_COLUMNS):
            fail(f"items line {n}: {len(cells)} columns")
        it = dict(zip(ITEM_COLUMNS, cells))
        if not re.match(r"^[A-Z]\d{2}(-s\d+)?$", it["item"]) or it["item"] in seen:
            fail(f"items line {n}: the item {it['item']!r} is not a new id like P01 (or X18-s12: a slice's new item "
                 f"before the lead renumbers it)")
        seen.add(it["item"])
        if not re.match(r"^\d+(,\d+)*$", it["slice"]):
            fail(f"items line {n}: slice {it['slice']!r} is not numbers joined by commas")
        st = it["status"]
        if st not in ("open", "done") and not re.match(r"^accepted: outside the game: \S", st):
            fail(f"items line {n}: status {st!r} is not open, done or 'accepted: outside the game: <division>'")
        it["years"] = seasons_of(it["seasons"])
        it["files"] = [f.strip() for f in it["comp_files"].split(";") if f.strip()]
        out.append(it)
    return out


BRA_KEYS = make_bra_formats.keys()      # {row id: (key, status)} of the state championship forms


def covers(item, row):
    if row["season"] not in item["years"]:
        return False
    for f in item["files"]:
        if f.endswith("*") and any(x.startswith(f[:-1]) for x in row["comp_file"].split(";")):
            return True
        m = re.match(r"^new \((.+)\)$", f)
        if m and row["comp_file"] == "new":
            word = m.group(1).lower()
            if word in (row["comp"].lower(), f"{row['nation']} {row['comp']}".lower()):
                return True
        elif f == "new state championships" and row["comp_file"] == "new" and "state" in row["comp"].lower():
            return True
        elif f != "new" and f in row["comp_file"].split(";"):    # a bare "new": a cup with no row yet (O01)
            return True
    return False


def count(places):
    return encode_leagues.count(places)


# A play-off or play-out that the up or down text names, where the playoffs column gives none ("3: last direct + two
# play-out losers"): the row then has that piece with no count. Not in a split season: there a section of the split
# plays it (the relegation play-off of the Pro League, encode_leagues.py SPLIT_FORM_BY_HAND).
# F464: "third division final round" is the Belgian second division's relegation play-out of 2008/09 (row hol-bel-100: its
# 15th to 17th; the game plays it, item X24, the class takes one second-division club 0x423a80), as the play-off texts
# of rows 2007 and 2009. The "second division final round" of the First Division rows is another thing (item X16).
TEXT_PLAYOFF = re.compile(r"play-?offs?|play-?outs?|promoci[oó]n|barrage|test match|third division final round", re.I)


def read_forms(path=FORMS):
    """{(file, season): form}: the ties of the play-offs of the Asian, American and Australian leagues, from the
    sources (the source column), not from the game's code. "a|b" is a season whose form depends on its table (the J1
    championship stage): the game must be able to build each of them and no other. The text is fin_plan_text (season_finals_plan.h), season_mls_form
    (season_mls_plan.h) or the ladder's (season_ladder.c)."""
    out = {}
    with open(path, newline="", encoding="utf-8") as f:
        lines = list(csv.reader(f, delimiter="\t", quoting=csv.QUOTE_NONE))
    if not lines or lines[0] != ["file", "first", "last", "form", "source"]:
        fail(f"{path}: the columns must be file, first, last, form, source")
    for n, c in enumerate(lines[1:], start=2):
        if len(c) != 5 or not c[3] or not c[4] or " " in c[3]:
            fail(f"forms line {n}: {c!r}")
        for y in range(int(c[1]), int(c[2]) + 1):
            if (c[0], y) in out:
                fail(f"forms line {n}: a second form of {c[0]} {y}")
            out[(c[0], y)] = c[3]
    return out


PLAY_OFF_FORMS = read_forms()
# 0.7.4 slice 29: the form of an international competition by file ("new:" and the comp of a new one) and season, from the
# sources (the columns of play_off_forms.tsv). The game notes the form that it built (season_shape_form).
COMP_FORMS = read_forms(os.path.join(HERE, "comp_forms.tsv"))


def league_shape(e, r=None):
    split = e["split"]
    if r is not None and r["split_text"].strip().lower().startswith("unknown"):
        structure = "gap"                   # an unknown split text: the structure is not compared (Q248)
    elif split == "-":
        structure = "table"
    elif split.startswith("after "):
        m = re.match(r"^after \d+: ([\d+]+),", split)
        structure = "split:" + m.group(1) if m else "gap"
    elif split in ("stages", "zones", "groups", "gap"):
        structure = split
    else:
        structure = "gap"
    exact = e["po_status"] == "ok"
    pieces = []
    # The encoder cannot read the play-off text, or the text is unknown (a future season with no announcement, which
    # plays on the rules of an earlier row, Q248): no play-off piece is compared.
    unknown = r is not None and (r["playoffs"] == "unknown" or (r["up"] == "unknown" and r["down"] == "unknown"))
    if e["po_status"].startswith("gap") or unknown:
        pieces.append("unread")
    # A text read in part with no places still says which play-off the division has (the period winners of the
    # Eerste Divisie play the promotion play-off): that word with no count.
    status = e["po_status"]
    partial = {"ladder": not exact and ("period winners" in status or "play-off places are not given" in status),
               "playout": not exact and ("play-out places" in status or "relegation play-off" in status)}
    for word, places, text in (("ladder", e["po_up"], "up_text"), ("playout", e["po_down"], "down_text")):
        if places == "-" and partial[word]:
            pieces.append(word)
        elif places != "-":
            pieces.append(f"{word}:{count(places)}" if exact else word)
        elif r is not None and not structure.startswith("split") and TEXT_PLAYOFF.search(r.get(text) or ""):
            pieces.append(word)
    if e["po_other"] != "-":
        other = e["po_other"].split("+")
        # A promotion play-off group (slice 4): the promotion play-off places play a group, so the ladder piece of
        # those places is a group piece of the same count.
        if "group" in other:
            other.remove("group")
            pieces = [("group" + p[len("ladder"):]) if p.split(":")[0] == "ladder" else p for p in pieces]
        pieces += other
    if e["calendar"] == "transition":
        pieces.append("transition")
    form = r is not None and PLAY_OFF_FORMS.get((r["comp_file"], int(r["season"])))
    if form:
        pieces.append("form:" + form)
    return " ".join([structure] + sorted(pieces))


def shape_of(r, encoded):
    if r["clubs"] == "not_held" or r["format"] == "not_held":
        return "not_held"
    if NOT_PLAYED in (r.get("notes") or ""):
        return "not_played"
    if r["id"] in BRA_KEYS:             # a state championship by its real form (0.7.4 slice 21c)
        return BRA_KEYS[r["id"]][0]
    e = encoded.get(r["id"])
    if e is not None and e["comp_file"] not in encode_leagues.LEAGUE_NOT:
        return league_shape(e, r)
    if is_new_cup(r):
        pieces = make_new_cup_forms.shape_of(r["nation"], r["comp"], int(r["season"]))
        return f"cup {pieces}" if pieces else "cup"
    if r["tier"] in ("cup", "super_cup") or any(f in CUP_ROWS for f in r["comp_file"].split(";")):
        return cup_shape(r)
    m = CHAIN_FORM.search(r.get("notes") or "")
    if m:
        return f"comp form:{m.group(1)}"
    form = COMP_FORMS.get((r["comp_file"] if r["comp_file"] != "new" else "new:" + r["comp"], int(r["season"])))
    if form:
        return "comp form:" + form
    return "comp"


NEW_CUPS = set(make_new_cup_forms.KEYS.values())


def is_new_cup(r):
    """A row of a new cup of 0.7.4 slice 26 (tools/seasons/new_cup_forms.tsv): its shape is the form of the cup's row."""
    return r["comp_file"] == "new" and (r["nation"], r["comp"]) in NEW_CUPS


# 0.7.4 slice 27 (src/recomp_rt/win/season_club_chain.h): the whole form of an Asian or South American club cup, or of the
# Copa Libertadores qualifying, in the notes of its row. The game notes the form that it built (season_shape_form).
CHAIN_FORM = re.compile(r"Form \(0\.7\.4 slice 2[78]\): (\S+?)\.(?:\s|$)")


def cup_shape(r, cups=None):
    """A cup row: "cup", with rounds:N in a season that an engine row of the cup table holds (0.7.4 slice 5, the cup
    engine; tools/seasons/make_cups_table.py). The latest row of the cup that is not later than the season holds the
    season, as the game takes it (season_cups_row); a type row (no entry) leaves the class's rounds, so no piece. An
    engine row with group stages adds cupgroups:G (0.7.4 slice 23)."""
    cups = CUP_ROWS if cups is None else cups
    latest = None
    real = str(r.get("real_season", ""))
    year = int(real) if real.isdigit() else int(r["season"])      # a calendar-year row Y is the real edition Y + 1
    for f in r["comp_file"].split(";"):
        for season, rounds, entry, groups in cups.get(f, []):
            if season <= year and (latest is None or season > latest[0]):
                latest = (season, rounds, entry, groups)
    if latest and latest[2]:
        return f"cup rounds:{latest[1]}" + (f" cupgroups:{latest[3]}" if latest[3] else "")
    return "cup"


def kind_of(r, encoded):
    e = encoded.get(r["id"])
    if e is not None and e["comp_file"] not in encode_leagues.LEAGUE_NOT:
        return "league"
    return "cup" if r["tier"] in ("cup", "super_cup") or is_new_cup(r) else "comp"


def is_format_row(r):
    return r["comp"] != "nation rules" and r["comp_file"] != "na"


def format_rows(rows=None, items=None):
    """The format table: a list of dicts of OUT_COLUMNS (and "years" for an item row of its own)."""
    rows = make_rules.read_rows() if rows is None else rows
    items = read_items() if items is None else items
    encoded = {e["id"]: e for e in encode_leagues.encode()[0]}
    out, used = [], set()
    for r in rows:
        if not is_format_row(r):
            continue
        mine = [it for it in items if covers(it, r)]
        used.update(x["item"] for x in mine)
        # A row of two items is open while either is open, accepted while either is accepted (the accepted statuses
        # joined by "; "), else done.
        statuses = [x["status"] for x in mine]
        status = ("open" if "open" in statuses else
                  "; ".join(s for s in statuses if s.startswith("accepted")) or "done" if statuses else "check")
        if r["id"] in BRA_KEYS:         # S17 is done row by row: done, or level (compared, not proved)
            status = BRA_KEYS[r["id"]][1]
        slices = sorted({s for x in mine for s in x["slice"].split(",")}, key=int)
        out.append({"row": r["id"], "season": r["season"], "nation": r["nation"], "comp_file": r["comp_file"],
                    "kind": kind_of(r, encoded), "shape": shape_of(r, encoded),
                    "item": ",".join(x["item"] for x in mine) or "-", "slice": ",".join(slices) or "-",
                    "status": status})
    # F386 (Q248): a row of the Gold Cup or the OFC Nations Cup whose format is not known yet (its format text says
    # "unknown") plays on the form of the latest earlier row that has one, as the game does: the Gold Cup of 2027
    # plays the qualifying chain row of 2026 (season_club_chain_rows.c, GQ 2026) and the groups of season_gold_cup.c,
    # the OFC Nations Cup of 2028 keeps the form of 2024 (season_nat_qual.c host_rows: after the table the last row's
    # form stays). So its key takes that form. Other competitions keep "comp": the game has no such rule for them.
    Q248_FORM = {("new", "CONCACAF Gold Cup"), ("oceania_nations", "OFC Nations Cup")}
    last_form = {}
    by_id = {r["id"]: r for r in rows}
    for t in sorted(out, key=lambda x: x["season"]):
        r = by_id.get(t["row"])
        if not r or t["kind"] != "comp":
            continue
        key = (r["comp_file"], r["comp"])
        if key not in Q248_FORM:
            continue
        if t["shape"].startswith("comp form:"):
            last_form[key] = t["shape"]
        elif t["shape"] == "comp" and "unknown" in (r.get("format_text") or r.get("format") or "").lower() \
                and key in last_form:
            t["shape"] = last_form[key]
    for it in items:
        if it["item"] not in used:
            for y in sorted(it["years"]):
                out.append({"row": it["item"], "season": y, "nation": "-", "comp_file": it["comp_files"],
                            "kind": "new", "shape": "new", "item": it["item"], "slice": it["slice"],
                            "status": it["status"]})
    return out


def parse_key(key):
    """(structure, {word: count or None}) of a shape key."""
    words = key.split()
    if not words:
        return "", {}
    pieces = {}
    for w in words[1:]:
        word, _, n = w.partition(":")
        pieces[word] = (n or None) if word == "form" else int(n) if n.isdigit() else None
    return words[0], pieces


def same_form(table, game):
    """A table form of "1of:a|b" (0.7.4 slice 18): the game notes the one form that the season's table and cups gave, and
    it must be one of the list. Any other form: the sets are equal."""
    forms = table.removeprefix("1of:").split("|")
    return game in forms if table.startswith("1of:") else set(game.split("|")) == set(forms)


def same(table, game):
    """1 when the game's key plays the table's key: the same structure (a table structure "gap" matches any), and
    each piece of one in the other, with the same count where the table gives one. A row that is not a league (cup,
    comp) compares only the pieces of the notes: the game's class of a cup or of a qualifying competition can be a
    League class (the Northern Irish league cup, the World Cup qualifiers), whose structure and places are its own."""
    ts, tp = parse_key(table)
    gs, gp = parse_key(game)
    if ts in ("cup", "comp"):
        gp = {w: n for w, n in gp.items() if w not in ("ladder", "playout")}
    elif ts != "gap" and ts != gs:
        return False
    if "unread" in tp:
        tp = {w: n for w, n in tp.items() if w not in PLAYOFF_WORDS}
        gp = {w: n for w, n in gp.items() if w not in PLAYOFF_WORDS}
    if set(tp) != set(gp):
        return False
    # 0.7.4 C31: the late ties of a Nations League are cancelled when a side of them plays the European play-offs (the
    # rule of the pages; season_nl.c late_wait).
    if gp.get("form") == "late:cancelled" and str(tp.get("form")).startswith("late:"):
        return True
    # 0.7.4 C36: a qualifying that began before the game did ("q:real", season_nat_qual_note) is not compared; the
    # finals hold the real teams. "q:none" (a qualifying that the game should have played) is compared and fails.
    if "q:real" in str(gp.get("form")).split("|") and "q:" in str(tp.get("form")):
        return same_form("|".join(p for p in tp["form"].split("|") if not p.startswith("q:")),
                         "|".join(p for p in gp["form"].split("|") if p != "q:real"))
    return all(tp[w] is None or tp[w] == gp[w] or (w == "form" and gp[w] in tp[w].split("/")) or
               (w == "form" and gp[w] is not None and same_form(tp[w], gp[w])) for w in tp)


def split_sizes(structure):
    """[8, 8] of "split:8+8", [] of any other structure."""
    word, _, n = structure.partition(":")
    return [int(x) for x in n.split("+")] if word == "split" and re.match(r"^\d+(\+\d+)*$", n) else []


def shared_split(table, game):
    """1 when the game's split is the table's in the same proportions of fewer clubs (season_split_share: the row's
    shares, the left-over clubs to the upper sections)."""
    want, got = split_sizes(parse_key(table)[0]), split_sizes(parse_key(game)[0])
    n, rows = sum(got), sum(want)
    if not want or len(want) != len(got) or n >= rows:
        return False
    share = [w * n // rows for w in want]
    for k in range(n - sum(share)):
        share[k % len(share)] += 1
    return share == got


ACCEPTED_STARTS = re.compile(r"\b(\d{4}) start: (\d+) clubs")


def without(key, word):
    """The key without one piece."""
    words = key.split()
    return " ".join(words[:1] + [w for w in words[1:] if w.split(":")[0] != word])


def accepts(status, table, game, start):
    """1 when the accepted status of a row accepts the game's key in a run from `start` (audit H of 0.7.4). An accepted
    status covers one thing only, and every other piece of the row is compared as in any row (same): the ladder, the
    form, the split, the rounds of a cup and so on.
    - The play-off against a division outside the game (L5): the game may lack the row's playout piece. No other piece,
      and a playout of another count is a difference.
    - A status with "YYYY start: N clubs" (X20, L28): in that start the split may be one of N clubs in the row's
      proportions."""
    statuses = status.split("; ")
    wants = [table]
    if not all(ACCEPTED_STARTS.search(s) for s in statuses):
        wants.append(without(table, "playout"))
    if any(same(w, game) for w in wants):
        return True
    size = sum(split_sizes(parse_key(game)[0]))
    if not any({int(y): int(n) for y, n in ACCEPTED_STARTS.findall(s)}.get(start) == size for s in statuses) or \
            not shared_split(table, game):
        return False
    return any(same(" ".join(game.split()[:1] + w.split()[1:]), game) for w in wants)


def nation_of_rows(nations):
    """The nations of the rules table for names of the Select League(s) screen ("Holland"), as rows hold them."""
    return {n.strip() for n in nations if n.strip()}


# ---------------------------------------------------------------------------------------------------------------------
# The format check of a format file (Bosman Editor slice G4; docs/format-file.md, "The format check"). The game's C
# checker (src/recomp_rt/win/season_format_check.c) applies the same rules with the tables that --shapes-c writes; this
# is the reference that tests/seasons/format_check_agree.py compares it with.
#
# A row of the file counts from its season, or from the start year Y (docs/format-file.md). For each counting row and
# each file of its comp_file, T is the table's row that the game plays the file's structure from: of the latest season
# at or before Y that holds the file (season_rules_structure_season), else of the row's own season or the latest before
# it; the nth row of that season for the nth row of the competition and season in the file (the stages of a season).
# The faults, by code word (the C checker gives the same words):
#   tier    the row's tier is not T's: a league stays at its tier, a cup stays a cup
#   size    a league row of fewer than 2 clubs
#   cap     a league row of more clubs than the league's class holds (league_sizes.py CAPS)
#   text    the play-off text of a league row is one that the build-time tool cannot read
#   shape   the shape key of the row (row_key: shape_of for a row of the file) is not one that T's key plays (same)
#   places  the direct places (up plus down) are more than the clubs; a promotion play-off place of T is below the
#           last club; or the direct and play-off places of T are more than the clubs (T's play-offs read whole only)
#   zones   T plays zones and the clubs are not the clubs of its zones
#   split   T splits the table and the clubs are more than its sections hold
# Cups and other competitions keep the forms of their build-time tables (docs/format-file.md), so only tier counts
# for them. A new competition (new_conference_league) has no check: the reader gives it the table's nation and comp. A
# row of two or more files gets the tier check only (no league row of the table names two files).
#
# The C checker cannot read research text. It finds the key of a league row by its shape texts (shape_texts): for each
# set of shape texts that a league row of the table holds, --shapes-c writes the key that row_key gives in each season
# 2001 to 2099, with the clubs of the first row that holds them. So C and this tool give one key for a row whose texts
# a row of the table holds, except where the tool reads a play-off place from the row's own clubs (a text that names
# no promotion or relegation: the top half plays up), and C refuses texts that no row of the table holds ("text").

SHAPE_SEP = "\x1f"
CHECK_CODES = ("file", "tier", "size", "cap", "text", "shape", "places", "zones", "split", "nation", "kind", "user",
               "record", "name")
LAST_SEASON = 2099


def text_playoff(text):
    return 1 if TEXT_PLAYOFF.search(text or "") else 0


def shape_texts(r):
    """The values of a row that its shape key reads, other than its season, its counts and its up and down texts: the C
    checker finds a row of the file in the table by them (season_format_shapes.c). The up and down texts only add a
    bare ladder or playout piece when they name a play-off (league_shape), so the table holds a key for each of the
    four readings (text_keys) and the C checker picks one. r is a row of make_rules.read_rows."""
    held = 0 if r["clubs"] == "not_held" or r["format"] == "not_held" else 1
    unknown = 1 if r["playoffs"] == "unknown" or (r["up"] == "unknown" and r["down"] == "unknown") else 0
    return SHAPE_SEP.join([r["comp_file"], str(r["playoffs"]), r["playoffs_text"], str(r["split"]), r["split_text"],
                           encode_leagues.encode_calendar(r), str(held),
                           "1" if NOT_PLAYED in (r.get("notes") or "") else "0", str(unknown),
                           "1" if r["clubs"] == "unknown" else "0"])


def shape_hash(r):
    """FNV-1a 64 of shape_texts in UTF-8 (season_format_check.c season_format_shape_hash)."""
    h = 0xcbf29ce484222325
    for b in shape_texts(r).encode("utf-8"):
        h = ((h ^ b) * 0x100000001b3) & 0xffffffffffffffff
    return h


def places_last(places):
    """The last place of a places text ("3-6" gives 6, "2,3" 3), 0 for none."""
    if places == "-":
        return 0
    return max(int(p) for part in places.split(",") for p in part.split("-"))


def split_total(split):
    m = re.match(r"^after \d+: ([\d+]+),", split)
    return sum(int(x) for x in m.group(1).split("+")) if m else 0


def zone_total(zones):
    return sum(int(x) for x in zones.split("+")) if re.match(r"^\d+(\+\d+)*$", str(zones)) else 0


class Table:
    """The rules table as the check reads it: the rows by file, and the facts of each league format row."""

    def __init__(self, rows=None):
        self.rows = make_rules.read_rows() if rows is None else rows
        encoded = {e["id"]: e for e in encode_leagues.encode(self.rows)[0]}
        table = {t["row"]: t for t in format_rows(self.rows)}
        self.by_file = {}
        for r in self.rows:
            if r["comp_file"] in ("na", "new"):
                continue
            for f in r["comp_file"].split(";"):
                self.by_file.setdefault(f, []).append(r)
        self.facts = {}
        for r in self.rows:
            t = table.get(r["id"])
            if not t or t["kind"] != "league":
                continue
            e = encoded[r["id"]]
            self.facts[r["id"]] = {
                "comp_file": r["comp_file"], "season": r["season"], "key": t["shape"],
                "exact": 1 if e["po_status"] == "ok" else 0, "up_last": places_last(e["po_up"]),
                "up_n": count(e["po_up"]), "down_n": count(e["po_down"]), "split": split_total(e["split"]),
                "zones": zone_total(e["zones"]), "po": (e["po_up"], e["po_down"], e["po_other"], e["po_status"])}
        self.league_files = {f["comp_file"] for f in self.facts.values()}

    def nth_row(self, f, season, nth):
        """The nth row of the latest season at or before season that holds f (the last when it has fewer)."""
        best = max((r["season"] for r in self.by_file.get(f, []) if r["season"] <= season), default=None)
        if best is None:
            return None
        same_season = [r for r in self.by_file[f] if r["season"] == best]
        return same_season[min(nth, len(same_season) - 1)]

    def structure_row(self, f, season, year, nth):
        latest = max((r["season"] for r in self.by_file.get(f, []) if r["season"] <= year), default=None)
        return self.nth_row(f, latest if latest is not None else season, nth)

    def row_key(self, r, f, season):
        """The shape key of a league row r of file f that counts in season (shape_of for a row of a format file), or
        None when the tool cannot read its play-off text."""
        if r["clubs"] == "not_held" or r["format"] == "not_held":
            return "not_held"
        if NOT_PLAYED in (r.get("notes") or ""):
            return "not_played"
        rr = dict(r, season=season, comp_file=f)
        # A text "as 2026/27" reads the play-offs of the file's last row of the table before the season; a row of
        # unknown clubs the clubs of its last row with a count (encode_leagues.encode).
        last_clubs = r["clubs"] if isinstance(r["clubs"], int) else None
        last_po, last_at = None, None
        for x in self.by_file.get(f, []):
            if x["season"] < season and x["id"] in self.facts and (last_at is None or x["season"] >= last_at):
                last_po, last_at = self.facts[x["id"]]["po"], x["season"]
            if not isinstance(r["clubs"], int) and x["season"] <= season and isinstance(x["clubs"], int):
                last_clubs = x["clubs"]
        got = encode_leagues.encode_shape(rr, last_po, last_clubs)
        if got is None:
            return None
        po, split, _hand, _gap = got
        e = {"id": r["id"], "comp_file": f, "po_up": po[0], "po_down": po[1], "po_other": po[2], "po_status": po[3],
             "split": split, "calendar": encode_leagues.encode_calendar(rr)}
        if r["id"] in BRA_KEYS:
            return BRA_KEYS[r["id"]][0]
        return league_shape(e, rr)

    # The up and down texts of the four readings of text_keys: no play-off named, and a play-off named.
    PLAYOFF_READINGS = ((0, 0), (1, 0), (0, 1), (1, 1))

    def text_keys(self):
        """[(file, hash, first season, last season, (key, key, key, key))]: for each set of shape texts of a league row
        of the table (the first row that holds it), the key of row_key in each season, as ranges. The four keys are
        those for up and down texts that name no play-off or a play-off, in the order of PLAYOFF_READINGS; the up and
        down texts are not in the hash (shape_texts)."""
        out, seen = [], set()
        for r in self.rows:
            if r["id"] not in self.facts:
                continue
            h = shape_hash(r)
            if (r["comp_file"], h) in seen:
                continue
            seen.add((r["comp_file"], h))
            readings = [dict(r, up_text="play-off" if u else "", down_text="play-off" if d else "")
                        for u, d in self.PLAYOFF_READINGS]
            run = None
            for y in range(make_rules.FIRST_SEASON, LAST_SEASON + 1):
                k = tuple(self.row_key(x, r["comp_file"], y) for x in readings)
                k = None if None in k else k
                if run and run[1] == k:
                    run[0][1] = y
                else:
                    if run and run[1] is not None:
                        out.append((r["comp_file"], h, run[0][0], run[0][1], run[1]))
                    run = ([y, y], k)
            if run and run[1] is not None:
                out.append((r["comp_file"], h, run[0][0], run[0][1], run[1]))
        return out


def c_string(s):
    out = []
    for b in s.encode("utf-8"):
        c = chr(b)
        out.append("\\" + c if c in '"\\' else c if 32 <= b < 127 and c != "?" else "\\%03o" % b)
    return '"' + "".join(out) + '"'


def shapes_c(rows=None):
    """The C tables of the game's format checker (season_format_check.h)."""
    sys.path.insert(0, os.path.join(ROOT, "tools", "recomp"))
    import league_sizes  # noqa: E402
    t = Table(rows)
    lines = ["/* The tables of the format check (Bosman Editor G4): made by tools/seasons/make_format_table.py",
             " * --shapes-c from the rules table at build time. Do not edit. season_format_check.h gives the fields. */",
             '#include "season_format_check.h"', "", "const SeasonFormatShape season_format_shapes[] = {"]
    for rid in sorted(t.facts, key=lambda x: x.encode("utf-8")):
        f = t.facts[rid]
        lines.append(f"    {{{c_string(rid)}, {c_string(f['key'])}, {f['exact']}, {f['up_last']}, {f['up_n']}, "
                     f"{f['down_n']}, {f['split']}, {f['zones']}}},")
    lines += ["};", f"const int season_format_shape_count = {len(t.facts)};", "",
              "const SeasonFormatTexts season_format_texts[] = {"]
    keys = t.text_keys()
    for f, h, a, b, k in sorted(keys, key=lambda x: (x[0].encode("utf-8"), x[1], x[2])):
        lines.append(f"    {{{c_string(f)}, 0x{h:016x}ull, {a}, {b}, {{{', '.join(c_string(x) for x in k)}}}}},")
    lines += ["};", f"const int season_format_text_count = {len(keys)};", "",
              "const SeasonFormatCap season_format_caps[] = {"]
    caps = sorted(league_sizes.CAPS.items())
    lines += [f"    {{{c_string(k)}, {v}}}," for k, v in caps]
    lines += ["};", f"const int season_format_cap_count = {len(caps)};", "",
              "/* encode_leagues.py SHORT_TRANSITIONS: rows whose season is a transition by their id. */",
              "const char *const season_format_short_transitions[] = {"]
    lines += [f"    {c_string(x)}," for x in sorted(encode_leagues.SHORT_TRANSITIONS)]
    lines += ["};", f"const int season_format_short_transition_count = {len(encode_leagues.SHORT_TRANSITIONS)};", ""]
    return "\n".join(lines)


class Faults:
    def __init__(self):
        self.items = []

    def add(self, line, rid, code, text):
        assert code in CHECK_CODES
        self.items.append((line, rid, code, text))


# Version 2 of the format file (Bosman Editor G5): the foreign player values of a nation row (season_rules.h).
FOREIGN_COLUMNS = ["squad_non_eu", "squad_foreign", "sign_non_eu", "sign_foreign"]
FOREIGN_MAX = {"squad_non_eu": 20, "squad_foreign": 20, "sign_non_eu": 50, "sign_foreign": 50}
NATION_RULES = "nation rules"
# season_nation.c season_nation_squad_kind: the kind of limit that the game's own match squad rule of a nation sets for
# its first division (the fillers of 0x8cf6b0). Any other nation of encode_rules.KEY_NATIONS sets neither.
SQUAD_NON_EU = {"Denmark", "England", "France", "Germany", "Greece", "Norway", "Portugal", "Spain", "Sweden"}
SQUAD_FOREIGN = {"Argentina", "Australia", "Brazil", "Croatia", "Japan", "Poland", "South Korea", "Turkey",
                 "United States"}


def foreign_value(text):
    """season_rules.c foreign_of: "na", "keep", "none", a number of 1 to 3 digits, or None."""
    if text in ("na", "keep", "none"):
        return text
    if text and len(text) <= 3 and text.isascii() and text.isdigit():
        return int(text)
    return None


def nation_fault(r):
    """The reader's fault of a row of version 2 for its foreign player values, or None (season_rules.c)."""
    if r["comp_file"] != "na":
        if any(r[k] != "na" for k in FOREIGN_COLUMNS):
            return "a competition row holds na in the four foreign player columns"
        return None
    if r["comp"] != NATION_RULES:
        return "a row of comp_file na must be a nation rules row"
    if not r["nation"]:
        return "the nation row names no nation"
    for k in FOREIGN_COLUMNS:
        v = r[k]
        if not (v in ("keep", "none") or isinstance(v, int) and v <= FOREIGN_MAX[k]):
            return f"{k} of a nation row must be keep, none or a number from 0 to {FOREIGN_MAX[k]}"
    return None


# Version 3 (Bosman Editor G6-2): the record and the form of a created competition (comp_file user_...).
USER_COLUMNS = ["record", "form"]
USER_PREFIX = "user_"
USER_KEY = re.compile(r"user_[a-z0-9_]{1,40}")
USER_MAX = 16
USER_LEAGUE_CAP = 21


def is_user(comp_file):
    """season_rules.c season_rules_user_file: a file of the ";" list starts with user_."""
    return any(f.startswith(USER_PREFIX) for f in comp_file.split(";"))


def file_rows(text, faults):
    """The rows of a format file as rows of make_rules.read_rows, with their line numbers; None when the text is
    damaged (one fault "file"). Version 2 rows also hold the four foreign player values, and their reader rules
    (season_rules.c: comp_file na only in version 2 and only as a nation rules row, one for a nation and season).
    Version 3 rows also hold record and form, which are empty in a row that is not of a created competition."""
    lines = text.split("\n")
    if not text.endswith("\n"):
        faults.add(len(lines), "-", "file", "the last line has no line break")
        return None
    lines = [ln[:-1] if ln.endswith("\r") else ln for ln in lines[:-1]]
    m = re.fullmatch(r"#bosman-formats\t([123])\t(\d+)", lines[0] if lines else "")
    if not m:
        faults.add(1, "-", "file", "line 1 is not #bosman-formats, the version 1, 2 or 3 and the row count")
        return None
    version = int(m.group(1))
    columns = make_rules.OUT_COLUMNS + (FOREIGN_COLUMNS if version >= 2 else []) + \
        (USER_COLUMNS if version >= 3 else [])
    if len(lines) < 2 or lines[1].split("\t") != columns:
        faults.add(2, "-", "file", f"line 2 is not the columns of version {version}")
        return None
    want = int(m.group(2))
    out, at = [], {}
    for n, ln in enumerate(lines[2:], start=3):
        cells = ln.split("\t")
        # The rules and the line numbers of the game's reader (season_rules.c parse and season_rules_formats_apply).
        if len(out) == want:
            faults.add(n, "-", "file", "more rows than line 1 says")
            return None
        if len(cells) != len(columns):
            faults.add(n, "-", "file", "a wrong number of columns")
            return None
        c = dict(zip(columns, cells))
        r = dict(c)
        season = count_value(c["season"])
        if not c["id"] or season is None or not make_rules.FIRST_SEASON <= season <= make_rules.LAST_SEASON:
            faults.add(n, "-", "file", "a bad id or season")
            return None
        if not (c["tier"][:1].isdigit() and count_value(c["tier"]) is not None) and c["tier"] not in TIER_WORDS:
            faults.add(n, "-", "file", "a bad tier")
            return None
        if any(count_value(c[k]) is None for k in make_rules.COUNTS):
            faults.add(n, "-", "file", "a bad count")
            return None
        r["season"] = season
        r["tier"] = int(c["tier"]) if c["tier"].isdigit() else c["tier"]
        for k in make_rules.COUNTS:
            r[k] = int(c[k]) if c[k].isdigit() else c[k]
        for k in FOREIGN_COLUMNS:
            r[k] = foreign_value(c[k]) if version >= 2 else "na"
        for k in USER_COLUMNS:
            r[k] = c[k] if version >= 3 else ""
        r["line"] = n
        out.append(r)
    if len(out) != want:
        faults.add(3 + len(out), "-", "file", "fewer rows than line 1 says")
        return None
    for r in out:
        if r["id"] in at:
            faults.add(r["line"], "-", "file", f"the id {r['id']} is in two rows")
            return None
        at[r["id"]] = r["line"]
    seen = set()
    for r in out:
        r["user"] = version >= 3 and is_user(r["comp_file"])
        if version >= 3 and not r["user"] and (r["record"] or r["form"]):
            faults.add(r["line"], "-", "file", "record and form are empty in a row of a built-in competition and in a "
                       "nation row")
            return None
        if r["comp_file"] == "na" and version < 2:
            faults.add(r["line"], "-", "file", "comp_file na (the rules of a nation) needs a format file of version 2")
            return None
        why = nation_fault(r)
        if why:
            faults.add(r["line"], "-", "file", why)
            return None
    for r in out:
        if r["comp_file"] == "na":
            if (r["nation"], r["season"]) in seen:
                faults.add(r["line"], "-", "file", f"two nation rows of {r['nation']} in {r['season']}")
                return None
            seen.add((r["nation"], r["season"]))
    return out


# season_rules.c count_of and tier_of: the words of a count, and the words of a tier other than a number.
COUNT_WORDS = ("na", "unknown", "not_held", "see_each", "as_cl", "text")
TIER_WORDS = ("cup", "super_cup", "na", "state_1", "international", "national_teams", "world", "nation")
MAX_COUNT = 100000


def count_value(text):
    """The value of a count as season_rules.c count_of reads it: a number from 0 to MAX_COUNT, -1 for a count word, or
    None for a bad count."""
    if text[:1].isdigit():
        if not text.isascii() or not text.isdigit() or int(text) > MAX_COUNT:
            return None
        return int(text)
    return -1 if text in COUNT_WORDS else None


_CAPS = []


def CAPS_OF():
    if not _CAPS:
        sys.path.insert(0, os.path.join(ROOT, "tools", "recomp"))
        import league_sizes  # noqa: E402
        _CAPS.append(dict(league_sizes.CAPS))
    return _CAPS[0]


def check_rows(frows, year, table, faults, db=None):
    """The checks of G4 on the rows of a file (file_rows) for a game from year: see the comment above."""
    comp_of = {r["line"]: "na:" + r["nation"] if r["comp_file"] == "na" else ";".join(sorted(r["comp_file"].split(";")))
               for r in frows}
    counting = []
    for r in frows:
        # A row before the year counts from the year when it is the latest of its competition at or before the year.
        if r["season"] < year and any(comp_of[x["line"]] == comp_of[r["line"]] and r["season"] < x["season"] <= year
                                      for x in frows):
            continue
        counting.append(r)
    for k, r in enumerate(counting):
        if r["comp_file"].startswith("new_") or r.get("user"):
            continue
        if r["comp_file"] == "na":
            # A nation row (G5): the game holds foreign player rules for the nations of season_nation_table.c.
            if r["nation"] not in encode_rules.KEY_NATIONS:
                faults.add(r["line"], r["id"], "nation", f"the game holds no foreign player rules for the nation "
                           f"{r['nation']}")
                continue
            n = r["nation"]
            if isinstance(r["squad_foreign"], int) and n not in SQUAD_FOREIGN:
                faults.add(r["line"], r["id"], "kind", f"squad_foreign: the game's match squad rule of {n} holds no "
                           "foreign player limit")
            if isinstance(r["squad_non_eu"], int) and n not in SQUAD_NON_EU | SQUAD_FOREIGN:
                faults.add(r["line"], r["id"], "kind", f"squad_non_eu: the game's match squad rule of {n} holds no limit")
            continue
        season = max(r["season"], year)
        # The rows of a competition and season are its stages: the nth against the nth row of the table's season.
        nth = sum(1 for x in counting[:k] if max(x["season"], year) == season and x["comp_file"] == r["comp_file"])
        files = r["comp_file"].split(";")
        for f in files:
            t = table.structure_row(f, season, year, nth)
            if t is None:
                continue
            if str(r["tier"]) != str(t["tier"]):
                faults.add(r["line"], r["id"], "tier", f"tier {r['tier']}, but the game plays {f} at tier {t['tier']}")
            if len(files) > 1 or f not in table.league_files or t["id"] not in table.facts:
                continue
            tf = table.facts[t["id"]]
            clubs = r["clubs"]
            cap = CAPS_OF().get(f, 0)
            if isinstance(clubs, int) and clubs < 2:
                faults.add(r["line"], r["id"], "size", f"{clubs} club{'' if clubs == 1 else 's'}: a league needs 2 or more")
            if isinstance(clubs, int) and cap and clubs > cap:
                faults.add(r["line"], r["id"], "cap", f"{clubs} club{'' if clubs == 1 else 's'}, more than the {cap} that {f} holds")
            key = table.row_key(r, f, season)
            if key is None:
                faults.add(r["line"], r["id"], "text", f"the play-off text of {f} is not one that the game reads")
            elif not same(key, tf["key"]):
                faults.add(r["line"], r["id"], "shape", f"its shape {key} is not the shape {tf['key']} that the game "
                           f"plays from {t['season']} (row {t['id']})")
            if isinstance(clubs, int):
                direct = sum(v for v in (r["up"], r["down"]) if isinstance(v, int))
                if direct > clubs or tf["up_last"] > clubs or \
                        (tf["exact"] and direct + tf["up_n"] + tf["down_n"] > clubs):
                    faults.add(r["line"], r["id"], "places", f"{clubs} club{'' if clubs == 1 else 's'} cannot hold the promotion and relegation "
                               f"places of {f}")
                if tf["zones"] and clubs != tf["zones"]:
                    faults.add(r["line"], r["id"], "zones", f"{clubs} club{'' if clubs == 1 else 's'}, but {f} plays zones of {tf['zones']}")
                if tf["split"] and clubs > tf["split"]:
                    faults.add(r["line"], r["id"], "split", f"{clubs} club{'' if clubs == 1 else 's'}, but the split of {f} holds {tf['split']}")


    check_user([r for r in counting if r.get("user")], year, table, faults, db)


def nation_top_tier(table, nation, first, last):
    """season_rules.c season_rules_nation_top_tier: the largest tier of the table's own league rows of the nation in
    force in a season from first to last (0 when none), -1 when the table holds no league row or no nation rules row
    of the nation."""
    rows = [r for r in table.rows if r["nation"] == nation and isinstance(r["tier"], int) and
            r["comp_file"] not in ("na", "new")]
    rules = any(r["nation"] == nation and r["comp_file"] == "na" and r["comp"] == "nation rules" for r in table.rows)
    if not rows or not rules:      # a confederation (UEFA, CONCACAF) has numbered competitions but no nation rules
        return -1
    top = 0
    for b in rows:
        if b["season"] > last:
            continue
        if b["season"] < first and any(x["comp_file"] == b["comp_file"] and b["season"] < x["season"] <= first
                                       for x in table.rows):
            continue
        top = max(top, b["tier"])
    return top


def cp1252(text):
    """season_format_db.c season_format_cp1252: the bytes in code page 1252, or None (the five bytes that 1252 does
    not define included)."""
    try:
        return text.encode("cp1252")
    except UnicodeEncodeError:
        return None


def fold(b):
    """A to Z as a to z (set_key_ids compares with _stricmp of the C locale)."""
    return bytes(c + 32 if 65 <= c <= 90 else c for c in b)


def read_database(folder):
    """season_format_db.c season_format_db_read: the nation names, the club comp count, the nation comp records
    (place, nation, name) and the clubs (name, division +0x57, tag +0x60) of a database folder."""
    index = open(os.path.join(folder, "index.dat"), "rb").read()
    entries = {}
    for at in range(8, len(index) - 66, 67):
        tid, count, offset = struct.unpack_from("<iii", index, at + 51)
        entries.setdefault(tid, (index[at:at + 51].split(b"\0")[0].decode("latin-1"), count, offset))

    def table(tid, size):
        name, count, offset = entries[tid]
        data = open(os.path.join(folder, name), "rb").read()
        if count < 0 or offset < 0 or offset + count * size > len(data):
            raise ValueError(f"{name} is shorter than index.dat says")
        return [data[offset + i * size:offset + (i + 1) * size] for i in range(count)]

    def name(rec):
        return rec[4:55].split(b"\0")[0]

    nations = [name(r) for r in table(4, 290)]
    club_comps = len(table(12, 107))
    records = [(club_comps + i, struct.unpack_from("<i", r, 0x5d)[0], name(r)) for i, r in enumerate(table(16, 107))]
    clubs = [(name(r), struct.unpack_from("<i", r, 0x57)[0], struct.unpack_from("<i", r, 0x60)[0])
             for r in table(0, 581)]
    return {"nations": nations, "club_comps": club_comps, "records": records, "clubs": clubs, "refused": []}


def check_user(urows, year, table, faults, db):
    """The checks of the rows of created competitions that count (version 3, G6-2), as season_format_check.c
    check_user: codes user, size and cap, and with a database name and record."""
    def add(r, code, text):
        faults.add(r["line"], r["id"], code, text)

    def league(r):
        return isinstance(r["tier"], int)

    def season(r):
        return max(r["season"], year)

    ok = [bool(USER_KEY.fullmatch(r["comp_file"])) for r in urows]
    to, first = [], []
    for k, r in enumerate(urows):
        later = [season(x) - 1 for j, x in enumerate(urows) if ok[j] and ok[k] and x["comp_file"] == r["comp_file"]
                 and season(x) > season(r)]
        to.append(min(later + [make_rules.LAST_SEASON]))
        first.append(min([j for j, x in enumerate(urows) if ok[j] and ok[k] and x["comp_file"] == r["comp_file"]] +
                         [k]))
    place = [-1] * len(urows)
    keys = 0
    for k, r in enumerate(urows):
        if not ok[k]:
            add(r, "user", f"comp_file {r['comp_file']}: a created competition is named by one key")
            continue
        f = urows[first[k]]
        if first[k] == k:
            keys += 1
            if keys > USER_MAX:
                add(r, "user", f"a file holds at most {USER_MAX} created competitions")
                continue
        if nation_top_tier(table, r["nation"], make_rules.FIRST_SEASON, make_rules.LAST_SEASON) < 0:
            add(r, "user", f"the rules table holds no nation rules and league of the nation {r['nation']}")
        elif league(r):
            top = nation_top_tier(table, r["nation"], season(r), to[k])
            if r["tier"] <= top:
                add(r, "user", f"tier {r['tier']}: a created league plays below every league of {r['nation']}")
        if not league(r) and r["tier"] != "cup":
            add(r, "user", f"tier {r['tier']}: a created competition is a cup or a league")
        elif first[k] != k and league(f) != league(r) and (league(f) or f["tier"] == "cup"):
            add(r, "user", f"{r['comp_file']} stays a cup or a league")
        if any(ok[j] and season(urows[j]) == season(r) and urows[j]["comp_file"] == r["comp_file"] for j in range(k)):
            add(r, "user", f"{r['comp_file']} has two rows in {season(r)}")
        if not r["record"]:
            add(r, "user", "a created competition names its record")
        elif first[k] != k and f["record"] != r["record"]:
            add(r, "user", f"record {r['record']}: every row of a created competition names one record")
        if league(r):
            plain = r["up"] in (0, "na") and r["down"] in (0, "na") and r["playoffs"] in ("na", "none") and \
                r["split"] in ("na", "none")
            if not plain:
                add(r, "user", "a created league has no promotion, relegation, play-off or split")
            clubs = r["clubs"]
            if isinstance(clubs, int) and clubs < 2:
                add(r, "size", f"{clubs} club{'' if clubs == 1 else 's'}: a league needs 2 or more")
            elif isinstance(clubs, int) and clubs > USER_LEAGUE_CAP:
                add(r, "cap", f"{clubs} clubs, more than the {USER_LEAGUE_CAP} that a created league holds")
            elif not isinstance(clubs, int) and clubs != "not_held":
                add(r, "user", f"clubs {clubs}: a created league gives its clubs as a number, or not_held")
            for j in range(k):
                q = urows[j]
                if ok[j] and q["comp_file"] != r["comp_file"] and league(q) and q["tier"] == r["tier"] and \
                        q["nation"] == r["nation"] and season(q) <= to[k] and season(r) <= to[j]:
                    add(r, "user", f"tier {r['tier']}: the created league {q['comp_file']} plays at that tier")
                    break
        if db is None:
            continue
        rec = cp1252(r["record"]) if r["record"] else None
        if first[k] == k:
            if rec is not None and fold(rec) in {fold(x) for x in db["refused"]}:
                add(r, "name", f"record {r['record']}: the game finds a competition of its own by that name")
            nat = cp1252(r["nation"])
            nation = db["nations"].index(nat) if nat is not None and nat in db["nations"] else -1
            found = [p for p, n, nm in db["records"] if rec is not None and nation >= 0 and n == nation and nm == rec]
            if r["record"] and not found:
                add(r, "record", f"the database holds no competition record {r['record']} of {r['nation']}")
            elif len(found) > 1:
                add(r, "record", f"the database holds {len(found)} competition records {r['record']}")
            elif found:
                place[k] = found[0]
                for j in range(k):
                    if first[j] == j and place[j] == found[0]:
                        add(r, "record", f"record {r['record']} is the record of {urows[j]['comp_file']} too")
                        place[k] = -1
                        break
            if place[k] >= 0 and league(r):
                total = db["club_comps"] + len(db["records"])
                for cn, div, tag in db["clubs"]:
                    if div == place[k] and 0 <= tag < total and tag != place[k]:
                        add(r, "record", f"a club of {r['record']} is also in the division of record {tag}")
                        break
        else:
            place[k] = place[first[k]]
        if place[k] >= 0 and league(r) and league(f) and isinstance(r["clubs"], int):
            have = sum(1 for cn, div, tag in db["clubs"] if div == place[k])
            if have < r["clubs"]:
                add(r, "record", f"{r['clubs']} clubs, but the database holds {have} of record {r['record']}")


def check_file(text, year, table=None, db=None):
    """The faults of a format file for a game from year: a list of (line, id, code, text). db (read_database, with
    its refused names) adds the checks name and record of created competitions."""
    table = Table() if table is None else table
    faults = Faults()
    frows = file_rows(text, faults)
    if frows is not None:
        check_rows(frows, year, table, faults, db)
    return faults.items


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--open", action="store_true")
    ap.add_argument("--nations", default="")
    ap.add_argument("--slice", type=int)
    ap.add_argument("--shapes-c", help="write the C table of the game's format checker (Bosman Editor G4)")
    ap.add_argument("--check-file", help="check a format file as the game's checker does (with --year)")
    ap.add_argument("--year", type=int)
    ap.add_argument("--database", help="with --check-file: the database folder of created competitions' records")
    ap.add_argument("--names", help="with --database: a file of the names a created record may not have, one a line")
    a = ap.parse_args(argv)
    if a.shapes_c:
        text = shapes_c()
        os.makedirs(os.path.dirname(os.path.abspath(a.shapes_c)), exist_ok=True)
        tmp = a.shapes_c + ".tmp"
        with open(tmp, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        os.replace(tmp, a.shapes_c)
        return 0
    if a.check_file:
        if a.year is None:
            ap.error("--check-file needs --year")
        db = None
        if a.database:
            db = read_database(a.database)
            if a.names:
                with open(a.names, encoding="utf-8") as f:
                    db["refused"] = [b for b in (cp1252(x.rstrip("\r\n")) for x in f if x.strip("\r\n"))
                                     if b is not None]
        with open(a.check_file, encoding="utf-8", newline="") as f:
            faults = check_file(f.read(), a.year, db=db)
        print("#bosman-format-check\t1")
        for line, rid, code, text in faults:
            print(f"fault\t{line}\t{rid}\t{code}\t{text}")
        print(f"result\t{'refused' if faults else 'pass'}\t{len(faults)}")
        return 1 if faults else 0
    if not (a.out or a.check or a.open):
        ap.error("give --out, --check or --open")
    table = format_rows()
    for t in table:
        s, p = parse_key(t["shape"])
        if s.split(":")[0] not in STRUCTURES or set(p) - PIECES:
            fail(f"row {t['row']}: shape {t['shape']!r} has a word that season_shape.h does not give")
    nations = nation_of_rows(a.nations.split(",")) if a.nations else None
    if nations:
        table = [t for t in table if t["nation"] in nations or any(n in t["nation"] for n in nations)]
    if a.check:
        items = read_items()
        print(f"make_format_table.py: {len(table)} format rows, {len(items)} items, "
              f"{sum(1 for t in table if t['status'] == 'open')} open rows")
    if a.open:
        for t in table:
            if t["status"] == "open" and (a.slice is None or str(a.slice) in t["slice"].split(",")):
                print(f"{t['item']}\tslice {t['slice']}\t{t['season']}/{(t['season'] + 1) % 100:02d}\t{t['nation']}\t"
                      f"{t['comp_file']}\t{t['shape']}")
    if a.out:
        os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
        with open(a.out, "w", encoding="utf-8", newline="\n") as f:
            f.write("\t".join(OUT_COLUMNS) + "\n")
            for t in table:
                f.write("\t".join(str(t[c]) for c in OUT_COLUMNS) + "\n")
        print(f"make_format_table.py: {len(table)} format rows written to {a.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
