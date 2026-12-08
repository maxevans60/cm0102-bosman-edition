# R7 part usa-aus-finals (issue 192, items P72 and P73)

All pages were read on 6 December 2026. The rows are in `r7-usa-aus-finals.tsv`, the fact checks in `r7-usa-aus-finals.check.tsv`.

## Scope

- MLS Cup play-offs of the rows 2001/02 (real 2002) and 2022/23 to 2027/28 (real 2023 to 2027 and 2027-28).
- A-League finals series 2005/06 to 2027/28 (rows aus-jap-kor-28 to -50).
- The `playoffs` field of each row is not changed. `fin_plan_aus` reads that text, so the detail is in `format` and `notes`.

## Game now

- `src/recomp_rt/win/season_mls_plan.c`: the play-off table `PLAYOFFS`. 2002 is one bracket of 8 with points series. 2023 to 2026 have the wild card, the best-of-three round one and single matches. 2027 has 8 a conference, single matches, fixed (inference in the code). 2028 has the 16-club two-leg form.
- `src/recomp_rt/win/season_mls.c`: game 1 and game 3 at the better seed. A level series game goes straight to penalties from 2023. A level wild card match goes straight to penalties from 2023. The MLS Cup is at the better club of the overall table from 2012. 2002: a level game has golden goal extra time (the engine's 30 minutes) and then stands as a draw. The third game of clubs level on points goes on to penalties.
- `docs/research/2026-12-06-mls-2027-format.md`: the 2027-28 format and the open points.
- `src/recomp_rt/win/season_aus_finals.c` and `fin_plan_aus` in `season_finals_plan.c`: the Page system of four (2005/06 to 2008/09), the double chance of six (2009/10 to 2011/12), top six with one-match semi-finals (2012/13 to 2020/21), top six with two-leg semi-finals (2021/22 on). The 2022/23 grand final is neutral. 2019/20 is at the clubs' grounds (decision L22).
- `tools/seasons/tie_rules.tsv`: usa_mls no away goals 2003, yes 2014, no 2027. aus_nsl away goals yes from 2005, no from 2021.

## Real format by season

### MLS 2002

- 8 clubs: the two conference winners seeded 1 and 2, then the 6 best other clubs by points.
- Fixed bracket: 1 v 8, 2 v 7, 3 v 6, 4 v 5, then 1/8 v 4/5 and 2/7 v 3/6.
- Quarter-finals and semi-finals are points series. Win 3, draw 1. The first club to 5 points goes on. At most three games.
- Game 1 and game 3 at the higher seed, game 2 at the lower seed (Wikipedia and RSSSF).
- A level game has one sudden-death period of 10 minutes (MLS), then it stands as a draw.
- Clubs level on points after three games play a further sudden-death period. Colorado beat Dallas this way after 4-4.
- MLS Cup: Los Angeles 1-0 New England after sudden death at Gillette Stadium, Foxborough.

### MLS 2023 to 2026

- 18 clubs, the top 9 of each conference.
- Wild card: 8th v 9th, one match at the 8th. A level match goes straight to penalties.
- Round one, best of three: 1st v the wild card winner, 2 v 7, 3 v 6, 4 v 5. Game 1 and game 3 at the higher seed, game 2 at the lower seed. No aggregate. A level game goes straight to penalties.
- Conference semi-finals in a fixed bracket (1/8/9 v 4/5, 2/7 v 3/6) and conference finals: one match at the higher seed, 30 minutes of extra time, then penalties.
- MLS Cup at the finalist higher in the Supporters' Shield table (Columbus 2023, LA Galaxy 2024, Inter Miami 2025).
- 2026 is the same form (MLS, 16 March 2026). It is in progress: the conference semi-finals were on 5 and 6 December, MLS Cup is on 18 December 2026.

### MLS 2027 sprint season

- The top 8 of each conference. A single-elimination bracket in each conference. The conference champions meet in MLS Cup 2027 on Memorial Day weekend.
- MLS says the postseason schedule comes later. Hosts, pairs, re-seeding and extra time are not known.

### MLS 2027-28

- As in the note of 6 December 2026. The first-leg host of the two-leg rounds is not stated. The tie-breaker (extra time or straight penalties) is not decided.

### A-League

- 2005/06 to 2008/09, Page system of four. Two-leg major (1st v 2nd) and minor (3rd v 4th) semi-finals. The lower placed club has the first leg, except the 2005/06 major semi-final (Adelaide, 1st, first) and the 2007/08 minor (Sydney, 3rd, first). Preliminary final at the major semi-final loser. Grand final at the major semi-final winner, except 2007/08 (below). Away goals in two-leg ties (2005/06 page), then extra time and penalties.
- 2007/08: the grand final was at Sydney Football Stadium. FFA chose it in place of Gosford (about 20,000 places). Central Coast was the host club.
- 2009/10 to 2011/12, double chance of six. One-match elimination finals at the 3rd and 4th. Two-leg major semi-final, the 2nd has the first leg. One-match minor semi-final at the higher placed club. Preliminary final at the major semi-final loser. Grand final at the major semi-final winner.
- 2012/13 to 2020/21, top six. One-match elimination finals at the 3rd and 4th. One-match semi-finals at the 1st and 2nd, the 1st against the lower placed winner. Grand final at the higher placed finalist. Extra time and penalties.
- 2019/20: every final was at Bankwest Stadium, Sydney (COVID-19 hub). 2020/21: the Melbourne City semi-final moved to Jubilee Stadium, Sydney.
- Some grand finals were at a larger ground in the host's city (2012/13 Allianz Stadium, 2015/16 Adelaide Oval, 2018/19 Optus Stadium).
- 2021/22 to 2025/26, top six with two-leg semi-finals. The higher placed club has the second leg. No away goals: a level aggregate goes to extra time and penalties in the second leg. Grand final at the higher placed finalist, except 2022/23.
- 2022/23: the grand final was at CommBank Stadium, Sydney, a neutral ground. APL had named Sydney for 2023 to 2025. Only 2023 was played there.
- 2025/26: the same structure (A-Leagues page). Auckland 1-0 Sydney at Go Media Stadium, 23 May 2026.
- 2026/27: top six (season page). Grand final on the weekend of 3 to 6 June 2027. The structure of ties is not announced.
- 2027/28: no finals format is announced.

## Where the game differs (build list)

1. A-League 2007/08 (aus-jap-kor-30): the game plays the grand final at the Central Coast ground. Real: Sydney Football Stadium, a neutral ground. Build: in the `page play-off system` branch of `fin_plan_aus`, give the last tie `FIN_NEUTRAL` when `season == 2007`. Small change. It changes the 2007/08 grand final ground only.
2. MLS 2002 (arg-usa-217): a level game has the engine's 30 minutes of golden goal. Real: one sudden-death period of 10 minutes. See decision 1.
3. MLS 2002: clubs level on points after a third game won inside 90 minutes play a fourth game in the game. Real: a sudden-death period straight after game 3. The code notes this. See decision 2.

No other difference was found. The MLS forms 2023 to 2026 match the game (wild card and round one straight to penalties, game hosts, fixed bracket, MLS Cup host). The 2026 play-offs use the same form. The A-League first-leg hosts, elimination final hosts, preliminary final hosts and grand final hosts match `fin_plan_aus` for every season from 2005/06 to 2025/26, except item 1.

## Inferences

- Away goals 2006/07 to 2011/12: no page names the rule and no tie needed it. The 2005/06 rule holds (as `tie_rules.tsv`).
- No away goals in 2022/23, 2024/25 and 2025/26: no tie tested it. 2021/22 and 2023/24 prove it from the scores.
- 2026/27 A-League finals: the 2025/26 structure is the likely one.
- MLS 2027: the fixed bracket and the higher seed as host stay inferences in the code.
- Dallas v Colorado 2002, game 3: Wikipedia has 1-1 and a series sudden death to Colorado. RSSSF has Dallas 2-1, but its semi-final has Colorado. Colorado went on. The game 3 score is not settled.

## Decisions for Max

1. MLS 2002 sudden death of a level game: keep the engine's 30 minutes of golden goal, or cut it to 10 minutes? Recommended: keep 30 minutes. The draw rule and the points are the same. A 10-minute extra time needs an engine change for one season.
2. MLS 2002 series level after a third game won inside 90 minutes: keep the fourth game (golden goal, then penalties)? Recommended: keep it. It is the nearest form the match engine can play.
3. A-League 2007/08 grand final at a neutral ground (build item 1): build it? Recommended: yes, as `FIN_NEUTRAL` like 2022/23.
4. A-League 2019/20 hub and the 2020/21 moved semi-final: keep the clubs' grounds (L22)? Recommended: keep L22.
5. MLS 2027 hosts and 2027-28 first-leg host and tie-breaker: revisit when MLS announces them? Recommended: yes, keep the code's inferences until then.
