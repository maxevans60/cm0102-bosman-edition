# November 2007 and September 2008 careers from later Update Team rows (data reports, 5 December 2026)

A player reported that a 2007/08 game shows many careers of the 2006/07 game a year late, with recent moves as new
signings (Ballack and Shevchenko at Chelsea, Villa at Valencia). `tests/audit/cross_season.py` confirmed it: the
November 2007 database holds those careers as the 2006 data wrote them, and the shift of `season_dates.c` (+6) moves
them a year too far, with no 2006/07 row. The September 2008 database of the Update Team holds them with 2006/07.

September 2008 does the same with 2007/08. The tool takes each missing career from the first later Update Team
database that holds it updated: September 2008, 2009, 2010 ODB, 2011 ODB, 2012.

- `careers.tsv`: the new career of each such person, by database, in real start years (2006 = 2006/07), made by
  `tools/seasons/career_rows.py <test-fixtures/databases> --write`. Its header gives the rules.
- `counts.tsv`: the counts of that run.
- `tools/seasons/make_careers_table.py` makes `src/recomp_rt/win/season_careers_table.c`; ctest
  `season_careers_table` checks that they agree. `season_careers.c` writes the careers after the year shift of a
  game with the November 2007 data, and takes the joined year of each player from his career in every Update Team
  database whose joined dates are the stand-in day 200 or 201 of 2000 (November 2007 on).
- `tests/seasons/careers_run.py` checks the named players in a new 2007/08 game, with the table and without it.

Not fixed here (counts.tsv): players that no later database holds (retired or gone from the data), players whose
careers no later database updated with appearances in the missing season (most of them lower-division players whose
rows the Update Team never fills), and careers with a club that the target does not hold.
