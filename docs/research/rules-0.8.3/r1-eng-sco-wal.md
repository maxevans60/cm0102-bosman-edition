# 0.8.3 research R1: England, Scotland, Wales (issues 167, 168, 177)

Pages read on 7 December 2026. The changed rows are in `r1-eng-sco-wal.tsv` (41 rows, full rows of the rules table, column `change` says what changed). The rows of `rules-0.6.0/eng.tsv`, `sco.tsv` and `wal.tsv` are not edited: the build round applies the new rows, because the build reads those files.

The issue tables were written after the 0.7.3 check. Since then 0.7.4 built most of these forms. The column "Game on 0.8.2" below comes from the code of `claude/release-0.8.2` (ce1eb148d), not from a game run.

## Summary

| Item | Competition | Rows | Game on 0.8.2 | Left for the build |
|---|---|---|---|---|
| P01 | EFL Championship play-off 2026/27 on | agree, detail added | built (`season_ladder_table.c`, row eng_first 2026: eliminators, re-seeded semi-finals) | nothing |
| C18 | EFL Trophy 2016/17 on | agree, detail added | built (`season_cups_more.c` group_formats eng_auto_cup, `season_cup_groups.c` academy sides, bonus point, away rule) | nothing |
| C19 | National League Cup 2024/25 on | agree, one entrant conflict, 2026/27 dates found | built (new_conf_cup rows) | the real knockout days of 2026/27 |
| P02 | Scottish League Two pyramid play-off 2014/15 on | agree | not played: the 10th stays up (L5, `season_playoffs.c` 1351) | decision 1 |
| C17 | Scottish League Cup bonus point 2016/17 on | agree | built (`season_cup_groups_result`) | nothing |
| C21 | Scottish Challenge Cup league phase 2025/26, 2026/27 | agree, detail added | built (`season_cups_table.c` sco_chal_cup 2025 and 2026) | nothing found |
| P29 | Cymru Premier European play-off | 2 rows held outcomes, now rule places | built (`season_uk_po_plan.c`) | nothing; the 2026/27 bracket is an inference |
| P61 | Cymru Premier relegation play-off 2026/27 on | detail added | not played (L5) | decision 1 |
| C15 | Welsh League Cup | 2025/26 clubs 46; 2026/27 and 2027/28 not held | built to 2025/26; the 2025 row carries into 2026/27 and 2027/28 | decision 2 |

## England (issue 167)

**EFL Championship play-off (P01).** From 2026/27 the 3rd to 8th play. The 5th v 8th and 6th v 7th play one-match eliminators at the higher place. The semi-finals have two legs, the second at the higher place, and re-seed: the 3rd plays the lowest-placed winner. The final is one match at Wembley. Sources: the EFL statement of 5 March 2026 (clubs approved the change), Sky Sports of 11 August 2026, en.wikipedia "EFL Championship play-offs". No source gives the rule for a level eliminator. The game plays extra time and penalties (inference, as in the code). 2027/28 is carried from 2026/27 (inference).

**EFL Trophy (C18).** 16 groups of 4, one Category One academy side in each, 8 north and 8 south. Academy sides play all group matches away. A level group match goes to penalties: the winner gets 2 points, the loser 1. Knockout ties level after 90 minutes go to penalties, the final has extra time first. Sources: en.wikipedia, premierleague.com, stevesfootballstats.uk. The 16 academy sides of 2026/27 on the page match `eng-academy.tsv`.

**National League Cup (C19).** Four groups of eight: four fifth-tier clubs and four Premier League 2 sides. Each club plays the four under-21 sides of its group, all at the club's ground. A level match goes to penalties for a bonus point. The top two go to the quarter-finals. All knockout ties are one match with penalties after 90 minutes. Sources: en.wikipedia season pages, premierleague.com explainer.
- Conflict: for 2026/27 en.wikipedia gives 14 National League clubs and 2 of National League South. The premierleague.com draw article gives 16 National League clubs. The game has no National League South (Q331), so it fills 16 Conference places either way. No decision is needed.
- Found: the 2026/27 days (premierleague.com). Match days 18/19 August, 8/9 September, 13/14 October, 3/4 November 2026. Quarter-finals 19/20 January, semi-finals 9/10 February, final 16/17 March 2027. The code says that 2026/27 keeps the knockout days of 2025/26 (inference). The build can put in the real days.

## Scotland (issue 168)

**League Two pyramid play-off (P02).** From 2014/15 the 10th plays the winner of the Highland v Lowland champions tie in a two-leg final. The loser plays in the Highland or Lowland League next season. A champion without a licence drops out, and the other goes straight to the final (2023/24 Highland, 2025/26 Lowland). The 2026-27 League Two table still has the play-off final place. The game keeps the 10th up, by Max's ruling L5 (a play-off against a division outside the game is not played).

