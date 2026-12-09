# R8 part C3: Irish, Northern Irish and Welsh cups (issue 142)

Research of 6 December 2026. The table is `c3-irl-nir-wal.tsv`, one row per cup and season (243 rows, 27 for each of nine cups). Every page in `sources` was read today with curl: Wikipedia as raw wikitext (`action=raw`), RSSSF as HTML. Wikipedia is one publisher, RSSSF the second. The script that wrote the table checks every knockout row: each round holds an even count, the last round holds 2, and the entry sum equals `entrants`.

Not in this part: the Irish Cup (`nir_cup`, already in `tools/seasons/cup_formats/nir.tsv`) and the Welsh League Cup (issue 177).

## How the rows were made

- The tie count of each round comes from the season pages: RSSSF match lines, Wikipedia tie numbers or match boxes. The new clubs of round r are 2 × ties(r) − ties(r − 1). So byes count as entry in the round where the club plays first.
- `types`: `R` where drawn ties were replayed, `E` where extra time and penalties decided, `L` for two-leg rounds, `G` for a group stage, `P` for straight penalties. The FAI Cup final keeps `.` in replay seasons, because no page states its rule.
- "Outside the game": the game holds the top two divisions of Ireland and Northern Ireland and the top division of Wales (`tests/reference/league_sizes.tsv`). A count marked "(inference)" is the entrants less the clubs of the divisions the game holds.
- Irish seasons: row 2001/02 holds 2001/02. Row 2002/03 holds the 2003 edition (decision D1). From row 2003/04 the row holds the next calendar year (row 2003/04 is 2004), the same as the league rows. Leinster and Munster keep split-season labels.

## The class forms (game_form)

Read from the function map (`docs/research/function-map/<file>.cpp.md`). The function map names are hints: this part did not read the functions' code. Before a slice builds on these forms, read the code at the cited addresses (legs and replays of each class round especially, which the map does not give).

| Cup | Class form |
|---|---|
| `ire_chal_cup` | 6 rounds, 42 clubs, entry 20 22 0 0 0 0 |
| `ire_lge_cup` | 8 groups of 3, one round robin, winners to quarter-finals, semi-finals, final |
| `ire_leinster_cup` | 16 clubs, 4 knockout rounds |
| `ire_munster_cup` | 20 clubs, 5 rounds from a preliminary round |
| `ire_pres_cup` | 1 match: the two highest Leinster clubs of last season |
| `ire_super_cup` | 4 clubs, one round robin |
| `nir_lge_cup` | 20 clubs, 4 groups of 5, one round robin, top two to the quarter-finals |
| `wel_cup` | 5 rounds, 32 clubs |
| `wel_prm_cup` | 12 clubs, 2 groups of 4 home and away, top two and 4 seeded clubs to the quarter-finals |

`ire_lge_cup`, `nir_lge_cup` and `wel_prm_cup` are League-based classes with group stages. The engine section of `2026-12-01-format-shapes.md` names only ItaCup and HolCup as League-based classes that it builds. The lead must decide whether the engine can take rows for these three.

## FAI Cup (`ire_chal_cup`)

| Rows (real) | Entrants | Rounds | Entry | Notes |
|---|---|---|---|---|
| 2001/02 (2001/02) | 43 | 6 | 22 21 | round 1 results not on RSSSF; 22 is an inference from the 11 non-league clubs of round 2 |
| 2002/03 (2003) | 41 | 6 | 18 23 | Belgrove had a bye to round 2 |
| 2003/04 to 2006/07 (2004 to 2007) | 42 | 6 | 20 22 | the class form |
| 2007/08 (2008) | 44 | 7 | 4 18 22 | league clubs in round 3 |
| 2008/09 (2009) | 48 | 7 | 12 14 22 | |
| 2009/10 (2010) | 47 | 7 | 10 15 22 | |
| 2010/11 (2011) | 45 | 7 | 4 20 21 | |
| 2011/12 to 2017/18 (2012 to 2018) | 40 | 6 | 16 24 | 2014: 39, entry 14 25 |
| 2018/19 (2019) | 40 | 6 | 16 24 | no replays from here, except a quarter-final replay in 2021 |
| 2019/20 (2020) | 19 | 5 | 6 13 | league clubs only (COVID-19) |
| 2020/21, 2021/22 (2021, 2022) | 38 | 6 | 12 26 | |
| 2022/23, 2023/24 (2023, 2024) | 40 | 6 | 16 24 | |
| 2024/25, 2025/26 (2025, 2026) | 44 | 6 | 24 20 | |
| 2026/27, 2027/28 | open | | | not played yet |

