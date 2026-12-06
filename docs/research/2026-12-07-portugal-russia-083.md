# Portugal and Russia: research for 0.8.3 (issues 173 and 184)

Research agent R3, 7 December 2026. Every page named here was read on 6 or 7 December 2026 (raw wikitext with curl, or the page text). The rows are in `docs/research/rules-0.6.0/por.tsv` and `rus.tsv`. No game code changed. The generated rules table (`tools/seasons/make_rules.py`) changes only in the text columns (`format_text`, `notes`, `sources`). No value column changed. `encode_leagues.py --check`, `encode_rules.py --check`, `make_por_series.py --check`, `make_cups_table.py --check` and the two encode tests pass.

## What the game plays already

The issue tables come from the 0.7.3 check. 0.7.4 built most of the items after it. Sources: `docs/research/2026-12-01-format-items.tsv`, `docs/research/2026-12-02-portugal-third-tier.md`, `docs/research/2026-12-02-cups-part1-rows.md`, `lead-notes/formats-not-exact-0.7.4-detail.md`.

| Item | State on `claude/release-0.8.2` |
|---|---|
| P22 Segunda Liga 17th and 18th v the promotion-group runners-up, 2016/17 | Built (slice 12b) |
| P23 Liga Portugal 2 16th v the Liga 3 club, 2021/22 on | Built (slice 12b) |
| P24 Segunda Divisão B play-out of three, 2001/02 to 2003/04 | Built (slice 12b) |
| P25 Açores tie, 2004/05 | Accepted under L5 (no Terceira Divisão in the game) |
| S12, S13 third tier second stages and play-offs | Built (slices 12b to 12d) |
| O10 Taça da Liga, 2007/08 on | Built (slice 26) |
| P41 Premier League and First League ties | Built (slice 17, away goals 17b). 2019/20 and 2020/21 not played (see decisions) |
| S06 the long season 2011/12 | Built (slice 6) |
| C08 Russian Cup entrants, 2002/03 to 2019/20 | Built (slice 23, third part): the real ties of each round from ru.wikipedia, checked by ctest `season_cup_ties`; fields in `2026-12-02-cup-fields.md` |
| C07 Russian Cup groups and paths, 2020/21 on | Partly built: the groups play, but the bonus point is not set in the rows and the double elimination plays as a straight knockout of 16 (X29 open) |

### Errors in the issue tables

- Issue 173: the column "The game now" is out of date for P22, P23, P24, S12, S13 and O10. All are built. The Taça da Liga row says "Not in the game", but the game has it.
- Issue 173: P25 is accepted under L5, so it is not a gap.
- Issue 184: P41 lists 2019/20 as a season with ties. The ties of 2019/20 were cancelled (rus-tur-19). The 0.7.4 item list leaves 2019/20 out.
- Issue 184: S06 and C08 are built. The "game now" text of C08 ("32 entrants") and C07 ("single matches") is out of date.
- Issue 184: "from 1/512 or 1/256": the pages read here (2001/02, 2015/16, 2020/21, 2021/22, 2022/23) start at the 1/256. Seasons 2003/04 to 2019/20 were not read again in this round (their ties are in `tools/seasons/cup_ties.tsv`).

## Russia (issue 184)

### Russian Cup 2001/02 (X30)

Sources: ru.wikipedia "Кубок России по футболу 2001/2002", RSSSF ruscup02. Both give nine single-match rounds of 54, 28, 14, 16, 16, 8, 4, 2 and 1 ties, so 144 clubs: 108 Second Division clubs in the 1/256 and 2 more in the 1/128 (regional brackets to 14 winners), 18 First Division clubs in the 1/32, 16 top division clubs in the 1/16. This is the same shape as the engine row of 2002 (`tools/seasons/cup_formats/rus.tsv`: entry 108 2 0 18 16). The 1/32 was played on 30 June 2001 and the 1/16 on 21 August 2001 (RSSSF). So the first four rounds were over before the game's first day. Row rus-tur-55.

### Russian Cup 2015/16

ru.wikipedia "Кубок России по футболу 2015/2016": two extra matches of four 1/64 losers (14 and 15 August 2015) for places in the 1/32. The cause was the late move of Torpedo Armavir to the FNL. This is an outcome (Q272), so the 2014 engine row stays right.

### Russian Cup 2020/21 and 2021/22 (C07, X29)

Sources: ru.wikipedia 2020/2021 and 2021/2022 ("Формат розыгрыша"), en.wikipedia 2020–21 and 2021–22 Russian Cup, TASS 24 July 2020.

