# R8 part C4: Copa do Brasil, Copa dos Campeões, US Open Cup, Korean FA Cup (issue 142)

Research of 6 December 2026. The table is `c4-bra-usa-kor.tsv`, one row per cup and season (108 rows). All four cups are calendar-year cups: row 2001/02 holds the edition of 2002. Every page in `sources` was read today with curl. Wikipedia is one publisher in all languages. The second publishers are RSSSF, the CBF, US Soccer, MLS and club sites, and national newspapers (Jornal do Brasil, Jornal de Brasília, Netflu, O Povo, BNews, NBC Sports, Sports Illustrated, Dailian, Goal Korea, Kyongbuk Maeil, Money Today).

Every engine row in the table is a valid knockout. Each round holds an even count, the last round holds 2, and the entry sum equals `entrants`. The check is in the script that wrote the table.

## How the class forms were read

The `game_form` column comes from the round records that each class's `create_round_table` writes (byte +0x21 is the legs, +0x1a the ties) in `build/recomp/gen`, and from the function map:

- BraCup (0x427700): 7 rounds, 71 clubs, entry 54 7 5 5 0 0 0, every round over two legs.
- UsaOpenCup (0x90b170): 5 rounds, 32 clubs, one match, extra time and penalties.
- KorFaCup (0x66a720): 5 rounds, 32 clubs, one match.
- BraChampCup (0x425c10): 9 clubs, a preliminary group of 3, two groups of 4, then semi-finals and a final.

## Copa do Brasil (`bra_cup`, rules rows bra-136 to bra-162)

| Seasons | Entrants | Rounds | Entry | Form |
|---|---|---|---|---|
| 2002, 2004 to 2012 | 64 | 6 | 64 | every round over two legs |
| 2003 | 65 | 7 | 2 63 | a one-match Paraná qualifying tie, then 64 |
| 2013 to 2015 | 87 | 8 | 2 79 0 0 6 | two-leg preliminary tie, 6 Copa Libertadores clubs in the round of 16 |
| 2016 | 86 | 7 | 80 0 0 6 | 6 clubs in the round of 16 |
| 2017 to 2020 | 91 | 8 | 80 0 0 0 11 | rounds 1 and 2 one match, 11 clubs in the round of 16 |
| 2021 to 2025 | 92 | 7 | 80 0 12 | rounds 1 and 2 one match, 12 clubs in round 3 |
| 2026 | 126 | 9 | 28 74 4 0 20 | rounds 1 to 4 one match, Série A in round 5, one-match final |
| 2027 | 128 | open | open | announced: Série A in round 5 |
| 2028 | open | | | nothing published |

No Copa do Brasil page shows extra time in any season, and two-leg ties went straight to penalties. So two-leg rounds have the type `LP`. Away goals come from `tie_rules.tsv`, which already holds the changes of 2015 and 2018.

These rules have no type word:

- 2002 to 2016: in rounds 1 and 2, an away win by 2 goals or more in the first leg ends the tie. The engine would play the second leg.
- 2017 to 2025: in round 1, a level match sends the better-ranked club through. The row keeps `.` for that round. With `.`, the engine copies the class round, which has two legs. A new type word (one match, the better-ranked club goes through on a draw) would hold it. That is a shape change for the lead.
- 2026: the pages do not state the level rule of rounds 1 to 4 or of the one-match final. Those rounds keep `.`.

Inferences: 2027 has a total (128) but no published round split. The 2026 form plus 2 clubs in round 3 does not make a knockout, so the row stays open.

Outside the game: none known. The game holds Série A, B and C and the state leagues. The state-league entrants below Série C are in the game only where their state league is held. I don't know the count per season.

Disagreements with the rules rows:

- bra-137 (2003): the row says 64 on pt.wikipedia and 65 on en.wikipedia. RSSSF lists 64 clubs in the national draw and a separate Paraná qualifying match, Paraná v Coritiba. The table counts 65 with a one-match preliminary round.
- bra-136 to bra-146: the text "Copa Libertadores clubs do not enter" agrees.
- bra-161 (2027): the total of 128 agrees (O Povo, BNews, 9 and 10 October 2026). The start date moved from 18 February to 6 January.

## Copa dos Campeões (`bra_champ_cup`, bra-190 to bra-216)

