# R7 part conmebol (issue 193, items C26, C27, C28)

## Scope

- C26: Copa Libertadores qualifying, and the group counts of 2002 to 2005 (item 312).
- C27: Copa Sudamericana. The bracket of 2002 to 2008, the bracket and home sides from 2017, the level rule of the one-match first stage of 2023 to 2026, and 2027.
- C28: Recopa Sudamericana 2005 to 2014 (game seasons 2005/06 to 2014/15) and the level rule after that.
- Files: `r7-conmebol.tsv` (81 rows, the 0.6.0 ids of comp `libertadores`, `sudamericana`, `recopa`), `r7-conmebol.check.tsv` (59 facts), `r7-conmebol-ties.tsv` (81 ties of 2002 to 2008 with the bracket slot and both hosts).
- All pages read on 6 December 2026.

## Game now

- `docs/research/2026-12-02-afc-conmebol-cups.md` sections 4, 6, 7 and 9.
- `src/recomp_rt/win/season_club_chain_rows.c`: the Sudamericana rows of 2002 to 2008 draw every round from the quarter-finals (2005 to 2008 from the round of 16) by chance, with the home side by chance. From 2009 the brackets of section 9 apply. `season_chain_level` plays a one-match first-stage tie straight to penalties.
- `season_club_cups.c`: the Recopa's two-legged round has no away goals and penalties with no extra time (+0x0d = 4, +0x0f = 1) in every edition.
- The Libertadores of 2004 plays 8 groups of 4 (League object 0x4c3b10). The season 2001/02 plays the original's 2002 edition (rule L2).

## Real format by season

Copa Libertadores
- 2002: a qualifying group of 4 (America and Morelia of Mexico, Caracas and Trujillanos of Venezuela), home and away, 26 September to 29 November 2001. America and Morelia joined 30 clubs in 8 groups of 4.
- 2003: 8 groups of 4, 2 clubs from the Pre-Libertadores of late 2002. The game plays this.
- 2004: no qualifying. 36 clubs in 9 groups of 4. Winners numbered 1 to 9 by group, runners-up 10 to 18 by record. The 9 winners and the 5 best runners-up go to the round of 16. Runners-up 15 v 18 and 16 v 17 play single-match play-offs on 28 and 29 April. ARG 5, BRA 5, MEX 2, the other eight nations 3 each.
- 2005: 12 clubs in 6 preliminary ties, 6 winners join 26 clubs in 8 groups. The game plays this.
- 2027: no change announced. Calendar: preliminary stages from 3 February, groups 7 April to 26 May, final 27 November.

