# Portugal's third tier after its series (0.7.4 slices 12 to 12d)

Spec: `docs/specs/2026-12-01-release-0.7.4-spec.md`, slice 12 (issue 173). Items P22 to P25, S12 and S13 of `docs/research/2026-12-01-format-items.tsv`. Code: `src/recomp_rt/win/season_por_third.c` and `season_por_third_plan.c`, ctest `season_por_third_plan`. Slice 12b (2 December 2026) plays every form in full: the real group sizes, the relegation groups, the finals, one meeting and neutral grounds, and 2019/20 under L22.

## Real life and the game

The rows of `docs/research/rules-0.6.0/por.tsv` (por_second and por_second_b) give the real formats. The season pages of en.wikipedia.org (Segunda Divisão 2007/08 to 2009/10, Campeonato Nacional de Seniores 2013/14, Campeonato de Portugal 2016/17, 2019/20 and 2020/21, Liga 3 2021/22 and 2023/24, LigaPro 2019/20; read 2 December 2026) give the groups, the points taken in, the legs, the venues and the clubs that went up and down.

The game holds the tier as PorSecondB: three zones of 20 (the class's own table and stage slots 0 and 1). Slice 12c plays the real series of every season from 2002/03 to 2020/21 in it, with changing rules on and the Portuguese extra division (`season_divisions.c`, "Portugal's real series"), and from 2021/22 the two series of Liga 3.

| Seasons | Real form, and the game's |
|---|---|
| 2001/02 to 2003/04 (P24) | three zones of 60, 59 and 59 clubs; the 16th of each zone in a play-out of three, one meeting at neutral grounds; the direct places go down, and 2 (2001/02) or 1 of the three |
| 2004/05 (P25) | lowest Açores club v the Açores champion of the Terceira Divisão: accepted under L5 |
| 2005/06, 2006/07 (S13) | 4 series; the winners in a knockout of four: two-leg semi-finals B v A and D v C (home first), final of one match at a neutral ground; the finalists go up |
| 2007/08 (S12) | 4 series (14, 13, 14, 14); top 6 in a promotion group of 6, the rest in two relegation groups (7th, 9th, 11th, 13th and 8th, 10th, 12th, 14th), all with half points; the last two of 4 (last of 3) and the worse of the two runners-up down; the group winners in the knockout of four (B v A, C v D) |
| 2008/09 (S12) | 4 series (12, 12, 11, 12); the same with one relegation group of 6 or 5, the last three down; B v A, D v C |
| 2009/10 to 2011/12 (S13) | 3 zones (15, 16, 16; 16 each); the winners in a group, home and away, points from 0; the first two go up. 2009/10 and 2011/12: the last 4 of each zone and the 2 worst 12ths (of the 15 clubs: the 11th) down |
| 2012/13 | 3 zones of 16; the winners go up, the last two of each down |
| 2013/14 to 2015/16 (S12) | 8 series of 10; top 2 in two promotion groups of 8 (A to D North, E to H South); winners up and a final at a neutral ground; runners-up two legs (South at home first, 2014/15 North); 3rd to 10th in a relegation group of 8 (half points), the last two down; the 6ths in four two-leg play-outs (pairs and home sides of each season's page), from 2015/16 the winners in two more |
| 2016/17 (S12, P22) | the same, 7th to 10th of neighbouring series swapped, a quarter of the points; the 17th of the Segunda Liga hosts the North runner-up first, the South runner-up hosts the 18th first |
| 2017/18 (S13) | 5 series of 16; the winners and the best 3 runners-up in a knockout of 8 (drawn in real life, by seed here) |
| 2018/19 (S13) | 4 series of 18; the top 2 in the knockout of 8 |
| 2019/20 (S13, L22) | 4 series of 18; in full, the two clubs with the most points a match up, none down |
| 2020/21 (S13) | 8 series of 12; the winners in two groups of 4 (A to D, E to H), a final at a neutral ground; the 2nd to 5th in eight qualification groups (A2 A3 B4 B5, B2 B3 A4 A5 and so on); 22 clubs stay for Liga 3 |
| 2021/22, 2022/23 (S12, P23) | Real: top 4 of each series in two promotion series of 4 (points from 0); winners up and a final at the Estádio Nacional (14 May 2022); the runners-up play over two legs; the winner plays Liga Portugal 2's 16th over two legs; the 5th to 12th in four relegation series of 4 with bonus points (5th 8 to 12th 1), the last of each down (2022/23: the last two, 8 down) | the same: promotion series 1A 2B 3B 4A and 1B 2A 3A 4B, relegation series 5A 7A 9A 11A, 6A 8A 10A 12A and the same of B (the "Format" tables of both season pages) |
| 2023/24 on (S12, P23) | top 4 of each series in one promotion series of 8; the first two go up; the 3rd plays Liga Portugal 2's 16th over two legs (first leg at the Liga 3 club); the 5th to 10th of each series in a relegation series of 6 with bonus points (2023/24: 5th 6 to 10th 1; from 2024/25 also 1, 2 or 3 more from 15, 20 and 25 points, and 0 below 10 points), the last two down; first leg of the tie at the 16th in 2025/26 | the same (2026/27 and 2027/28 as 2025/26: no source yet) |

A reserve side that may not go up into the division above (`season_playoffs_barred`, as the play-off kind) leaves the promotion places to the next club.

## Time

PorSecondB::create_schedule 0x7d1c40 makes 38 dates (29 August to 11 June). A series of n clubs plays the first 2 (n - 1) of them (2 n with an odd count), so a series of 10 ends in January, as in real life, and the second stage follows it. The entry of Portugal waits for the second stage (`season_playoffs_hold`, at most 60 days after the update day, day 170). The wrap of 0x7d1c40 moves the dates earlier only when a form does not fit (no season of the real series needs it).

## Decisions

Lead decisions of slices 12 and 12b (Max, 13 November and 1 December 2026: decide with the recommended answer and act; no cuts).

1. The real series of the rows' clubs text (`season_por_third_series`). create_table 0x7d2400 is wrapped: the tier's clubs, sorted by the compare of the class's own deal (0x53fd40), fill series A (northernmost, the own table) to the last. The builder 0x7d2870 makes slots 0 and 1 for the class; its wrap makes the other slots with the same code. The readers of the class's three tables are covered: the chain 0x7cfbf0, the refill 0x7cff70, the deal 0x7d0210, the reserve sides 0x7d0320 (through the row finder 0x68ab70), the club array 0x7d2b80 and the predicted places 0x7d2cd0.
2. A club ranks by points a match. Seeds play 1 v 8, 4 v 5, 2 v 7 and 3 v 6 in the knockout of 8 (the real pairs were drawn).
3. A new game from 2002 to 2020 takes the season's club list (`make_clubs.py`: three zones in the three divisions, or every series in the North division). With changing rules on and the extra division, a real club that the database does not hold has no stand-in (L28, "Real clubs alone" below).
4. The play-outs of 2013/14 to 2016/17: the pairs and home sides of the pages.
5. Points taken into a group: half, rounded up, in 2007/08 and 2008/09 (the season pages' tables: Ribeirão 44 to 22, Penafiel 50 to 25) and in the relegation groups of 2013/14 to 2015/16 (Fafe 33 to 17); a quarter, rounded up, in 2016/17 ("25% of the first-stage points"); Liga 3's bonus points by place; 0 elsewhere. Checked against every start point of the season pages: 2007/08 54 of 55, 2008/09 45 of 47, 2013/14 62 of 64, 2014/15 63 of 63, 2015/16 64 of 64 (half, rounded up), 2016/17 62 of 64 (a quarter, rounded up). The others differ by one or two points or name a club twice.
6. Finals of one match at a neutral ground: venue flag 4 of the round (as EngFirst's final), which Stadium::set_fixture_venue 0x85c260 gives the nation's stadium or a free venue of the nation. A final between group winners decides the title only.
7. 2019/20 (L22, "play in full"): the season plays in full; then the two clubs with the most points a match of all zones go up and none go down (row por-165; the zones are of one size, so points a match orders as points). LigaPro's own row keeps its 2 down: its reprieve came from the licence refusals of Vitória de Setúbal and Aves, outside the game.
8. 2020/21: with the extra division on, the six other promotion clubs and the 16 qualifiers stay, every other club leaves the tier at the change, and Liga 3 starts with 24 (with the two clubs down from LigaPro).
9. The tie of the Liga 3 club and Liga Portugal 2's 16th, and the two ties of 2016/17, wait for the Segunda Liga's table. Liga Portugal 2's 16th (17th and 18th in 2016/17) holds a relegation play-off place (+0xc0) from the Segunda Liga's set_up_rules.
10. Liga 3's start points from 2024/25: the place's 6 to 1 of the FPF's format of 2023/24 (point 15), and 1, 2 or 3 more from 15, 20 and 25 points of the first stage, 0 in all below 10 points. The rule gives all 24 start points of 2024/25 and 2025/26 (Anadia's 19 points of 2024/25 are in the table of the Portuguese page; the English page has 22). 30 points and more were not seen. The FPF's own documents of 2024/25 on were not readable (HTTP 403).
11. Away goals (`tools/seasons/tie_rules.tsv`, file por_second_b): off in 2005/06 and 2007/08 (two level ties with unequal away goals went to penalties) and 2015/16 (Arões and Nogueirense), on in 2017/18 and 2018/19 (ties decided on them), off in 2024/25 (a level tie with unequal away goals went to extra time). A season without such a tie takes the rule of the same competition: off to 2016/17, on in 2017/18 to 2020/21, Liga 3 off. The caller passes the rule to `season_po_knockout_make_rules`; the other callers of the builder keep away goals on.

## The format table

The notes of each form (`season_shape.h`): play-out `playout:3`; play-off of four `ladder:4`; knockout of 8 `ladder:8`; group of the zone winners `group:3`; 2007/08 and 2008/09 the structure `groups` with `ladder:4`; 2013/14 to 2016/17 `groups` with `ladder:2` and `playout:8`; 2020/21 `group:4`; Liga 3 `ladder:1`; and the Segunda Liga `playout:1` (2021/22 on) or `playout:2` (2016/17). Row por-57 (2007/08) gives 19 down: 5 in each series and 4 in Série B of 13 clubs (the tables and the infobox of the page). Row por-174 (2020/21) gives `group:4`: `tools/seasons/encode_leagues.py` reads "N promotion series of M" as promotion groups of M (po_other `group:M`) and a "qualification series" as no promotion play-off. Row por-165 (2019/20) gives `table` (no play-off, L22).

## Real clubs alone (slice 12d, L28)

A stand-in came from two places. The club moves of a new game filled the division to the row's count (`move_clubs`: the database's own clubs of the division first, then clubs with no division), and `series_table` filled the tier from the pool. Both now stop at the real clubs in a new game with changing rules on and the extra division: `season_divisions_real_least` sets the division's count to the clubs of its list that the database holds, and `series_table` gives each series the size of its own clubs (`season_divisions_por_built`). The class takes the sizes from `rt_por_group_clubs` (0x7d2412) and `rt_por_stage_clubs` (0x7d2965, 0x7d29ff, 0x7d2ab2). After a load the layout is the object's own club counts, at most the row's (the class's zones of 20 are over a size of every row). Liga 3 counts the clubs of each group (`liga3_clubs`).

The clubs that a list leaves out of the three zones go to the Third Division at the club moves, as `series_table` sends them, so the Portuguese Cup still counts them (0x7ce220: the zones and the tier in pass 1, the Third Division and A Lower Division in pass 2, 164 places at 0x7ce234; a club with no division is passed over at 0x7ce37d).

The second stage with a short series: the promotion groups take the places of the form (top 6 in 2007/08 and 2008/09, top 2 in 2013/14 to 2016/17, the first five in 2020/21), and the relegation groups hold the other clubs. In a relegation group at least one club does not go down directly. The last places of a group go down as in real life, and the play-out place is the one above them. Direct places are at most half of a series. A round robin of an odd count rests one club a round, as Série B of 2007/08 (13) and the zones of 19 and 15.

No club of the pool joins a series of a new game. A start on a database of another season can leave a series with few clubs:

- 0 clubs: the series is left out, and the tier has one series less.
- 1 club: no match is possible, so the club joins the smaller neighbouring series (a series of 20 gives it a club instead, as the class's list holds 20: push 0x50 at 0x7d28d3).
- 2 clubs: the series plays its round robin, two matches a club (record_season_honours 0x684640 reads row 2 only with more than 2 clubs, 0x684653..0x684663).

The second stage is left out when the series cannot hold it (`season_por_third_holds`): a series count other than the form's, or fewer clubs in a series than 10 (2007/08), 8 (2008/09), 5 (2013/14 to 2016/17, 2020/21), 8 (Liga 3 of 2021/22 and 2022/23) or 6 (from 2023/24). Then the winners by points a match, and after them the next places, go up to the row's count, and the direct places go down. With fewer than 2 real clubs in all (Liga 3: 4) the extra division is not played. A Liga 3 series of fewer than 2 takes clubs of the other.

Every season database holds every second stage: no season of the table below leaves one out. The starts on the base data (3.9.68) are in `2026-12-02-portugal-third-tier-3968.tsv`, by series and name (the plain names that the club moves match; initials and records made at the start can find more). Starts on other databases are not listed: the log line of the club moves names the missing clubs.

Next seasons: the season change fills the tier to the next row's count, the real clubs of that season in the pool first (by their names, best reputation first), then the pool (`real_first`).

Too few clubs in the whole pool: the series get smaller one club at a time, the largest first (`season_por_third_short`), so the class builds the clubs that there are and its box (por_second_b.cpp line 0x264, 0x7d2a2c) does not come.

The check by name: the long and short names of every Portuguese club of the season's club.dat, by each part of the real name without accents, and the same names in other nations and in none. No real club is missing in 2002/03 (Summer 2002, 59), 2012/13 (September 2012, 48), 2014/15 (October 2014, 80), 2016/17 (October 2016, 80), 2017/18 (October 2017, 80) and 2019/20 (October 2019, 72). The others:

| Season | Start database | Real clubs | Game clubs | Not in the database (by series or zone) |
|---|---|---|---|---|
| 2003/04 | October 2003 | 59 | 57 | Centro: FC Pampilhosa; Sul: CD Santo António |
| 2004/05 | Summer 2004 | 59 | 56 | Norte: Fiães SC; Centro: GD Tourizense, FC Pampilhosa |
| 2005/06 | September 2005 | 58 | 51 | A: União Torcatense; B: Fiães SC, Aliados Lordelo; C: GD Tourizense, FC Pampilhosa, SL Nelas; D: Vitória Setúbal B |
| 2006/07 | Summer 2006 | 56 | 50 | A: AC Vila Meã; B: Fiães; C: SL Nelas, FC Pampilhosa; D: UD Messinense, Eléctrico |
| 2007/08 | November 2007 | 55 | 47 | B: Vila Meã, Fiães; C: Eléctrico, Pampilhosa, Nelas, Sátão; D: Carregado, Messinense |
| 2008/09 | September 2008 | 47 | 40 | B: Aliados Lordelo, Santana; C: FC Pampilhosa, GDR Monsanto, Eléctrico FC; D: AD Carregado, Mineiro Aljustrelense |
| 2009/10 | September 2009 | 47 | 36 | Norte: Aliados FC Lordelo, Padroense FC, Vieira SC; Centro: FC Pampilhosa, Eléctrico FC, Vitória FC do Pico, GDR Monsanto; Sul: Atlético de Reguengos, Aljustrelense, Igreja Nova, Santana |
| 2010/11 | September 2010 ODB | 48 | 40 | Norte: AD Oliveirense, CF Andorinha; Centro: Padroense FC, SC Coimbrões, Aliados FC Lordelo, FC Pampilhosa, Eléctrico FC; Sul: Atlético SC Reguengos |
| 2011/12 | September 2011 ODB | 48 | 47 | Norte: Marítimo B |
| 2013/14 | Autumn 2013 | 80 | 74 | B: Vitória de Guimarães B; D: Lusitano Vildemoinhos; E: Águias do Moradal, Carapinheirense; H: Almodôvar, Ferreiras |
| 2015/16 | October 2015 | 80 | 79 | B: Varzim B |
| 2018/19 | October 2018 | 72 | 67 | A: Chaves B, Mirandês; C: Mação, Santa Iria; D: Vasco da Gama Vidigueira |
| 2020/21 | November 2020 | 96 | 86 | A: Águia Vimioso, Vidago; B: Brito, Rio Ave B; D: Vila Cortez; E: GRAP; G: Belenenses SAD B, Estrela da Amadora, Oriental Dragon, Sporting CP B |
| 2021/22 | October 2021 | 24 | 23 | B: União de Santarém |

Four of these clubs are in the club.dat as a record with no nation, no squad and no division of Portugal: "Clube Sport Marítimo B" (7112, September 2011 ODB), "Sporting Clube de Portugal B" (10920) and "CF Estrela Amadora" (11465, both November 2020), and "UD Santarém" (958, October 2021). They do not play: the original's top-up gives virtual players only to a club with a nation (0x90db33), and the lead's reading of L28 and L29 is that a club with no nation stays out.

Clubs that slice 12c called missing and the database holds under another name: RSC Queluz (2005/06) and Real SC (2008/09, 2010/11) are "Real Sport Club Massamá" (en.wikipedia.org: RSC Queluz redirects to Real S.C., of Queluz). Atlético SC (2011/12), Atl. Reguengos (2014/15) and Atlético de Reguengos (2015/16) are "Atlético Sport Clube" (pt.wikipedia.org: Reguengos de Monsaraz; the record's short name is "Atl. Reguengos"). Oliveirense in Série C of 2016/17 is União Desportiva Oliveirense (the page's link), not a second AD Oliveirense. CD Santo António (2003/04), Mirandês (2018/19) and Estrela da Amadora (2020/21) matched a club of another nation, or of none, in the old check. The lists of 2004/05 (59 clubs) and 2006/07 (56) are from en.wikipedia.org, 2004–05 Segunda Divisão B and 2006–07 Segunda Divisão (read 2 December 2026).

Expected file `changing-2020-...-spain-portugal.tsv`: not regenerated, not proved. The lines of por_second_b 2020 that the new sizes change wait for a run with `--update-expected`.

2026/27: the saved page en.wikipedia.org "2026-27 Liga 3" names 20 clubs (2 from Liga Portugal 2, 4 up) and points to the format of 2023/24. It gives no bonus rule (audit J, S12).

Audit J, S13: the start of 2010/11 is September 2010 ODB; June 2010 holds the same 40 of 48.
