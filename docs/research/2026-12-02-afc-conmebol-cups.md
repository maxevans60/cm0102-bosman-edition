# Asian and South American club cups (0.7.4 slice 27, items C24 to C28, issue 193)

Spec: `docs/specs/2026-12-01-release-0.7.4-spec.md`, slice 27. Rows: `docs/research/rules-0.6.0/continental.tsv` (comp `asian_champions`, `acl_two`, `libertadores`, `sudamericana`, `recopa`). Code: `src/recomp_rt/win/season_club_chain.c` and `season_club_chain_rows.c` (the language, the forms and the dates, no game memory), `season_club_chain_game.c` (the stages), `season_acl_groups.c` (the AFC Champions League object), `season_club_cups.c` (the other cups, the Libertadores places, days and qualifying). Tests: ctest `season_club_chain`, the format-row check. Addresses are of the original 3.9.68. "Inference" marks a statement that the code does not prove.

## 1. One engine: the chain

Each edition is a chain of phases. A phase has one to three steps that are drawn together. A step is a knockout round (a Cup_Stage of one round), groups (League_Stage objects) or a league stage (one League_Stage for each zone). The steps take the stages of the Cup object, so the Cup's own stage loop plays them: Cup::update_for_date 0x51f890 calls slot 10 (advance_stage) each day while every stage up to +0x30 is complete and +0x30 is below +0x2c - 1 (0x51f8da..0x51f8f5). The evidence of that loop, of the League_Stage (0x68b100) and Cup_Stage (0x522e00) arguments is in `season_cup_groups.c`. The cup's own round table (+0xa3) is one round that it never plays (+0xb1 is set).

- Pairs. Cup_Stage::map_fixture_tree 0x5241e0 keeps the pairs of the list (round flag 0x200) and puts the first club of a pair at home (`season_bel_playoffs.c` make_tie).
- League stage. League::create_fixtures 0x6835c0 plays the fixed match list at +0xea when its year fits (0x68382e..0x68383d), as the UEFA league phase (`season_uefa_league.c`). The stage ends after 8 matches a club (argument 20, +0xa7).
- Draw day. A phase is drawn when the phases before it are complete and its first match is at most 6 days away (10 for the first phase).
- Late days. When a match day lies on or before the day of the draw (a game that starts inside an edition, a tie that ended late), it moves to the day after it, the next ones 3 days apart, and the log says so.
- Load. Cup::load_from_disk 0x51fc00 makes the stage array of the saved count when +0xc is null (0x520c69..0x520c92).

The language of a row is in `season_club_chain.h`. Example, the AFC Champions League of 2014/15: three qualifying rounds, 4 groups of 4 in the West and 4 in the East, a two-legged round of 16 of group winners (second leg at home) against runners-up of other groups of their zone, quarter-finals and semi-finals in the zones, and a final of West against East.

## 2. The form key

`season_club_chain_form` writes the whole form of a chain: each step's kind, its counts by zone, the legs or meetings, extra time (e), away goals (a), a neutral ground (c), the group sizes, the pairing rule, the places that go on and the clubs of other competitions. The game notes it as the piece `form:TEXT` when it sets up the stages (`season_shape_form`), and notes `form:short` or `form:failed` when a draw does not get its clubs or fails. The table side takes the form from the notes of the row ("Form (0.7.4 slice 27): TEXT."), and the check compares the texts as they are. So a nearer form (a missing stage, another group count, one match in place of two legs, a draw with no zones) fails. The Libertadores row carries the form of its qualifying.

The club counts of the forms are checked in ctest against the counts of the pages (for example 47, 49, 45, 47, 46 and 51 clubs for the AFC Champions Leagues of 2014 to 2019, 21, 35, 35, 34, 34, 34 and 34 for the Copas Sudamericanas of 2002 to 2008 with the holder).

## 3. Sources

