# R8 part C1: English, Scottish, German and French cups (issue 142)

Research of 6 and 7 December 2026. The table is `c1-eng-sco-ger-fra.tsv`, one row per cup per season (216 rows). Every row names its rules row, its sources and its second-source result. The `entry` column is the engine row form: the new clubs of each round, first round first.

Sources: the English Wikipedia season pages, and the French Wikipedia season pages for the two French cups (one publisher). Second sources: the RSSSF season pages of England, Scotland, Germany and France, the RSSSF list of the German super and league cups (PDF), and thefa.com for the FA Trophy. Tie counts on RSSSF were counted per round by script and read by hand where the page layout broke the count.

## FA Cup (`eng_fa_cup`)

- Every season from 2001/02 to 2026/27 has the same game part: 9 rounds from the fourth qualifying round. The 4QR has 64 clubs, round 1 adds the 48 clubs of the third and fourth tiers, round 3 adds the 44 clubs of the top two tiers. Entry `64 48 0 44 0 0 0 0 0`, 156 clubs.
- The class holds 152 entrants (`EngFaCup::collect_entrants` 0x56fab0). The real game part is 156. So 2001/02 is a new row.
- The 4QR clubs: 22 Conference clubs and 42 qualifiers to 2005/06, then 24 and 40. The split is stated for 2001/02 to 2007/08 and 2011/12 to 2022/23. The other seasons are an inference. The 40 to 42 qualifiers come from divisions outside the game, and the engine fills them with other English clubs.
- The replay rows of `tools/seasons/cup_formats/eng.tsv` (2016, 2018, 2020, 2021, 2022, 2024) all agree with the season pages. For 2021/22 the qualifying page shows a replays table in the 4QR, so `R R R E ...` holds.
- Outcomes kept out of the rows: Bury's expulsion in 2019/20 (79 clubs in round 1), one Level 5 club short in 2020/21 and 2021/22.
- Totals for 2001/02 to 2003/04 are an inference: the sum of the round entries on the qualifying pages.

## League Cup (`eng_cc_cup`)

The rounds depend on the count of English clubs in Europe (E), who enter in round 3 (last 32).

| Seasons | Rounds | Entry | E |
|---|---|---|---|
| 2001, 2004, 2009, 2010, 2012 to 2014, 2016 to 2022, 2024 | 7 | 70 15 7 | 7 |
| 2003, 2005 to 2008, 2015, 2023 | 7 | 72 12 8 | 8 |
| 2002, 2011 | 8 | 2 69 13 8 (a preliminary tie) | 8 |
| 2025, 2026 | 8 | 4 68 11 9 (two preliminary ties) | 9 |

- Semi-finals are two legs every season except 2020/21 (single). The type rows of `eng.tsv` (2018, 2020, 2021) agree.
- All 92 clubs are in divisions the game holds. RSSSF tie counts agree for every season to 2025/26.

## FA Trophy (`eng_fa_trophy`)

- The game part starts in the round where the fifth tier enters: the third round to 2004/05, the first round proper from 2005/06 to 2019/20, the third round proper from 2020/21. Each has 64 clubs and six rounds to the final. Entry `64 0 0 0 0 0` every season.
- In that round 40 to 42 clubs come from divisions outside the game (Conference North and South and below). Total entrants run from 177 (2001/02) to 336 (2025/26).
- 2002/03 to 2007/08: the 64 is an inference from the six rounds to the final.
- From 2020/21: single matches, penalties after 90 minutes, extra time in the final only, single-leg semi-finals. The `eng.tsv` row of 2020 has 5 rounds. The real form has 6.
- 2019/20: the two-leg semi-finals were played as single matches in September 2020 (outcome).
- thefa.com confirms the third-round entry of the National League for 2021/22, 2022/23, 2023/24 and 2025/26. The other seasons have no second source.

## Scottish League Cup (`sco_lge_cup`)

