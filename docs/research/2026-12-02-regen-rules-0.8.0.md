# Regen rule options (0.8.0, issues 129 and 215)

Read in the disassembly of 3.9.68. Code: `src/recomp_rt/win/regen_rules.c`, `tools/recomp/regen_rules.py`.

## Regen fixes (issue 129, `regen_fixes`)

| Function | Address | What it does | With the option |
|---|---|---|---|
| `PLAYER_REGEN::pick_best_club_for_player` | 0x7ad0e0, test at 0x7ad1bd | A new player joins the club with the best score. Clubs with 50 players or more are out. | Clubs with 45 players or more are out. |
| `PLAYER_REGEN::pick_club_from_nation_list` | 0x7ad590, test at 0x7ad6aa | The same for the club list of a nation. | The same. |
| `PLAYER_REGEN::regenerate_as_youth_player` | 0x7abac0, tests at 0x7abe9a and 0x7abea6 | A new player of a nation that is not loaded (flags +0x11c are 0) with fewer than 350 players at the start (+0x88) is 23 to 27, or 17 to 23. | He gets the ages of the other nations (0x7ac3dd), 15 to 20 in nearly all cases. |
| daily staff update | 0x5ce2d0 | On each of a player's 3 days a year, past his peak age (31 for a defender), with a defender rating above 15 + rand(5) and Positioning (+0x39) below 100: Positioning becomes the larger of p + 5 and 1.1 p (0x5d4d52 to 0x5d4dac). That is about +15 a year from 34. Smaller: + 0 or 1 at 33 and 34 (0x5d54a7 to 0x5d54ce) and at 30 to 32 below 15 (0x5d5713 to 0x5d5740). Corrected 11 Dec 2026, `2026-12-11-long-game-goals.md`. | Not changed. |
| `regenerate_as_youth_player` | 0x7abac0 | The new player keeps the player data of a retired player. Anticipation and Decisions (+0x24) lose a random amount, Positioning does not, so each career adds to it. Defenders of the long run of 2221 have a mean of 66, against -7 in 2001. | After the call Positioning is rolled again in the spread of the 2001 data of his position. After, because 0x538ec0 subtracts a third of the sum of Anticipation, Decisions and Positioning of a keeper (+0xf 20) from all three (0x539406 to 0x53945d). |

The spread comes from the Positioning bytes of a new 2001 game, in the form that 0x535a80 makes: 21 values (the lowest, each twentieth, the highest) for keepers, for sweepers, defenders and anchors, and for the others. It also brings the Positioning of an old long game back, one new player at a time.

Not changed: the losses of Anticipation and Decisions, and the second run of 0x538ec0 and 0x538bc0 on converted attributes, which moves One On Ones, Throw Ins and the keepers' Handling and Reflexes. Issue 129 names Positioning only.

## Player, retirement and regen rules (issue 215)

| Option | Function and address | What the original does | With the option |
|---|---|---|---|
| `players_of_any_age` | `database_player_initialisation` 0x535a80, called at a new game from 0x828110. 0x53684b, 0x536850, 0x537c71, 0x537c75 | A player under 14 or over 50 and other staff under 29 or over 75 get a new birth date. | Players of 10 to 60 and other staff of 16 to 90 keep theirs. The original lists each player over 45 as retired at the next check (0x7a7b63, 0x7a7513), so a player of 46 to 60 and other staff of 76 to 90 stay off the list. Free agents without reputation and injuries still go. After 60 and 90 the original rules apply. |
| `retirements` | `PLAYER_REGEN::add_retirement` 0x7a8510, fed by 0x7a7310, 0x7a79c0 and 0x7a8050 | Players retire from 31, keepers from 35, and a free agent of a year at any age. | fewer: none before 34, keepers 37. none: no player, so almost no new players come through, because a new player takes the data of a retired one. Injury retirements stay. An injury (kind 8) and a retirement of the database (kind 0x20) stay in both. |
| `managers_retire_later` | 0x7a7310 (0x7a73ff, 0x7a743e) and 0x7a79c0 (0x7a7ab5, 0x7a7af3) | Staff who do not play retire over 55 + rand(10) without a club and 61 + rand(5) with one. Jobs 1, 2 and 4 (70) and 8 and 9 (60) have their own limits. | 65 + rand(10) and 70 + rand(5). |
| `regens_strong_nations` | 0x7abac0 (0x7abe92, 0x7abea0), in the wrap of `youth_pool.c` | An older new player keeps the nation of the retired player. | An older one with a potential of 120 or more (player +7, which the new player keeps) goes to a random nation of reputation (+0x8e) 7,500 or more: 12 in the 2001 data. He keeps the older ages. With the regen fixes he gets the young ones. |
| `more_regens` | `database_trim_staff_tables` 0x524d70, 0x525f84 to 0x525f91 | Makes up players: 1 % of the kept staff, 2 % with the two smaller database sizes. | That count times 1.3, 1.5 or 1.9, as far as the loaded tables have room. |
| `brazil_common_names` | `database_get_empty_common_name` 0x53a5b0, call 0x7abd91 | No common name. | A name of the 3,330 Brazilian rows of the common names (index entry +8 and +0x20, 0x539750). |
| `b_team_clubs_50` | `database_trim_senior_and_b_team_squads` 0x541e60, 0x541f06 and 0x541f14, called at a new game | Cuts a club and its B team to 48 players. | 50. |
| `no_position_complaints` | `TRAINING_MANAGER::update_player_training` 0x8b1750, 0x8b20b7 | A player in a new training position can complain: contract flag 0x8000, morale less 5, news (0x5885c0). | He never does. |

The order of the wrap of 0x7abac0 (`youth_pool.c`): the youth pool of a nation first, then the strong nation (both on the pool entry before the call), and after the call the Positioning roll on the new player, so later code can take over the new player.