Read on 2 December 2026, the wikitext or page of each: en.wikipedia.org, the page of each edition of the AFC Champions League (2002-03 to 2023-24), the AFC Champions League Elite and Two (2024-25 to 2026-27), the Copa Libertadores and the Copa Sudamericana (2002 to 2027); the qualifying play-off pages of 2002-03, 2009 and 2015 to 2023-24; the group stage pages of 2021, 2022 and 2023-24; the league stage pages of 2024-25 to 2026-27 and the knockout page of 2024-25. rsssf.org: ascup03, ascup04, sudamcup02 to sudamcup09, sudamcup2010, copa02 to copa09, copa2010. Each row of `season_club_chain_rows.c` names its pages.

The level rules of the ties and their pages are at `season_chain_level` in `season_club_chain_rows.c`.

What the sources settle:

- 2007 AFC Champions League: 28 clubs entered the groups, Esteghlal was disqualified and group B was reduced to three, and the holder Jeonbuk entered in the quarter-finals. So 27 clubs play in the groups and the holder makes 28. The page's box says 27 clubs.
- 2006: groups F and G had two clubs each after the disqualifications.
- 2004: 28 clubs and the holder. Group A lost a club during the edition (its record was expunged): the row plays the draw's 7 groups of 4.
- ACL Elite 2024/25 and 2025/26: 12 clubs in each region, a grid of 3 columns of 4, every club plays the 8 clubs of the other columns, the first eight of each region in a round of 16 (1 against 8), quarter-finals of West against East. 2026/27: 16 clubs in each region, 4 columns, the club plays the clubs of the column to its right at home and of the column to its left away.
- 2025/26: the round of 16 of the West was one match. The quarter-finals and semi-finals of the West of ACL Two were one match.
- Copa Sudamericana from 2023: the group runners-up play the Libertadores third places, the winners play the group winners.
- The two losers of the last Libertadores qualifying stage that join the Sudamericana of 2017 to 2020: the best records of their ties (points, goal difference, goals, away goals). The seeds 17 to 24 of the play-off round from 2023: the third places by their group records.
- Libertadores qualifying: 2003 (the Pre-Libertadores of October and November 2002, two clubs of Mexico and two of Venezuela, the first two enter), none in 2004, 12 clubs for 6 places from 2005 to 2016, 19 clubs in three stages for 4 places from 2017.

## 4. Where the game differs, and why

- Dates. A page that gives two or three days for a round gives its first day here. The quarter-finals and semi-finals of the ACL Elite of 2026/27 lie in the window that the page gives (23 to 30 April). The editions of 2020 play on their original days (Q277).
- 2021 and 2022 AFC Champions League qualifying: the ties that were cancelled because clubs withdrew are played (the regulation form).
- Entrants of the AFC cups: section 8.
- With no rules table the chains, the Libertadores days and the places of section 6 do not act: the game plays the original's cups (`season_rules_count`).
- The season 2001/02 of C26 and C24: a game that starts in 2001 plays the original's editions of that season (the rules of the start season stay the original's, L2), and no other start plays January to July 2002.
- Copa Sudamericana of 2002 to 2008: the bracket after the draw is drawn round by round and the home side comes by chance (open). The editions from 2009: section 9.
- AFC qualifying ties: the pairs and the home side of a single match are drawn. The pages of 2009 to 2023-24 give brackets by the association ranking, with the higher-ranked association at home (open).
- Zones: the two nation lists of AsiaClubChamp::select_qualified_clubs 0x40b950 (0x40b96e..0x40bb68). Bangladesh, India, the Maldives, Nepal, Pakistan and Sri Lanka are in the East until 2016 and in the West from 2017 (the qualifying pages: India in the East in 2015 and 2016, in the West in 2017). One exception (F385): the club of India played the West final of the qualifying play-off of 2009, 2010 and 2011 (rows 2008 to 2010: Sharjah v Dempo, Al-Wahda v Churchill Brothers, Al-Sadd v Dempo; the qualifying pages of 2009 to 2011, read on 8 December 2026). The pages of 2002-03, 2014, 2015 and 2016 have India in the East. `season_afc_moved` gives India the West for rows 2008 to 2010.
- ACL Two in the first season of a game: its object is made on 28 August (entry 6), so the preliminary stage of the edition of the start season plays in the days after it (17 days late in a 2025 start).
- An edition that is under way on the day a game starts is not played (the Copa Sudamericana of 2025 in a game that starts in July 2025, the AFC Champions League of 2010 in a game that starts in July 2010).
- The Copa Libertadores of 2004 plays 8 groups of 4, not the 9 groups and two play-offs of the page (a League object with 8 fixed groups, 0x4c3b10). It is outside C26, which is the qualifying; see the open items.

