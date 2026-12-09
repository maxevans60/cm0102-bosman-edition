#!/usr/bin/env python3
"""G7 (0.8.3, issue 142): engine rows of the R8 cup research (docs/research/r8-083/c1..c4) for the Cup classes.
Prints rows per file as TSV lines (file season rounds types entry groups sentence) and a status list."""
import csv, glob, os, re, sys
ROOT = sys.argv[1]
R8 = os.path.join(ROOT, "docs/research/r8-083")
NAMES = {"wel_cup": "The Welsh Cup", "por_cup": "The Portuguese Cup", "kor_fa_cup": "The Korean FA Cup",
         "usa_open_cup": "The US Open Cup", "eng_cc_cup": "The League Cup", "ire_chal_cup": "The FAI Cup",
         "fin_cup": "The Finnish Cup", "pol_cup": "The Polish Cup", "fra_lge_cup": "The Coupe de la Ligue",
         "bra_cup": "The Copa do Brasil", "fra_cup": "The Coupe de France", "eng_fa_cup": "The FA Cup",
         "cro_cup": "The Croatian Cup", "eng_fa_trophy": "The FA Trophy", "ger_lge_cup": "The German League Cup"}
CALENDAR = {"kor_fa_cup", "usa_open_cup", "bra_cup", "fin_cup", "ire_chal_cup"}
files = [f for f in sys.argv[2].split(",")]
rows = []
for p in sorted(glob.glob(os.path.join(R8, "c[1-4]-*.tsv"))):
    rows += [r for r in csv.DictReader(open(p, encoding="utf-8"), delimiter="\t") if r["file"] in files]

def table_season(r):
    if r["file"] in CALENDAR:
        return int(r["real_season"]) if re.fullmatch(r"\d{4}", r["real_season"]) else None
    return int(r["season"])

def legs_text(words):
    n = len(words)
    legs = [i for i, w in enumerate(words) if w.startswith("L")]
    if not legs: return ""
    if len(legs) == n: return " Every round has two legs."
    if legs == [n - 1]: return " The final has two legs."
    if legs == [n - 2]: return " The semi-finals have two legs."
    if legs == [n - 3]: return " The quarter-finals have two legs."
    return f" {len(legs)} rounds have two legs."

def level_text(words):
    one = [w for w in words if not w.startswith("L") and w != "."]
    if not one: return ""
    s = set(one)
    if "R" in s: return " Drawn ties are replayed in the early rounds." if s != {"R"} else " Drawn ties are replayed."
    if s == {"E"}: return " Level ties go to extra time and penalties."
    if s <= {"P", "E"} and words[-1] == "E": return " Level ties go straight to penalties. Only the final has extra time."
    if s == {"P"}: return " Level ties go straight to penalties."
    return ""

out, status = {}, []
for f in files:
    mine = sorted((r for r in rows if r["file"] == f), key=lambda r: int(r["season"]))
    prev = None
    for r in mine:
        y = table_season(r)
        st = r["status"]
        rid = r["rules_row"]
        if st == "not held":
            status.append((f, r["season"], rid, st, "cup breaks")); continue
        if st == "open" or r["entry"] in ("open", "") or r["rounds"] == "open":
            status.append((f, r["season"], rid, st, "left: open in the research" + (" (the row before carries on)" if prev else ""))); continue
        if y is None or y < 2002:
            status.append((f, r["season"], rid, st, "left: the base season (Q152, no row before 2002)" if y else "left: no calendar year")); continue
        words = r["types"].split()
        if f == "bra_cup":
            words = ["P" if w == "." else w for w in words]       # C4-2
        val = (int(r["rounds"]), " ".join(words), r["entry"], r["groups"] or "-")
        if prev is None and st == "as class":
            status.append((f, r["season"], rid, st, "class form")); continue
        if val == prev:
            status.append((f, r["season"], rid, st, f"row {last}" if st != "as class" else f"class form, row {last}")); continue
        n = sum(int(x) for x in r["entry"].split() if int(x) > 0)
        if prev and (prev[0], prev[2]) == (val[0], val[2]):
            sent = f"{NAMES[f]} changes its tie rules." + legs_text(words) + level_text(words)
        else:
            sent = f"{NAMES[f]} {'has' if st == 'as class' else 'now has'} {n} clubs in {val[0]} rounds{' again' if st == 'as class' else ''}." + legs_text(words) + level_text(words)
        out.setdefault(f, []).append([f, str(y), str(val[0]), val[1], val[2], val[3], sent])
        prev, last = val, y
        status.append((f, r["season"], rid, st, f"row {y}"))
with open(sys.argv[3], "w") as h:
    for f in files:
        for row in out.get(f, []): h.write("\t".join(row) + "\n")
with open(sys.argv[4], "w") as h:
    h.write("file\tseason\trules_row\tresearch_status\tbuilt\n")
    for s in status: h.write("\t".join(s) + "\n")
print(sum(len(v) for v in out.values()), "rows")
