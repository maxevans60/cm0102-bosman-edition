# R8 part P2: places of Japan and Finland (issue 156)

Pages read on 6 December 2026. The table is `p2-jap-fin.tsv`: 108 rows, one per league row of J1, J2, the Veikkausliiga and the Ykkönen (Ykkösliiga from 2024), seasons 2001/02 to 2027/28. All four are calendar-year leagues: row 2001/02 holds the year 2002, and the game plays it as edition 2002 (`season_league_edition_row`).

## Sources

- First source: the English Wikipedia season pages (raw wikitext, table result codes and text).
- Second source: RSSSF season pages `tablesj/jap02` to `jap04`, `jpn05` to `jpn09`, `jpn2010` to `jpn2025`, and `tablesf/fin02` to `fin2025`. They give the place marks of each final table (Promoted, Promotion Playoff, Relegation Playoff, Relegated).
- Japan 2026 and 2026/27: jleague.jp pages of the special season (J1 and J2/J3: "no promotion or relegation") and the 2026/27 competition outlines (J1 bottom 3 down, J2 top 2 and the play-off winner up, J2 bottom 3 to J3; period 7 August 2026 to 6 June 2027).
- League decisions read as a third page: jleague.jp news 9521 (J1 entry play-off from 2018), 16863 (no relegation in 2020), 18751 (4 down in 2021), 24240 (2023: 1 down from J1, 3 up from J2).

Counts: agree 100, disagree 0, found 0, no second source 8 (J1 and J2 2027/28; Veikkausliiga and Ykkösliiga 2025/26 to 2027/28, as RSSSF has no 2026 page). Every reconciled place equals the rules row. No row changes.

## What the game plays now

The expected files of the rules report (`tests/seasons/rules_report_expected/*-start.tsv`) run with changing rules off. In that mode the game keeps the 0.7.2 places by design (spec L2): the places code of 0.7.3 slice 4 (`season_sizes_places.c`, `season_playoffs.c`, `season_sizes.c`, `season_sizes_fin.c`) runs only with changing rules on and the league sizes on. So the differences that issue 156 lists are still in the expected files:

- J1 down: 2003 game 2 v table 0, 2008 game 2 v 3, 2019 game 2 v 0, 2020 game 0 v 4 (and 18 clubs v 20).
- J1 and J2 play-offs: 2003, 2005, 2006, 2007, 2017 and 2018 have no J1/J2 tie in the game.
- J2 up: 2008 game 2 v 3, 2011 game 3 v 2.
- Veikkausliiga: 2001, 2005 and 2010 to 2013 keep the class's relegation play-off place.

There is no expected file for 2004 or for 2021 to 2025 with Japan or Finland, so those seasons rest on the code only.

With changing rules on, the code plays the rows (column `game_plays`):

- J1 and J2: the row's direct places each season (`set_places`); J1 16th v J2 3rd over two legs in the real 2004 to 2008 (`season_places_jap_cross`, rows 2003 to 2007); the J2 ladder of the 3rd to 6th (`season_ladder_table.c`) and the one-match J1 entry play-off of 2018, 2019 and 2022; 1 down and 3 up in 2023 so that J1 grows to 20 (`season_places_jap_grows`); the special season of 2026 (`season_jap_vision.c`).
- Veikkausliiga: no relegation play-off in the real 2002, 2006 and 2011 to 2014 (`season_places_fin_no_playoff`), the class play-off in the other seasons.
- Ykkönen from the real 2003: one table with the row's places, the ties with the Veikkausliiga, the ladders of 2022 and 2023, and the relegation ties against clubs of the Second Division groups (`season_fin_first.c`, 0.7.4 slice 16).

So the seasons that issue 156 names for Japan (2003/04, 2004/05, 2006/07 to 2008/09, 2019/20, 2020/21, 2022/23) and for Finland (2001/02, 2005/06) are played by the code with changing rules on. A game run has not checked this (research only).

## Where the game still differs (changing rules on)

1. J2 relegation places (13 rows: 2011/12 to 2018/19, 2020/21, 2021/22, 2023/24, 2024/25, 2026/27). The places go to the J3 League or the JFL. The game has no tier below J2 (Q331), so it plays 0 down. The one exception is 2022/23 (the real 2023), where J2 drops from 22 to 20 and sends 2 clubs to no division (`season_places_jap_j2_down`). These rows need a division the game does not hold. The rows say so already (Pass 2 notes).
2. J2 2020/21 (the real 2021). J1 sends 4 down and J2 sends 2 up, and J2 sends no club down, because its count does not change (22 to 22). I don't know from the code read how the size step brings J2 back to 22 for 2022. A run of 2021 with changing rules on would show it.
3. Veikkausliiga 2001/02 (the real 2002). The real form puts the bottom 4 of the 22-match table into a group of 8 with the Ykkönen top 4, and the bottom 2 of that group go down. The game plays 2 direct places from the 12-club table and no play-off. The form needs no missing division, only a group of two divisions that the game does not build.
4. Ykkönen 2001/02 (the real 2002). Two zones of 9 in real life. The game keeps the class's two groups of 10, its 2 places up, 2 down and 1 relegation play-off place, because the one-table plan skips a "two zones" row. This is open item X06. R4 also leaves it open.
5. J1 and J2 2027/28: no page gives the format. The game plays the last known row (Q248). Open.

## Decisions for Max

1. Veikkausliiga 2001/02 (row nor-fin-7), the `down` count. The text ends "(1)", the outcome (only VPS was a Premier club). `make_rules.py` encodes 2, the bottom 2 of the group. By Q272 the place count is 2. Recommended: keep 2 and write "2" in the cell, with the outcome in the notes.
2. Veikkausliiga and Ykkönen 2001/02 form (items 3 and 4 above). Recommended: keep the nearest form (2 direct places up and down, no mixed group) and close the line of issue 156 for Finland, as the real 2002 is the only season of that form.
3. J2 relegation places. Recommended: close them under Q331 as outside the game, as the rows already note.

## Agreement with R4 and R5

R5 (worktree `research-083-r5`, commit 07acbcfb2, `docs/research/rules-0.8.3/r5-jap-kor.md` and `.tsv`) rewrites the J1 and J2 rows of 2011/12 to 2016/17, 2022/23 to 2026/27 and the 2026 special season. Its `up` and `down` cells are the same as mine in every row, and its 2026/27 rows give J1 3 down and J2 2 up, the play-off and 3 down, from the same jleague.jp outlines. No disagreement on places. R5 finds that the final of the 2023 J2 play-off was at the higher-placed club (Tokyo Verdy's choice of the National Stadium), not neutral. That is a form, not a place.

R4 (worktree `research-083-r4`, commit f8c9179a4, `docs/research/formats-0.8.3/swe-fin.md` and `swe-fin.rows.tsv`) rewrites the Veikkausliiga rows nor-fin-177, 207, 217 and 227 for the European play-off. Their `down` (12th, 1) and relegation play-off (11th v the Ykkönen or Ykkösliiga 2nd, the 2023 ladder) are the same as mine. R4 also keeps the Ykkönen two zones of 2002 (X06) open. No disagreement on places.
