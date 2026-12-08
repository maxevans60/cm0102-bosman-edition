# R7 part intl (issue 193, items C29 to C36, calendar moves O31)

Research only. Pages read on 6 December 2026. Rows: `r7-intl.tsv` (19 rows, ids of `rules-0.6.0/continental.tsv`). Checks: `r7-intl.check.tsv` (44 facts: 30 agree, 13 found, 1 no second source, 0 disagree, 0 conflict).

## Scope

The open items of the "game now" notes only: X98 (Asian Cup joint qualifying), Africa Cup 2006 and 2010 qualifying, X96 and X97 (UEFA Nations League ties), the 2026-27 UEFA Nations League, Gold Cup and Champions' Cup golden goal, the OFC 2004 qualifying hosts, the Gold Cup Prelims of March 2027, the OFC Champions League 2025 play-offs and the CONCACAF Champions Cup 2027 and 2028. The Asian Cup of 16 and the Copa América 2020 have no open item and no row here.

## Game now

- `docs/research/2026-12-02-concacaf-ofc.md`: Champions Cup chain from 2002 to 2027, 2028 repeats the last row (Q248). OFC 2025: one club a nation, no tie. 2004 OFC qualifying: one host for both groups. Gold Cup Prelims days of March 2027 are an inference.
- `docs/research/2026-12-02-nations-finals.md`: UEFA ties of March 2022 to March 2027 built. X96 and X97 not built. Asian Cup 2019, 2023 and 2027: real second-round teams stand in (X98). Africa 2006 and 2010 read the game's World Cup African section.
- `lead-notes/formats-not-exact-0.7.4-detail.md`, "From 28c", "From 29 and 29c", "From audit J": the same gaps, plus golden goal in the Gold Cups of 2002 and 2003 and the Champions' Cup 2003.

## Real format by season

Asian Cup qualifying, joint rounds (X98):

| Cup | Round 1 | Round 2 (joint) | Play-off round | Round 3 |
|---|---|---|---|---|
| 2019 | 12 teams, 6 ties, March 2015 | 8 groups of 5. 8 winners and 4 best runners-up (12, host UAE among them) to the finals. 16 to round 3 | two rounds, 11 teams, 8 places, June to October 2016 | 6 groups of 4, home and away, 28 March 2017 to 27 March 2018, top two (12). Draw 23 January 2017 |
| 2023 | 12 teams, 6 ties, June 2019 | 8 groups of 5. 8 winners and 5 best runners-up (13) to the finals. 22 to round 3 | one round, 4 teams, 2 ties, October 2021 | 6 groups of 4, one round robin at one ground per group, 8, 11 and 14 June 2022. Winners and 5 best runners-up (11). Draw 24 February 2022 |
| 2027 | 20 teams, 10 ties, October 2023. 3 best losers to round 3 | 9 groups of 4. Winners and runners-up (18, host Saudi Arabia among them) to the finals. 18 to round 3 | one round, 6 teams, 3 ties, 5 and 10 September 2024 | 6 groups of 4, home and away, 25 March 2025 to 31 March 2026, winners only (6). Draw 9 December 2024 |

The groups of each round 3 are in the notes of the rows. RSSSF and the AFC agree.

Africa Cup qualifying: 2006 took the top three of each of the five final World Cup groups, and Libya (fourth) took the place of host Egypt. 2010 took the top three of each of the five round-3 groups, with host Angola. Angola and South Africa played round 2 for one cup each and went out there. RSSSF agrees. The game's rule matches both.

UEFA Nations League:

- 2024-25: March 2025 quarter-finals and A/B, B/C play-offs (20 and 23 March). C/D play-offs on 26 and 31 March 2026: Gibraltar v Latvia and Malta v Luxembourg. Latvia and Luxembourg won, so no team moved.
- 2026-27 (system changed 15 September 2026): league phase 24 September to 17 November 2026. On 25 and 27, 28 and 30 March 2027: quarter-finals, A/B play-offs (two lowest A thirds and two best A fourths v B runners-up) and B/C play-offs (B fourths v C runners-up). B and C winners and all six D teams go up. The two lowest A fourths go down. Draw 20 November 2026. Finals 9 to 13 June 2027. The UEFA paper agrees.
- X96, World Cup 2026: draw 13 December 2024 with placeholders. Groups A to F of 4, G to L of 5. The four quarter-final winners go to groups of 4. A group of 5 holds at most one March team, which has the March days free. Groups of 5 alone play March and June 2025. Groups of 4 start in September 2025.
- X96, Euro 2028: draw 6 December 2026, Belfast, with the same rules. Groups of 5 alone play 26 and 29 March and 11 to 15 June 2027. Groups of 4 start on 23 to 25 September 2027.