Outside the game: the non-league clubs, 19 to 26 a season (none in 2020). Each row's notes give the count.

Disagreements with the rules rows:
- wal-nir-irl-319 (2013/14, the 2014 cup) says 40. RSSSF and the Wikipedia round text give 39 (7 first-round ties, 6 byes, 19 league clubs). The Wikipedia lead and teams table say 40. Settled at 39.
- wal-nir-irl-19 and wal-nir-irl-44 say unknown. The table fills them (43, inference, and 41).
- wal-nir-irl-644 (2026/27) gives "44 (2026 entry)". The 2027 cup is not announced, so the row stays open.

## League of Ireland Cup (`ire_lge_cup`)

| Rows (real) | Entrants | Form |
|---|---|---|
| 2001/02 | 21 | knockout, two-leg final; real byes make round 1 odd, so the row 10 11 0 0 0 keeps the 13 ties before the quarter-finals (inference) |
| 2002/03 (2003) | open | only the quarter-finals on are on RSSSF |
| 2003/04 (2004) | 24 | 8 groups of 3, the class form |
| 2004/05 to 2018/19 | 22 to 29 | knockouts with byes, 5 or 6 rounds |
| 2019/20 (2020) | 22 | abandoned in round 1 (decision D2) |
| 2020/21 on | not held | |

Outside the game: 1 to 7 a season (regional league sides, A Championship clubs). wal-nir-irl-120 (2005/06, the 2006 cup) says 25 (inference). RSSSF lists 8 first-round ties and 8 new clubs in round 2, so 24 (Wikipedia lists one first-round tie only).

## Leinster Senior Cup (`ire_leinster_cup`)

Not held from 2001 to 2009, abandoned in 2019/20 and not held to 2021/22. The real cup is mostly junior and intermediate clubs, all outside the game. From 2012/13 to 2022/23 the 11 or 12 Leinster league clubs enter at the last 16, with 4 or 5 qualifiers: that part is the class form. Known rows: 2010 (20 clubs, 8 12 0 0 0), 2012/13 (39, 16 12 0 11), 2015/16 and 2018/19 (30, 6 5 2 5 12), 2022/23 (32, 12 4 5 11). Seasons with incomplete pages stay open. From 2023/24 a qualifying stage gives 5 places, but it is not a straight knockout: losers of rounds 1 and 2 play again. Then come 4 groups of 4 with the 11 league clubs, and the quarter-finals. Those rows stay open.

wal-nir-irl-646 (2026/27) gives 29 entrants as "13 qualifiers plus 11 league clubs and 5 group places". The 5 group places are filled by the qualifiers, so the sum counts them twice. The article's own figures make 24 (13 plus 11).

## Munster Senior Cup (`ire_munster_cup`)

No season page and no second publisher was found. Held every season except 2020/21 (no final listed). Rounds and entrants stay open.

## President's Cup (`ire_pres_cup`) and Super Cup (`ire_super_cup`)

The LFA President's Cup (2001/02, 2002/03) is one match, the class form. The FAI President of Ireland's Cup (from 2014, rows 2013/14 on, 2020 cancelled) is one match too. Its clubs are the league champions and the FAI Cup winners, but the class picks the top two Leinster clubs. That is an entry rule, not a round form. The Super Cup of 2001 (one round robin of 4) is the class form. It was not held after 2001. No second publisher was found for either cup.

## Northern Ireland League Cup (`nir_lge_cup`)

