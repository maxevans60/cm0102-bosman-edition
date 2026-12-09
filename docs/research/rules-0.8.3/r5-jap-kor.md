# 0.8.3 research R5: Japan and South Korea (issues 188, 189)

Pages read on 7 December 2026. The changed rows are in `r5-jap-kor.tsv` (36 rows, full rows of the rules table, column `change` says what changed). The rows of `rules-0.6.0/jap.tsv` and `kor.tsv` are not edited: the build round applies the new rows, because the build reads those files.

The issue tables come from the 0.7.3 check. 0.7.4 built most of these forms since then. The column "Game on 0.8.2" comes from the code and data of `claude/release-0.8.2` (ce1eb148d), not from a game run. The branch `claude/fix-japan-stall` (d628ed804) changes only the draw days of a play-off round that waits for an earlier round (F327). It does not change a form below.

## Summary

| Item | Competition | Rows | Game on 0.8.2 | Left for the build |
|---|---|---|---|---|
| P53 | J2 promotion play-off | 2023 (aus-jap-kor-238) disagreed, now settled; detail added to the others | built (`play_off_forms.tsv` jap_j2) | the 2022/23 form: final at the higher-placed club |
| S04 | J1 championship stage 2015, 2016 | agree, brackets and rules added | built (`season_jap_title.c`, forms jap_j1 2014 and 2015) | nothing found |
| S05 | J1 and J2/J3 special season 2026 | agree, hosts added | built (`season_jap_vision.c`) | nothing found; X34 (database clubs) stays |
| C11 | Emperor's Cup | 2009 to 2011 counts found (88); 2026 dates added | built (`cup_formats/jap.tsv`, 2003 to 2025 rows) | nothing found |
| C12 | J.League Cup | 2021 disagreed (no J2 club); 2022 to 2025 detail; the 34th edition found as played | built to the 2025 edition | a new row for the 34th edition (decision 2) |
| P54 | K League 1 relegation play-off | agree | not played: no K League 2 (L5, Q331) | decision 1 |
| S02 | K League stages and championship 2004 to 2006 | agree, bracket added | built (`season_kor_stages.c`, form kor_league 2003 to 2005) | nothing found |
| S03 | K League championship play-off 2007 to 2011 | agree, ladder added | built (form kor_league 2006 to 2010) | nothing found |
| C13 | Korean League Cup 2004 to 2011 | agree, 2009 and 2011 detail added | built (`cup_formats/kor.tsv`) | the strongest clubs stand for the AFC clubs (accepted inference) |

## Japan (issue 188)

**J2 promotion play-off (P53).** The 3rd to 6th play single matches: 3rd v 6th, 4th v 5th, then the final. Each match lasts 90 minutes. A draw sends the higher-placed club through. Grounds by season:
- 2012 to 2015: semi-finals at the higher-placed club, a final at a ground that the league fixed in advance (National Olympic Stadium 2012 and 2013, Ajinomoto Stadium 2014, Yanmar Stadium Nagai 2015). The rows and the game agree.
- 2016, 2017, 2024, 2025: semi-finals and final at the higher-placed club. The rows and the game agree.
- 2023: the J.League rules of 20 December 2022 put the semi-finals and the final at the higher-placed club. Tokyo Verdy (3rd) chose the Japan National Stadium as its ground for the final (club notice of 14 November 2023). The row said "neutral ground", and the game plays a neutral final (`play_off_forms.tsv` jap_j2 2022 `finalNr`, item X19). Correct form: `finalHr`. The ladder of X19 (J1 sends 1 down and takes 3 up that year) is not affected.
- 2026/27: the J.League outline of the season says the top 2 go up with the winner of the play-off of the 3rd to 6th, and the bottom 3 of J1 go down. Semi-finals on 29 and 30 May 2027, final on 5 and 6 June 2027. No match rules were published by 7 December 2026. The row carries the 2025 rules (inference). The game plays them (`finalHr`).
Sources: Wikipedia season pages 2012 to 2025, jleague.jp news 24238, the 2025 play-off outline, the 2026/27 J2 outline and press release 15725, verdy.co.jp news 12454.

**J1 championship stage (S04).** The official outlines of 2015 and 2016 give every bracket of 3, 4 or 5 clubs, the grounds and the level rules. The game's forms (`play_off_forms.tsv` jap_j1 2014 and 2015) match each case. 2015: round 1 and the semi-final have extra time and penalties, and the final is decided by wins, goal difference, away goals, then extra time with no away goals, then penalties. 2016: no extra time, a level single match sends the better-placed club through, and a level final goes to the overall 1st after away goals. One loose end: the 2015 final takes no away goals in extra time. The build should check that the engine's away goals rule (`FIN_LEVEL_PENALTIES`) does not count away goals in extra time.

**Special season of 2026 (S05).** The J1 page: two regions of 10, a shoot-out after a level match (2 points and 1 point), then same-rank ties over two legs, the East club at home in the second leg, extra time and penalties, no away goals. The J2/J3 page: four groups of 10, then single matches: East A at home to East B and West A to West B, then the winners and the losers meet at the club with the better regional record. `season_jap_vision.c` plays all of this.