- 2001/02 to 2008/09: rounds 1 to 3 plus quarter-finals, semi-finals and final, entry `28 10 4`.
- 2009/10: `32 4 6` (six clubs in Europe).
- 2010/11 to 2015/16: `30 7 5`.
- 2016/17 on: 8 groups of 5, then a last 16. 4 byes and the 4 best runners-up to 2020/21, then 5 byes and 3 best runners-up. The game plays this form already (`season_cups_more.c`, rows 2016 and 2022, byes from the clubs in Europe). So these rows have status `as class`.
- Outside the game: 2 group places to 2020/21 and 3 from 2021/22 for Highland and Lowland League clubs (inference from 40 minus the SPFL clubs not in Europe).

## DFB-Pokal (`ger_cup`)

64 clubs and six single-match rounds every season. It is the class form. The 24 regional cup places mostly go to clubs below the game's third tier (inference). RSSSF agrees on 32 first-round ties.

## DFL-Ligapokal (`ger_lge_cup`)

Pre-season editions of July 2001 to July 2007: 6 clubs, a qualifying round of 4, the champions and the cup winners in the semi-finals. Entry `4 2 0`. 2007 replaced the fifth Bundesliga club with the 2. Bundesliga champions. Not held from 2008/09. The game still plays it every season.

## Coupe de France (`fra_cup`)

Game part from round 7, where Ligue 2 enters: 8 rounds.

| Seasons | Entry | Note |
|---|---|---|
| 2001 | 184 0 18 | 18 Division 1 clubs (inference from the round of 64) |
| 2002 to 2008, 2010 to 2019, 2021 | 176 0 20 | 2002 to 2004 inference |
| 2009 | 172 0 21 | holders Guingamp enter in the round of 64 |
| 2020 | 124 20 23 | COVID-19 paths, see the decisions |
| 2022 | 168 4 20 | four overseas clubs enter in round 8 |
| 2023 to 2026 | 176 4 18 | Ligue 1 of 18 clubs |

- From 2020/21 no extra time before the final. It is stated for 2020/21 and 2021/22. For later seasons it is an inference (no result in the pages went to extra time).
- The round 7 places from earlier rounds go to National and CFA clubs, which the game holds, and to lower and overseas clubs, which it does not. Round 7 and 8 counts have a second source only for 2005/06. RSSSF confirms the round of 64 (32 ties) for 2007/08 to 2018/19.

## Coupe de la Ligue (`fra_lge_cup`)

| Seasons | Rounds | Entry |
|---|---|---|
| 2001 | 6 | 22 21 |
| 2002 to 2004 | 6 | 24 20 |
| 2005 | 6 | 20 22 |
| 2006 | 7 | 6 17 18 2 |
| 2007, 2008 | 7 | 10 15 18 2 |
| 2009 | 8 | 6 17 0 15 6 |
| 2010 to 2012, 2015 to 2018 | 7 | 24 0 14 6 |
| 2013 | 7 | 22 1 14 6 |
| 2014 | 7 | 20 2 14 6 |
| 2019 | 8 | 2 23 0 14 6 |

Not held from 2020/21. RSSSF tie counts agree for every season.

## Disagreements with the rules rows

- fra-8 to fra-62 (2001/02 to 2007/08): the count is "unknown". The table fills 43, 44, 44, 44, 42, 43 and 45.
- fra-98 (2011/12) says 42. The Wikipedia infobox also says 42, but its match list and RSSSF show 12 first-round ties, so 44. Settled at 44.
- fra-116 (2013/14) says 44. The match list and RSSSF give 43 (Nancy exempt to round 2).
- fra-134 (2015/16) says 42 and fra-152 (2017/18) says 43. The places are 44. A club lost its professional status and its opponent got a bye.

## Decisions for Max

1. Coupe de France 2020/21 (fra-178). COVID-19 split the cup into an amateur path and a professional path. Recommended: use the normal row `176 0 20` with the season's new rule (no extra time). The two-path form was a COVID-19 measure, and the places rule keeps the normal form.
2. Coupe de la Ligue 2015/16 to 2017/18. Recommended: keep 44 places. The withdrawals are outcomes.
3. League Cup 2027/28. The count of English clubs in Europe is not known. Recommended: keep the 2026/27 row (nine clubs, preliminary round).
4. FA Cup class count. Recommended: the engine row of 156 clubs in place of the class's 152.