| Rows | Entrants | Form |
|---|---|---|
| 2001/02 | 20 | 4 regional groups of 5, top two to the quarter-finals; semi-finals over two legs |
| 2002/03 | 20 | the class form |
| 2003/04 to 2007/08 | 16 | 4 groups of 4, home and away, top two to the quarter-finals |
| 2008/09 | 29 | qualifying tie, then two-leg ties to the quarter-finals; Premiership clubs in round 3 |
| 2009/10 | 26 | two-leg ties to the quarter-finals |
| 2010/11 to 2022/23 | 35 to 42 | single matches, extra time and penalties, 6 rounds |
| 2023/24 to 2025/26 | 38 | a preliminary round of 12 Premier Intermediate clubs |
| 2020/21 | not held | |
| 2026/27, 2027/28 | open | the Premier Intermediate League ended |

Outside the game: none to 2009/10. Then the third-tier clubs: 16 (2010/11 to 2013/14), 15, 14, then 12 (2016/17 to 2019/20, 2022/23), 11 (2021/22), 14 (2023/24 to 2025/26). These counts are inferences from the division sizes. wal-nir-irl-514, -539 and -564 (2021/22 to 2023/24) say unknown. The table gives 35, 36 and 38. wal-nir-irl-464 (2019/20) says 36. The draw had 36, but Lurgan Celtic left, so 35 played.

## Welsh Cup (`wel_cup`)

The real cup has 81 to 284 clubs. The game holds only the top division (12 to 18 clubs), so 63 to 268 entrants a season are outside the game. The table keeps the real rounds and the round in which the top division enters. As with the Belgian Cup (`2026-12-02-cup-engine-rows.md`), the engine's fit makes the first rounds smaller. Every round is one match with extra time and penalties.

- 2001/02 to 2009/10: 7 or 8 rounds. Most top-division clubs enter in round 2, some in round 3.
- 2010/11 to 2019/20: 9 rounds (two qualifying rounds). The 12 top-division clubs enter in round 3, the last 32.
- 2021/22 on: 9 rounds. The Cymru Premier clubs enter in round 2, the last 64 (16 clubs in 2026/27).
- 2015/16: open (the page lists the first qualifying round and the quarter-finals on only). 2020/21: not held. 2027/28: open.

Disagreements:
- wal-nir-irl-232 (2010/11) says 158, from the Wikipedia infobox. The round lists give 170: 169 ties, and the text says qualifying round 2 held the 30 winners and 66 new clubs. RSSSF has the last 16 on only (decision D3).
- 2004/05, 2005/06, 2008/09: RSSSF and Wikipedia differ by one or two first-round ties (decision D4).
- 2014/15 and 2022/23: the Wikipedia pages allow two totals (193 or 195, 249 or 253). The rows take the tie numbers of the page.
- wal-nir-irl-632 (2026/27, 284) agrees.

## Welsh Premier Cup (`wel_prm_cup`)

2001/02 to 2003/04 is the class form: 12 clubs, 2 groups of 4 home and away, 4 seeded clubs at the quarter-finals. For 2001/02, RSSSF lists the quarter-finals on only. From 2004/05 to 2007/08 there were 16 clubs in a knockout (RSSSF: 4, 4 and 4 ties, entry 8 4 4 0 0). The cup was not held from 2008/09. Cardiff City, Swansea City and Wrexham are clubs of the game's English divisions. Newport County, Merthyr Tydfil and Colwyn Bay are outside the game (inference).

## Decisions for Max

- D1. Row 2002/03 of the Irish cups covers two real editions: the interim FAI Cup of July to October 2002 (42 clubs, the class form) and the 2003 cup (41). Recommended: the 2003 edition, as the league rows of 2002/03 hold 2003.
- D2. The League of Ireland Cup 2020 was abandoned in round 1. Recommended: the row keeps the drawn form (22 clubs, 12 10 0 0 0), under the rule that a stopped season keeps what was set before it.
- D3. Welsh Cup 2010/11: 170 (round lists) or 158 (infobox). Recommended: 170, since the round text supports it and the engine needs the split by rounds.
- D4. Welsh Cup 2004/05, 2005/06 and 2008/09: RSSSF (113, 116, 130) or Wikipedia (111, 115, 132). Recommended: RSSSF. The difference is in the first round only, which the engine makes smaller anyway.
- D5. Leinster and Munster Senior Cups: most real clubs are junior and intermediate clubs outside the game, and most rounds are not on any page found. Recommended: no engine rows. Both cups keep the class form in every held season, and the not-held seasons come from the rules rows.