| Season | Rounds (ties) | Group round | Last 16 | Clubs |
|---|---|---|---|---|
| 2020/21 | 1/256 14, 1/128 20, 1/64 in two paths: 10 ties of 20 FNL clubs, 10 ties of PFL path winners | 10 groups of 3: 10 PFL path winners, 10 FNL path winners, 10 RPL clubs not in Europe | 10 group winners and 6 RPL clubs in Europe (at home), drawn, no bracket | 90 |
| 2021/22 | 1/256 21, 1/128 22, 1/64 18 (11 of the FNL-2 path, 7 of 14 FNL clubs) | 11 groups of 3: 11 FNL-2 path winners, 11 FNL clubs (7 winners and the 4 best of the last table), 11 RPL clubs not in Europe | 11 group winners and 5 RPL clubs in Europe (at home), drawn | 99 |

In both seasons no match has extra time. A level match goes to penalties. In a group, a win gives 3 points, a penalty win 2, a penalty loss 1. The quarter-finals and semi-finals are drawn each round.

### Russian Cup 2022/23 to 2026/27 (C07, X29)

Sources: ru.wikipedia 2022/2023 to 2026/2027, en.wikipedia 2022–23 to 2026–27 Russian Cup and the group table templates, the RFU regulation news of 2023/24 (rfs.ru/cup/news/218421) and of 17 June 2026 (rfs.ru/news/224545), Sovetsky Sport on the 2026/27 draw. The RFU and Sovetsky Sport pages are the second publisher.

