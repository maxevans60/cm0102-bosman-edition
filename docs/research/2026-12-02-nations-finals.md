# Nations League ties and international finals (0.7.4 slice 29, items C31, C34, C36 and the Copa América part of C35, issue 193)

Spec: `docs/specs/2026-12-01-release-0.7.4-spec.md`, slice 29. Addresses are of the original 3.9.68. Every page was read on 2 December 2026 as wikitext of en.wikipedia.org. "Inference" marks a statement that the sources or the code do not prove. No game was run (L30).

The table side of the form key for an international competition is `tools/seasons/comp_forms.tsv` (file or `new:<comp>`, seasons, form, source), read by `make_format_table.py`.

## 1. UEFA Nations League (C31)

Code: `season_nl_rules.c` (`season_nl_ties`, `season_nl_tie_result`, no game memory), `season_nl.c` (the stages), `make_nl.py` (`FINALS`). Days: `rules-0.6.0/nations-league-dates.tsv` (events `qf1`, `qf2`, `po1`, `po2`, `late1`, `late2`). Test: ctest `season_nl`.

| Edition | Played | Page |
|---|---|---|
| 2018-19 | finals of four with a third place match (extra time) | 2021 UEFA Nations League Finals (names the change from 2019) |
| 2020-21 | March 2022 (24 and 29): the four fourths of League C by the ranking, 1 v 4 and 2 v 3, the losers go down | 2020–21 UEFA Nations League C |
| 2022-23 | March 2024 (21 and 26): the two lowest fourths of League C, the loser goes down | 2022–23 UEFA Nations League C |
| 2024-25 | March 2025 (20 and 23): quarter-finals, A thirds v B runners-up, B thirds v C runners-up. March 2026 (26 and 31): the two best C fourths v D runners-up | 2024–25 UEFA Nations League, its League A page and its promotion/relegation play-offs page |
| 2026-27 | March 2027 (25 and 28): quarter-finals, the two worst A thirds and the two best A fourths v B runners-up, B fourths v C runners-up | 2026–27 UEFA Nations League and its League A page |

- Two legs, the higher side at home in the second leg, extra time and penalties, no away goals, in every tie. The page of 2020-21 League C says that the away goals rule was abolished before March 2022.
- Quarter-finals: a group winner meets the runner-up of another group, by draw. Play-offs: a draw within each pair of leagues. The finals: an open draw of the semi-finals.
- Third place match from 2021: penalties with no extra time.
- The late ties are cancelled when one of their sides plays the European play-offs of the same days. Then the lowest of League C go down (2020-21 and 2022-23), or nobody moves (2024-25).
- The next edition is drawn when the late ties are over (30 March 2022, 27 March 2024, 1 April 2026). The real draws came before them and used placeholders, which the game's draw cannot hold (moved date, decision).
- The friendlies of June 2022 in Europe are kept free for the 2022-23 league phase, which is now drawn less than 12 weeks before it (`season_nl_late_window`).
- The 2026-27 ties are on two days (25 and 27 March, 28 and 30 March). All play on the first of them (decision).
- A save of 0.7.3 or older that has drawn the 2024-25 edition plays it with no March stage.

Stages: the quarter-finals and the play-offs are two Cup_Stages after the groups, then the finals, then the late ties. The head comment of `held_groups` in `season_nl.c` gives the layout and why the save needs no field. `League::update_for_date` gives the end of the competition when +0x30 is the last stage (0x6849d1 to 0x684a9e), so the late stage is added on 1 December, after the winner is known. A result of a two-leg stage gives no news item: the handler at vtable +0x44 returns -1 (0x519711).

Not real:

- X96: the game draws the European qualifying of the 2026 World Cup and of Euro 2028 in March of the campaign year (Date 0x549f70 with 10 March at 0x57e983 for the Euro class). In real life the draw came after the Nations League phase, and a nation of the March ties played in a group of four or rested in March. So a March tie can meet a matchday of a group of five, and the game then moves a match.
- X97: a game that starts in 2025/26 holds no 2024-25 edition, so it plays no C/D play-offs in March 2026.
- The qualifying for the 2028-29 edition (three leagues of 18) is after the table. The 2026-27 sizes stay (Q248).
- CONCACAF: League A from 2023-24 and its quarter-finals are C32 (slice 28). `march_stages` takes two more stages for the two March stages, so a quarter-final stage alone needs its own case there.

