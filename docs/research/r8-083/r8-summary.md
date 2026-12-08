# R8 research for 0.8.3: national cups (issue 142) and places (issue 156)

Research only, 6 and 7 December 2026, from `claude/release-0.8.2` (ce1eb148d). No game code, no game runs. Six research agents wrote one part each. Each part has a table and a note in this folder. Every row cites its pages. Each filled fact has a second-publisher check (column `check`).

| Part | Issue | Competitions | Rows |
|---|---|---|---|
| `c1-eng-sco-ger-fra` | 142 | FA Cup, League Cup, FA Trophy, Scottish League Cup, DFB-Pokal, DFL-Ligapokal, Coupe de France, Coupe de la Ligue | 216 |
| `c2-por-nor-swe-fin-pol-cro` | 142 | Taça de Portugal, Norwegian Cup, Svenska Cupen, Finnish Cup (not 2016/17 to 2020/21), Polish Cup, Croatian Cup | 157 |
| `c3-irl-nir-wal` | 142 | FAI Cup, League of Ireland Cup, Leinster, Munster, President's and Super Cups, NI League Cup, Welsh Cup, Welsh Premier Cup | 243 |
| `c4-bra-usa-kor` | 142 | Copa do Brasil, Copa dos Campeões, US Open Cup, Korean FA Cup | 108 |
| `p1-cro-gre` | 156 | Prva HNL, Druga HNL / Prva NL, Greek top two tiers | 162 |
| `p2-jap-fin` | 156 | J1, J2, Veikkausliiga, Ykkönen | 108 |

## Scope of issue 142

Every nation of the game is in one of the issues 167 to 193. So the part of issue 142 that is not in those issues is a set of cups, not of nations. These are the national cups with no per-season engine rows in `tools/seasons/cup_formats/` and no line in issues 167 to 193. Super cups of one match are out: they have no rounds or entrant counts to change.

## What the game already plays (not a research gap)

- Cups not held in a season: the rules rows hold `not held`, and the cup breaks code of 0.6.0 slice 21b plays them (`season_cup_breaks.c`, `season_kind_cup_breaks.c`). Examples are the Ligapokal after 2007, the Coupe de la Ligue after 2020, the Welsh Premier Cup after 2008 and the Copa dos Campeões after 2002.
- The Scottish League Cup group stage from 2016/17 (`season_cup_groups.c`).
- The DFB-Pokal in every season. The Norwegian Cup in 24 seasons. These are rows of status `as class`.
- FA Cup replays by season (`cup_formats/eng.tsv`). C1 found that every row agrees with the season pages.
- Issue 156: with changing rules on, 0.7.3 and 0.7.4 slice 14 play every form that the last comment of the issue lists. This covers the Croatian two-group seasons, the Greek play-off groups and rounds, the ties between tiers and the Super League's 4 down in 2014/15 (P1). The J1 and J2 places and the Finnish play-offs of the issue are played too (P2, from the code).

## Real gaps

1. Engine rows for the cups of this folder: rows of status `new row` in the four cup tables (about 290). They are ready for a build slice.
2. Before a row can play, the class needs the slice 21 wrap and an `ENGINE_COUNT` line. Only `fin_cup` has it among the C2 cups (C2). `ire_lge_cup`, `nir_lge_cup` and `wel_prm_cup` are League-based classes. The engine builds only ItaCup and HolCup of that kind (C3).
3. Two Copa do Brasil rules have no type word: the away win by two goals that ends a tie (2002 to 2016), and the better-placed club that goes through after a level round 1 match (from 2017) (C4).
4. The Norwegian autumn-to-spring cup from 2025/26 needs a dates row on the class rounds, plus one row of 80 clubs for 2025/26 (C2).
5. Issue 156, still different with changing rules on:
   - Relegation play-offs against third-level clubs, 12 Croatian and Greek rows. The game does not hold the third tier (L5).
   - J2 relegation to the J3 League or the JFL, 13 rows. The game does not hold them (Q331).
   - Six rows with unknown places in the rules table. P1 found the places: see decision P1-4.
   - Finland 2001/02: the mixed promotion and relegation group and the two zones (open item X06).
   - J2 2020/21: I don't know how the size step takes J2 from 24 back to 22 clubs. One game of 2021 with changing rules on shows it.

- The `game_form` column of `c3-irl-nir-wal.tsv` comes from the function map names only. Read each class's code before a build slice relies on it (repo `CLAUDE.md`).

