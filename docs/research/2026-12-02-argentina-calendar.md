# The calendar of the Argentine leagues (0.7.4 slice 22b, the Argentine part of O31)

Code: `src/recomp_rt/win/season_arg_cal.[ch]` (pure), `season_arg_cal_game.c`, `season_arg_trans.c`. Test: ctest `arg_cal`. No game run (L30). Pages read on 2 December 2026.

## Real life

| Season | Primera | Second division | Source |
|---|---|---|---|
| 2014 transition | 8 August to 14 December 2014, 20 clubs, 19 rounds, no relegation | 9 August to 8 December 2014, two zones of 11, 20 matches, the first five of each zone up, no relegation | en.wikipedia 2014 Argentine Primera División; 2014 Primera B Nacional; RSSSF arg2015.html (its page "Argentina 2014") |
| 2015 | 13 February to 9 November, 30 rounds (then the Liguillas) | 13 February to 17 November, 42 rounds (then the Reducido) | RSSSF arg2015a.html |
| 2016 | 5 February to 22 May, 16 rounds, final 29 May | 29 January to 19 June, 21 rounds | RSSSF arg2016.html |
| 2016/17 to 2019/20 | August to June: the class's dates | the same | rules rows |
| 2021 | 16 July to 13 December | 12 March, first play-offs 21 November, end 21 December | en.wikipedia 2021 AFA Liga Profesional de Fútbol, 2021 Primera Nacional |
| 2022 | 3 June to 25 October | 11 February, first play-offs 15 October | en.wikipedia, the pages of 2022 |
| 2023 | 27 January to 30 July | 3 February, first play-offs 27 October | en.wikipedia, the pages of 2023 |
| 2024 | 10 May to 16 December | 2 February, first play-offs 2 November | en.wikipedia, the pages of 2024 |
| 2025 | 23 January, Apertura final 1 June, Clausura final 13 December | 6 February, final 11 October | en.wikipedia, the pages of 2025 |
| 2026 | 22 January, Apertura final 24 May, Clausura final 12 December | 13 February, first play-offs 14 November | en.wikipedia, the pages of 2026 |

2014, second division (RSSSF): in Zone A the 4th, 5th and 6th were level on 30 points and played a single round-robin (11, 15 and 19 December). In Zone B the 5th and 6th were level and played one match at Mendoza (14 December, extra time). Clubs level on points above the line were placed by the table.

In 2020 the Copa de la Liga and the second division's transition tournament (28 November 2020 to 31 January 2021) took the place of the league. The game has the first as a cup (slice 26). It does not play the second: its two promotions are those of row 2019/20 (slice 20).

## Inferences

- The last round of the second division of 2021 to 2026 is one week before the first play-off of the page.
- The rounds of the Apertura end three weeks before its final and those of the Clausura about three weeks before its final. The Clausura of 2025 and 2026 starts on 10 and 23 July. An edition after 2026 takes the window of 2025.
- The change of January is on 5 January: it has no real day.

## The game

Entry 8 of the league table (0xb63fa0) holds the two leagues and the new cups. Its update day is 1 August (0x6678f6..0x667919; the creator 0x832100 writes it again at 0x832323..0x832348). It stays, so the cups of the entry keep their days. The change of January starts ArgPrm and ArgSecond with `season_change_late_start`. `ArgPrm::start_new_season` 0x4056f0 makes the third division exchange (0x40573f), the chain (0x405760, 0x40577c) and the size step (0x405789) before it adds 1 to the edition (0x4057d9). The averages hold no edition (0x406651..0x406699).

Editions: 2013 (August), 2014 (transition), 2015 (January), 2016 (January, the short season), 2016 again (August), 2017 to 2019 (August), 2021 (January) and each January after it. An edition that 0.7.3 made plays to its end, then: 2014 and 2015 stay on the class's calendar to August 2016. An edition of August Y from 2019 is followed by the calendar year Y + 2. The mode is read from the date template, which is in the save (0x6891c0).

A 2014 start keeps the class's calendar until August 2016: the research has no club list of the transition. A 2020 start has no league before 2021.

## Not exact

- A match of the round-robin of three or more level clubs that is level after extra time goes to penalties (the real ones could be drawn). The order is by matches won, then by the table.
- The rows of the transition have no line in the format-row check: it knows one row of a file and season.
- The league table entry keeps its start and end dates and its two-years flag, so labels of a calendar year show two years.
- With changing rules off the window of the start season is kept. A 2023 start with changing rules off ends the Primera in July: the leagues are held back on 1 August (season_change_hold), and the pass still updates their attendances and discipline that day and again in January.
- With changing rules off the Argentine change does not run (calendar years stay). A 2020 start has no league until January 2021.
- With no rules table nothing of the calendar acts.
- `tests/seasons/league_size_run.py` (arg_row_of_edition) and `tests/seasons/rules_report_check.py` read the row of an Argentine edition as season_arg_cal_row does. No game run has shown it.
