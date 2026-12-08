#!/usr/bin/env python3
"""Check the rows of the Brazilian state championships (0.7.4 slice 21c, item S17).

The format: docs/research/2026-12-02-brazil-states-rows.md. The files: docs/research/bra-states/<uf>-rows.tsv and
<uf>-stages.tsv, one pair a state.

Usage:
    check_bra_states.py [uf ...]        check these states (default: every state that has a file)
    check_bra_states.py --self-test     the checks of this script
    check_bra_states.py --counts        rows done and open a state
    check_bra_states.py --new uf        write the two files of a state with its 26 rows open
Exit 0: no fault.
"""
import csv
import os
import re
import unicodedata
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.join(HERE, "..", "..")
FOLDER = os.path.join(REPO, "docs", "research", "bra-states")
RULES = os.path.join(REPO, "docs", "research", "rules-0.6.0", "bra.tsv")

LAST_YEAR = 2027          # the last real season of the slice (2026/27)
# state: its competition in the rules table (comp_file, the first word of comp)
STATES = {
    "sp": ("bra_reg_sp", "Paulista"), "rj": ("bra_reg_rio", "Carioca"), "mg": ("bra_reg_minas_gerais", "Mineiro"),
    "rs": ("bra_reg_gaucho", "Gaúcho"), "pr": ("bra_reg_parana", "Paranaense"), "ba": ("bra_reg_bahia", "Baiano"),
    "pe": ("bra_reg_pern", "Pernambucano"), "ce": ("bra_reg_northeast", "Cearense"),
}
# The other 16 states, researched for 0.8.3 (issue 191). make_bra_formats.py reads ALL_STATES, so their rows reach the
# game (season_bra_champ.c STATE lists all 24).
MORE_STATES = {
    "sc": ("bra_reg_santa", "Catarinense"), "mt": ("bra_reg_central", "Mato-Grossense"),
    "go": ("bra_reg_goias", "Goiano"), "pa": ("bra_reg_north", "Paraense"), "rn": ("new", "Potiguar"),
    "pb": ("new", "Paraibano"), "al": ("new", "Alagoano"), "se": ("new", "Sergipano"), "ma": ("new", "Maranhense"),
    "am": ("new", "Amazonense"), "pi": ("new", "Piauiense"), "ac": ("new", "Acriano"), "df": ("new", "Brasiliense"),
    "es": ("new", "Capixaba"), "ms": ("new", "Sul-Mato-Grossense"), "to": ("new", "Tocantinense"),
}
ALL_STATES = {**STATES, **MORE_STATES}
ROW_COLUMNS = ["row", "year", "clubs", "status", "reason", "champion", "down", "matches", "src", "note"]
STAGE_COLUMNS = ["year", "stage", "kind", "from", "groups", "in", "out", "carry", "bonus", "legs", "pair", "home",
                 "level", "rank", "when", "ev"]
GROUP_COLUMNS = ["year", "stage", "group", "clubs"]      # <uf>-groups.tsv (0.8.3): the groups that the page names
STATUS = ("done", "level", "part", "open")
KINDS = ("table", "ties")
PAIR = ("listed", "best")
HOME = ("better", "second", "first", "lot", "neutral")
LEVEL = ("better", "pens", "et-pens", "et-better", "away-pens", "away-better", "usual")
CLUBS_MAX, GROUPS_MAX, STAGES_MAX, TIES_MAX = 24, 6, 10, 8
ID = re.compile(r"[A-Z][A-Z0-9]{0,3}\Z")
REF = re.compile(r"([A-Z][A-Z0-9]{0,3}(?:\+[A-Z][A-Z0-9]{0,3})*|\*|@)\.(?:(w|l)(\d+)|([a-f])(\d+)|(\d+)|r(\d)\.(\d+)|(next)|(last)([1-9]\d*)?)\Z")
RANGE = re.compile(r"(.*?)(\d+)-(\d+)\Z")


class Fault(Exception):
    pass


def expand(text):
    """The references of a list: "A.1-4" is A.1, A.2, A.3, A.4."""
    out = []
    for part in text.split(","):
        part = part.strip()
        m = RANGE.match(part)
        if m and m.group(1).rstrip()[-1:] in ".abcdefwl":
            a, b = int(m.group(2)), int(m.group(3))
            if b <= a:
                raise Fault(f"range {part}")
            out += [f"{m.group(1)}{i}" for i in range(a, b + 1)]
        elif part:
            out.append(part)
    return out