## 2. Asian Cup of 16 (C34)

Built in 0.6.2 (`season_intl_cups.c`, `asian16`). The knockout brackets of the four pages (2004, 2007, 2011, 2015 AFC Asian Cup) agree with the code: 2004 1A-2C and 1B-2D in one half, 1D-2B and 1C-2A in the other, later editions 1A-2B and 1C-2D, 1B-2A and 1D-2C. All four have a third place match. This slice adds the form note. The entrants are C36.

## 3. Copa América 2020 (C35)

Pages: 2021 Copa América (revision 944012462 of 5 March 2020) and 2021 Copa América knockout stage (revision 943988557 of 5 March 2020), the state before the move to 2021 (Q277). Two zones of 6 (A: Argentina, Australia, Bolivia, Uruguay, Chile, Paraguay. B: Colombia, Brazil, Qatar, Venezuela, Ecuador, Peru), five matchdays from 12, 16, 20, 25 and 30 June, the top four go through, A1-B4 and A2-B3, B2-A3 and B1-A4. Quarter-finals straight to penalties, then extra time. Code and addresses: head comment of `season_intl_copa.c`.

Not real: the pairs of each matchday come from the League scheduler, not from the page's list. The rules row int-continental-209 said that only the final has extra time. The page of March 2020 gives extra time in the semi-finals, the third place match and the final, so the row is corrected. Slice 29c: the form note also holds the level rules of the knockout template (`k:p,ep,ep,ep`: quarter-finals, semi-finals, third place, final), read from the template that the knockout uses.

## 4. Africa Cup of Nations and Asian Cup qualifying (C36, slice 29c)

Built, with no game run. The objects are those of slice 28c (`season_nat_qual.c`, Eur_Super_Cup class on new records), with two more competitions (`new_acn_qual`, `new_asian_qual`). Chains: `season_club_chain_rows.c`. Entrants, real groups and real finalists: `season_nat_qual_rules.c`. Finals: `season_intl_cups.c` (`qualified_first`).

Every page was read on 2 December 2026. "Moved" marks a date that is not the page's.

