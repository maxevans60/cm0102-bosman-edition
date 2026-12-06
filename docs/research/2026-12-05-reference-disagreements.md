# Reference data: disagreements with the repo (5 December 2026)

Track H6a. The reference tables are in `tests/reference/` (see its README for sources and method). This doc lists each place where the reference disagrees with what the repo holds: the rules table, the research club lists (`docs/research/rules-0.6.0/<part>-clubs.tsv`) and the season databases. The database facts come from `tools/research/db_divisions.py` extracts of each season database.

The start check (`docs/research/2026-12-05-reference-start-check.tsv`) gives, for each start year and nation, the top-division clubs that the data gives at the start: the research list of that season when one exists, else the season database. It compares them with the reference. It reads data only. It does not run the game, so the clubs that the game takes to fill an open place (step 4 of `docs/research/2026-10-17-club-moves-and-names.md`) are not in it.

## Serie A

1. 2026/27 has no Italian club list. `ita-clubs.tsv` ends at 2025/26. The October 2026 database holds 18 Serie A clubs: the 17 clubs of 2025/26 that stayed up, and Frosinone. Monza (record 7538) and Venezia (record 6185) are in Serie B. The rules table gives 20. In a 2026 start, the two open places go to the clubs of the fill order of step 4: clubs with no division first, then the spare divisions, then lower divisions. Monza and Venezia come last in that order, so a 2026 start most likely shows two wrong Serie A clubs. This matches the user report of wrong clubs in the first season. Not checked in a game run. Fix: add the 2026/27 Serie A list from `top_divisions.tsv` (rows `season` 2026, `nation` Italy) to `ita-clubs.tsv`, and the Serie B and Serie C lists of 2026/27 with it.
2. 2025/26 and 2024/25: the research lists agree with the reference. The December 2025 database holds 18 clubs (no Cremonese, no Pisa). The list adds them from Serie B.
3. The class ItaSerA takes 18 clubs (create_table, 0x641522, `CLASS_SIZE` in `src/recomp_rt/win/season_clubs.c`). Every season database holds 18. The real Serie A has 20 from 2004/05, and the rules table gives 20. A season game takes the count of the rules table (`season_sizes.c`, `sizes_on`). A base game keeps 18 in every season.
4. 2001/02: the Original 3.9.68 database holds the Serie A of 2002/03 (Como, Empoli, Modena and Reggina in, Fiorentina, Hellas Verona, Lecce and Venezia out). See "Base game" below.

## Allsvenskan (issue 226)

1. The rules table gives 14 clubs for 2002 to 2007 and 16 from 2008 (row 2007/08). The reference agrees in every season.
2. Every season database holds 14 clubs in the Swedish Premier Division. The class SwePrm takes 14 (0x890442, `CLASS_SIZE`). The research lists hold 16 clubs for 2008 to 2026 (rows 2007/08 to 2025/26) and agree with the reference.
3. The game takes the count of the rules table only in a season game (`sizes_on`, `season_game_changes`). A base game (2001/02 start, changing rules off) keeps 14 in 2008 and later. I don't know which game the reporter of issue 226 played. If it was a base game, the 14 is by design (base game in GLOSSARY.md). If it was a season game from 2007 or later, the list and the rules table give 16, and the fault is in the code. A test run of a 2008 start decides it.
4. 2002/03 start: no list. The Summer 2002 database holds the Allsvenskan of 2002. Game season 2002/03 plays the Allsvenskan of 2003. Missing: Östers IF, Enköpings SK. Extra: Kalmar FF, IFK Norrköping.
5. 2003/04 start: no list. The October 2003 database holds 2003. Missing: Kalmar FF, Trelleborgs FF. Extra: Enköpings SK, Östers IF.
6. 2026/27 start: no list. The October 2026 database holds the 2026 clubs (14, Degerfors IF in, Halmstads BK already in the First Division). The Allsvenskan 2027 has 16: IFK Norrköping and Falkenbergs FF promoted, and the winner of Örgryte IS against Varbergs BoIS (second leg on 6 December 2026). Fix: add a 2026/27 list after the play-off.

## Other start faults in the databases

Seasons with no research list for the top division, where the season database differs from the reference:

| Start | Nation | Database | Missing | Extra |
|---|---|---|---|---|
| 2003 | Spain | October 2003 | Málaga | Real Oviedo |
| 2002 | Norway | Summer 2002 | Tromsø, Aalesund | IK Start, Moss FK |
| 2003 | Norway | October 2003 | HamKam, Fredrikstad | Aalesund FK, Bryne FK |
| 2005 | Norway | September 2005 | Stabæk, Sandefjord | FK Bodø/Glimt, Aalesund FK |
| 2007 | Norway | November 2007 | Bodø/Glimt | Odd Grenland |
| 2004 | Argentina | Summer 2004 | Banfield, Arsenal, Quilmes, Olimpo, Instituto, Huracán (Tres Arroyos) | Talleres, Unión, Belgrano, Chacarita Juniors, Huracán, Los Andes |
| 2026 | Brazil | October 2026 | Vila Nova | 9 of the 28 clubs of the database's first division (Botafogo, CRB, Ceará, Chapecoense, Criciúma, Goiás, Internacional, Sport, Remo) |
| 2026 | United States | October 2026 | 20 of the 30 MLS clubs of 2027 (two of them have no record) | Tampa Bay Mutiny, Miami Fusion FC (clubs that folded in 2001) |

The Norwegian rows have the cause of the Swedish ones: a calendar-year league, and a database that holds the year before the game season. The Argentine database of Summer 2004 holds the clubs of 2003-04.

