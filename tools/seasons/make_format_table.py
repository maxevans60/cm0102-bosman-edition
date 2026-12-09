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
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, HERE)
import make_rules  # noqa: E402
import make_bra_formats  # noqa: E402
import encode_leagues  # noqa: E402
import make_cups_table  # noqa: E402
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


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument("--out")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--open", action="store_true")
    ap.add_argument("--nations", default="")
    ap.add_argument("--slice", type=int)
    a = ap.parse_args(argv)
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