## 5. The AFC Champions League object

| Fact | Address |
|---|---|
| Constructor: the load of a save first (0x40ab71), then +0xc = 4 stages, select_qualified_clubs, build_team_table, create_round_table (vtable +0x3c), create_second_zone_cup_stage, free of +0xb2, map_fixture_tree, rank_teams | 0x40aae0, 0x40ab85, 0x40b950, 0x40b620, 0x40ae90, 0x40bec0, 0x40acb1 |
| start_new_season: frees the season, +0x30 = -1, +0x40 + 1, then the same calls | 0x40b700, 0x40b7e1 |
| Own slots that read stages by fixed place: advance_stage (10), honours (12, shared with AfricanNations), staff records (17), fate text (18), rank_teams (23) | 0x40c070, 0x401b90, 0x40c5b0, 0x40b460, 0x40c720 |

The start. The entry of the Asian cups (6) starts them on 28 August. The editions of a calendar year (2004 to 2022) play from January to November, and the editions from 2023/24 have qualifying in August. So the object starts its next edition on its own day, 25 days before the first match (`season_change_late_start`), and the pass of 28 August waits. The next edition is the one after the object's own year (`season_kind_club_world.c`), so no edition is left out.

## 6. The Copa Libertadores

ConmebolLiber: set_up_rules 0x4c3890 (the day of the draw +0xb6, 15 January, 0x4c38e1..0x4c392a), create_schedule 0x4c31c0 (stages 0 to 6 the six group days, 0x4c3261..0x4c3334; stage 7 the knockout, 0x4c3407..0x4c366f), collect_entrants 0x4c3f40 (exactly 32 clubs with the mark +0x1db, box at 0x4c3fe2). The seeding assign_libertadores_places 0x4c6430 runs on 10 January.

From the edition of 2005 the days are the pages' (`season_liber_rows`), because the qualifying of 2017 and later ends in February to April, after the original's groups start. From 2019 the final is one match at a neutral ground.

The qualifying is a new competition ("Copa Libertadores Qualifying", one new record, MAX_NEW 24 of 32), a World_Club_Cup object in entry 5 with a chain. On 10 January the seeding marks the clubs of the groups (32 less the places of the qualifying) and the clubs of the qualifying: from 2005 to 2016 one of each nation and Mexico and a twelfth; from 2017 one of Argentina and two of every other nation (the third and the fourth place enter in the second and first stage; Brazil, Argentina, Chile and Colombia only in the second). When the last stage is over, its winners get the Libertadores mark. Each nation's places are filled from its own clubs (the league order, then the clubs of the nation in the database), and a holder that took one of them gives it to the nation's next club. A place that has no nation (no holder in the history) goes by the seeding rows. When one club is too many, the nation that is over its count gives its last place up; the holders and the winners of Brazil's two records (0x4c650d, 0x4c662b) keep theirs. Rows with "ARG 5 (holder ... included)" count as 4 and the holder (2002, 2004, 2006): before, Brazil had one place too many in 2006. On the day of the group draw a place that is still open goes to a club that is still in the qualifying, then to its losers. The box at 0x4c3fe2 wants 32: with no such club the best club in no cup enters, and `conmebol_places_check.py` fails on its line.

## 7. The Recopa (C28)

