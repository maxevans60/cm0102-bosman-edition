# P1: places of Croatia and Greece (issue 156), 2001/02 to 2027/28

Part P1 of the R8 research for 0.8.3. Table: `p1-cro-gre.tsv`, one row per league row of the top two tiers (162 rows: `cro_a1`, `cro_a2a`, `cro_a2b`, `gre_prm`, `gre_second` and the second Greek group, file `new`). Every page was read on 6 December 2026: the English Wikipedia season page (raw wikitext) and the RSSSF season page (`kroaYY`, `grkYY`). The game side comes from the code and its comments only (no game runs).

## Counts

- Second source: 147 agree, 2 disagree (both settled earlier: Q278 and the pass 2 of the rules table), 0 found, 13 no second source (2026/27 and 2027/28, which RSSSF does not hold yet, and the Beta Ethniki 2005/06, which RSSSF `grk06` leaves out).
- The game agrees with the reconciled places in 140 rows and differs in 22.

## What the game plays now (issues 175 and 187 closed)

The comment of issue 156 dates from 0.7.3. Slice 14 of 0.7.4 (commit bc23da5aa) plays every form that the comment lists:

- Croatian two-group seasons 2001/02 to 2005/06: `season_cro_po.c`. 2001/02: North 1st v the Prva HNL 11th and South 1st v the 12th. 2002/03 to 2004/05: the tie of the group winners, then its loser v the 11th. 2005/06: no tie, the South 1st goes up (the row).
- Greek second tier: the groups of 2009/10 (`GRE_PO_2009`), the promotion group of 2010/11 to 2012/13 (slice 4, `season_po_plan.c`), the joint rounds of 2013/14 and 2014/15 (`GRE_PO_2013`, `GRE_PO_2014`), the title tie of 2021/22 (`GRE_PO_2021`), the group winners of 2022/23 and the splits of 2023/24 to 2025/26 (split engine).
- The single ties between the two tiers (`tie_form` in `season_playoffs.c`, pairs `gre_second`/`gre_prm` and `cro_a2a`/`cro_a1`): Croatia 2006/07 to 2008/09 and 2013/14 to 2019/20, Greece 2002/03, 2003/04 and 2018/19 to 2020/21.
- The other items of the issue text: the Druga HNL takes its up places from the row (`season_cro_gre_up`), the Super League 2014/15 plays 4 down (`season_gre_prm_down`), and the 2018/19 relegation play-off is played.

All of this needs changing rules on. With changing rules off the classes keep their places (L2), which is what the rules report expected files show.

## Where the game still differs

1. Play-offs against third-level clubs (outside the game, L5; the club of that place stays up): Druga HNL 10th in 2001/02, the 5th of the play-out groups 2002/03 to 2004/05 (both groups), 11th in 2017/18, 14th in 2019/20, Prva NL 11th in 2022/23 and 2023/24, 15th in 2026/27 and 2027/28 (10 rows in all), and the Beta Ethniki 14th in 2002/03 and 2003/04 (2 rows). One place per row.
2. Rows with unknown places, where the game keeps the class's places:
   - Druga HNL 2008/09: real 4 up (1st-4th) and the 5th in the play-off (inference: "those should have been top four clubs"; the 4th withdrew, so the 5th went up and the 6th played). The row has up unknown and the 6th in the play-off, so the game plays the 6th.
   - Druga HNL 2009/10: real 2 up (1st and 3rd went up, the 2nd had no licence). Row unknown.
   - Druga HNL 2012/13: real 5 down (12th-16th). Row unknown. The size step still brings the tier to 12 (inference from `season_sizes.c`).
   - Beta Ethniki 2004/05: real 3 down (14th-16th). Row unknown, so the class's 2.
   - Football League 2010/11: real 2 down (17th-18th, inference from 2009/10) and a play-out group of the 13th to 16th for one place, cancelled after the demotions. Row unknown. The game plays 2 down and no play-out group.
   - Super League 2026/27 and 2027/28: no page gives the count. The game plays 2 (the clubs that come up), which matches the inference.

## The Greek club counts (16 in 2006/07 and 2012/13)

Cause, from the code notes of 0.7.3 (commit a7036f60e, items 281 and 282, `season_sizes_cro.c`, `season_sizes.c` `pool_division`): the season databases keep the small Greek clubs in the Greek Lower Division (record id at 0x9cf874), the pool of GrePrm's exchange 0x5eb120, and not in A Lower Division. The size step took the extra clubs of a larger division only from the spare divisions, so it found none for the Greek second tier, and the tier stayed at 16 where the rows give 18 (2006/07) and 21 (2012/13). The fix makes the Greek Lower Division a pool of the step, and a club that has just gone down there does not come back in the same change. No expected file now holds a Greek club difference for 2006/07 or 2012/13. The two left (2014/15: 14 v 13 per group, 2022/23: 17 v 15) come from runs with changing rules off. The run with changing rules on from 2014 (`changing-2014-england-greece`) holds none.

## Decisions for Max

- D1. Croatia 2005/06 (rows 329, 356, 383). The rules of 2002/03 to 2004/05 still held. The tie was cancelled because the North winner had no licence, and the South winner went up. By Q272 (places, not outcomes) the rows should give the form of 2004/05, and the game would then play the tie. Recommended: change the three rows to the 2004/05 form, and keep the licence case in the notes.
- D2. Croatia 2008/09 (rows 332, 359). Recommended: Druga HNL up 4 (1st-4th), the 5th in the play-off v the Prva HNL 12th (inference), as the rule that both sources give.
- D3. Greece 2010/11 (row 64). Recommended: down 2 (17th-18th) and the 13th-16th play-out group for one place, as 2009/10. The game would then play the play-out group of 2009/10 in this season too (a new form entry).
- Fill the unknown rows with the sourced values: row 360 up 2, row 363 down 5 (12th-16th), row 58 down 3 (14th-16th), rows 53 and 54 down 2 (13th-14th, inference). No decision needed: both sources agree, except for rows 53 and 54.