RPL path:
- The 16 RPL clubs in 4 groups of 4, pots by the last league table, home and away (6 matches).
- A match level after 90 minutes goes to penalties: win 3, penalty win 2, penalty loss 1, loss 0 (the PW and PL columns of every season's table; the 2026/27 ru page states the points).
- Tie-breaks: points, head-to-head points, head-to-head wins, head-to-head goal difference, head-to-head goals, wins, goal difference, goals, shoot-out goal difference, a draw.
- 1st and 2nd go to the upper bracket, the 3rd to the lower bracket, the 4th is out.

Regions path: six single-match rounds to 4 winners.

| Season | Round 1 | Round 2 new | Round 3 new | Round 4 new (First League) | Clubs |
|---|---|---|---|---|---|
| 2022/23 | 24 (10 amateur, 14 Second League) | 44 (1 amateur, 43 Second League) | 2 (Rotor, Metallurg Lipetsk) | 17 | 103 |
| 2023/24 | 34 (13 amateur, 21 Second League B) | 39 (18 Second League A, 21 B) | 0 | 18 | 107 |
| 2024/25 | 34 | 39 | 0 | 18 | 107 |
| 2025/26 | 28 (15 amateur, 13 Second League B) | 42 (16 A, 26 B) | 0 | 18 | 104 |
| 2026/27 | 24 (16 amateur and media, 8 Second League B) | 44 (15 A, 29 B) | 0 | 18 | 102 |

The engine row of 2022 (entry 34 39 0 18) is right for 2023/24 and 2024/25 only. The build needs rows for 2022 (24 44 2 17), 2025 (28 42 0 18) and 2026 (24 44 0 18).

The second stage (double elimination):
- Upper bracket (the 8 group 1sts and 2nds): two legs, a level aggregate goes straight to penalties (no extra time, no away goals). A quarter-final pairs clubs of different groups, the runner-up at home first (2023/24 draw rules).
- Lower bracket: single matches, level after 90 minutes to penalties. Each round has two stages. Quarter-final stage 1: the 4 regions path winners at home v the 4 group 3rds. Stage 2: the 4 winners v the 4 upper quarter-final losers. Semi-final stage 1: the 4 winners in 2 ties. Stage 2: the 2 winners v the 2 upper semi-final losers.
- Path finals 2022/23: the upper final over two legs. The lower final in two stages: the 2 lower semi-final winners, then the winner v the upper final loser.
- Path finals 2023/24 on: the upper final loser is out. The lower final is one match of the 2 lower semi-final winners, host drawn.
- The superfinal: one match at Luzhniki, the upper winner v the lower winner, level after 90 minutes to penalties (final pages 2024 and 2025: no extra time).
- 2026/27: the same structure with new names (1/8, 1/4, 1/2 for the old quarter-final, semi-final and path final; the last match is "the final"). New host rules: in the upper 1/8 the group runner-up is at home first; in the upper 1/4 and 1/2 the club with fewer group points is at home first; in the second stages of the lower 1/8 and 1/4 a club from outside the RPL is at home, and of two RPL clubs the club out of the upper bracket.

One conflict: the ru page of 2023/24 marks the second leg of Baltika v Lokomotiv (1:1) as after extra time. The en page, the regulation summary of both ru pages and the final pages say no extra time. The row keeps no extra time.

2027/28: no page (en and ru). The row stays unknown. Proposed for the build: the 2026/27 form (inference).

### Premier League and First League ties (P41)

- Away goals 2011/12 and 2012/13: no source on the en and ru season pages. No tie was level (Rostov 4-0 Shinnik and Volga 2-1 Nizhny Novgorod in 2012; Rostov 3-0 SKA-Energiya and Krylia 7-2 Spartak Nalchik in 2013), so the rule decides nothing. Inference: on, as 2013/14. Note in rus-tur-11.
- 2019/20 (rus-tur-19): the ties were in the rules and were cancelled after the FNL stopped (en 2019–20 Russian Premier League).
- 2020/21 (rus-tur-20): the ties were in the rules (en 2020–21 Russian Premier League, "Promotion and relegation"). They were cancelled when the FNL 2nd and 4th failed licensing on 12 May 2021 (en 2020–21 FNL). That is an outcome.
- 2027/28 (rus-tur-27, rus-tur-54): no page. Proposed: the 2026/27 rows (inference).

## Portugal (issue 173)

### Taça da Liga group tie-breaks (O10)

The game ranks a group by goal difference and goals (`2026-12-02-new-cups.md`). The real rule had a third step:
- 2008/09: points, goal difference, goals (en 2008–09 Taça da Liga, table rules).
- 2015/16, 2017/18, 2019/20, 2021/22, 2023/24: goal difference, goals scored, then the lowest average age of the players fielded in the group matches; no head-to-head (en season pages, "Tiebreakers"). Second publisher for 2023/24: Flashscore Portugal on the 2023/24 draw ("média etária mais baixa").
- 2016/17, 2018/19, 2022/23: inference, the rule of the seasons around them.
- 2024/25 on: no groups (8 clubs, knockout).

2027/28 (por-242): no page. The row stays unknown. Proposed: the 2024/25 to 2026/27 form (inference).

### Liga 3, 2026/27 and 2027/28 (P23, S12)

A Bola, 16 July 2026: the format is unchanged, two series of ten, the top four of each to the promotion phase. The en page 2026–27 Liga 3 agrees (20 clubs, 2 from Liga Portugal 2, 4 from the Campeonato de Portugal). The relegation bonus points of 2026/27 are not stated anywhere readable (FPF documents give HTTP 403). The row keeps the rule of 2024/25 and 2025/26 as an inference. 2027/28 (por-238): no page. Down stays unknown. Proposed: 4, as 2026/27.

Note: the general en page "Liga 3 (Portugal)" says the 5th starts the relegation series with 8 points. That is the form of 2021/22 and 2022/23, not of the series of six from 2023/24. The season pages and the FPF format of 2023/24 win.

### Other checks

- por-57 (2007/08): 19 down, as the season page infobox and tables. The "20" of the 0.7.4 not-exact list is from an older row. Settled.
- The knockouts of 8 in 2017/18 and 2018/19 were drawn (season pages, bracket of 2017–18 and 2018–19 Campeonato de Portugal). The game seeds them. See decisions.

## For the build round

1. Russian Cup rows 2020 and 2021: add the bonus point (`pens=1`; the engine has it in `season_cup_groups.c`, C17 to C19).
2. Russian Cup rows 2022 on: the bonus point in the RPL groups, the real regions path entries per season (table above), and the double elimination with stage 1 and 2 of each lower round, the 2022/23 lower final in two stages, and the 2026/27 host rules. The engine cannot play a second chance today (`season_cup_phases_advance`, X29).
3. Taça da Liga: the age tie-break in the group seasons, or accept it (see decisions).

## Decisions for Max

1. Russian Cup 2001/02 (X30): the real cup was in its 1/16 when the game starts. Recommended: keep the class form for 2001/02 (Q152). The early rounds were played before the first day of the game.
2. Russian Cup 2015/16 extra matches of four losers: recommended: not played (an outcome, Q272).
3. Premier League ties of 2020/21: recommended: play them. The rule of the season held them, and the licence refusals are outcomes (Q272).
4. Premier League ties of 2019/20: recommended: play them. L22 plays the FNL in full, so the places exist.
5. Taça da Liga age tie-break: recommended: build it. Use the mean age of the players fielded in the group, which the game can count. If not built, accept it as a known difference.
6. Knockouts of 8 in 2017/18 and 2018/19: recommended: a random draw, as in real life, in place of the seeds.
7. 2027/28 rows with no source (Russian Cup, RPL, First League, Liga 3 down, Taça da Liga): recommended: the 2026/27 form, marked as an inference. The rows stay "unknown" until Max says yes, so the game does not change in this research round.
