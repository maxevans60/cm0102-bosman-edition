# Greek and Croatian play-offs (0.7.4 slice 14, items P27, P47 to P52, S07, S08)

Every page named here was opened on 2 December 2026. Code: `season_gre_po.c`, `season_gre_po_plan.c`, `season_cro_po.c`, `season_cro_po_plan.c`, the Greek part of `season_divisions.c`. Test: ctest `season_gre_cro_po`, which holds the points and the start points of the season pages (the European group of 2015/16 is not in it: its page holds no regular season points).

## Greece, Super League (P27, S07)

Source: en.wikipedia.org, the pages 2007–08 to 2016–17 Super League Greece, and the RSSSF page grk2015 for 2014/15.

- 2007/08 to 2016/17: the 2nd to 5th play each other twice. Each starts with its lead over the 5th divided by 5 and rounded to the nearest (2007/08: divided by 3). The order of the group gives places 2 to 5 for Europe. Form `2-5.group2.div5`.
- The game gives the four clubs the final places 2 to 5. The number of places and their competitions stay those of the access list (to 2008/09 the original's count by rank, 0.6.2 open item 306).
- 2024/25 to 2026/27: the split of 4, 4 and 6. The 5th to 8th take half of their points (2024/25: Aris 42 to 21, Asteras 35 to 18), the others all of them. The 5th takes the last European place. The split engine plays it (slice 11 of 0.7.2 and the points by section of 0.7.3); this slice adds the note `europe:4`, which it makes only when the engine plays that split. The place goes by the final table, so with a cup winner outside the top 4 the access list decides whether the 5th has a place, as in 2025/26.

## Greece, second tier (P49 to P52, S08)

Sources: en.wikipedia.org 2009–10 Beta Ethniki, 2010–11 to 2014–15 Football League (Greece), 2021–22 to 2025–26 Super League Greece 2, 2013–14 and 2021–22 Super League Greece; el.wikipedia.org 2013-14 and 2014-15; RSSSF grk2015.

| Season | Real form | Form text |
|---|---|---|
| 2009/10 | 3rd to 6th in a group, the winner goes up; 13th to 16th in a group, the last goes down. Lead over the last divided by 4, rounded to the nearest | `3-6.group2.div4.up1,13-16.group2.div4.down1` |
| 2010/11 to 2012/13 | The promotion group only (slice 4). Slice 14 corrects its start points: to the nearest, where slice 4 rounded down | |
| 2013/14 | Top 4 of both groups in one group of 8 (14 rounds). First 2 up, the 3rd plays the Super League's 16th in one match at a neutral ground (11 June 2014, Kleanthis Vikelidis Stadium) | `1-4x2.group2.lead3div3+3.up2,3rd.v16.1n` |
| 2014/15 | Top 3 of both groups in one group of 6, first 2 up. 5th to 10th of each group in a group of 6, last 3 down with the 11th to 13th | `1-3x2.group2.lead3div3+3.up2,5-10x2.group2.down3` |
| 2021/22 | Group winners over two legs (8 May 2022 at Veria, North). The winner goes up. The loser plays the Super League's 13th, first leg at the Super League 2 club (11 June 2022) | `1x2.title.2N,loser.v13.2l` |
| 2022/23 | Group winners up | |
| 2023/24 to 2025/26 | Each group splits (5+6+1, 5+5, 4+6), half points rounded up, the first goes up (the split engine) | |

Start points. The Greek page of 2014/15 gives the promotion round: the lead over the 3rd of the group divided by 3, and 3 more for the first. The table of 2013/14 gives no rule, and its eight start points fit the rule of 2014/15. No source gives the rule of the relegation groups of 2014/15. Their twelve start points (RSSSF grk2015) fit the lead over the fifth of the six divided by 2.5, rounded up, and 2 more for the first. Both of these are inferences from the tables.

The two groups are regional. At a season change into a season of two groups, the clubs of both records are dealt by latitude (0x53fd40), the first ones to the South. Before slice 14 the second group took its clubs from the Lower Division only, and the one table kept its own. The group is made inside GrePrm's start (wrap of 0x5eb120), when the clubs of the new season are known. When the groups end, the safe clubs of the South join the one table up to its row. Niki Volos and Olympiacos Volos (2013/14) and Fokikos (2014/15) were placed outside the geography by a draw or a withdrawal; a deal by latitude does not do that.

The dates. The class's table ends on about day 119 and the entry changes its season on day 170. The second stages of 2013/14 and 2014/15 need 106 and 73 days, so the groups' rounds end earlier (`season_gre_po_cut`).

The ties with the Super League in a season of one group (0.7.3): one match at a neutral ground in 2002/03 (1 June 2003, Volos) and 2003/04 (30 May 2004), two legs in 2018/19 and 2020/21 (first at the second tier's club) and 2019/20 (first at Xanthi, the Super League club).

P52: the 14th of 2002/03 and 2003/04 played the Gamma Ethniki's 3rd in one match at a neutral ground (Kavala v Levadiakos, 8 June 2003; PAS Giannina v Ilisiakos, 6 June 2004). The game has no Gamma Ethniki, so the items are accepted (L5). The play-out of 2009/10 is inside the game: its row is in P49, which the check compares with the play-out and the form.

2010/11: the relegation play-offs were cancelled after the demotions of July 2011, and the row holds none.

## Croatia (P47, P48)

Sources: en.wikipedia.org 2001–02 to 2005–06 Croatian First Football League and Croatian Second Football League; RSSSF kroa06.

| Season | Real ties (two legs each) | First legs |
|---|---|---|
| 2001/02 | North winner v Prva HNL 11th (Vukovar '91 v Šibenik 3–4), South winner v 12th (Istra v Kamen Ingrad 1–3) | Both at the Druga HNL club |
| 2002/03 | North v South winner (Marsonia on away goals), loser v 11th (Inker v Pomorac 3–1) | South; Prva HNL club |
| 2003/04 | The same (Pula on penalties; Međimurje v Cibalia 4–2) | North; Druga HNL club |
| 2004/05 | The same (Cibalia 5–1; Međimurje v Novalja 3–1) | North; Prva HNL club |
| 2005/06 | No tie: Belišće had no licence, both ties were cancelled, the South winner (Šibenik) went up and the Prva HNL's 11th stayed | None |

Away goals: `tie_rules.tsv`, cro_a2a from 2002/03 (the tie of 2003). Greece: gre_second from 2020/21 (the tie of 2021).

The form text: `N1vS1.2f` is a tie of two legs with the first at the first named club, `a` at the second; `L` the loser of the tie before, `A11` the Prva HNL's 11th. A level aggregate goes to away goals, extra time and penalties (2003: away goals; 2004: penalties after 2–0 and 2–0; no source names the order of the rules).

P48: the Druga HNL's and Prva NL's relegation play-offs were against third-level clubs (3. HNL, 2. NL). The game does not hold that level, so the items are accepted (L5).
