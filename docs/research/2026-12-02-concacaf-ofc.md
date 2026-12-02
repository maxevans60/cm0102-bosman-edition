# North American and Oceanian competitions (0.7.4 slice 28, items C29, C30, C32, C33 and the OFC part of C35, issue 193)

Spec: `docs/specs/2026-12-01-release-0.7.4-spec.md`, slice 28. Rows: `docs/research/rules-0.6.0/continental.tsv` (comp_file `con_champ`, `oceania_club_champ`, `oceania_nations`). Code: `season_club_chain_rows.c` (the forms and dates), `season_con_champ.c`, `season_ofc_champ.c`, `season_intl_ofc.c` in `src/recomp_rt/win/`. The engine is the chain of slice 27 (`2026-12-02-afc-conmebol-cups.md`). Addresses are of the original 3.9.68. "Inference" marks a statement that the sources or the code do not prove.

## 1. Additions to the chain

| Word | Meaning |
|---|---|
| rule `S` | the first half of the clubs by reputation against the rest, not two clubs of one nation, the seed at home in the second leg |
| rule `D` | the first half of the sources against the rest, not two clubs of one nation, at home by chance |
| rule `t` with no zones | the first source against the last, the second against the last but one |
| rules `P`, `U` (groups) | the pots are the sources in order; `U` also keeps clubs of Mexico and the United States apart |
| `pen`, `nag` | penalties with no extra time (`p` in the form); no away goals (`a` in the form) |
| source `<l` | the losers of a phase (a third place match; `l` in the form) |
| source `<b` in a step with no zones | the best clubs of that place over all groups |

The form piece of the format-row check is slice 27's (`form:TEXT`). The table side reads "Form (0.7.4 slice 28): TEXT." in the notes of a row. A nearer form gives another text: another count of ties or groups, one leg in place of two, a missing stage, another draw rule, a missing third place.

## 2. CONCACAF Champions Cup (C29)