2002 was the last edition. It had 16 clubs in four groups of four, a single round robin with each group in one city. Then came one-match quarter-finals, one-match semi-finals and a two-leg final. RSSSF and the 2002 Wikipedia page agree. The en.wikipedia main article says the quarter-finals had two legs. Both other pages show one match, so the table keeps one match. The row agrees with bra-190. The class plays 9 clubs in another group form, so 2002 is a `new row` for the group engine. The type `E` of the one-match rounds is an inference, because no page states their level rule. From 2003 the cup is not held. That needs the idle object of 0.6.0 part 21b, which already lists this cup.

## US Open Cup (`usa_open_cup`, arg-usa-271 to arg-usa-297)

| Seasons | Entrants | Rounds | Entry | MLS enter |
|---|---|---|---|---|
| 2002 | 32 | 6 | 16 8 8 | round 3 (8) |
| 2003 | 34 | 7 | 8 8 10 8 | 2 in round 3, 8 in round 4 |
| 2004 | 40 | 7 | 16 8 8 8 | 2 in round 3, 8 in round 4 |
| 2005, 2006 | 42 | 8 | 4 14 8 8 8 | 4 in round 3, 8 in round 4 |
| 2007 to 2011 | 40 | 6 | 32 0 8 | round 3 (8) |
| 2012 | 64 | 7 | 32 16 16 | round 3 (16) |
| 2013 | 68 | 8 | 4 34 14 16 | round 3 (16) |
| 2014 | 80 | 8 | 16 40 8 16 | round 4 (16) |
| 2015 | 91 | 9 | 4 40 21 9 17 | round 4 (17) |
| 2016 | 91 | 8 | 46 19 9 17 | round 4 (17) |
| 2017 | 99 | 8 | 56 24 0 19 | round 4 (19) |
| 2018 | 97 | 9 | 6 49 22 0 20 | round 4 (20) |
| 2019 | 84 | 8 | 38 25 0 21 | round 4 (21) |
| 2020, 2021 | not held | | | COVID-19 |
| 2022 | 103 | 8 | 32 46 17 8 | 17 in round 3, 8 in the round of 32 |
| 2023 | 100 | 8 | 28 46 18 8 | 18 in round 3, 8 in the round of 32 |
| 2024 | 96 | 8 | 64 0 16 16 | 8 first teams in the round of 32, 11 reserve sides in round 1 |
| 2025 | 96 | 8 | 64 0 16 16 | 16 first teams in the round of 32 |
| 2026 | 80 | 7 | 64 0 16 | 16 in the round of 32 |
| 2027 | 96 | 7 | 64 32 | all 27 in the round of 64 |
| 2028 | open | | | |

The splits come from the round counts of the Wikipedia pages and the entry tables. RSSSF confirms 2002 to 2009, and US Soccer confirms 2022 to 2027. Two splits need a note:

- 2023 and 2024 count the places, with one club that withdrew or forfeited (see the notes column).
- 2024 MLS reserve rule: 8 MLS first teams entered. The other MLS clubs sent their MLS Next Pro sides (11 in round 1). From 2027 an MLS Next Pro side of an MLS club may not enter.

Types: `E` where the rules row says extra time, then penalties. The row keeps `.` where the penalties are unknown (2002 to 2004, 2011, 2013, 2026, 2027). The class round is already one match with extra time and penalties.

Outside the game: only US-based clubs enter (Q288). The game holds MLS and draws ten clubs from each of two US lower competitions. Every amateur and Open Division club is outside the game: 16 in 2002, 32 from 2007 to 2011, and 32 from 2024 to 2027. The engine fills those places with other clubs of the nation (L33).

Disagreements with the rules rows:

- arg-usa-283 to arg-usa-288 (2014 to 2019) say "80 or more". The real counts are 80, 91, 91, 99, 97 and 84.
- arg-usa-292 (2023) says 100 and agrees with US Soccer. Wikipedia lists 99 after a withdrawal.
- arg-usa-297 holds the real season "2027/28". As a calendar-year cup the row holds 2028, and nothing is published for it.

## Korean FA Cup and Korea Cup (`kor_fa_cup`, aus-jap-kor-406 to 432)

The rules rows said "entrant count not found" for 2002 to 2025. All of those seasons are now found:

