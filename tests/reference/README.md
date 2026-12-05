# Reference tables (L4 truth oracles)

These tables give the real facts of each season, 2001/02 to 2026/27, so that a test can compare the game with them. A test that reads the clubs of a division at the start of a season, or the size of a division, can find a silent data fault without a person who checks by eye. The research of 5 December 2026 made them (track H6a). The disagreements with the rules table and the season databases are in `docs/research/2026-12-05-reference-disagreements.md`.

## Files

| File | Rows | What it holds |
|---|---|---|
| `top_divisions.tsv` | 6,973 | The clubs of the top division of 15 nations at the start of each season, one row per club |
| `league_sizes.tsv` | 2,709 | Size, promotion, relegation and play-off places of every league row of the rules table, 32 nations, with a check of the top divisions |

## top_divisions.tsv

Nations: Argentina, Belgium, Brazil, Denmark, England, France, Germany, Holland, Italy, Norway, Portugal, Scotland, Spain, Sweden, United States. The nation names are those of the game and the rules table.

| Column | Meaning |
|---|---|
| `season` | The start year of the game season: 2001 is 2001/02 |
| `real_season` | The real season. A calendar-year league gives the next year: Allsvenskan 2003 is game season 2002 (rule of the rules table) |
| `nation`, `division` | As in the rules table (`name` column) |
| `clubs` | The number of clubs in the division in that season |
| `club` | The club as the source page names it |
| `db` | The season database of the start year (`src/recomp_rt/win/seasons_table.c`, role season; 2001 is Original 3.9.68) |
| `db_club_id`, `db_club` | The club record of that database, as the database spells it. Empty when the database holds no record of the club |
| `db_match` | How the record was found (below) |
| `second_source` | `agree`, `no second source` or `pending` |
| `source`, `source2` | The first and the second source of the row |

Coverage:

- Every nation has every season from 2001 to 2026, except Norway 2026 and Argentina 2026. Their 2027 leagues are not complete on 5 December 2026 (the 2026 Eliteserien ends on 13 December, the 2026 Argentine season in December).
- Sweden 2026 (Allsvenskan 2027) holds 15 known clubs and one row "Örgryte IS or Varbergs BoIS". The relegation play-off between them ends on 6 December 2026. Update that row after the match.
- Argentina 2013 gives the clubs of 2013-14 (Torneo Inicial 2013 and Torneo Final 2014). The Torneo de Transición 2014, the second tournament of that game season in the rules table, is left out, because the table gives the clubs at the start of each season.
- Brazil 2026 and United States 2026 come from the 2027 season pages. Those seasons have not started.

How `db_match` finds the record, in this order:

1. `research list of the season`: the club of the same season in the repo research list (`docs/research/rules-0.6.0/<part>-clubs.tsv`), matched one to one by name, when that record is in the season database.
2. `research list name`: the database name that a research list of any season gives for the same club.
3. `name`: the same name in the season database (accents, dots and words such as FC, AC or Calcio left out).
4. `fuzzy`: a near name (75 rows, each checked by hand).
5. `top-division match`: a record in the database's top division that replaces a record outside it (6 rows: Feyenoord, San Martín de Tucumán, Belenenses SAD).
6. `no record`: the database holds no record of the club (57 rows: 54 MLS clubs, Eendracht Aalst and Molenbeek in 2001, and the open Swedish play-off row).

## Sources

The first source of every row is the English Wikipedia page of the season, read on 5 December 2026: the league table of the page (`source` holds the URL of each page). The second source is the RSSSF page of the season (`source2`), a separate publisher. A script compared the two lists. The tool `tools/reference/compare.py` lists every difference, and each one was checked by hand:

- Name forms only (AaB and Aalborg BK, Atlético-MG and Atlético Mineiro, KV Kortrijk and Kortrijk): `agree`.
- Belgium 2002/03 (Lommel) and 2009/10 (Mouscron): the club left during the season. The RSSSF final table leaves it out, the Wikipedia table holds it. It started the season, so the row stays: `agree`.
- Italy 2026: the second source is the RSSSF page of 2025/26 (Serie A table with Cremonese, Hellas Verona and Pisa relegated, Serie B table with Venezia and Frosinone promoted and Monza winner of the play-off).
- Sweden 2026: the second source is the RSSSF page of 2026 (Halmstads BK and Degerfors IF relegated, IFK Norrköping and Falkenbergs FF promoted, play-off not played).