CONCACAF and OFC:

- Gold Cup 2002: golden goal in knockout extra time (Costa Rica 2-1 Haiti), then penalties. 2003: golden goal in the semi-final (USA 1-2 Brazil) and the final (Mexico 1-0 Brazil). Champions' Cup 2003: golden goal in the extra time of a second leg (America 0-4 Toluca, 92nd minute). RSSSF marks each "asdet".
- OFC 2004 qualifying, 10 to 19 May 2004: Group 1 at Honiara (Solomon Islands), Group 2 at Apia (Samoa).
- Gold Cup 2027 (new format, 5 November 2026): 16 teams, 2 groups of 8, 4 matches each, top four to the quarter-finals. Higher-placed teams meet lower-placed teams. Knockout of one match. 17 June to 11 July 2027. Draw 8 April 2027. Prelims: 7 two-legged ties in March 2027, days not known.
- CONCACAF Nations League 2026-27: the quarter-final pairs follow the pre-seed rank and the group record. Finals 25 to 28 March 2027 at SoFi Stadium.
- Champions Cup 2027: round one 2 to 25 February, round of 16 9 to 18 March, quarter-finals 6 to 15 April, semi-finals 27 April to 6 May, final 5 June. Draw 21 December 2026. 2028: not announced.
- OFC Champions League 2025: the national play-off rule is on the page, but every entrant is a league champion. Play-offs are found for the 2024 edition only. Whether play-offs were held for 2025: not known.

## Where the game differs (build list)

1. B1 (X98): Asian Cup 2019, 2023 and 2027 must take their direct places (12, 13, 18) and their round-3 and play-off entrants from the game's own World Cup Asian rounds 1 and 2, as Africa 2006 and 2010 do. The real teams no longer stand in.
2. B2 (X98): play-off rounds as the table gives (2019 two rounds, 2023 one round of 4, 2027 one round of 6 with the 3 best round-1 losers direct). Round-3 places: top two (2019), winners and 5 best runners-up (2023), winners only (2027). Check each against `season_nat_qual_rules.c` (inference: some may already match).
3. B3 (X96): draw the World Cup 2026 European groups on 13 December 2024 and the Euro 2028 groups on 6 December 2026, after the Nations League phase. Pairs that meet in March take a placeholder. QF winners go to groups of 4. A group of 5 holds at most one March team.
4. B4 (X96): groups of 5 alone play the March and June days (2025, 2027). The March team of a group of 5 sits out those two March days. Groups of 4 start in September.
5. B5 (X97): ruled by Max (D1).
6. B6: golden goal in the knockout extra time of the Gold Cups 2002 and 2003 and in the extra time of the Champions' Cup 2003 (second legs).
7. B7: OFC 2004 qualifying, Group 2 at Apia (Samoa), Group 1 at Honiara. The host table needs two hosts that year.
8. B8: Gold Cup 2027 in the new form: 2 groups of 8, 4 matches each, top four to quarter-finals by placing, one-match knockout, no third place, 17 June to 11 July. Draw 8 April 2027. The rules row had 19 June and "format unknown".
9. B9: rules rows only (no game change): int-continental-278 (2026-27 promotion system), int-continental-281 (pairs and finals), club-world-484 (2027 dates), club-world-503 (2028 not announced).

## Inferences

- Gold Cup 2002 and 2003 group matches end level with no extra time (inference, the usual rule).
- OFC 2025: the entrants are champions with no play-off (inference from the champion labels, no result found).
- Champions Cup 2028: the 2024 to 2027 form (Q248, inference).
- B2: which round-3 forms the game already has is not checked here (no code read).

## Decisions for Max

- D1 (X97): in a game that starts in 2025/26, play the two C/D ties of 26 and 31 March 2026 with Latvia, Luxembourg, Gibraltar and Malta? Recommended: yes, with an object for the late stage only. A tie the game plays may move a team, as the other late ties do.
- D2 (B8): build the new Gold Cup 2027 form now? Recommended: yes, it is the last Gold Cup in the table and later rows repeat it.
- D3: 2023 Asian Cup round 3 was moved by COVID-19 from home and away (March 2021 to March 2022, two play-off rounds) to one round robin in June 2022. Recommended: the original plan, as Q277 does for the finals.
- D4: Gold Cup Prelims days of March 2027 are not known. Recommended: keep the slice 28c inference until CONCACAF gives days.
- D5: the 2027 Gold Cup gives six places in a 2028 Copa América in the United States (one publisher, 24 November 2026). Recommended: record only, no build until a second source and the rules exist.
