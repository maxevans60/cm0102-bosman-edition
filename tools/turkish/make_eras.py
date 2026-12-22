"""Writes data/turkish/comp_eras.tsv: the Turkish name of a competition text in each season of the game.
Usage: python3 -I tools/turkish/make_eras.py <comp-real-names.tsv> <Seasons/names.tsv> <out comp_eras.tsv> [report]
Inputs: the researched real Turkish names (one row per game id and era: english_name, turkish_long, turkish_short,
seasons "a-b", ..., game_id) and the names table of the game (season, file, n, long, short, abbr: the English
text that the game draws in a season). Output columns: English text, first season, last season, Turkish.
A text with two different Turkish names in one season (two competitions share the English text) is left out:
the display cannot tell them apart, and the season-free table keeps its single Turkish. Rows marked unknown
are left out. The English of names.tsv is never changed: the table only says how it is shown (rule Q152)."""
import csv, sys, collections

real, names, out = sys.argv[1:4]
report = sys.argv[4] if len(sys.argv) > 4 else None
objects = {}
for line in open(names, encoding="cp1252"):
    p = line.rstrip("\n").split("\t")
    if len(p) >= 5 and p[0].isdigit() and p[2] == "0":
        objects[int(p[0]), p[1]] = (p[3], p[4])
shown = collections.defaultdict(set)         # (English text, season) -> {(Turkish, game id)}
wrong_english = []
for r in csv.DictReader(open(real, encoding="utf-8"), delimiter="\t"):
    first, last = (int(x) for x in r["seasons"].split("-"))
    for long_tr, short_tr in ((r["turkish_long"], r["turkish_short"]),):
        if "unknown" in (long_tr, short_tr) or not long_tr:
            continue
        for season in range(first, last + 1):
            got = objects.get((season, r["game_id"]))
            if not got:
                continue
            english_long, english_short = got
            if r["english_name"] not in (english_long, english_short) and r["english_era_ok"] == "yes":
                wrong_english.append((season, r["game_id"], r["english_name"], english_long))
            shown[english_long, season].add((long_tr, r["game_id"]))
            if english_short and english_short != english_long:
                shown[english_short, season].add((short_tr or long_tr, r["game_id"]))
conflict = sorted(k for k, v in shown.items() if len({t for t, _ in v}) > 1)
eras = collections.defaultdict(list)          # English text -> [(season, Turkish)]
for (text, season), v in shown.items():
    if (text, season) not in conflict:
        eras[text].append((season, next(iter(v))[0]))
rows = []
for text, seasons in eras.items():
    seasons.sort()
    start = prev = None
    for season, turkish in seasons:
        if start and turkish == start[1] and season == prev + 1:
            prev = season
            continue
        if start:
            rows.append((text, start[0], prev, start[1]))
        start, prev = (season, turkish), season
    rows.append((text, start[0], prev, start[1]))
rows.sort()
with open(out, "w", encoding="utf-8") as f:
    f.write("# English text of a competition, first and last game season, Turkish. Made by tools/turkish/make_eras.py.\n")
    f.writelines("%s\t%d\t%d\t%s\n" % row for row in rows)
print("%d eras of %d texts, %d (text, season) pairs left out for two Turkish names, %d rows whose English differs"
      % (len(rows), len(eras), len(conflict), len(wrong_english)))
if report:
    with open(report, "w", encoding="utf-8") as f:
        for text, season in conflict:
            f.write("conflict\t%s\t%d\t%s\n" % (text, season, " | ".join(sorted("%s (%s)" % x for x in shown[text, season]))))
        for w in wrong_english:
            f.write("english\t%d\t%s\tthe row says %r, the game draws %r\n" % (w[0], w[1], w[2], w[3]))