def group_sizes(text):
    if not re.match(r"\d+(\+\d+)*\Z", text):
        raise Fault(f"groups {text!r}")
    return [int(x) for x in text.split("+")]


def check_ref(ref, stages, clubs):
    m = REF.match(ref)
    if not m:
        raise Fault(f"reference {ref!r}")
    name = m.group(1)
    if name == "@":
        if not m.group(6) or not 1 <= int(m.group(6)) <= clubs:
            raise Fault(f"{ref}: '@' takes the number of a club of the field")
        return
    if "+" in name:
        names = name.split("+")
        if any(x not in stages or stages[x]["kind"] != "table" for x in names) or len(set(names)) < len(names):
            raise Fault(f"{ref}: the sum of earlier table stages")
        if not (m.group(6) or m.group(10)):
            raise Fault(f"{ref}: a sum takes a place or last")
        return
    if name == "*":
        if m.group(6):
            if not 1 <= int(m.group(6)) <= clubs:
                raise Fault(f"{ref}: no such place")
        elif not (m.group(9) or m.group(10)):
            raise Fault(f"{ref}: '*' takes a place, next or last")
        if not any(s["kind"] == "table" for s in stages.values()):
            raise Fault(f"{ref}: no table before it")
        return
    s = stages.get(name)
    if not s:
        raise Fault(f"{ref}: no earlier stage {name}")
    if s["kind"] == "ties":
        if not m.group(2) or not 1 <= int(m.group(3)) <= s["n"] // 2:
            raise Fault(f"{ref}: a ties stage takes w<tie> or l<tie>")
        return
    g = s["sizes"]
    if m.group(4):
        k = ord(m.group(4)) - 97
        if k >= len(g) or not 1 <= int(m.group(5)) <= g[k]:
            raise Fault(f"{ref}: no such group place")
    elif m.group(6):
        if not 1 <= int(m.group(6)) <= s["n"]:
            raise Fault(f"{ref}: no such place")
    elif m.group(7):
        if len(g) < 2 or not 1 <= int(m.group(7)) <= max(g) or not 1 <= int(m.group(8)) <= len(g):
            raise Fault(f"{ref}: rP.K is the K-th best of the clubs placed P of the groups")
    elif m.group(10) or m.group(9):
        if m.group(9):
            raise Fault(f"{ref}: next only with '*'")
    else:
        raise Fault(f"{ref}: w and l only with a ties stage")


def meetings(text, name):
    if not re.match(r"[0-4]\Z", text):
        raise Fault(f"{name} {text!r}")
    return int(text)