Sources, read on 2 December 2026 (wikitext of en.wikipedia.org): the page of each edition, 2002 to 2008 (CONCACAF Champions' Cup), 2008-09 to 2016-17 and 2018 to 2023 (CONCACAF Champions League), 2024 to 2027 (CONCACAF Champions Cup), and the page CONCACAF Champions Cup.

| Editions | Form | Where the pages give it |
|---|---|---|
| 2002, 2003 | 16 clubs, 8 of North America against 6 of Central America and 2 of the Caribbean, two legs, final of one match in 2002 | qualified teams, match lists |
| 2004 to 2008 | 8 clubs, two legs, Mexico and the United States against the rest in the first round | match lists |
| 2008-09 to 2011-12 | preliminary round of 16 (pots A and B), 4 groups of 4 (pots A and B, and the 8 winners), group winners at home in the second leg of the quarter-finals | format and pot tables |
| 2012-13 to 2016-17 | 8 groups of 3 from three pots, no group with two clubs of Mexico and the United States, quarter-finals by record (1 v 8), semi-finals 1-8 against 4-5 and 2-7 against 3-6 | format of 2012-13 |
| 2018 to 2023 | 16 clubs, pots 1 and 2, no tie of one association in the first round, penalties with no extra time before the final | format, draw |
| 2022 | 15 clubs played: a club went to the quarter-finals with no opponent | page of the edition |
| 2024 on | 27 clubs, 11 ties, 5 byes, two legs, final of one match at the club with the better record | qualification, draw |

Decisions:

- Dates: where a page gives two or three days, the first. Rounds with several weeks (2002 and 2003, the first round; round one from 2024) take the days of one tie.
- 2020: the original days and the two-legged form (Q277). 2021: the second legs of the semi-finals on their original days.
- 2028: the rule of the last row stays (Q248).
- Entrants: each nation's places of the edition. The clubs of a nation come by league order, the MLS and US Open Cup winners first, and by reputation for a nation with no league in the game. The Leagues Cup places go to the next MLS clubs (Q333).
- The seeding by the club index is the order of reputation (the game has no index).
- Round of 16 from 2024: the bracket keeps the five clubs with byes and the three best clubs of round one apart, as the draw does; their order in the bracket is an inference.

Slice 28b:

- Home advantage by record (rule `h0`, `h1`): semi-finals and final of 2018 to 2023 over all previous rounds, quarter-finals to the final from 2024 on without round one (the page of each edition). Order of a record: points, goal difference, goals, away goals; level records: the first of the pair (inference).
- 2024 on: round one by rule `R` (two clubs of one nation may meet: St. Louis v Houston 2024, Colorado v Los Angeles FC 2025). The three pre-seeded clubs have fixed places, the eight other ties drawn ones. Rule `c`: the five clubs with byes by reputation in the places 1, 5, 4, 2, 3. The brackets of 2024, 2025 and 2026 agree: byes 1 and 5 with seed 1 and bye 4, byes 2 and seed 3 with seed 2 and bye 3.
- 2027: the days of the page of 2 December 2026; the Leagues Cup places stay with the MLS (Q333).
- Entrants of the Central American and Caribbean cups and of Canada, and the Puerto Rican club of 2008/09 to 2011/12: the clubs of the edition by name (`season_con_champ.c` entrants; "Teams" of each page). After 2027 the clubs of the regions by reputation, Canada's last clubs. The databases hold the Canadian clubs of the MLS as clubs of the United States: they take no place of the United States.
- L28: a place whose club is not in the database stays empty. A tie with an empty place has no match, the other club is through; a group has a club fewer. The cases are in section 6.

## 3. Oceania club competition (C30)

Sources, read on 2 December 2026: en.wikipedia.org, the page of each edition from 2005 to 2026, the group, qualifying and knockout pages of 2018 to 2020 and 2022 to 2026 that exist; rsssf.org oceacup07 and oceacup08 (the days of 2007 and 2007-08). Each row names its pages.

The class is a League object. The chain's stages are its stages, and its own table holds no club. The class facts and addresses: head comment of `season_ofc_champ.c`.

Decisions:

- The national play-offs of 2022 to 2024 and the qualifying stages are played.
- 2022 and 2026: the whole edition at the normal time of the season (Q277): the days of 2023 and of 2025.
- 2020: the knockout on its original days (Q273, Q277). 2021: not held.
- 2005: the five preliminary ties of February to April play on the days of one tie. 2017 to 2020: the four groups play on the days of one group.
- 2027 and 2028: the form of 2026 stays (the pages give no rounds).
- Entrants by nation and league or reputation. Every nation of the rows has enough clubs in all the databases (section 6), so no place is open (L28).
- Slice 28b: in a start from 2006/07 Australia is in Asia and no nation of the key table is in Oceania, so the original's creator made no object (0x831f84). It makes one when Australia is selected, as in the starts before. There is no Oceania ruling body there: cards in this competition give no ban (`season_intl.c`).

## 4. OFC Nations Cup (C35, the OFC part)

The editions of 8 (2002, 2012, 2016, 2024), of 6 (2004) and of 4 (2008) are in the game since 0.6.2 (`season_intl_ofc.c`). This slice gives the note of the form on the draw day, and drops the third place match of 2016, which the edition's page does not give.

Slice 28c plays the qualifying rounds (section 7).

## 5. Nations League A (C32) and Gold Cup (C33), slice 28b

Sources, read on 2 December 2026 (wikitext of en.wikipedia.org): 2023-24, 2024-25 and 2026-27 CONCACAF Nations League and Nations League A, 2024 and 2025 CONCACAF Nations League Finals; the page of each CONCACAF Gold Cup from 2002 to 2027, the knockout stage of 2019, 2021, 2023 and 2025, and Gold Cup qualification 2021, 2023 and 2025.

C32 (`season_nl.c`, `season_nl_rules.c`, `make_nl.py`):

- Two groups of 6 of the real pots (column group `1.3` of nations-league-tiers.tsv: the pot of the place), 4 matches each by the list that the three editions played. Later editions: the four nations of the highest reputation have byes, the others go by pots of two. The matches are a fixed list (+0xea) and +0xa7 = 4.
- A group of 5 or 4 (Martinique, Guadeloupe and French Guiana have no continent in some databases, so they cannot play, L28): each nation still plays 4 matches, 2 at home.
- The quarter-finals are made on the day after the A groups end, because League calls advance_stage only after Leagues B and C end, in the slot after the groups (+0x2c = 10). Pairs by the pages. Away goals, then extra time and penalties. The nation with the bye is at home in the second leg (its choice in real life).
- The four nations with byes are the nations of the edition that no group holds, so the save needs no new field. They are the first places of the ranking.
- Semi-finals 1 v 4 and 2 v 3 by the record in the quarter-finals (the 2026-27 page; the draws of 2024 and 2025 agree). Third place match, with no extra time in 2024.
- Down: places 5 and 6. A save of 0.7.3 inside an edition of 4 + 4 + 3 groups plays it out.

C33 (`season_gold_cup.c`, `season_intl_copa.c`):

- 2002 and 2003: 4 groups of 3. The group size is a value (sites 0x5e11ee, 0x5e171c, 0x5e17c5), so a team that the data cannot field leaves its place empty.
- Teams and guests of each edition by name. From 2021 the Nations League gives the places when its object holds the tables of the edition and the league phase is over; else the real teams.
- Brackets of the editions with four groups from the pages. Third place match in 2002, 2003 and 2015 only.
- The preliminary rounds, the brackets of the editions with three groups and the group draws: section 7.

## 6. Places with no club (L28)

Check: the clubs of each nation in club.dat (nation id at +0x53) of the databases of the starts, read on 2 December 2026.

- Oceania: every nation of the rows has 3 clubs or more in every database from 3.9.68 to December 2025.
- Canada: no club of the nation before November 2007. Montreal Impact and Vancouver Whitecaps are in every database as clubs of the United States, Toronto FC from September 2008, Forge and Cavalry from October 2019, Atlético Ottawa and Vancouver FC from October 2023.
- Puerto Rico Islanders: only in the databases of September 2008 to September 2012. Dominican Republic: no club before September 2010. Guyana: none before September 2008, Alpha United from September 2012. Cavalier: not in September 2009 to September 2012. Arcahaie, Moca, Mount Pleasant, Central and others: only in databases after their founding or entry.
- So a game of an early start has fewer clubs in the later editions. The log line "place of ... empty" names each case.

## 7. Gold Cup qualifying and draws, OFC qualifying (C33, C35), slice 28c

Code: `season_nat_qual.c` (the objects), `season_nat_qual_rules.c` (entrants, brackets, pots), `season_gold_cup.c`, `season_intl_copa.c` (`knockout12`), `season_intl_ofc.c`, the rows `new_goldcup_qual` and `new_ofc_qual` of `season_club_chain_rows.c`. ctests: `season_nat_qual`, `season_club_chain`.

Sources, read on 2 December 2026 (wikitext of en.wikipedia.org): 2003 (page CONCACAF Gold Cup qualification of the year), 2021, 2023, 2025 and 2027 CONCACAF Gold Cup qualification; 2015 and 2017 CONCACAF Gold Cup qualification (CFU-UNCAF play-off); CONCACAF Gold Cup qualification; 2024-25 and 2026-27 CONCACAF Nations League Play-in; 2002 to 2027 CONCACAF Gold Cup; the group pages of 2011 to 2017 and the knockout pages of 2011 to 2025; 2002 OFC Nations Cup qualification; the OFC first round of the 2006, 2014 and 2018 World Cup qualification; 2024 OFC Men's Nations Cup qualification.

| Qualifying | Form | Entrants |
|---|---|---|
| Gold Cup 2003 | group of 3, 23 to 27 April 2003, two through | Martinique, Trinidad and Tobago, Honduras |
| Gold Cup 2015, 2017 | one tie of two legs, March | the fifths of the two regions |
| Gold Cup 2021, 2023 | 6 ties, then 3 ties, one match, penalties, at one ground | Nations League: League A thirds, League B seconds, League C winners |
| Gold Cup 2025 on | play-in of 4 ties of two legs in November, then 7 ties of two legs in March | Nations League (the pages) |
| OFC 2002 | group of 5, two through | ranks 7 and lower |
| OFC 2004 | two groups of 5, two through each | all but Australia and New Zealand |
| OFC 2012, 2016 | group of 4, one through | the four lowest |
| OFC 2024 on | group of 3, one through | Samoa, Tonga, Cook Islands |

Decisions:

- The regional cups (Caribbean Cup, Copa Centroamericana, the Caribbean qualifying of 2003) are competitions of their own and have no object, as before. Their results are the real ones.
- The play-off of 2002 (July and August 2001) is before every game.
- The Gold Cups of 2019 and of 2005 to 2013 had no qualifying of their own.
- The seeds are the order of reputation (the game has no CONCACAF ranking).
- The entrants come from the Nations League that the game holds, else the real nations. Leagues A and C end before B, so the play-in reads them alone.
- After the table the last row repeats. When the year before a Gold Cup has no Nations League (item 209), the one before it gives the places. Days of March 2027: inference (the page gives the month).
- The object of the qualifying keeps its teams and the direct teams in the unplayed club list of its base cup (`keep`), because the Nations League of 2023 is drawn the day before the Gold Cup's draw and its tables are then gone.
- Changing rules off: no qualifying, as in the Nations League path of slice 28b.
- The draw of the Gold Cup and of the OFC Nations Cup moves to the day after the last match of its qualifying, when that is later. `add_fixture` 0x5aa680 calls up the squads of a fixture that is less than two weeks away (0x5aab15).
- Group draws: the real groups where the real teams play. With teams of the Nations League: pots by reputation, the first pot in order of rank, in 2021 and 2023 the guest and the qualified teams in the last pot, from 2025 the guest in it. The pages give the seeds of 2021 to 2025 in no rule.
- Quarter-finals of three groups: the bracket of each edition. `season_nat_qual_rules.c` gives the pages and what is inference. Two best thirds by points, goal difference and goals, per match, as a group can be a team short.
- No extra time in the quarter-finals and semi-finals of 2017 and from 2025 (their pages).
- 2004: the two groups have one host in the game (the host table holds one host a year).

Empty places, read in the code: the League scheduler 0x6835c0 makes rows / 2 matches on rows - 1 days (0x6838d6, 0x683ac9), makes none for a table of 0 or 1 rows (0x683adb with +0x3c 1 and edi 0; the padded count is even, so 1 row gives one day with a bye, 0x683b4e), and its day choice 0x68a030 does not divide. The table sort 0x6827d0 divides by the sum 1 to the rows (0x682ebf..0x682edf), which is 0 for a table of 0 rows only. The Gold Cup therefore gives every group two teams or more. The chain refuses a group of one.

Save and load, read in the code: League save 0x6891c0 writes the rows by +0x3e (0x6896f0), the form bytes by +0xa7 (0x6897af), +0x2c, +0x30 and then each stage with a type byte. The load reads the type of each stage (1 a Cup_Stage 0x5230e0, 2 a League_Stage 0x68b4f0, 0x688eb1..0x688f9b), so the quarter-finals of the Nations League in the slot after the groups (+0x2c 10) and the groups of 2 of the Gold Cup come back. A saved row with no club is -1 (0x688d5d). The form has no pure part, so it has no ctest. The qualifying objects: head comment of `season_nat_qual.c`.

L28: French Guiana and Martinique have no record in the databases to October 2014 (nation.dat), so a game that starts then plays no play-off of 2015 (Honduras is through) and the group of 2003 has two teams (both through). From October 2016 both are in the data with no continent of their own, and concacaf_members (season_intl.c) gives them North America. Guadeloupe, Saint-Martin and Sint Maarten as in section 5. The log names each case.

Not proved: no game run. Not built: the host of the second group of 2004.

Edition 2025 of the Oceania Champions League (row 2024): the page names a national play-off of the top two clubs in seven nations and gives no result. The game takes one club of each nation with no tie (audit J, S7). Not known if each tie was held.
