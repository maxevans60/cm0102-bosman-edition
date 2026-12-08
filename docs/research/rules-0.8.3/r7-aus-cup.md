# R7 aus-cup: the Australia Cup (issue 192, item O04)

## Scope

The Australia Cup (FFA Cup to 2021) from the round of 32 to the final, editions 2014 to 2026, and 2027.
Rows follow `docs/research/rules-0.6.0/aus.tsv`: edition E sits in row E/E+1 (2014 in 2014/15, 2026 in 2026/27).
Row 2013/14 is "not held". Row 2020/21 is "not held" (cancelled 3 July 2020). Row 2027/28 is "not known".
Files: `r7-aus-cup.tsv` (15 rows), `r7-aus-cup.check.tsv` (150 facts), `r7-aus-cup-entrants.tsv` (384 clubs, 32 an edition).
Preliminary rounds are out of scope, except the play-offs that fill the round of 32.

## Game now

- `src/recomp_rt/win/season_new_cups.c`: `season_def_aus_cup`, file `new_aus_cup`, entry 9, a new record.
- `tools/seasons/new_cup_forms.tsv`: one form an edition. The round of 32 is `K32 hl c10`, then `K16 c20 hl`, `K8 hl`, `K4 hl`, `K2`. All rounds `E`.
- The draw of every proper round is by chance (no pairing word). `hl` puts the club of the lower division at home, by chance in one division.
- A-League play-off 2021 to 2025: `K4 <T1.9-12n` (2025 `T1.10-13`), pairs by chance, ground by chance.
- 2026: step 9 `K42 n22 @30.6 pg` is one tie of the two weakest winners of any federation, then 21 federation clubs, `<O1n` and South Melbourne (`<F1.2:y`).
- `tools/seasons/new_cup_entrants.tsv` label `z` holds the real round of 32 clubs by name, `y` the NPL or Australian Championship club.
- `docs/research/2026-12-02-new-cups.md`, "Where a form is not the real one": quotas real only where the field is full, the 2026 play-off clubs are not Victorian.

The round of 32 clubs of label `z` match the real lists (checked by name against `new_cup_clubs.tsv`). Gold Coast City holds Palm Beach (one club). Moreland Zebras holds Brunswick Juventus.

## Real format by season

All editions: 32 clubs, five rounds of one match, extra time then penalties. No away goals, no replays.

Quotas of the round of 32 (A-League, FA slot, federations). All rows add up to 32.

| Edition | A-League | FA slot | ACT | NSW | NNSW | NT | QLD | SA | TAS | VIC | WA |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 2014 | 10 | 0 | 1 | 7 | 2 | 0 | 4 | 1 | 1 | 4 | 2 |
| 2015 to 2019 | 10 | 1 NPL champion | 1 | 5 | 2 | 1 | 4 | 1 | 1 | 4 | 2 |
| 2021 | 10 (8 + play-off 2) | 1 NPL champion | 1 | 4 | 2 | 1 | 4 | 2 | 1 | 4 | 2 |
| 2022 to 2024 | 10 (8 + play-off 2) | 0 | 1 | 4 | 2 | 1 | 4 | 2 | 1 | 5 | 2 |
| 2025 | 11 (9 + play-off 2) | 0 | 1 | 4 | 2 | 1 | 4 | 2 | 1 | 4 | 2 |
| 2026 | 10 (all Australian clubs) | 1 Australian Championship | 1 | 4 | 2 | 1 | 4 | 2 | 1 | 4 | 2 |

The NPL champions: North Eastern MetroStars (2015), Blacktown City (2016), Sydney United 58 (2017), Heidelberg United (2018), Campbelltown City (2019), Wollongong Wolves (2021).
2019: Western United and Macarthur FC were not eligible. 2026: Wellington Phoenix and Auckland FC were out.

A-League play-off (two ties, 9 v 12 and 10 v 11, 2025 10 v 13 and 11 v 12):

| Edition | Dates | Ground | Winners |
|---|---|---|---|
| 2021 | 13 and 24 Nov 2021 | Western United at home, then neutral (Adelaide) | Western United, Melbourne Victory |
| 2022 | 12 and 13 May 2022 | the higher-placed club | Newcastle Jets, Brisbane Roar |
| 2023 | 17 and 18 Jul 2023 | Darwin, neutral | Newcastle Jets, Macarthur FC |
| 2024 | 23 and 24 Jul 2024 | Darwin, neutral | Perth Glory, Newcastle Jets |
| 2025 | 13 and 14 May 2025 | Darwin, neutral | Perth Glory, Wellington Phoenix |

2026 Victorian play-off: Victoria had 4 places. Its round 7 had 5 ties. Football Victoria drew 2 of the 5 ties at random. Three winners went straight to the round of 32. The winner of Brunswick Juventus v Oakleigh Cannons hosted the winner of Goulburn Valley Suns v FC Bulleen Lions. Brunswick Juventus beat FC Bulleen Lions 1-0 on 16 June 2026.

First match days (round of 32, round of 16, quarter-finals, semi-finals, final):