| Year | Entrants | Rounds | Entry | Note |
|---|---|---|---|---|
| 2002 | 46 | 7 | 8 28 4 6 | November to December |
| 2003 | 48 | 6 | 32 16 | national rounds only (inference) |
| 2004 | 47 | 6 | 30 17 | one qualifier withdrew |
| 2005 | 32 | 5 | 32 | equals the class form |
| 2006 | 40 | 6 | 16 24 | |
| 2007 | 37 | 7 | 8 4 22 3 | two-leg final |
| 2008 | 42 | 8 | 8 4 4 24 2 | |
| 2009 | 47 | 8 | 12 6 0 29 | |
| 2010 | 49 | 7 | 18 7 24 | |
| 2011, 2012 | 47 | 7 | 16 6 25 | |
| 2013 | 64 | 7 | 32 16 16 | |
| 2014 | 72 | 7 | 40 20 12 | |
| 2015 | 79 | 8 | 16 30 21 12 | |
| 2016 | 83 | 8 | 28 20 23 12 | two-leg final |
| 2017, 2018 | 86 | 8 | 34 17 23 12 | two-leg final |
| 2019 | 86 | 8 | 34 17 23 12 | two-leg semi-finals and final |
| 2020, 2022 | 60 | 7 | 32 16 8 4 | universities out; two-leg final |
| 2021 | 59 | 7 | 30 17 8 4 | two-leg final |
| 2023 | 58 | 7 | 28 18 8 4 | one-match final |
| 2024 | 59 | 7 | 30 17 8 4 | Korea Cup; two-leg semi-finals |
| 2025 | 58 | 7 | 28 18 8 4 | two-leg semi-finals |
| 2026-27 | 63 | 8 | 8 26 17 8 4 | every tie one match |

The 2026-27 edition runs from June 2026 to June 2027. It sits in row 2025/26, as the rules row has it (Q276: the season of its first match). Rows 2026/27 and 2027/28 stay open.

Inferences:

- 2003: a regional group stage and a university path came before the play-off round. The row counts only the national rounds (48). The regional clubs are a qualifying stage outside the game.
- 2021: 31 clubs were drawn in round 1 and one went through by default. The row gives that club a round 2 place, because an engine round needs an even count.
- Two-leg rounds have the type `L` (extra time, penalties, away goals). The rules rows say the away goals were decided only in 2021, so the away-goal part of earlier finals is an inference.

Outside the game: the game holds only the K League, as the rules table has no other Korean division. Every club below the top division is outside the game: K League 2, the National League, K3, K4, K5 and the universities. The class already fills 22 places with Korean clubs from outside the K League.

Disagreements with the rules rows: none on the rounds. aus-jap-kor-406 to 429 can now hold the counts above. aus-jap-kor-411 (2007, two-legged final) agrees. aus-jap-kor-423 (2019, two-leg semi-finals) agrees.

## Counts

108 rows:

- agree: 45
- disagree: 4 (3 settled, 1 open)
- found: 2
- no second source: 57 (26 of them are the not-held Copa dos Campeões rows, and 5 are open rows)

## Decisions for Max

1. Korean FA Cup 2020 semi-finals. The KFA plan of February 2020 (Goal Korea) gives two-leg semi-finals. Wikipedia shows one-match semi-finals in the season played under COVID-19. Recommended: the played form, one match (the row as written). I don't know if the KFA changed the rule before the round.
2. Copa do Brasil round 1 from 2017 (a level match sends the better-ranked club through) and the early-round away-win-by-2 rule of 2002 to 2016. Recommended: keep the engine's nearest form and accept the difference, because both need a new type word. The rows mark the round 1 rule with `.`. Without a new word, `.` must become `P` before the rows go into `tools/seasons/cup_formats/bra.tsv`, because `.` copies a two-leg class round.
3. US Open Cup 2016, 2023 and 2024 entrant counts. US Soccer gives the places (92 announced in 2016, 100, 96). Wikipedia gives the clubs that played (91, 99, 95). Recommended: places, as Q272 says, for 2023 and 2024 (100 and 96). For 2016, keep 91, because the 92 announced places make no knockout with the announced entry rounds (48 in round 1 and 20 USL clubs give 22 winners, and 9 NASL clubs make an odd round 3).
