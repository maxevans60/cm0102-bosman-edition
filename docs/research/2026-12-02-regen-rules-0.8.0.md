# Regen rule options (0.8.0, issues 129 and 215)

Read in the disassembly of 3.9.68. Code: `src/recomp_rt/win/regen_rules.c`, `tools/recomp/regen_rules.py`.

## Regen fixes (issue 129, `regen_fixes`)

| Function | Address | What it does | With the option |
|---|---|---|---|
| `PLAYER_REGEN::pick_best_club_for_player` | 0x7ad0e0, test at 0x7ad1bd | A new player joins the club with the best score. Clubs with 50 players or more are out. | Clubs with 45 players or more are out. |
| `PLAYER_REGEN::pick_club_from_nation_list` | 0x7ad590, test at 0x7ad6aa | The same for the club list of a nation. | The same. |
| `PLAYER_REGEN::regenerate_as_youth_player` | 0x7abac0, tests at 0x7abe9a and 0x7abea6 | A new player of a nation that is not loaded (flags +0x11c are 0) with fewer than 350 players at the start (+0x88) is 23 to 27, or 17 to 23. | He gets the ages of the other nations (0x7ac3dd), 15 to 20 in nearly all cases. |
| daily staff update | 0x5ce2d0 | Over 32, each year: Positioning (+0x39) + 0 or 1 with no limit (0x5d54a7 to 0x5d54b9 and on). At 30 to 32: the same for a keeper, sweeper, defender or anchor below 15 (0x5d5713 to 0x5d5740). Anticipation (+0x1e) grows in the same branches. | Not changed. |
| `regenerate_as_youth_player` | 0x7abac0 | The new player keeps the player data of a retired player. Anticipation and Decisions (+0x24) lose a random amount, Positioning does not, so each career adds to it. Defenders of the long run of 2221 have a mean of 66, against -7 in 2001. | Before the call Positioning is rolled again in the spread of the 2001 data of his position. |

The spread comes from the Positioning bytes of a new 2001 game, in the form that 0x535a80 makes: 21 values (the lowest, each twentieth, the highest) for keepers, for sweepers, defenders and anchors, and for the others. It also brings the Positioning of an old long game back, one new player at a time.

Not changed: the losses of Anticipation and Decisions with no limit, and the second run of 0x538ec0 and 0x538bc0 on converted attributes, which moves One On Ones, Throw Ins and the keepers' Handling and Reflexes. Issue 129 names Positioning only.