| Edition | R32 | R16 | QF | SF | Final |
|---|---|---|---|---|---|
| 2014 | 29 Jul | 16 Sep | 14 Oct | 11 Nov | 16 Dec |
| 2015 | 29 Jul | 26 Aug | 22 Sep | 21 Oct | 7 Nov |
| 2016 | 27 Jul | 24 Aug | 21 Sep | 19 Oct | 30 Nov |
| 2017 | 26 Jul | 23 Aug | 13 Sep | 11 Oct | 21 Nov |
| 2018 | 25 Jul | 21 Aug | 19 Sep | 5 Oct | 30 Oct |
| 2019 | 24 Jul | 21 Aug | 17 Sep | 1 Oct | 23 Oct |
| 2021 | 14 Sep | 17 Oct (N, W), 1 Dec (S, E) | 21 Dec | 18 Jan 2022 | 5 Feb 2022 |
| 2022 | 21 Jul | 10 Aug | 28 Aug | 11 Sep | 1 Oct |
| 2023 | 4 Aug | 26 Aug | 14 Sep | 24 Sep | 7 Oct |
| 2024 | 30 Jul | 25 Aug | 11 Sep | 21 Sep | 29 Sep |
| 2025 | 22 Jul | 10 Aug | 19 Aug | 30 Aug | 4 Oct |
| 2026 | 14 Jul | 8 Aug | 18 Aug | 9 Sep | 10 Oct |

Draw rules:
- 2014 to 2019: the round of 32 was drawn from three pots into fixed positions. Pot A held the four A-League finals semi-finalists of the season before, pot B the other six A-League clubs, pot C the 22 federation clubs. The result was always 3 ties A-League v A-League, 9 ties federation v federation and 4 ties federation v pot A. The round of 16 and quarter-finals used two pots, so that at least 9, 3 and 1 federation clubs reached the round of 16, quarter-finals and semi-finals. The semi-finals were an open draw.
- 2021: the round of 32 and the round of 16 were drawn in four zones. East: NSW and ACT clubs with Central Coast, Macarthur, Sydney FC and Western Sydney. North: QLD and NT clubs with Brisbane Roar. South: VIC and TAS clubs with Melbourne City, Wellington and Western United. West: SA and WA clubs with Adelaide United and Melbourne Victory. The round of 16 joined North and West.
- 2022 on: one pot, open draw, every round. From 2024 the round of 16 draw also fixed the quarter-final and semi-final bracket.

Home side, every edition: a federation club plays at home against an A-League club. In other ties the first club drawn is at home. Wellington Phoenix (and Auckland FC in 2025) always play away, in Australia.
Final: at the ground of a finalist or in its city (2018 venue drawn, from 2022 chosen by Football Australia). 2025: Heidelberg United v Newcastle Jets at Lakeside Stadium, Melbourne.

2027: no edition page and no notice on 6 December 2026. Not known.

## Where the game differs (the build list)

1. B1 Draw 2014 to 2019: the game draws by chance. The real round of 32 had fixed counts: 3 A-League ties, 9 federation ties, 4 federation v pot A (places 1 to 4 of the finals). Rounds of 16 and quarter-finals kept the minimums of 9, 3 and 1 federation clubs.
2. B2 Draw 2021: the round of 32 and round of 16 were drawn in four zones (B2 needs the zone of each A-League club by state).
3. B3 Home rule: `hl` puts the lower-tier club at home in a federation v federation tie. The real rule is the first club drawn. Wellington Phoenix and Auckland FC must never be at home.
4. B4 A-League play-off pairing: real 9 v 12 and 10 v 11 (2025 10 v 13, 11 v 12), the game by chance. Grounds: 2021 Western United at home and one neutral tie, 2022 the higher-placed club, 2023 to 2025 neutral.
5. B5 Dates: 2018 quarter-finals 19 Sep (game 18 Sep). 2022 quarter-finals 28 Aug (game 27 Aug). 2024 play-off 23 Jul (game 20 Jul). 2026 Victorian play-off 16 Jun (game 30 Jun).
6. B6 2021 play-off: real 13 and 24 Nov 2021, after the round of 32 began on 14 Sep. The game plays it on 31 Aug (an inference of 0.7.4).
7. B7 2026 Victorian play-off: two Victorian round 7 winners drawn at random, first drawn at home. The game takes the two weakest winners of any federation.
8. B8 2024 to 2026: the quarter-final and semi-final bracket was drawn with the round of 16. The game draws each round. The chances are the same.
9. B9 2021 withdrawal: Devonport City withdrew, Avondale FC had a bye. A note only.

## Inferences

- The draw rule of 2016 to 2019: the official 2015 draw sheet and the main page say so for "prior years". Every edition from 2014 to 2019 has the same 9, 4 and 3 pattern of ties (inference).
- The play-off pairs of 2021, 2023 and 2025 by table place: from the RSSSF final tables and the pairs (inference). 2022 and 2024 are official.
- The 2014 pot A rule for later years (four finals semi-finalists): stated for 2014 and on the 2015 sheet. Not seen for 2016 to 2019.

## Decisions for Max

1. B1 draw 2014 to 2019. Recommended: add a pairing word for the fixed counts in the round of 32 (pot A as places 1 to 4 of the table). In later rounds pair A-League clubs and federation clubs among themselves first, then mix the rest.
2. B2 zones of 2021. Recommended: yes, a zone pairing by federation (East NSW, NNSW, ACT. North QLD, NT. South VIC, TAS. West SA, WA), A-League clubs by their state, Wellington South, Melbourne Victory West.
3. B3 home rule. Recommended: a new home word: federation club at home against an A-League club, else by chance, New Zealand clubs always away.
4. B4 play-off. Recommended: pairing `pd` on the table places. Ground `hs` for 2021 and 2022, `hn` for 2023 to 2025.
5. B6 2021 play-off date. Recommended: keep 31 Aug 2021. The real date falls after the round of 32 started, which one step cannot play.
6. B7 2026. Recommended: a source of two random Victorian winners of round 7, at home the first drawn, on 16 June.
7. B8 bracket draw. Recommended: no change.