The United States also has no MLS list for 2004 and 2006. The databases hold 12 MLS clubs, and the real league had 12 and 13. In the seasons with a list, 2 to 4 MLS clubs a season have no record in the season database (54 rows). These are in `docs/research/club-moves-0.6.0/missing.tsv` already, except the seasons with no list (2004, 2006). The two of 2026 (Inter Miami CF, Los Angeles FC) are in it from 5 December.

## Base game (2001/02)

The Original 3.9.68 database holds the top divisions of 2002/03, not of 2001/02, in England, Italy, Spain, Germany, Holland and Scotland (all clubs), and in Portugal, Denmark and Belgium (all clubs except name forms). France and Argentina hold 2001/02. Sweden and Norway hold 2002, which is right for game season 2001/02. The reference gives the real 2001/02. Examples: England has West Bromwich Albion, Birmingham City and Manchester City in place of Ipswich Town, Derby County and Leicester City. Germany has Arminia Bielefeld, VfL Bochum and Hannover 96 in place of SC Freiburg, 1. FC Köln and FC St. Pauli.

This is the original's data, and the base game keeps it by design. A test of a base game must compare with the database, not with the reference. A season game that starts in 2001 with changing rules on has no 2001/02 list for these top divisions, so it keeps the same clubs. Max to decide if a 2001/02 list is wanted for a season game.

## Research club lists

In every season with a top-division list in the 15 nations, the list holds the same clubs as the reference. The script found 43 differences, and each is a name form only: Inter and Internazionale, MetroStars and New York Red Bulls, Grêmio Barueri and Grêmio Prudente (the same club, which moved in 2010), KFC Brussels and Molenbeek Brussels Strombeek, STVV and Sint-Truiden, Moeskroen and Excel Mouscron, the long official names of the Brazilian lists.

Seasons with no top-division list: see the tables above. The other seasons with no list agree with the database.

## Rules table

1. Club counts: the 389 top-division rows from 2001 to 2026 agree with the reference.
2. Relegation: a check of places against outcomes found 92 differences (`docs/research/2026-12-05-reference-relegation-outcomes.tsv`). Under Q272 the `down` column holds the places of the rules, and play-off losers, withdrawals and size changes are not in it, so a difference is not a fault by itself. I checked the Italian and Swedish rows. Sweden: the third club down each season is the loser of the 14th-place play-off (the play-off is in the `playoffs` column). Italy: 2003/04 is the year Serie A grew to 20, and 2009/10 and 2010/11 are a name form of Chievo. The other rows are not checked one by one.

## Second source

Wikipedia and RSSSF agree on every season both cover, except Belgium 2002/03 (Lommel withdrew during the season) and 2009/10 (Mouscron was excluded during the season). The RSSSF final table leaves those clubs out. They started the season, so they stay in the reference.

## Fixes of 5 December 2026 (0.8.0)

The starts of "Other start faults" and Serie A 2026/27 now have a top-division list in the research clubs files, made from `top_divisions.tsv`: Italy 2026/27, Spain 2003/04, Norway 2002/03, 2003/04, 2005/06 and 2007/08, Sweden 2002/03, 2003/04 and 2026/27, Argentina 2004/05, United States 2026/27. `make_clubs.py` now maps the Spanish label "La Liga" to the Spanish First Division, so the La Liga lists of 2004/05 and 2006/07 are in the table too (they agree with their databases). The club moves (`season_clubs.c`) put the listed clubs in the top division at a new game, and the clubs that leave it fill the second division. `tests/reference/start_lists_check.py` (ctest `reference_start_lists`) checks every top-division list against the reference, and that each start that its database gets wrong has a list.

- Sweden 2026/27: the list holds the 15 known clubs. The 16th place is the winner of Örgryte IS against Varbergs BoIS (6 December 2026). Add that club after the match.
- Brazil 2026/27 is not a fault. A start in 2026 plays the Brazilian edition of the real 2026 and takes the list of row 2025/26 (`season_clubs_list_season`, 0.7.4 slice 21b). A 2026 start holds the 20 clubs of that list. The reference row 2026 holds the real 2027.
- Portugal: the rows of Benfica in 2001 to 2003, 2005 and 2014 to 2020 named record 4232 (Clube Futebol Benfica, a Lisbon club of the third division). They now name 1497 (Sport Lisboa e Benfica), and the start check rows of those seasons agree. The cause was in `map_db.py`: of two research names with one key, it took the first and not the one in the top division.
- The fill of open places (`move_clubs` in `season_clubs.c`, `fill_takes`) took Italian youth sides that the name rule did not catch: a 2026/27 start with no Italian list put Cosenza Primavera and Genoa Primavera in Serie A (state audit H6b). The October 2026 database keeps 282 such sides in its division "Reserve", and the club moves see them with no division. `season_clubs_reserve_name` now also takes the word Primavera after a club name, a last "(R)", and "Sub-23" or "Under 23" at the end, and the last-resort groups 5 and 6 take no reserve side into a top division. `tests/seasons/reserve_fill_run.py` checks it.
- Option A (the lead's decision of 5 December 2026): a top or second tier fills its open places from the nation's next lower division, highest reputation first, before clubs with no division and the spare divisions. A 2026/27 start with no Italian list now gives the 20 clubs of the reference, Monza and Venezia included. Other 2026 starts with no list changed for the better: the NIFL Premiership lost Linfield Swifts (a reserve side) and PSNI FC, the J1 League and the Eliteserien take clubs of their second tiers in place of small clubs.
