# November 2007 careers from the September 2008 rows (data reports, 5 December 2026)

A player reported that a 2007/08 game shows many careers of the 2006/07 game a year late, with recent moves as new
signings (Ballack and Shevchenko at Chelsea, Villa at Valencia). `tests/audit/cross_season.py` confirmed it: the
November 2007 database holds those careers as the 2006 data wrote them, and the shift of `season_dates.c` (+6) moves
them a year too far, with no 2006/07 row. The September 2008 database of the Update Team holds them with 2006/07.

- `careers.tsv`: the new career of each such person, in real start years (2006 = 2006/07), made by
  `tools/seasons/career_rows.py <November 2007> <September 2008> --write`. Its header gives the rules.
- `counts.tsv`: the counts of that run.
- `tools/seasons/make_careers_table.py` makes `src/recomp_rt/win/season_careers_table.c`; ctest
  `season_careers_table` checks that they agree. `season_careers.c` writes the careers after the year shift of a
  game with the November 2007 data, and takes the joined year of each player from his career in every Update Team
  database whose joined dates are the stand-in day 200 or 201 of 2000 (November 2007 on).
- `tests/seasons/careers_run.py` checks the named players in a new 2007/08 game, with the table and without it.

Not fixed here: careers that neither database updated (September 2008 keeps 42 % of the November 2007 careers as
they are, so the 2008/09 game shows those a year late too), and the 17 % of matched players with no career rows in
November 2007 that September 2008 does not give either.