def stage_fields(s, stages, clubs):
    """Checks one stage against the earlier ones, returns its matches (least, most)."""
    if not ID.match(s["stage"]) or s["stage"] in stages:
        raise Fault("stage id")
    if s["kind"] not in KINDS:
        raise Fault(f"kind {s['kind']!r}")
    if not s["ev"].strip():
        raise Fault("ev is empty")
    if s["from"] == "all":
        n, refs = clubs, []
    else:
        refs = expand(s["from"])
        n = len(refs)
        if len(set(r for r in refs if r != "*.next")) + refs.count("*.next") != n:
            raise Fault("a reference twice in from")
        for r in refs:
            check_ref(r, stages, clubs)
    s["n"] = n
    s["rank"] = s["rank"] or "-"
    if s["rank"].endswith("^"):
        x = stages.get(s["rank"][:-1])
        if not x or x["kind"] != "table":
            raise Fault(f"rank {s['rank']!r}: an earlier table stage")
    elif s["rank"] not in ("-", "*") and any(x not in stages for x in s["rank"].split("+")):
        raise Fault(f"rank {s['rank']!r}")
    if s["when"] != "-":
        m = re.match(r"(\S+?)(!=|==)(\S+)\Z", s["when"])
        for x in re.findall(r"([A-Z][A-Z0-9]*)\.", s["when"]):
            if x in stages and stages[x]["when"] != "-":
                raise Fault(f"when {s['when']}: a stage with a condition of its own")
        if not m:
            raise Fault(f"when {s['when']!r}")
        check_ref(m.group(1), stages, clubs)
        check_ref(m.group(3), stages, clubs)
    if s["kind"] == "table":
        g = s["sizes"] = group_sizes(s["groups"])
        if sum(g) != n or len(g) > GROUPS_MAX or not 2 <= n <= CLUBS_MAX or min(g) < 2:
            raise Fault(f"groups {s['groups']} of {n} clubs")
        a, b = meetings(s["in"], "in"), meetings(s["out"], "out")
        if not a and not b or len(g) == 1 and b:
            raise Fault("in and out")
        if s["carry"] not in ("-", "all") and any(x not in stages for x in s["carry"].split("+")):
            raise Fault(f"carry {s['carry']!r}")
        if s["bonus"] != "-":
            for x in s["bonus"].split(","):
                m = re.match(r"(\S+):(\d)\Z", x.strip())
                if not m:
                    raise Fault(f"bonus {s['bonus']!r}")
                check_ref(m.group(1), stages, clubs)
        for k in ("legs", "pair", "home", "level"):
            if s[k] != "-":
                raise Fault(f"{k} is for ties")
        inside = sum(x * (x - 1) // 2 for x in g) * a
        across = sum(g[i] * g[j] for i in range(len(g)) for j in range(i)) * b
        m = inside + across
        return (0 if s["when"] != "-" else m), m
    for k in ("groups", "in", "out", "carry", "bonus"):
        if s[k] != "-":
            raise Fault(f"{k} is for a table")
    if n % 2 or not 2 <= n <= 2 * TIES_MAX or s["from"] == "all" and n > 16:
        raise Fault(f"{n} clubs in ties")
    for k, v in (("legs", ("1", "2")), ("pair", PAIR), ("home", HOME), ("level", LEVEL)):
        if s[k] not in v:
            raise Fault(f"{k} {s[k]!r}")
    if s["legs"] == "2" and s["home"] == "neutral":
        raise Fault("neutral with two legs")
    if s["legs"] == "1" and s["home"] == "second":
        raise Fault("second with one leg")
    if s["legs"] == "1" and s["level"].startswith("away"):
        raise Fault("away goals with one leg")
    m = n // 2 * int(s["legs"])
    return (0 if s["when"] != "-" else m), m


def check_row(r, stages_in):
    """The faults of one row."""
    faults = []
    if r["status"] not in STATUS:
        return [f"status {r['status']!r}"]
    if r["status"] == "open":
        if not r["reason"].strip() or r["reason"] == "-":
            faults.append("open with no reason")
        if stages_in:
            faults.append("an open row has no stages (put what you read in the note)")
        return faults
    if not re.search(r"https?://", r["src"]):
        faults.append("no source")
    if not stages_in:
        return faults + ["no stages"]
    if len(stages_in) > STAGES_MAX:
        faults.append("too many stages")
    if not r["clubs"].isdigit() or not 4 <= int(r["clubs"]) <= CLUBS_MAX:
        return faults + [f"clubs {r['clubs']!r}"]
    clubs, stages, low, high, field = int(r["clubs"]), {}, 0, 0, []
    usual = 0
    for k, s in enumerate(stages_in):
        try:
            if k == 0 and s["kind"] != "table":
                raise Fault("the first stage is a table")
            field += [x for x in expand(s["from"]) if x.startswith("@")] if s["from"] != "all" else []
            a, b = stage_fields(s, stages, clubs)
            low, high = low + a, high + b
            stages[s["stage"]] = s
            usual |= s["level"] == "usual"
        except Fault as e:
            faults.append(f"stage {s['stage']}: {e}")
            return faults
    if stages_in[0]["from"] != "all" and sorted(field) != sorted(f"@.{i + 1}" for i in range(clubs)):
        faults.append("each club of the field enters once ('@.1' to '@.<clubs>')")
    for s in stages.values():
        for x in s["rank"].rstrip("^").split("+"):
            if x in stages and stages[x]["when"] != "-":
                faults.append(f"stage {s['stage']}: rank {s['rank']} counts a stage with a condition")
    for name, text, most in (("champion", r["champion"], 2), ("down", r["down"], 8)):
        if len(expand(text)) > most:
            faults.append(f"{name}: more than {most}")
    for s in stages.values():
        if s["bonus"] != "-" and len(s["bonus"].split(",")) > 4:
            faults.append(f"stage {s['stage']}: more than 4 bonus points")
    if r["status"] == "part" and "left out:" not in r["note"]:
        faults.append("note: 'left out:' and the side stage that the row does not have")
    if usual and r["status"] == "done":
        faults.append("a tie of level 'usual': the row is level")
    if r["status"] == "level" and ("level rule not proved" if usual else "not proved:") not in r["note"]:
        faults.append("note: 'level rule not proved' and the ties, or 'not proved:' and what else")
    try:
        for ref in expand(r["champion"]):
            check_ref(ref, stages, clubs)
        if r["champion"] in ("", "-"):
            faults.append("champion")
        if r["down"] != "-":
            for ref in expand(r["down"]):
                check_ref(ref, stages, clubs)
    except Fault as e:
        faults.append(str(e))
    if not r["matches"].isdigit():
        faults.append("matches: the matches that the page lists")
    elif not low <= int(r["matches"]) <= high and "matches:" not in r["note"]:
        faults.append(f"the stages give {low} to {high} matches, the page {r['matches']} (explain: 'matches: ...')")
    return faults


def read(path, columns):
    with open(path, encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE))
    for i, r in enumerate(rows):
        if list(r) != columns or None in r.values():
            raise SystemExit(f"{os.path.basename(path)}:{i + 2}: columns {list(r)}, want {columns}")
    return rows