The rows of 2005/06 to 2013/14 give "points, then goal difference, then penalties, no extra time" over two legs. Over two legs that rule gives the same winner as the aggregate score with no away goals and no extra time: level points come from a win each (the goal difference is the aggregate) or two draws (a level aggregate). The Recopa's two-leg round already has these flags: +0x0d = 4 (no away goals), +0x0f = 1 (penalties, no extra time), so the second leg plays 5 (`season_club_cups.c` round_table, as the Libertadores 0x4c343e..0x4c346a; flag bits: `2026-10-17-cup-round-record.md` section 2). No code change.

## 8. The clubs of the AFC cups (slice i1)

Sources: the section on the teams of each edition's page (2002-03 to 2026-27, ACL Two 2024-25 to 2026-27), the qualifying pages of 2002-03, 2009, 2021 and 2022, and the allocation table of the 2027-28 page, all read on 2 December 2026. The form of each edition holds the places of every nation in every entry round, so the key of the format-row check holds them on both sides. The clubs are in `season_afc_clubs.c`. ctest `season_club_chain` compares the two.

- Japan, South Korea and Australia, when the nation's league plays in the game and the game has played the season that gives the places: the clubs in the order of the league (level of the division +0x69, position +0x5f). The winner of the Emperor's Cup or the Korean FA Cup has the second place, from 2026/27 (Japan) and 2025/26 (South Korea) the place of ACL Two. The order puts the first places into the group or league stage and the last ones into the qualifying.
- Every other nation, and these three in the first edition of a game: the clubs of the real edition by name. After the table, the clubs of the nation's last rows.
- A club that holds a place already (the holder of 2004 to 2008) gives it to the nation's next club of the league.
- From 2023/24 the winner of the Champions League has a place of its nation (2023-24: the play-off place, Urawa in place of the third club of Japan; from 2024-25 the last league-stage place: the notes of the pages of 2024-25 and 2025-26). From 2026/27 the winner of ACL Two has the last qualifying place of its nation (2026-27: Gamba Osaka; the 2027-28 page). Both only for editions that the game has played.
- 2011: Al-Ain (United Arab Emirates) played the East final of the qualifying (the 2011 qualifying page: a second draw moved Al-Ain from the West into the East side of the play-off). 2012 and 2013: Bunyodkor (Uzbekistan) was in an East group.
- 2012: the West had one tie in the first round of the play-off and two in the second (Esteghlal v Zob Ahan, then two ties). The form had two and one.
- 2024-25: three qualifying losers of the Elite joined ACL Two (two West, one East). The form had two.
- 2027-28: not settled. The page contradicts itself: its lines give Saudi Arabia and Japan 3 direct and 2 preliminary places (13 and 5 clubs in each region, as its list of teams), its total lines give 14 and 4 and its infobox 32 clubs. The row takes the totals with the form of 2026-27 (4 and 1 for these two), because no source says how a preliminary stage of five clubs would play. The other places, the first and the last day are the page's, and the other days are those of 2026-27 a day earlier (inference). ACL Two of 2027-28 keeps the form of 2026-27: the page has no count of the qualifying losers that it can settle.
- 2009: the draw of the quarter-finals had no restriction (the knockout page). 2010 to 2013: two nations. The pages of 2004 and 2008 also bar two clubs of one group: the winners of different groups and the holder, who is in no group, meet that rule in every draw.

L28: a place whose club is not in the database stays empty, and the log names it. Check: the names of the first two seasons of editions of each start against the `club.dat` of all 49 databases of the starts (2 December 2026, the texts of `season_afc_match`). The empty places are below. Every other start has none. Later editions of an early start lack more (3.9.68: 3 to 19 places of an edition from 2007/08 on), clubs that were founded later or that the early databases do not hold.

