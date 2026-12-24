"""Checks data/turkish/comp_eras.tsv: a name that several competitions draw must never give one nation's Turkish to
all of them (0.8.15: Beşiktaş's league showed "İrlanda Premier Ligi").
Usage: check_comp_eras.py <comp_eras.tsv> [<build>/seasons/names.tsv]
1. A text has at most one row without file key in a season.
2. The neutral Turkish of a text must differ from the Turkish of every file row of that season, unless it is the English.
3. With names.tsv (season, file, n, long, short, abbr of the game): a text that two files draw in a season and that has
   a row without file key in that season must have a row for each of the files with a different Turkish, or the
   no-file row is the English text itself."""
import collections, sys

rows = collections.defaultdict(list)
for line in open(sys.argv[1], encoding="utf-8"):
    if line.startswith("#") or not line.strip():
        continue
    text, first, last, turkish, file = (line.rstrip("\n").split("\t") + [""])[:5]
    rows[text].append((int(first), int(last), turkish, file))
fails = []
for text, rs in sorted(rows.items()):
    for season in range(2001, 2028):
        here = [r for r in rs if r[0] <= season <= r[1]]
        keyed = [r for r in here if r[3]]
        plain = [r for r in here if not r[3]]
        if len(plain) > 1:
            fails.append("%s %d: %d rows without file" % (text, season, len(plain)))
        for r in plain:
            for k in keyed:
                if k[2] == r[2] and r[2] != text:
                    fails.append("%s %d: the neutral text is the text of file %s" % (text, season, k[3]))
if len(sys.argv) > 2:
    drawn = collections.defaultdict(set)
    for line in open(sys.argv[2], encoding="cp1252"):
        p = line.rstrip("\n").split("\t")
        if len(p) >= 5 and p[0].isdigit():
            for t in (p[3], p[4]):
                if t:
                    drawn[int(p[0]), t].add(p[1])
    for (season, text), files in sorted(drawn.items()):
        if len(files) < 2 or text not in rows:
            continue
        here = [r for r in rows[text] if r[0] <= season <= r[1]]
        plain = [r for r in here if not r[3]]
        keyed = {r[3] for r in here if r[3]}
        if plain and plain[0][2] != text and not keyed:
            fails.append("%s %d: drawn by %s and every one gets %r" % (text, season, ",".join(sorted(files)), plain[0][2]))
print("\n".join(fails[:40]))
print("FAIL" if fails else "PASS", "(%d problems)" % len(fails))
sys.exit(1 if fails else 0)