## Errors in the issue tables

- Issue 142 says that the Croatian Cup already matches real life. That is true only to 2013/14. From 2014/15 the legs differ. In every season the real one-match rounds have extra time, and the class goes to penalties after 90 minutes (C2, from CroCup 0x517740).
- Issue 142 lists the Coppa Italia, KNVB Cup, Belgian, Danish, Russian, Turkish and Greek Cups, the Japanese cups, the K League Cup and the Welsh League Cup as fixed formats. 0.7.4 slices 5, 23 and 24 built engine rows for them.
- Issue 156: the Greek Football League counts of 16 clubs (2006/07, 2012/13) were fixed in 0.7.3 (commit a7036f60e). The cause was the pool division: the databases keep the small Greek clubs in the Greek Lower Division (P1).
- Issue 156: the rules report expected files run with changing rules off. So the J1, J2 and Finnish differences in them are the base game by design, not faults (P2).
- Rules rows corrected from pages: FAI Cup 2014 39 clubs (wal-nir-irl-319), League of Ireland Cup 2006 24 (wal-nir-irl-120), Leinster Cup 2026/27 24 (wal-nir-irl-646), Coupe de la Ligue 2011/12 44 (fra), Coupe de France counts fra-98, fra-116, fra-134, fra-152, the Korean FA Cup and US Open Cup counts that the rules rows left as unknown or "80 or more".

## Agreement with R4 and R5

P2 read R5 (commit 07acbcfb2) and R4 (commit f8c9179a4). Both give the same up and down places in every row that overlaps. R5 found that the 2023 J2 play-off final was at the ground of the higher club. That is a form, not a place. No disagreement is open.

## Decisions for Max (recommended answer first)

Issue 142:
- C1-1. Coupe de France 2020/21: the normal row (176, 0, 20) with that season's rule of no extra time, not the COVID-19 two-path form.
- C1-2. Coupe de la Ligue 2015/16 to 2017/18: keep 44 places. The withdrawals are outcomes.
- C1-3. League Cup 2027/28: keep the 2026/27 row (nine English clubs in Europe, preliminary round).
- C1-4. FA Cup: an engine row of 156 clubs in place of the class's 152.
- C2-1. Taça de Portugal 2011/12: 173 clubs (infobox and rules row), not 172.
- C2-2. Taça de Portugal 2015/16 to 2019/20: count the repechage clubs as new clubs of round 2.
- C2-3. Taça de Portugal 2001/02 to 2007/08: keep the total and the rounds where the top tiers enter. Round 2 takes the rest, as the KNVB Cup rows do.
- C2-4. Change the issue 142 text: the Croatian Cup matches real life only to 2013/14.
- C2-5. Norway from 2025/26: a dates row on the class's 7 rounds, plus one 2025/26 row of 80 clubs.
- C3-1. Irish row 2002/03: the 2003 FAI Cup, to match the league rows.
- C3-2. League of Ireland Cup 2020: keep the drawn form (22 clubs, entry 12 10 0 0 0).
- C3-3. Welsh Cup 2010/11: 170 clubs (round lists), not 158 (infobox).
- C3-4. Welsh Cup 2004/05, 2005/06, 2008/09: the RSSSF counts.
- C3-5. Leinster and Munster Cups: no engine rows. They keep the class form.
- C4-1. Korean FA Cup 2020 semi-finals: one match, as played.
- C4-2. Copa do Brasil: accept the two rules with no type word as a known difference. Write `P` for those rounds in place of `.` before the rows go into `bra.tsv`.
- C4-3. US Open Cup: count places (Q272): 2023 100, 2024 96. 2016 stays 91.

Issue 156:
- P1-1. Croatia 2005/06: the play-off form of 2004/05 (Q272). The rows now give the outcome.
- P1-2. Croatia 2008/09: Druga HNL 4 up and the 5th in the play-off against the Prva HNL 12th (the 5th is an inference).
- P1-3. Greece 2010/11: 2 down and a play-out group of the 13th to 16th for one place, as 2009/10.
- P1-4. Fill the unknown rows: gre-pol-cro-360 up 2, 363 down 5, 58 down 3, 53 and 54 down 2 (53 and 54 are inferences).
- P2-1. nor-fin-7 `down`: write 2, the places of the group, with the outcome in the notes.
- P2-2. Finland 2001/02: keep the nearest form and close the Finnish line of issue 156.
- P2-3. J2 relegation places: close them under Q331 as outside the game.