Rows with `no second source` (358): the RSSSF page does not exist yet or holds an unfinished season (every nation in 2026 except Italy and Sweden, Brazil 2025, United States 2025), the parser does not read its table form (Holland 2001 to 2003), the page holds another tournament (Argentina 2014), or RSSSF has no page (United States 2001 and 2003). The club count of each of these seasons agrees with the rules table.

The count of clubs of every season agrees with the `clubs` count of the top-division row of the rules table (389 rows).

## league_sizes.tsv

It is an extract of the rules table, not new research. Each row is one league row of the table with tier 1 or below, in seasons 2001 to 2026. The counts are those that `tools/seasons/make_rules.py` makes from the research parts. The table adds:

| Column | Meaning |
|---|---|
| `promoted_playoff`, `relegated_playoff` | The places of `up` or `down` that a play-off decides, read from the text ("1 direct + 1 via play-offs" gives 1). `see text` when the text names a play-off but no count. `na` when the row has no count |
| `playoffs` | `yes` when the row has a play-off, else the code of the table (`none`, `na`, `unknown`, `not_held`) |
| `reference_clubs` | The club count of `top_divisions.tsv` for a top division |
| `check` | `agree` when the rules count equals `reference_clubs` |
| `rules_id` | The id of the row in the rules table, which holds the sources of each fact |

The sources of the sizes and places are in the `sources` column of the rules table row (`rules_id`). The research of 0.6.0 checked them against a second publisher. This track found no top-division count that disagrees.

A second check compares the relegation places of each top division with the clubs that left it, from the club lists of two seasons in a row. A place count and an outcome are not the same thing (Q272): play-off losers, withdrawals, size changes and seasons with no relegation make them differ. The 92 differences are in `docs/research/2026-12-05-reference-relegation-outcomes.tsv` for review.

## Make the tables again

The scripts are in `tools/reference/`. They need the database extracts of `tools/research/db_divisions.py` (one `<database>.clubs.tsv` per season database, kept outside the repo because they hold database content). Set `REFERENCE_CACHE` to a folder for the downloaded pages, then run, from an empty folder:

```
W=<repo>; T=$W/tools/reference; D=<db-divisions folder>
python3 -I $T/build_top.py $W raw.tsv log.tsv
python3 -I $T/rsssf.py $W rsssf.tsv
python3 -I $W/tools/seasons/make_rules.py --out rules.tsv
python3 -I $T/map_db.py $W $D raw.tsv mapped.tsv
python3 -I $T/compare.py $W $D mapped.tsv rsssf.tsv rules.tsv .
python3 -I $T/finalize.py top_divisions.tsv $W/tests/reference/top_divisions.tsv
python3 -I $T/sizes.py rules.tsv $W/tests/reference/top_divisions.tsv $W/tests/reference/league_sizes.tsv outcomes.tsv
```

`compare.py` also writes `disagreements.tsv` (source and research list differences) and `start_audit.tsv` (the clubs that a start of each season takes from its research list or its database, against the reference). `finalize.py` stops when a source disagreement has no hand-checked answer. `build_top.py` adds `tools/reference/extra_rows.tsv`, the rows written by hand for a season with no page.

## Use in a test

- Start audit: for a start year Y and nation N, the clubs of the top division at the start must be the `db_club_id` values of the rows with `season` Y and `nation` N. A row with no record cannot be checked by id: compare by name, or count it as a known gap (`docs/research/club-moves-0.6.0/missing.tsv`).
- Size audit: the club count of a league after each season change must be `clubs` of `league_sizes.tsv` for that season.
- The base game (2001/02 start, changing rules off) keeps the data of the original database and its sizes by design. Its 2001 rows differ from the 3.9.68 data in 9 nations (see the disagreements doc). Compare a base game with the database, and a season game with this table.