- Entrants: the real ones of each edition, by name. A team that withdrew or was disqualified before its first match leaves its place empty. A team that left later plays on (Chad 2017, Sierra Leone 2019, Lebanon 2007).
- Groups: the real groups of each page (chain rule `F`), with the winner of a preliminary tie in its real group. The rest of the groups after the table (from 2029) are drawn by reputation. The matchdays inside a group come from the League scheduler, not from the page.
- Level teams of a group: head to head, as the pages of 2012 to 2027 (Africa) and of 2007 to 2027 (Asia). For 2004 and 2008 the pages do not say (inference).
- Level ties: Africa away goals, then penalties (pages of 2013, 2015 and 2021; the other years: inference). Asia away goals, extra time, penalties (play-off pages of 2019 and 2023; 2007 and 2011: inference), no away goals in 2024 (inference).
- Places: the pages' places, and the best teams of the next place by points, goal difference and goals per match. A host that plays in a group from 2019 has one of its places. 2012: the page leaves out the matches against the last team of a group after a withdrawal. The game ranks by the average of all matches.
- Dates: the most common day of each matchday. 2021 and 2023 of Africa play the dates of the finals' planned months (January 2021: the page's revised dates; June 2023: the page's revision of 14 June 2022). Asia 2004: the groups had their own calendars, and all play that of group E (moved). Africa 2027: two matchdays in one window, the days inside it are an inference.
- Draws: 88 days before the first match, and at the end of the round before. The finals are drawn the day after the last match (`season_nat_qual_draw_day`, +0xb6 and +0xb8; the class's own days are 5 October of the year before, 0x401afb to 0x401b59, and 5 May, 0x40f507 to 0x40f567, moved with the dates).
- Finals: ACN 0x40242f takes exactly the hosts and the teams that qualified (the class sorts the list and takes the first, 0x402446 and 0x4024c6). Asian Cup 0x40ffc8: the same teams come first in the list. When the game starts after the qualifying began, the real finalists play. With changing rules off nothing changes.
- 2006 and 2010 of Africa: no page of their own. "2006 FIFA World Cup qualification (CAF)" and "2010 FIFA World Cup qualification (CAF)" say that the top three of each of the five groups of the last round qualified, the host's place to the fourth of its group. The game reads the five groups of its own World Cup African section (stages of 0x90f210; five with no host, 0x90f357; last matchday 12 October, `rt_caf_round_date`), and the finals are drawn the day after. The finalists for a start after it: "2006 Africa Cup of Nations" and "2010 Africa Cup of Nations".

Not real: X98 (the joint rounds of 2019, 2023 and 2027 in Asia: the real teams of their second round stand in), the Challenge Cup places of 2011 and 2015 (the real winners), the places of the last Asian Cup in 2011 and 2015 (the real top three), the grounds of the groups at one place (2004 first round and some groups of its second, 2023): the matches are at the grounds of the teams.

X96, read and not built. "2026 FIFA World Cup qualification (UEFA)": drawn on 13 December 2024. Pot 1 held the eight quarter-finalists; the four winners had to be in groups of four; a group of five held at most one of the losers and of the play-off teams, and that team had two free matchdays in March. The draw used placeholders for the quarter-finals. The game's draw (0x918ec0, wrap in `season_wcq26.c`) holds no placeholder, and the League scheduler gives no team two free days running, so the groups of five need a fixed match list in the group builder 0x9196d0. X97, read and not built: the 2024-25 edition is not in an object of a 2025 start.

Games drawn late or by a save of 0.7.3: such a save has no record, so no object, and its finals have the real teams of the edition.

| Edition | Form (page "<year> Africa Cup of Nations qualification") |
|---|---|
| 2004 | 46 teams, 7 groups of 4 and 6 of 3: the winners and the best runner-up of the groups of 4. Hosts and holders direct |
| 2006 | Joint with the 2006 World Cup (rules row int-continental-51: the top three of 5 groups). Page: "2006 and 2010 FIFA World Cup qualification (CAF)" |
| 2008 | 11 groups of 4 and 1 of 3: the winners and the 3 best runners-up of the groups of 4 |
| 2010 | Joint with the 2010 World Cup (rules row int-continental-95). Page: "2006 and 2010 FIFA World Cup qualification (CAF)" |
| 2012 | 11 groups (44 teams, Togo added to group K as a fifth): the winners, the runner-up of K and the 2 best other runners-up |
| 2013 | Preliminary round of 4, first round of 28 and second round of 30, two legs, away goals, then penalties with no extra time |
| 2015 | Preliminary rounds, 7 groups of 4: the top two and the best third |
| 2017 | 12 groups of 4 and 1 of 3 (the host plays no counting match): the winners and the 2 best runners-up |
| 2019 | Preliminary round of 6, 12 groups of 4: the top two |
| 2021 | Preliminary round of 8, 12 groups of 4: the top two, the host plays in its group |
| 2023 | Preliminary round of 12, 12 groups of 4: the top two, the host plays in its group |
| 2025 | Preliminary round of 8, 12 groups of 4 |
| 2027 | Preliminary round of 12, 12 groups of 4, the hosts play in the groups |

| Edition | Form (page "<year> AFC Asian Cup qualification") |
|---|---|
| 2004 | Preliminary: 6 groups of 3 and one of 2, then 7 groups of 4: the top two. Host and holder direct |
| 2007 | A play-off of two legs, 6 groups of 4: the top two. Four hosts direct |
| 2011 | A play-off of two legs (Lebanon and Maldives), 5 groups of 4: the top two. Six direct |
| 2015 | 5 groups of 4: the top two and the best third. Five direct |
| 2019 | Joint first and second rounds (8 groups of 5), two play-off rounds, 6 groups of 4 |
| 2023 | Joint first and second rounds (8 groups of 5), a play-off round, 6 groups of 4 in one round |
| 2027 | Joint first and second rounds (9 groups of 4), a play-off round, 6 groups of 4: the winners |