Copa Sudamericana, the bracket after the sections (pairs and hosts in the ties file)
- 2002: quarter-final seeds 1 to 8 by the first-round tie won. QF 1v2, 3v4, 5v6, 7v8, SF 1/2 v 3/4 and 5/6 v 7/8. The higher seed hosts the second leg, also in the final.
- 2003 (regulation): section winners D1 to D8. QF D1 v D8, D2 v D7, D3 v D6, D5 v D4. SF S1 v S4, S2 v S3. The first named hosts the first leg.
- 2004: quarter-final numbers by section, pairs as 2002, the lower number hosts the second leg.
- 2005: labels drawn before the edition. Round of 16 Argentine label i v Brazilian label i, the others O k v O 9-k. A fixed path to the final. The first bracket line hosts the second leg.
- 2006: four round of 16 ties Argentina v Brazil, the rest among the others. Fixed path. Labels not known.
- 2007 (regulation): round of 16 C1 to C8 (Argentina v Brazil in C1 to C4), QF S1 C8 v C1, S2 C2 v C7, S3 C6 v C3, S4 C4 v C5, SF S1 v S4, S2 v S3. First named hosts the first leg. Two clubs of one nation in the semi-finals must meet there.
- 2008 (regulation): O1 to O8 (first-stage winners, O8 the holder's tie) v O9 to O16 (Argentina and Brazil), O k v O 17-k, home side drawn. QF labels C1 to C8 drawn per tie, C1 v C8, C4 v C5, C2 v C7, C3 v C6, SF S1 v S4, S2 v S3. The lower C number hosts the second leg. The semi-finals are redrawn when two clubs of one nation or of CONCACAF reach them.
- 2017 to 2026: the brackets and home sides of section 9 of the game notes are right (two publishers for 2017, 2023 and 2024).
- 2023 to 2026: the one-match first stage goes to penalties with no extra time (Regulations article 2.4.2). The first team drawn is at home. The game agrees.
- 2027: the first stage is two legs again (3 and 10 March). The game row has this.

Recopa Sudamericana
- 2005 and 2007 (regulations): points, goal difference, away goals, penalties, no extra time.
- 2006, 2008, 2009: rule not known. Every tie was won on points or goal difference.
- 2010 to 2012: points, goal difference, extra time, penalties, no away goals (2011 regulation, Wikipedia).
- From 2013: aggregate, no away goals, extra time, penalties. The editions played in 2014, 2018, 2021 and 2023 went to extra time.
- Dates of 2005 to 2014 agree in both publishers, except the first leg of 2007 (31 or 30 May).

## Where the game differs (build list)

1. S1, Copa Sudamericana 2002 to 2008: play the fixed bracket of each edition from the first knockout round after the sections, with the real home sides. The rules per edition are above. The ties file gives every real tie as a check.
2. S2, Copa Sudamericana 2005 to 2008 round of 16: Argentina v Brazil in four ties and the others among themselves (2005 to 2007). In 2008 Argentina and Brazil against the others. The game pairs all 16 by chance.
3. S3, Copa Sudamericana 2007 and 2008: two clubs of one nation (2008 also of CONCACAF) in the semi-finals meet there.
4. L1, Copa Libertadores 2004: 9 groups of 4 with 36 clubs and two single-match play-offs, in place of 8 groups of 4 with 32 clubs (decision D1).
5. R1, Recopa 2005 and 2007: away goals before penalties (2006 by inference, decision D5).
6. R2, Recopa from 2010 to 2027: extra time before penalties. The game plays none.
7. R3, table text: the Recopa rows of 2005/06 to 2013/14 cited a "2009 regulation" that no archive holds. The rows now give the rules found.

No build item: the Sudamericana from 2017, the one-match first stage of 2023 to 2026, the 2027 formats, the Libertadores of 2003 and 2005.

## Inferences

- 2002 and 2004 Sudamericana: the seed numbers come from Wikipedia. The rule "higher seed hosts the second leg" is an inference from the leg order of every tie, which agrees with it.
- 2005 and 2006 Sudamericana: "a draw before the edition set the labels" is an inference for 2006 from the fixed path.
- 2006 Recopa: as 2005 and 2007 (inference).
- 2027 dates: the newspapers give Wednesdays, the game rows Tuesdays of the same weeks. Not a difference.

## Decisions for Max

- D1. Libertadores 2004 in 9 groups with play-offs (L1)? Recommended: yes. Formats stay correct. If the League object cannot take 9 groups, play the 2004 groups as a chain, as the qualifying is.
- D2. Sudamericana 2005 to 2008: the labels were drawn, so keep the labels by chance but play the fixed path and the Argentina v Brazil round of 16 (S1, S2)? Recommended: yes.
- D3. Libertadores 2002 qualifying group in 2001/02 (September to November 2001): play it? Recommended: no. Rule L2 keeps the original's editions in the start season.
- D4. Recopa 2007 first leg, 31 May (Wikipedia, with a 21:30 local kick-off) or 30 May (RSSSF)? Recommended: 31 May, no change to the game.
- D5. Recopa 2008 and 2009, rule not known: recommended, extra time and no away goals as from 2010, by inference from the 2008 change in the Libertadores and Sudamericana finals. 2006 as 2005 and 2007.
