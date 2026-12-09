#!/usr/bin/env python3
"""Issue 240 (0.8.3): the growth table of src/recomp_rt/win/inflation_table.c against the real money of football.
The reference indices (2001/02 = 1.00) and their sources are in docs/research/2026-12-08-inflation-start-level.md:
- wages: Premier League wage bill (Deloitte) to 2015/16; from 2016/17 the level at which the English top division of
  the season database gets the real Premier League pay (Spotrac): the geometric mean of the top 10 and the median
  ratio of game to real is 1;
- fees: the mean of the 10 highest fees of each summer in pounds (Transfermarkt, ECB rates), over three summers, never
  below 1 and never falling;
- club income: Premier League club income (Deloitte) to 2015/16, then the wage level (lead decision, 9 Dec); the game
  takes the higher of its own series and the wage level.
Each factor must be within 3 percent of its reference."""
import os
import re
import sys

TABLE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "src", "recomp_rt", "win", "inflation_table.c")
REFERENCE = {   # season: (wages, fees, club income)
    2006: (1.38, 1.00, 1.38),   # income: the wage level is the higher (Premier League income 1.35)
    2011: (2.36, 1.47, 2.36),   # income: the wage level is the higher (Premier League income 2.08)
    2016: (3.77, 2.61, 3.77),
    2021: (3.89, 3.64, 3.89),
    2026: (4.03, 3.93, 4.03),
}


def factors(season):
    text = open(TABLE).read().split("rise[", 1)[1]
    rise = [tuple(int(x) for x in m) for m in re.findall(r"\{\s*(\d+),\s*(\d+),\s*(\d+)\s*\}", text)]
    w = f = i = 1.0
    for y in range(2001, min(season, 2001 + len(rise))):
        a, b, c = rise[y - 2001]
        w, f, i = w * (1 + a / 1000), f * (1 + b / 1000), i * (1 + c / 1000)
    return w, f, max(i, w)


failed = 0
for season, ref in REFERENCE.items():
    for name, got, want in zip(("wages", "fees", "income"), factors(season), ref):
        if abs(got / want - 1) > 0.03:
            print("FAIL %d %s: %.3f against %.2f" % (season, name, got, want))
            failed += 1
print("inflation series: ok" if not failed else "inflation series: %d failed" % failed)
sys.exit(1 if failed else 0)