| Start database (start year) | Editions, real clubs, game clubs | Clubs that it lacks |
|---|---|---|
| 3.9.60, 3.9.65 (2001) | 2002/03: 53, 50 | Al-Aqsa (PLE), DPMM (BRU), Air Force (SRI) |
| 3.9.68 (2001) | 2002/03: 53, 52 | Al-Aqsa |
| September 2005 (2005) | 2005/06: 24, 22. 2006/07: 27, 26 | Saba (IRN), Mash'al (UZB). Bangkok University (THA) |
| November 2007, February 2008 (2007) | 2007/08: 28, 27. 2008/09: 35, 33 | Bunyodkor (UZB). Bunyodkor, PEA (THA) |
| September 2008, December 2008, March 2009 (2008) | 2008/09: 35, 34. 2009/10: 37, 36 | PEA. Muangthong (THA) |
| September 2009 (2009) | 2009/10: 37, 36. 2010/11: 36, 35 | Muangthong. Muangthong |
| June 2010, September 2010, February 2011 ODB (2010) | 2011/12: 37, 36 | Buriram (THA) |
| September 2011 ODB (2011) | 2012/13: 35, 34 | El Jaish (QAT) |
| March 2012 SIM (2011) | 2012/13: 35, 34 | Lokomotiv (UZB) |
| September 2012, March 2013 (2012) | 2013/14: 47, 46 | Al-Hidd (BHR) |
| Autumn 2013 (2013) | 2014/15: 49, 48 | Al-Nahda (OMA) |
| October 2015 (2015) | 2016/17: 47, 46 | Sukhothai (THA) |
| April 2017 (2016) | 2016/17: 47, 46 | Hanoi (VIE) |

The stages with empty places: a tie with one has no match and the other club is through. A group has a club fewer. A league stage with fewer clubs than its grid plays a round robin in at most 8 days (`season_chain_circle`); the stage ends when every club has played `most` matches (League::check_complete 0x689ad0 compares row +0x11 with +0xa7). A step with no tie, and a group of one club, is a table of one club with no match. Read in the code: a null club in the list +0xa7 saves as -1 and loads as null (0x521468..0x521476, 0x520a70..0x520a8f); rank_teams 0x5223a0 takes null clubs (the copy 0x4c09ae, the test 0x5225b2). Not proved: no game run.

## 9. The bracket of the Copa Sudamericana (slice i1)

Sources: the pages of the final stages of 2009 to 2027 and of the second stage of 2017 to 2020, read on 2 December 2026 (2027 has no rounds yet: the form of 2026).

| Editions | Round of 16 | Home side |
|---|---|---|
| 2009 to 2011 | the holder and the winners of Argentina and Brazil against the rest, places drawn (the brackets of the pages) | the higher seed in the second leg, by chance |
| 2012, 2013 | the same, with the even seeds for the holder, Argentina and Brazil | seed |
| 2014 | the same, with the odd seeds for them | seed |
| 2015, 2016 | all 16 by draw | seed |
| 2017 to 2020 | second stage: Pot 1 (10 from the Libertadores and the six best winners of the first stage by points, goal difference, goals, away goals) against Pot 2, Pot 1 at home in the second leg, ties O1 to O16 drawn; then O1 v O16, O2 v O15 and so on | seed = the number of the tie |
| 2021, 2022 | group winners (seeds 1 to 8 by results) against third places of the Libertadores (9 to 16), places drawn | group winner |
| 2023 on | group winners against the winners of the play-offs (seeds 9 to 24 kept), places drawn | group winner |

From the quarter-finals: A v H, B v G, C v F, D v E, then S1 v S4 and S2 v S3, with the higher seed at home in the second leg (the one-match final: the home side by name only). 2010 to 2015: two semi-finalists of one association meet (the pages of 2010 to 2015; 2016 ended the rule). The seed of a club is read again from the stages (`seed_of`), so a save needs no new field.

Audit J, S1: the Japanese places of the AFC Champions League Elite 2026/27 were the first three of J1 2025 and the winner of the transition season (page of the edition, note JPN); the J1 page gives the two finalists places. The game takes the nation by the last final places, which are those of the transition season, so the J1 2025 order is gone. Open: no code keeps it.