def rules_rows(uf):
    file, word = ALL_STATES[uf]
    with open(RULES, encoding="utf-8", newline="") as f:
        return [r for r in csv.DictReader(f, delimiter="\t") if r["comp_file"] == file and
                r["comp"] == f"{word} state championship" and int(r["real_season"]) <= LAST_YEAR]


# Words that say what kind of club it is, not which: left out when a name of the page meets a name of the game.
NAME_STOP = {"ec", "fc", "sc", "ac", "cr", "ce", "se", "ad", "aa", "ca", "cs", "ff", "esporte", "clube", "club",
             "futebol", "sport", "sociedade", "esportiva", "associacao", "atletica", "de", "do", "da", "dos", "das", "e"}


def name_key(text):
    """A club name as the game compares it (season_bra_form_name_group): ASCII, lower case, the words of NAME_STOP and a
    state code in brackets left out, the words joined by one space."""
    t = unicodedata.normalize("NFKD", text).encode("ascii", "ignore").decode().lower()
    t = re.sub(r"\([a-z]{2}\)", " ", t)
    return " ".join(w for w in re.findall(r"[a-z0-9]+", t) if w not in NAME_STOP)


def groups_of(uf):
    """{year: [line]} of <uf>-groups.tsv, or {} when the state has none."""
    path = os.path.join(FOLDER, f"{uf}-groups.tsv")
    out = {}
    for g in read(path, GROUP_COLUMNS) if os.path.exists(path) else []:
        out.setdefault(g["year"], []).append(g)
    return out


def check_groups(r, stages_in, lines):
    """The faults of the named groups of a row: the first stage, a table of all clubs in groups; each group once, at most
    its size of names, each name once in the row (by its key)."""
    if not lines:
        return []
    if r["status"] == "open":
        return ["an open row has no named groups"]
    a = stages_in[0] if stages_in else None
    if not a or a["kind"] != "table" or a["from"] != "all" or "+" not in a["groups"]:
        return ["named groups: the first stage must be a table of all clubs in groups"]
    sizes, seen, keys, faults = group_sizes(a["groups"]), set(), set(), []
    for g in lines:
        if g["stage"] != a["stage"] or len(g["group"]) != 1 or not "a" <= g["group"] < chr(97 + len(sizes)) or g["group"] in seen:
            faults.append(f"named groups: stage {g['stage']} group {g['group']!r}")
            continue
        seen.add(g["group"])
        names = [x.strip() for x in g["clubs"].split(";")]
        if not all(names) or len(names) > sizes[ord(g["group"]) - 97]:
            faults.append(f"named groups: group {g['group']}: {len(names)} names for {sizes[ord(g['group']) - 97]} places")
        for x in names:
            k = name_key(x)
            if not k or k in keys:
                faults.append(f"named groups: name {x!r} (key {k!r}) is empty or twice")
            keys.add(k)
    if "groups named" not in r["note"]:
        faults.append("note: 'groups named by the page' and its rule, if any")
    return faults


