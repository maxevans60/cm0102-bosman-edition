# The play-offs of the Argentine leagues (0.7.4 slice 20, issues 158 and 181)

Read 2 December 2026. The season is the rules row: row 2014 is the 2015 season, row 2015 the 2016 tournament, row 2022 the 2023 season, row 2025 the 2026 season. Code: `src/recomp_rt/win/season_arg_po.c`, the pure rules `season_arg_po_plan.c` (ctest `arg_po_plan`). Each row's ties are the piece `form:` of the format table (`tools/seasons/play_off_forms.tsv`).

## Primera División

| Row | Form | Sources |
|---|---|---|
| 2012, 2013 | Superfinal: the winners of the Torneo Inicial and the Torneo Final, one match at a neutral ground (Mendoza, La Punta). That of 2012/13 is a league title, that of 2013/14 a national cup (Copa Campeonato). The winner plays the next Supercopa Argentina and is Argentina 1 of the Copa Sudamericana. Each tournament's champion had a place in the Libertadores (Vélez and Newell's in 2014, San Lorenzo in 2014 and River Plate in 2015), so the other champion comes second; then the season's table. | en.wikipedia 2012–13 and 2013–14 Argentine Primera División season; es.wikipedia Campeonato de Primera División 2012-13 and 2013-14, Copa Campeonato; RSSSF arg2013 |
| 2014 | Liguilla Pre-Libertadores: the four best clubs after the champion and the runner-up, 4th v 7th and 5th v 6th in one match at the better club (the 3rd had a place), a final of two legs, the better club at home second. Liguilla Pre-Sudamericana: the next 12, best v worst in one match at the better club (the Copa Argentina's club, the holder of the Libertadores and the relegated clubs are left out), then the 6 winners and the 2 losing semi-finalists, 1st v 8th to 4th v 5th, two legs, the better club at home second. | es.wikipedia Campeonato de Primera División 2015 and Anexo:Liguilla pre-Sudamericana 2015; RSSSF arg2015a |
| 2015 | Two zones of 15. The final of the zone winners and the match of the runners-up, both at a neutral ground. The final's clubs are Argentina 1 and 2 of the Libertadores, the match gives 3 and 4, then the table. | en and es.wikipedia 2016 |
| 2010, 2013, 2014 | Two clubs level on the average at a relegation line play one match at a neutral ground: Huracán 0-2 Gimnasia (18th and 19th, 22 June 2011), Colón 0-1 Rafaela (18th, 24 May 2014; "the tournament rules established ... a playoff game"). 2015: goal difference orders the averages "but not relegation". | en.wikipedia 2010–11, 2013–14; RSSSF arg2015a |
| 2022, 2024, 2025 | Clubs level on points at the annual table's relegation place play one match at a neutral ground, extra time and penalties (Gimnasia 1-0 Colón, 1 December 2023). Later rows keep it (Q248). | en.wikipedia 2023, 2025 and 2026 AFA Liga Profesional de Fútbol |
| 2002 to 2011 | The promoción: the 17th of the averages v the 4th of the second division, the 18th v the 3rd. 2008/09 Rosario Central (17th) v Belgrano (4th), Gimnasia (18th) v Rafaela (3rd); 2009/10 Rosario Central v All Boys, Gimnasia v Rafaela; 2010/11 River Plate (17th) v Belgrano (4th), Gimnasia (18th) v San Martín (3rd); 2011/12 San Martín (17th) v Rosario Central (4th), San Lorenzo (18th) v Instituto (3rd). The Primera club plays the second leg at home and stays on a level aggregate. | es.wikipedia Campeonato de Primera División 2008-09 to 2011-12 (Promociones) |

## Second division

| Row | Form | Sources |
|---|---|---|
| 2001 | The class's own form: Apertura of 25, Clausura of 3 zones of 8, the Reducido, two promoción ties (item X03). | en.wikipedia 2001–02 Primera B Nacional |
| 2002 to 2006 | Apertura and Clausura of 20 clubs, the Clausura the return matches. The two winners play a final of two legs; the winner is the champion and goes up. Its loser plays the best other club of the overall table over two legs for the second place. With one club first in both, that club goes up and the next two of the overall table play for the second place. The better placed club of the overall table plays the second leg at home. Level: extra time and penalties (2003/04: the golden goal decided Instituto v Almagro, and Almagro beat Huracán 4-3 on penalties after extra time; 2005/06: extra time). The golden goal of 2003/04 is in `tools/seasons/tie_rules.tsv`; no source names one for 2002/03. | es.wikipedia Campeonato de Primera B Nacional 2002-03 to 2006-07; RSSSF arg2-03 to arg2-07 |
| 2002 | The next club of the overall table plays the 17th of the Primera; the second final's loser plays the 18th. | the same |
| 2003 | The next two clubs play a tie of two legs for the 17th's opponent. | the same |
| 2004 to 2006 | The next four clubs play the Reducido, best v worst, two legs; its winner plays the 17th. A level aggregate goes to the better placed club (2006/07: Tigre, "ventaja deportiva"). | the same |
| 2007 to 2011 | The relegation play-offs against Primera B Metropolitana and Torneo Argentino A: the game holds neither division (P69, accepted under L5). | RSSSF arg2-08 |
| 2013 | Three up. The 3rd and the 4th level on points play one match at a neutral ground (Independiente v Huracán, 11 June 2014). | en and es.wikipedia 2013–14 |
| 2019 | Cut short on 28 April 2020: no club went down. | en.wikipedia 2019–20 Primera Nacional |
| 2023 | Two zones of 19. Each club meets its rival of the other zone twice, the clubs that rest in each round. | en and es.wikipedia 2024 Primera Nacional |
| 2024, 2025 | The Reducido's final has two legs; level on aggregate it goes to penalties. | en.wikipedia 2025 and 2026 Primera Nacional |
| 2025 | Two zones of 18 with a round of rivals on the 7th and the 25th matchday. | en and es.wikipedia 2026 Primera Nacional |
| 2026, 2027 | No format is announced: the edition plays the form of row 2025 (Q248). | |

The zones of rows 2019, 2020 and 2022 to 2025 and the rivals of 2023 and 2025: `docs/research/arg-zones-0.7.4/second.tsv`, from the standings and the interzonal tables of en.wikipedia.

## Not stated in the sources

- The level rule of the Superfinal and of the Liguillas (no match of them ended level): extra time and penalties.
- A tie-break of more than two level clubs ("extra matches would be played", 2025): the clubs play in turn from the best place, the loser against the next, and the last loser goes down (up to four clubs).
- The second title match of a half (2006 and 2008 Aperturas) and the relegation tie-breaks of the second division are not part of the items.

## The original's code

- `League::record_final_positions` 0x68aa30 writes club +0x5f from the rows of the league object; ArgPrm's chain calls it (vtable +0xa4 at 0x406807 and 0x406811). `Conmebol_Seeding` collects it at 0x4c63ba and sorts the clubs by nation, division and place (0x4c6410).
- `ArgSecond`'s vtable 0x9673d8: add_result 0x685d30, advance_stage 0x4080c0, the result handler 0x408cd0 (status 0 for the winner at 0x408d54, the staff record 0x869480 at 0x408d66), set_up_rules 0x407e50 (rule flags 3 at 0x407ec0).
- `League::record_season_honours` 0x684640 adds its history row with 0x4afce0 (object, first, second, third, host) at 0x684771.

## Relegation of the second division by averages (audit H, rows 2002 to 2011)

Read 2 December 2026: es.wikipedia Campeonato de Primera B Nacional 2002-03 to 2011-12 (Descensos, Tabla de promedios), es.wikipedia Anexo:Clubes directamente afiliados a la AFA.

- Points over matches of three seasons. Rows 2002 and 2003: one table for each affiliation, the last of each goes down. Rows 2004 to 2011: the last two of one table.
- A club that went up and came back after one season counts its season before. The pages of 2007-08, 2009-10 and 2010-11 state it. The tables show it from 2004-05 (Atlético de Rafaela 77, -, 58) to 2011-12 (Quilmes 64, -, 72).
- Affiliation: the zone record of the club (+0x60). The databases hold Rosario Central, Newell's Old Boys, Unión and Colón in the Interior Zone, and they are direct affiliates (Unión is in the Metropolitana table of 2003-04).
- The third club of 2004/05 and 2005/06 lost a promoción against a club of a division that the game does not hold. The two rows give 2 direct places, as rows 2007 to 2011.
- Code: `season_arg_second_averages_down` (season_sizes_arg_second.c), the pure rule `season_arg_second_avg_pick` (ctest `arg_po_plan`). The original's class does the same for its two worst averages at 0x408666..0x4086f5. `ArgSecond::update_relegation_averages` 0x409c20 clears the record of each club that leaves (0x409f46..0x409fb6). The chain 0x4067f0 (0x405735) moves clubs before the swap 0x4068d0 calls it (0x4068f9).
- Not built: the match between clubs level on the average at the line (Defensores de Belgrano v Chacarita Juniors, 25 June 2005). The worse place of the table goes down.
- Not built: the earlier points of the clubs in a start after 2001. The averages of a start begin with its first season.
