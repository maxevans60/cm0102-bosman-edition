"""Writes data/turkish/comp_eras.tsv: the Turkish name of a competition text in each season of the game.
Usage: python3 -I tools/turkish/make_eras.py <comp-real-names.tsv> <Seasons/names.tsv> <out comp_eras.tsv> [report] [comp-menu-bykey.tsv]
Inputs: the researched real Turkish names (one row per game id and era: english_name, turkish_long, turkish_short,
seasons "a-b", ..., game_id) and the names table of the game (season, file, n, long, short, abbr: the English
text that the game draws in a season). Output columns: English text, first season, last season, Turkish.
A text with two different Turkish names in one season (two competitions share the English text, such as the
Premier League of England and of Russia) gets one row per competition with its game file key (column 5): the
display finds the file of the record that holds the drawn text. A text of one Turkish has no file. A game id
with two Turkish names in one season (the two groups of Greek Super League 2) gives the k-th name to its k-th
object. OVERRIDES holds names that the research gave for the game's own two objects (single source). Rows marked unknown
are left out. The English of names.tsv is never changed: the table only says how it is shown (rule Q152)."""
import csv, sys, collections

real, names, out = sys.argv[1:4]
report = sys.argv[4] if len(sys.argv) > 4 else None
menu = sys.argv[5] if len(sys.argv) > 5 else None
objects = {}                                  # (season, file) -> [(long, short) of object 0, 1, ...]
for line in open(names, encoding="cp1252"):
    p = line.rstrip("\n").split("\t")
    if len(p) >= 5 and p[0].isdigit():
        objects.setdefault((int(p[0]), p[1]), {})[int(p[2])] = (p[3], p[4])
# Regionalliga Nord and Sud, 2001 to 2007: the game draws one text for each group, the research row says
# "Regionalliga". One source only (eras-answers.md of slice 3): Almanya Regionalliga Kuzey and Guney.
OVERRIDES = {"ger_regional": (2001, 2007, {0: "Almanya Regionalliga Kuzey", 1: "Almanya Regionalliga G\u00fcney"})}
shown = collections.defaultdict(set)         # (English text, season) -> {(Turkish, game id)}
wrong_english = []
by_id = collections.defaultdict(list)         # (game id, season) -> [(Turkish long, Turkish short, English name, era ok)]
for r in csv.DictReader(open(real, encoding="utf-8"), delimiter="\t"):
    first, last = (int(x) for x in r["seasons"].split("-"))
    if "unknown" in (r["turkish_long"], r["turkish_short"]) or not r["turkish_long"]:
        continue
    over = OVERRIDES.get(r["game_id"])
    for season in range(first, last + 1):
        if over and over[0] <= season <= over[1]:
            continue
        entry = (r["turkish_long"], r["turkish_short"] or r["turkish_long"], r["english_name"], r["english_era_ok"])
        if entry[:2] not in [e[:2] for e in by_id[r["game_id"], season]]:
            by_id[r["game_id"], season].append(entry)
if menu:
    # The second source (slice 3 menu rows: game id, seasons, English, Turkish long and short): it fills a game id and
    # season that the research file has no row for. The research file wins where both have a row.
    for r in csv.DictReader(open(menu, encoding="utf-8"), delimiter="\t"):
        first, last = (int(x) for x in r["seasons"].split("-"))
        for season in range(first, last + 1):
            have = by_id[r["game_id"], season]
            # A research row whose Turkish is the English text (left untranslated) gives way to the menu row.
            if have and not all(e[0] == e[2] or e[0] == e[1] == r["english_name"] for e in have):
                continue
            if r["turkish_long"] and r["turkish_long"] != r["english_name"]:
                by_id[r["game_id"], season] = [(r["turkish_long"], r["turkish_short"] or r["turkish_long"],
                                                r["english_name"], "yes")]
for file, (a, b, names_tr) in OVERRIDES.items():
    for season in range(a, b + 1):
        by_id[file, season] = [(t, t, None, "yes") for _, t in sorted(names_tr.items())]
# Answers of slice 3 (names-ui/eras-answers.md) to the report of this tool, for the rows of the research file:
# the Argentine Torneo de
# Transicion was real year 2014, which the game holds in season 2013 (calendar-year rule: season N is year N+1).
# The French divisions: "Fransa 1. Lig" and "Fransa 2. Lig" in 2001 (the game's Division 1 and Division 2, as the menu rows
# say) and "Fransa Ligue 1" and "Fransa Ligue 2" from 2002, when the real names began (the lead's answer of 23 Dec).
for season in range(2001, 2028):
    for file, number in (("fra_first", 1), ("fra_second", 2)):
        name = "Fransa %d. Lig" % number if season == 2001 else "Fransa Ligue %d" % number
        by_id[file, season] = [(name, name, "Division %d" % number if season == 2001 else "Ligue %d" % number, "yes")]
transition = by_id["arg_prm", 2014]
by_id["arg_prm", 2014] = by_id["arg_prm", 2013]
by_id["arg_prm", 2013] = transition
for (file, season), entries in by_id.items():
    objs = objects.get((season, file))
    if not objs:
        continue
    for k, (long_tr, short_tr, english_name, ok) in enumerate(entries if len(entries) > 1 else entries[:1]):
        got = objs.get(k)
        if not got:
            continue
        english_long, english_short = got
        if english_name and english_name not in (english_long, english_short) and ok == "yes":
            wrong_english.append((season, file, english_name, english_long))
        shown[english_long, season].add((long_tr, file))
        if english_short and english_short != english_long:
            shown[english_short, season].add((short_tr, file))
conflict = sorted(k for k, v in shown.items() if len({t for t, _ in v}) > 1)
eras = collections.defaultdict(list)          # (English text, file or "") -> [(season, Turkish)]
for (text, season), v in shown.items():
    if (text, season) in conflict:
        for turkish, file in v:
            eras[text, file].append((season, turkish))
    else:
        eras[text, ""].append((season, next(iter(v))[0]))
rows = []
for (text, file), seasons in eras.items():
    seasons.sort()
    start = prev = None
    for season, turkish in seasons:
        if start and turkish == start[1] and season == prev + 1:
            prev = season
            continue
        if start:
            rows.append((text, start[0], prev, start[1], file))
        start, prev = (season, turkish), season
    rows.append((text, start[0], prev, start[1], file))
rows.sort()
with open(out, "w", encoding="utf-8") as f:
    f.write("# English text of a competition, first and last game season, Turkish, game file key (empty: every competition). Made by tools/turkish/make_eras.py.\n")
    f.writelines("%s\t%d\t%d\t%s\t%s\n" % row for row in rows)
print("%d eras of %d texts, %d (text, season) pairs with a row per file key, %d rows whose English differs"
      % (len(rows), len({t for t, _ in eras}), len(conflict), len(wrong_english)))
if report:
    with open(report, "w", encoding="utf-8") as f:
        for text, season in conflict:
            f.write("conflict\t%s\t%d\t%s\n" % (text, season, " | ".join(sorted("%s (%s)" % x for x in shown[text, season]))))
        for w in wrong_english:
            f.write("english\t%d\t%s\tthe row says %r, the game draws %r\n" % (w[0], w[1], w[2], w[3]))