def check_state(uf):
    rows = read(os.path.join(FOLDER, f"{uf}-rows.tsv"), ROW_COLUMNS)
    stages = read(os.path.join(FOLDER, f"{uf}-stages.tsv"), STAGE_COLUMNS)
    named = groups_of(uf)
    faults = []
    want = {r["id"]: r for r in rules_rows(uf)}
    if [r["row"] for r in rows] != list(want):
        faults.append(f"{uf}: the rows are not {list(want)[0]} to {list(want)[-1]} in order")
    years = {r["year"] for r in rows}
    for y in named:
        if y not in years:
            faults.append(f"{uf} {y}: named groups of a year with no row")
    for s in stages:
        if s["year"] not in years:
            faults.append(f"{uf} {s['year']}: a stage of a year with no row")
    for r in rows:
        w = want.get(r["row"])
        if w and w["real_season"] != r["year"]:
            faults.append(f"{uf} {r['year']}: {r['row']} is {w['real_season']}")
        faults += [f"{uf} {r['year']}: {x}" for x in check_row(r, [dict(s) for s in stages if s["year"] == r["year"]])]
        faults += [f"{uf} {r['year']}: {x}" for x in check_groups(r, [s for s in stages if s["year"] == r["year"]],
                                                                     named.get(r["year"], []))]
        if w and r["status"] != "open":
            down = len(expand(r["down"])) if r["down"] != "-" else 0
            if w["clubs"] != "unknown" and w["clubs"] != r["clubs"] and "clubs:" not in r["note"]:
                faults.append(f"{uf} {r['year']}: {r['clubs']} clubs, the rules table has {w['clubs']} (note 'clubs: ...')")
            if w["down"] != "unknown" and w["down"] != str(down) and "down:" not in r["note"]:
                faults.append(f"{uf} {r['year']}: {down} down, the rules table has {w['down']} (note 'down: ...')")
    return rows, faults


def new_state(uf):
    os.makedirs(FOLDER, exist_ok=True)
    for name, columns in (("rows", ROW_COLUMNS), ("stages", STAGE_COLUMNS)):
        path = os.path.join(FOLDER, f"{uf}-{name}.tsv")
        if os.path.exists(path):
            raise SystemExit(f"{path} is there")
        with open(path, "w", encoding="utf-8") as f:
            f.write("\t".join(columns) + "\n")
            for r in rules_rows(uf) if name == "rows" else []:
                f.write("\t".join([r["id"], r["real_season"], r["clubs"], "open", "not read yet", "-", "-", "-", "-",
                                   "-"]) + "\n")