**Emperor's Cup (C11).** 2009 to 2011 each had 88 clubs: 47 prefectural winners and the university champion in round 1; 18 J1 clubs, the J2 clubs (18, 19, 20) and the JFL seeds (4, 3, 2) in round 2. The engine row of 2008 (48 and 40) plays them. Only one publisher gives the split (Wikipedia edition pages). RSSSF's season pages for those years were not readable. The 106th edition (game edition 2026) has 88 clubs as the row says. The engine row of 2025 plays it.

**J.League Cup (C12).**
- 2021: the 20 J1 clubs only, as J1 had 20 clubs. The row said "plus 1 or 2 clubs relegated". The engine row (16 in groups, 4 byes) is right.
- 2022 to 2025: detail added. The engine rows match the bracket counts (2024: 34 and 23 clubs, then 10 winners and 3 byes; 2025: 54 and 1, then 7 winners, 1 AFC club and 4 byes).
- The 34th edition (rules season 2025/26, game edition 2026) was played from 2 September 2026. The page now shows it: 54 clubs in 4 single-elimination brackets (2 of 13, 2 of 14) of 4 rounds; round 1 holds 44 clubs and 10 enter in round 2; the 3rd to 6th of the 6 AFC clubs enter in round 4 and meet each other; the 6 winners and the 2 best AFC clubs make the prime round. Quarter-finals and semi-finals over two legs, extra time and penalties when level; a one-match final on 8 May 2027 at a neutral ground. The game plays the 2025 row for this edition (7 brackets, a play-off round, 4 byes). That is wrong. The row of `aus-jap-kor-188` (35th edition) now carries the 34th edition (inference).
- Proposed engine row for season 2025 in `cup_formats/jap.tsv`: rounds 7, types `E E E E L L E`, entry `44 10 0 4 2 0 0`.

## South Korea (issue 189)

**K League 1 relegation play-off (P54).** The rows agree with the pages to 2026. The 2026 season has 2 K League 2 clubs up, the play-off winner up, and a tie of the 12th v the losing finalist only if Gimcheon Sangmu do not finish last. K League 2 is not in the game, so the tie has no opponent (decision 1).

**Stages and championship, 2004 to 2006 (S02).** Semi-finals of one match at the stage winners' grounds. The better-placed stage winner (overall table) plays the worse-placed of the two other qualifiers. The final has two legs, the first at the winner of the first-stage winner's tie. All three years fit this rule (2004: Suwon v Jeonnam, Pohang v Ulsan, first leg at Pohang; 2005: Seongnam v Ulsan, Busan v Incheon, first leg at Incheon; 2006: Seongnam v Seoul, Suwon v Pohang, first leg at Seongnam). Second source: RSSSF skor04, skor05, skor06. The game's form agrees.

**Championship play-off, 2007 to 2011 (S03).** A ladder of the top six: 3rd v 6th and 4th v 5th at the 3rd and 4th; the winners meet at the better-placed; that winner plays at the 2nd; the final over two legs with the second leg at the 1st. The 2010 and 2011 match lists fit it. A level single match goes to extra time and penalties (2011 semi-final). In 2007 Suwon played its semi-final at the Seoul World Cup Stadium. The game's form agrees. The away goals rule of the finals of 2004 to 2010 still has no source. No final of those years would have been decided by it.

**Korean League Cup (C13).** The engine rows match the pages: 2004 to 2006 one table of 13 or 14 (single round robin), 2007 and 2008 two groups of 6 (double round robin) with the 2 AFC clubs in the first knockout round, 2009 two groups (6 and 5) with 4 AFC clubs in two-leg quarter-finals, 2010 three groups of 5 with no byes, 2011 two groups of 6 with 4 AFC clubs in one-match quarter-finals.

## Errors in the issue tables

- 188, J2 play-off: "final at the higher-placed club" is wrong for 2012 to 2015 (a ground fixed in advance). It is right for 2016, 2017 and 2023 to 2025.
- 188, J.League Cup: "1 or 2 J2 clubs 2018 to 2023" is wrong for 2021 (none).
- 188 and 189, "The game now": stale for every line. 0.7.4 built P53, S04, S05, C11, C12, S02, S03 and C13.
- 189, Korean League Cup: "groups with ACL clubs straight to the knockout (2007 to 2011)" is wrong for 2010 (all 15 clubs in three groups).

## Decisions for Max

1. K League 1 relegation play-off (P54). K League 2 is not in the game (Q331). Recommended: close the line as outside the game, as for the other play-offs against a division outside the game (L5).
2. J.League Cup 34th edition. Recommended: add the engine row above. The 4 AFC clubs that enter in round 4 are not marked in the game. Let the 3rd to 6th strongest Japanese clubs stand for them, as the strongest clubs stand for the AFC clubs in C13 (inference). The 2 byes go to the 2 strongest.

## For the build

- `play_off_forms.tsv` jap_j2 2022: `finalNr` to `finalHr`.
- `cup_formats/jap.tsv`: a jap_j_cup row for season 2025 (above).
- Apply the 36 rows of `r5-jap-kor.tsv` to `rules-0.6.0/jap.tsv` and `kor.tsv`, then rerun the format table and the rules report expected files.
- Check that extra time of the 2015 J1 final counts no away goals.
