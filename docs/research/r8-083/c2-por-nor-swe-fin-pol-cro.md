# C2: Portuguese, Norwegian, Swedish, Finnish, Polish and Croatian cups (issue 142)

Research only, 6 December 2026. The table is `c2-por-nor-swe-fin-pol-cro.tsv`: one row per cup and season, 157 rows (Finland leaves out 2016/17 to 2020/21, which are R4's issue 179). Pages were read on 6 December 2026 as raw wikitext (`action=raw`) and raw RSSSF HTML. Each row's `sources` names its pages.

## How the rows were made

- `entrants` is the real count: the page's infobox, its round table or its sentences.
- `entry` is an engine row (a knockout, even counts, last round 2). When the real cup had byes or odd counts, the clubs with a bye count as new clubs of the next round. When a page gives only the total, rounds 1 and 2 take the rest of the total and the stronger clubs enter where the text says. That split is marked "(inference)" in `notes`. A row with no usable counts has `entry` "open".
- `types` uses E for one match (extra time and penalties), R for one match with a replay, P for penalties after 90 minutes, L for two legs and G for a group stage. The away goals rule and golden goal come from `tools/seasons/tie_rules.tsv`, not from these rows.
- `status` compares rounds, types, entry and groups with the season before. `as class` means the real rounds, entry and legs equal the class form.
- The class forms come from `create_round_table` of each class in the original (3.9.68). I read the round fields of PolCup 0x7c8040 and CroCup 0x517740, which section 4 of the round record does not list:
  - PolCup: 7 rounds of 4, 16, 16, 8, 4, 2 and 1 ties. The new clubs are 8, 28 and 16. Rounds 1 to 3 are one match (+0x0d 0x403, 3, 0x403). The last 16, quarter-finals, semi-finals and final are two legs (+0x21 2, second leg +0x0f 3).
  - CroCup: 6 rounds of 16, 16, 8, 4, 2 and 1 ties. The new clubs are 32 and 16. Rounds 1 to 3 are one match with +0x0d 1 (penalties after 90 minutes, no extra time). The quarter-finals, semi-finals and final are two legs, with +0x0f 1, 3 and 1.
  - PorCup 0x7cdc40 has 64, 41, 29, 15, 7, 4, 2 and 1 ties, with 128, 18, 17 and 1 new clubs (164). It has an odd count after round 4, which the class handles itself.
- Only `fin_cup` is a class that the engine builds (`ENGINE_COUNT`). For the other five cups, a row needs the slice 21 wrap and an `ENGINE_COUNT` line first (format-shapes, "For slices 23 to 29").

## Portugal (`por_cup`)

- 2001/02 to 2007/08: 9 rounds (rounds 1 to 6, quarter-finals, semi-finals, final). Tier 3 enters in round 2, the Liga de Honra in round 3 and the Primeira Liga in round 4. 2001/02 replays draws to the quarter-finals. From 2002/03 every round is one match with extra time and penalties.
- 2008/09: 8 rounds. The Liga de Honra enters in round 2, the Primeira Liga in round 3, and the semi-finals have two legs. This form plays to 2025/26.
- 2015/16 to 2019/20: the repechage draws 14 to 22 first-round losers back into round 2. The engine cannot do this, so the row counts them as new clubs of round 2. Entry then sums to more than the real distinct clubs (see `notes`).
- 2026/27: the Primeira Liga clubs (14) enter in round 3 and the 5 European clubs in round 4. The semi-finals are one match (rules row por-231; the page does not show them yet).
- Inferences: the split of rounds 1 and 2 in 2001/02 to 2007/08 and 2011/12. The real 9-round cups had byes in rounds 1, 5 and 6, and a knockout of 9 rounds needs 64 clubs in round 4. So the row keeps the total and the rounds where tiers 1 and 2 enter, and round 2 takes the rest (tier 3 and the byes).
- Outside the game: the district clubs and every tier below the game's third division (por_second_b), about 60 to 140 clubs each season.
- Rules rows: they agree on totals and round counts. por-15 (2002/03) says "inference: page lists round 4 onward", which is still true.

## Norway (`nor_cup`)

- 2002 to 2019 cups, and 2021 to 2025: 128 clubs in the competition proper, all in round 1, 7 rounds, one match each. This is the game form (class NorCup with row nor_cup 2002), so these rows are `as class`. The regional qualifying rounds are outside the game. Of the 128 places, about 100 go to clubs below the game's two divisions.
- 2020: not held (COVID-19). The game holds it (an accepted not_held difference).
- The 2021 cup ran from July 2021 to 1 May 2022, and the 2022 cup to 20 May 2023. The shape did not change.
- 2025-26 (rules row nor-fin-244): the first autumn-spring cup, with 80 clubs. Round 1 has 64 clubs without the Eliteserien, and the 16 Eliteserien clubs enter in round 3. It has 7 rounds.
- 2026-27 (nor-fin-254): 128 clubs in round 1 (84 direct, 44 from district qualifiers), 7 rounds. The shape is the class's, but the dates run from August to May. The class plays April to November, so the autumn-spring form needs a dates row, not new rounds.
- fotball.no forbids robots on its pages. I read one page (the 2025 decision) and no others.

## Sweden (`swe_cup`)

- 2002 to 2008: 7 rounds, one match each. Round 1 holds 68 clubs (64 in 2005, 66 in 2008), and the 30 or 32 Allsvenskan and Superettan clubs enter in round 2.
- 2009 to 2011: 8 rounds, with a preliminary round. The Allsvenskan enters in round 3.
- 2012: not held (rules row den-swe-227). The 2012-13 cup ran from June 2012 to May 2013.
- 2012-13 to 2026-27: 96 clubs. Round 1 holds 64 clubs of the third tier and lower, and the 32 Allsvenskan and Superettan clubs enter in round 2. Then come eight groups of four (one match each, the winners go through), and one-match quarter-finals, semi-finals and final. Rules row den-swe-317 says "format changed" for 2026/27. The Swedish page and RSSSF show the same form as 2025/26, so the only change is in the wording of the row.
- The game form (class SweCup) is a pool of 244 clubs with preliminary sections and a two-leg final. It never equals the real form.

## Finland (`fin_cup`, outside 2016/17 to 2020/21)

- The real cup has 9 or 10 rounds and 125 to 420 clubs. Most clubs are below the Ykkönen and outside the game. The rows give the rounds where the national clubs enter: the top three tiers or the Ykkönen and Kakkonen in round 3 or 4, the Veikkausliiga clubs later by League Cup finish, and the clubs in European competition last (round 5 or 6).
- 2005 and 2007 have no season page. 2005 takes its total (392) from the 2025 page. In 2006 the page lists no early matches. The `entry` of 2005, 2006, 2007 and 2023 is open.
- 2026: level matches up to the quarter-finals go straight to penalties (P), and the semi-finals and final have extra time (rules row nor-fin-249, the Palloliitto rules).
- The game plays the class form (7 rounds, 76 clubs) before 2017, and row fin_cup 2022 (`.`, the class form) from 2022. The engine rows of fin.tsv take the cup year as `season`, so the 2022 row plays the cup of rules row 2021/22.
- Inferences: the 2003 total (the page's matches give 337, its text 338), the 2012 round 3 and 4 split (sums to 196, page 198), the 2026 preliminary split, and the Veikkausliiga counts in 2009 and 2010 (from match counts).

## Poland (`pol_cup`)

- 2001/02 and 2002/03: 52 clubs (8, 28, 16), the same counts as the class. The last 16 is one match, but the class plays it over two legs, so these rows are `new row`, not `as class`. The quarter-finals, semi-finals and final have two legs.
- 2003/04: 50 clubs. 2004/05: groups in round 2 (eight groups of four, home and away, the top two go to a two-leg last 16). 2005/06: two legs from round 2.
- 2006/07 to 2014/15: 8 rounds, with an extra preliminary and a preliminary round. The I liga enters in round 1 and the Ekstraklasa in the last 32. The quarter-finals and semi-finals have two legs and the final is one match. The 2012/13 final has two legs. The split of the first two rounds is an inference from the infobox totals (65 to 86).
- 2015/16 to 2017/18: 68 clubs (40, 12, 16), with two-leg quarter-finals and semi-finals.
- 2018/19 to 2021/22: a small preliminary round, then the last 64. Every round is one match.
- 2022/23 to 2025/26: 70 clubs (20, 46, 4). The 4 clubs in European competition enter in the last 32. 2026/27: 22, 43 and 5.
- Rules rows gre-pol-cro-163 to 175 and 178 to 187 give `clubs` unknown. The pages give 52, 52, 50, 62, 65, 65, 65, 65, 83, 83, 79, 85, 86 and 68 to 70.
- Outside the game: the 16 regional cup winners and the clubs below the II liga.

## Croatia (`cro_cup`)

- Every season has 48 clubs: a preliminary round of 32 (clubs from the regional cups), then 16 seeded clubs in round 1. There are 6 rounds.
- Issue 142 says the Croatian Cup already matches real life. That is true for 2001/02 to 2013/14: the clubs, rounds and legs equal the class form (two-leg quarter-finals, semi-finals and final). It is not true from 2014/15:
  - 2014/15: one-match final.
  - 2015/16 and 2016/17: one-match quarter-finals, two-leg semi-finals.
  - 2017/18 to 2022/23: every round one match.
  - 2023/24 and 2024/25: two-leg final.
  - 2025/26 and 2026/27: every round one match.
- There is also one tie difference in every season. Real one-match rounds go to extra time and penalties (rules rows). The class's rounds 1 to 3 go to penalties after 90 minutes, and its quarter-final and final second legs go to penalties without extra time.
- The 32 preliminary-round places include clubs of regional leagues that the game does not hold. The game fills them from its three divisions (the cup takes at most 48, see `lead-notes/sizes-gaps.md` row 19).

## Second-source results

- 157 rows: agree 135, disagree 2 (1 settled, 1 open), found 1, no second source 12, open 7 (2027/28 and the Finnish 2027 and 2028 rows).
- No second source: Portugal 2001/02, 2002/03 and 2026/27 (RSSSF has no cup on those pages), Norway 2002 to 2005 and 2026-27, Finland 2002 and 2026, Poland and Croatia 2026/27.
- Disagree, settled: Poland 2022/23. The infobox says 69, but RSSSF and the page's own matches give 70. The row uses 70.
- Disagree, open: Portugal 2011/12. RSSSF lists 60 first-round matches, which gives 172 clubs. The page infobox and rules row por-96 give 173.

## Decisions for Max

1. Portugal 2011/12: should the row use 173 clubs (page infobox, rules row) or 172 (RSSSF matches)? Recommended: 173. The one club makes no change to the rounds, and the engine's fit takes up a first round one club smaller.
2. Portugal repechage (2015/16 to 2019/20): should the row count the repechage places as new clubs of round 2, or shrink round 1 to keep the real distinct total? Recommended: count them as new clubs. This keeps the real round sizes and the round where the Primeira Liga enters.
3. Portugal 9-round seasons (2001/02 to 2007/08): the real cup had byes in rounds 1, 5 and 6, so no knockout row can match its round sizes. Should the row keep the total and the rounds where the top tiers enter, with round 2 taking the rest? Recommended: yes, as the KNVB Cup rows do.
4. Croatia: should issue 142's sentence change to "matches real life to 2013/14; the legs differ from 2014/15"? Recommended: yes. The class needs an engine wrap for the later seasons.
5. Norway's autumn-spring cup (2025-26 on): should it be a dates row on the class's 7 rounds, with the 2025-26 transition row of 80 clubs? Recommended: yes. Leave the 2025 overlap of two cups in one year out of scope, so the 2025 cup plays at its normal time (Q272).