def self_test():
    row = dict(zip(ROW_COLUMNS, ["bra-1", "2014", "12", "done", "-", "F.w1", "A.11-12", "72", "http://x", "-"]))
    stage = lambda *v: dict(zip(STAGE_COLUMNS, v))  # noqa: E731
    a = stage("2014", "A", "table", "all", "12", "1", "0", "-", "-", "-", "-", "-", "-", "-", "-", "x")
    s = stage("2014", "S", "ties", "A.1,A.4,A.2,A.3", "-", "-", "-", "-", "-", "2", "listed", "better", "better", "A", "-", "x")
    f = stage("2014", "F", "ties", "S.w1,S.w2", "-", "-", "-", "-", "-", "2", "best", "better", "better", "A", "-", "x")
    run = lambda r, *st: check_row(dict(row, **r), [dict(x) for x in st])  # noqa: E731
    assert run({}, a, s, f) == []
    assert run({}, a, dict(s, **{"from": "A.1,A.4,A.2,A.13"}), f)
    assert run({}, a, s, dict(f, **{"from": "S.w1,S.w3"}))
    assert run({"matches": "60"}, a, s, f)
    assert run({}, a, s, dict(f, level="usual"))
    assert run({"status": "level", "note": "level rule not proved: F"}, a, s, dict(f, level="usual")) == []
    assert run({"status": "part"}, a, s, f)
    assert run({"status": "part", "note": "left out: the consolation cup"}, a, s, f) == []
    assert run({"status": "open"}, a)
    assert run({"src": "-"}, a, s, f)
    assert run({}, dict(a, groups="6+5"), s, f)
    g = dict(a, groups="6+6", out="1", **{"in": "0"})
    assert run({"matches": "42"}, g, dict(s, **{"from": "A.a1,A.b2,A.b1,A.a2"}), f) == []
    assert run({"matches": "42", "down": "A.a6,A.b6"}, g, dict(s, **{"from": "A.r1.1,A.r2.1,A.r1.2,A.r2.2"}), f) == []
    assert run({"matches": "42"}, g, dict(s, **{"from": "A.c1,A.b2,A.b1,A.a2"}), f)
    b = dict(a, stage="B")
    fin = dict(f, **{"from": "A.1,B.1", "when": "A.1!=B.1", "rank": "*"})
    assert run({"matches": "132", "champion": "F.w1", "down": "*.11-12"}, a, b, fin) == []
    assert run({"matches": "135", "down": "*.last2"}, a, b, fin)
    assert expand("A.a1-3, *.next") == ["A.a1", "A.a2", "A.a3", "*.next"]
    assert run({"matches": "42"}, g, dict(s, **{"from": "A.r1.1,A.r1.3,A.r1.2,A.r2.2"}), f)
    p, q = dict(a, groups="4", **{"from": "@.9-12"}), dict(a, stage="B", groups="10", **{"from": "@.1-8,A.1-2"})
    e = dict(s, **{"from": "B.1,B.4,B.2,B.3", "rank": "B"})
    assert run({"matches": "57", "down": "A.3-4"}, p, q, e, dict(f, rank="B")) == []
    assert run({"matches": "57", "down": "A.3-4"}, p, dict(q, **{"from": "@.1-9,A.2"}), e, f)
    assert run({"matches": "132", "champion": "F.w1", "down": "*.last0"}, a, b, fin)
    assert run({"matches": "132", "champion": "F.w1,A.1,B.1", "down": "-"}, a, b, fin)
    g2 = dict(fin, stage="G", **{"from": "A.1,B.2", "when": "F.w1!=A.1"})
    assert any("condition of its own" in x for x in run({"matches": "132", "down": "-"}, a, b, fin, g2))
    g3 = dict(f, stage="G", rank="F", **{"from": "A.1,B.2"})
    assert any("counts a stage with a condition" in x for x in run({"matches": "132", "down": "-"}, a, b, fin, g3))
    assert name_key("Rio Branco FC (AC)") == "rio branco" and name_key("São Raimundo EC") == "sao raimundo"
    gr = dict(a, groups="6+6", out="1", **{"in": "0"})
    gl = [{"year": "2014", "stage": "A", "group": "a", "clubs": "Rio Branco ; Vasco"},
          {"year": "2014", "stage": "A", "group": "b", "clubs": "Atlético"}]
    nr = dict(row, note="groups named by the page")
    assert check_groups(nr, [gr], gl) == []
    assert check_groups(dict(row), [gr], gl)
    assert check_groups(nr, [a], gl)
    assert check_groups(nr, [gr], gl + [dict(gl[1], group="c")])
    assert check_groups(nr, [gr], [dict(gl[0], clubs="Vasco ; Vasco EC")])
    print("self-test ok")


def main(argv):
    if argv == ["--self-test"]:
        self_test()
        return 0
    if len(argv) == 2 and argv[0] == "--new":
        new_state(argv[1])
        return 0
    counts = "--counts" in argv
    ufs = [a for a in argv if a != "--counts"] or [u for u in ALL_STATES if os.path.exists(os.path.join(FOLDER, f"{u}-rows.tsv"))]
    bad, total = 0, dict.fromkeys(STATUS, 0)
    for uf in ufs:
        rows, faults = check_state(uf)
        bad += len(faults)
        for x in faults:
            print(x)
        n = {k: sum(r["status"] == k for r in rows) for k in STATUS}
        for k in STATUS:
            total[k] += n[k]
        if counts or len(ufs) < 25:
            print(f"{uf}: " + ", ".join(f"{n[k]} {k}" for k in STATUS) + f", {len(faults)} faults")
    print("all: " + ", ".join(f"{total[k]} {k}" for k in STATUS) + f", {bad} faults")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