**Scottish League Cup bonus point (C17).** From 2016/17 a level group match goes to penalties and the winner gets one extra point. Sources: en.wikipedia (2016-17, 2026-27), the SPFL League Cup Regulations. 2026/27: the guests are Linlithgow Rose, Brora Rangers and Brechin City, and five European clubs enter in the last 16 (SPFL). This agrees with row sco-207.

**Scottish Challenge Cup league phase (C21).** 2025/26: 30 clubs (League One, League Two, 10 Premiership B teams) in North and South sections, three pots by division, six matches each, one table, top 22 through. The 10 Championship clubs and the top six of the league phase are seeded in the round of 32. B teams play all league phase matches away. 2026/27: 40 clubs with 10 Highland and Lowland guests, four pots, two opponents from each other pot. A level league-phase match stays a draw (the 2025/26 table holds draws). Sources: SPFL announcements of 2025 and 2026, en.wikipedia. The code rows hold these forms and the real days.

## Wales (issue 177)

**Cymru Premier European play-off (P29).** One-match ties at the higher place for one European place. The places by season are in the header of `season_uk_po_plan.c` and agree with the season pages: 3rd to 8th in 2010/11 to 2012/13, 3rd to 7th from 2013/14, 2nd to 7th in 2024/25, 3rd to 7th in 2025/26. A Welsh Cup winner in the places leaves them. Rows wal-nir-irl-579 and 604 held the clubs that played, so they broke Q272; the new rows hold the rule places. The rows of 2010/11 to 2023/24 also list the clubs that played (loose end 1).
From 2026/27 the 16 clubs split after 30 matches into groups of 6, 4 and 6. The 2nd to 6th of the top group and the 7th after match day 33 play off. Sources: BBC Sport of 27 September 2024, en.wikipedia. No source gives the bracket of six clubs. The game uses the 2024/25 bracket (inference).

**Cymru Premier relegation play-off (P61).** From 2026/27 the 15th and 16th go down. The Cymru North and Cymru South runners-up meet in a semi-final, and its winner plays the 14th. Only en.wikipedia states the runners-up semi-final. The game does not play it (L5).

**Welsh League Cup (C15).** The 2025/26 cup had 46 clubs: 44 of the top two tiers and the Cardiff City and Swansea City wildcards. 14 first-round ties and 18 byes, as the code row. The FAW removed the cup from the 2026/27 calendar (statement of 7 May 2026). The rows of 2026/27 and 2027/28 said "unknown". They now say "not held" (2027/28 is an inference). The game carries the 2025 row into 2026/27 and 2027/28, so it plays a cup that did not exist.

## Loose ends

1. Rows wal-nir-irl-229 to 554 (2010/11 to 2023/24) list in `playoffs` the places that played, not the rule places (Q272). The code plays the rule form. Rewrite them in the build round with the text of `season_uk_po_plan.c`.

## Errors in the issue tables

The issue tables (from the 0.7.3 check) say "the game now" for the state before 0.7.4. On 0.8.2:
- 167: P01 is built (the issue says the EngFirst builder takes 4 clubs). C18 is built with 16 academy sides (the issue says 3 of the 56 League clubs). C19 is built (the issue says "Not played").
- 168: C17 is built (the issue says a draw stays a draw). C21 is built for 2025/26 and 2026/27 (the issue says knockout). P02 is right: not played, by L5.
- 177: P29 is built (the issue says places by table position). C15 is built to 2025/26 (the issue says six groups of 3 every season; the original's WelLgeCup::collect_entrants 0x927010 makes 6 groups of 3, but the 0.7.4 rows replace it). P61 is right: not played, by L5. The issue misses that the Welsh League Cup was not held in 2026/27.
- 168 and 177 list P02 and P61 as open, but L5 accepted them in 0.7.4 (`lead-notes/formats-not-exact-0.7.4-detail.md`).

## Decisions for Max

1. P02 and P61: keep ruling L5 (no play-off against a division outside the game) for the League Two 10th and the Cymru Premier 14th? Recommended: yes, keep L5. Both ties need clubs of a league that the game does not hold, and Q331 forbids new tiers. Closing issues 168 and 177 on these two items then needs only a note.
2. Welsh League Cup 2026/27 and 2027/28: apply "not held", so that the game skips the cup in those seasons? Recommended: yes. The FAW statement is clear, and the rules table already skips a cup in a not-held season (`season_kind_cup_breaks.c`, as in 2020/21).
3. National League Cup 2026/27 knockout days: put in the real days of the premierleague.com explainer in place of the 2025/26 days? Recommended: yes, a data change only.
