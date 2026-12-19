#!/usr/bin/env python3
"""Writes site/real-new-players.html: every player of Real new players and the season he arrives (issue 260).

Usage: python3 tools/real_players/make_page.py
Run it again when docs/research/real-players-0.8.0/real_players.tsv changes.
"""
import html
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
LIST = os.path.join(ROOT, "docs", "research", "real-players-0.8.0", "real_players.tsv")
PAGE = os.path.join(ROOT, "site", "real-new-players.html")

HEAD = """<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Real new players by year - CM 01/02: Bosman Edition</title>
<style>
body { font: 16px/1.5 system-ui, sans-serif; margin: 0 auto; max-width: 60rem; padding: 1rem; }
table { border-collapse: collapse; width: 100%; }
td, th { border-bottom: 1px solid #8884; padding: 2px 8px; text-align: left; }
:root { color-scheme: light dark; }
</style>
</head>
<body>
<h1>Real new players by year</h1>
<p><a href="index.html">CM 01/02: Bosman Edition</a></p>
<p>With the option Real new players on, these players join your game. The year is the season in which a player is
due, for example 2005 is the 2005/06 season. A player who finds no place then can join in one of the two seasons
after it. A player whom your database already holds does not join a second time.</p>
"""


def main():
    with open(LIST, encoding="latin-1") as f:
        lines = f.read().splitlines()
    columns = lines[1].split("\t")
    years = {}
    for line in lines[2:]:
        row = dict(zip(columns, line.split("\t")))
        name = row["common"] or f'{row["first"]} {row["second"]}'.strip()
        years.setdefault(int(row["entry"]), []).append((name, row["club"], row["nation"], int(row["born"][:4])))
    out = [HEAD, "<p>" + " ".join(f'<a href="#y{y}">{y}</a>' for y in sorted(years)) + "</p>\n"]
    for year in sorted(years):
        out.append(f'<h2 id="y{year}">{year} ({len(years[year])} players)</h2>\n')
        out.append("<table><tr><th>Player</th><th>Born</th><th>Nation</th><th>Club</th></tr>\n")
        for name, club, nation, born in sorted(years[year]):
            cells = (name, str(born), nation, club)
            out.append("<tr>" + "".join(f"<td>{html.escape(c)}</td>" for c in cells) + "</tr>\n")
        out.append("</table>\n")
    out.append("</body>\n</html>\n")
    with open(PAGE, "w", encoding="utf-8", newline="\n") as f:
        f.write("".join(out))
    print(f"{PAGE}: {sum(map(len, years.values()))} players in {len(years)} years")


if __name__ == "__main__":
    main()
