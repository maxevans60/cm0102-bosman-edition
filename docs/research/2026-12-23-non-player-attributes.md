# The non-player attribute bytes (Bosman Editor slice GE1)

Date 2026-12-23. Original: `clean-3968/cm0102.exe` 3.9.68, virtual addresses. Data: the 3.9.68 files of the game
folder. Code: `non_player_names` in `tools/schema/make_schema.c`, `write_np_shown` in
`src/recomp_rt/win/schema_dump.c`, the check in `tests/schema/named_check.py` (the 3.9.68 rows of Arsène Wenger and
Alex Ferguson).

## Result

- The non-player record (68 bytes, `include/database.h`, table id 9 of `staff.dat` in a database, the part
  `nonplayer.dat` in a save) has 21 unknown bytes at 0x0e..0x22 and one at 0x43. This slice names 21 of them. The
  byte 0x15 stays `unknown_15`: its one reader, the job candidate score 0x69d1b0, has no proof run (see the table).
- The database form and the save form have the same layout. The load copies each field to the same offset
  (`non_player_fields`, `src/cm3/database.c`).
- The names go into the new named record `non_player_names_1` under `named_records`, as slice G1 did for seven other
  records (docs/research/2026-12-15-named-bytes.md). The schema version stays 1. `version_check.py` already checks a
  named record, so the check needed no change.
- 13 bytes are plain: 0 to 20 in a database and in a save, 0 where a database row gives no value (most rows). 8
  bytes are relative: a rating 0 to 20 in a database, a value relative to the current ability in a save.
  `database_non_player_to_attribute_vector` 0x53a8b0 copies the 13 plain bytes first (0x0e, 0x0f, 0x12, 0x13, 0x14, 0x15, 0x16, 0x1a, 0x1c, 0x1d, 0x1f, 0x20, 0x22), writes the count
  13, then copies the 8 relative bytes (0x11, 0x10, 0x17, 0x18, 0x19, 0x1b, 0x1e, 0x21).
  `database_attribute_vector_to_non_player` 0x53a980 writes them back in the same order.
- 0x53a8b0 and most readers load the bytes sign-extended (`movsx`), so every field is `s8`. A few readers load
  them plain (`mov`, 0x5d44d3, 0x87b22c) and compare them with small positive values, which gives the same result.
- The test dump of the schema check (`RECOMP_SCHEMA_DUMP`) now also writes `np_shown.bin`: for each staff row, the
  12 attributes of the staff profile as 0x543fd0 gives them. Bosman Editor can compare its ratings with it.

## The staff profile

`staff_screens_draw_profile_tab` 0x87a510 draws a staff member's Profile tab from his non-player data (staff +0x69).

- 0x87ad61..0x87adb4: the twelve attributes 1 to 12 of `staff_compute_non_player_attribute` 0x543fd0, with the
  names of `database_get_non_player_attribute_name` 0x543b10 (jump table 0x543ef8, in order). Attribute 10,
  Physiotherapy, is shown only for a physio or when it is 10 or more (0x87ad6b..0x87ad8c).
- 0x87ad57: a chairman (club job +0x3d of 1) skips the twelve attributes. His views follow from 0x87b0f8, only when
  bit 0x40 of his staff state byte is set (0x87b117), which needs the option `staff_attributes` (0.8.4).
- 0x87af1a: Coaching Style. 0x87b90d: Preferred Formation. 0x87ba8b: Preferred Style. 0x87bb8f, 0x87bbd9, 0x87bc48:
  the "Other" lines.

0x543fd0 (jump table 0x5442b4) gives for each attribute:

| Attribute | Name on the profile | Source | Form |
|---|---|---|---|
| 1 | Adaptability | staff +0x56 | the staff record, not this record |
| 2 | Coaching Goalkeepers | non-player +0x11 | relative |
| 3 | Coaching Outfield Players | non-player +0x10 | relative |
| 4 | Determination | staff +0x58 | the staff record, not this record |
| 5 | Judging Player Ability | non-player +0x17 | relative |
| 6 | Judging Player Potential | non-player +0x18 | relative |
| 7 | Level of Discipline | non-player +0x14 | shown as it is |
| 8 | Man Management | non-player +0x19 | relative |
| 9 | Motivating | non-player +0x1b | relative |
| 10 | Physiotherapy | non-player +0x1e | relative |
| 11 | Tactical Knowledge | non-player +0x21 | relative |
| 12 | Working With Youngsters | non-player +0x22 | shown as it is |

A relative byte v is shown as trunc(clamp((x + 0.1 x²) / 3 + 0.5, 1, 20)) with x = 10 + 0.05 (2 v + current
ability) (0x544059..0x5440eb; constants 0.05 at 0x967888, 10 at 0x9688b0, 0.1 at 0x967880, 1/3 at 0x968a80, 0.5 at
0x968968, 1 at 0x967890, 20 at 0x968ea8). `non_player_attribute_rating` 0x544410 is the same sum, and the other
readers of the relative bytes call it.

## From a database to a save

- `database_player_initialisation` 0x535a80, at a new game, first sets some values in other ways: directness from
  the nationality when it is 0 (0x538010..0x538071), and for a manager (job 5) of a club with a reputation over 6250
  attacking, directness, motivating, pressing and tactical knowledge, each only when it is outside 1 to 20, from their
  own random ranges (0x5380b8..0x5381fd).
- 0x5383d1..0x538539: then each of the 21 values outside 1 to 20 gets a value, copied with a small change from the
  most alike of a sample of staff, or current ability / 10 − 3 + random(6 or 7). A result below 1 becomes
  1 + random(8), one above 20 becomes 20 (0x53842b..0x53844c). Most rows of the 3.9.68 data hold
  0 (for example 27,441 of 30,865 rows at 0x0e).
- 0x538ac6..0x538af9: each relative value becomes v = (10 × rating − current ability) / 2, with 10 × rating −
  current ability held to −200..200. 0x53a980 writes the values (0x538b1a), and 0x539490 (called at 0x538b20)
  adjusts the eight relative values and writes them back itself (0x53973a).
- So a database holds ratings and a save holds relative values. In `schema-cp-2008.sav` the relative bytes run from
  −95 to 125, the plain bytes from 0 to 20, and 0x43 from −1 to 9.

## The bytes

| Offset | Field | Readers (beyond the profile) |
|---|---|---|
| 0x0e | attacking | Manager style (GLOSSARY.md). `MATCH_MAN::set_computer_instructions` 0x6ddab0 (docs/research/2026-12-17-long-game-drift3.md), `calc_match_attributes` 0x6ec010 at 0x6ed363, weighted by Tactical Knowledge. Profile: Preferred Style, attacking from 15, defensive up to 5 (0x87ba8b). Job candidate score (0x69d768). |
| 0x0f | business | A chairman's Business Acumen (0x87b1eb, bands from 6, 11 and 16 at 0x87b22c). Read from the chairman (club +0xbf) by the weekly merchandising income (0x59b7fe) and the cash injection test (0x59e670). |
| 0x10 | coaching_outfield | Attribute 3. `game_daily_staff_update` 0x5ce2d0: a player's daily development under his coach (club +0x19f) or assistant (club +0xd3) uses this byte for an outfield player (0x5d449b) and 0x11 for a goalkeeper (0x5d4495). |
| 0x11 | coaching_goalkeepers | Attribute 2. As above. |
| 0x12 | coaching_style | Coaching Style on the profile: fitness-based up to 5, technique-based from 15, else general (0x87af1a). Job candidate score `score_staff_for_job` 0x69d1b0 (0x69d7da, see below). |
| 0x13 | directness | Manager style. 0x6ddab0 (the team's passing). Profile: Preferred Style, direct from 15, patient up to 5 (0x87ba93). Job candidate score (0x69d80d). |
| 0x14 | discipline | Attribute 7, shown as it is. Daily development of a player with professionalism (staff +0x5b) below 6: a coach's discipline below 6 takes 1 to 5 off, below 15 takes 1 off (0x5d44ca..0x5d44f1). A chairman's Discipline view (0x87b2cd). Job candidate score (0x69d838). |
| 0x15 | unknown_15 | A plain attribute (0x53a8b0), filled at a new game like the others. Its only reader found is `score_staff_for_job` 0x69d1b0 (0x69d867, 0x69d86f, and copies at 0x69dc19, 0x69df96, 0x69e30d): a job candidate scores lower the further his value is from the value of the person who hires (the staff argument, or the club's chairman). No screen shows it, and no proof run shows its effect, so it stays unnamed. |
| 0x16 | interference | A chairman's Interference: very hands on from 16 (0x87b3e5). Board takeover test (0x59ea41). The hirer's value weighs the job candidate score (0x69d76c). |
| 0x17 | judging_ability | Attribute 5. `FOG_OF_WAR_MAP::raise_knowledge` 0x5b0a00 (0x5b0a28): how much a scout learns of a player. |
| 0x18 | judging_potential | Attribute 6. |
| 0x19 | man_management | Attribute 8, and a chairman's Man Handling (0x87b46f, through 0x544410). Daily development of a player with pressure (staff +0x5a) below 6, when the coach's discipline is above 10: a rating below 6 takes 1 to 5 off, below 15 takes 1 off (0x5d44f3..0x5d453c). |
| 0x1a | marking | Profile: from 15 he likes a man-marking system (0x87bc48). Job candidate score (0x69d894). |
| 0x1b | motivating | Attribute 9, manager style. Daily development: above 15 adds up to 2 (0x5d44ad). |
| 0x1c | offside | Profile: from 15 he likes the offside trap (0x87bbd9). Job candidate score (0x69d8c1). |
| 0x1d | patience | A chairman's Patience (0x87b5ac). `MANAGER_MANAGER::consider_sacking_manager` 0x69aba0 reads it five times; one test (0x69ac8d, for a manager whose current reputation is over 5000 and over the club's reputation less 750, and who joined less than 400 days ago, 0x69ac47..0x69ac7a) needs random(patience) to be 0, so a lower value makes a sacking more likely there. The hirer's value weighs the job candidate score (0x69d71b). |
| 0x1e | physiotherapy | Attribute 10. `Injury::add_injury` 0x62d250 takes the best rating of the club's three physios (club +0x1cf, 0x62d5d7). |
| 0x1f | pressing | Manager style. 0x6ddab0 (closing down). Profile: from 15 he likes his players to close down (0x87bb8f). Job candidate score (0x69d8ee). |
| 0x20 | resources | A chairman's Resources (0x87b682). The cash injection test (0x59e687). The Ambition view uses it with staff +0x57 (0x87b75d). |
| 0x21 | tactical_knowledge | Attribute 11. `calc_match_attributes` 0x6ec010 at 0x6ed36b. |
| 0x22 | working_with_youngsters | Attribute 12, shown as it is. Daily development: the manager's value (club +0xcf) for a computer-run club (0x5d441a), and the coach's value by the player's age (0x5d454e). |
| 0x43 | preferred_formation | Profile (0x87b90d): 1 5-3-2 sweeper, 2 5-3-2, 3 4-4-2, 4 4-3-3, 5 4-2-4, 6 3-5-2, 7 4-1-2-1-2, 8 4-5-1, 9 3-4-3, any other value shows "-". Also read at 0x7be772 (the opposition report) and 0x83ce14 (the shortlist's squad check). |

### How the readers were found

A scan of every function of `tools/recomp/functions.txt` listed each byte load `[r + off]` within 12 instructions
of `mov r, [x + 0x69]` (a staff record's non-player pointer), for off 0x0e..0x22 and 0x43. The table cites only
readers whose code was read. A reader that reaches the record another way (through the table at 0xae23c0, or a
pointer kept on the stack) would not show in the scan. `score_staff_for_job` 0x69d1b0 is one such reader: it holds
the candidate's non-player data in ebp (0x69d762) and the hirer's in edi (0x69d765) for a long run of compares. It
scores a candidate lower the further his value is from the hirer's for 0x0e (0x69d768), 0x12 (0x69d7da), 0x13
(0x69d80d), 0x14 (0x69d838), 0x15 (0x69d867), 0x1a (0x69d894), 0x1c (0x69d8c1) and 0x1f (0x69d8ee), and weighs the
result with the hirer's 0x16 (0x69d76c) and 0x1d (0x69d71b). Other readers of this kind may exist.

## Proof runs

Logs, dumps and pictures: `run-logs/editor-ge1/` (outside the repo). Build of this branch, `-seed 1`, test clock.

### A save: edited bytes show on the staff profile

`start.sav` (Test Smoke at Arsenal, 14.7.01) with bytes of the non-player rows of Test Smoke (current ability 93) and
of the chairman Peter Hill-Wood (180) changed, and nothing else (`saves/ge1-edited.sav`). For a relative byte the
value was chosen so that the formula above gives a target rating.

`tests/schema/save_check.py --keep` loads each save, and the game writes its tables and `np_shown.bin` (0x543fd0 for
every staff row). Both saves PASS the schema check (`save_check-start.log`, `save_check-edited.log`).

| Field | Byte before | Byte after | Profile before | Profile after |
|---|---|---|---|---|
| coaching_goalkeepers 0x11 | -21 | -82 | 9 | 4 |
| coaching_outfield 0x10 | -41 | 45 | 7 | 19 |
| judging_ability 0x17 | 8 | -48 | 13 | 7 |
| judging_potential 0x18 | -21 | 25 | 9 | 16 |
| discipline 0x14 | 9 | 17 | 9 | 17 |
| man_management 0x19 | -2 | -29 | 12 | 9 |
| motivating 0x1b | -2 | 39 | 12 | 18 |
| physiotherapy 0x1e | -11 | -4 | 11 | 12 |
| tactical_knowledge 0x21 | 8 | 18 | 13 | 15 |
| working_with_youngsters 0x22 | 16 | 2 | 16 | 2 |

Each edited attribute shows the target value, and the two attributes of the staff record (Adaptability 9,
Determination 12) stay as they were.

The chairman's Profile tab (`shots/edited/chairman.png`, option `staff_attributes` on) shows the edited values with
their bands: Business Acumen 8 (average), Discipline 13 (strict), Interference 3 (quite reserved), Man Handling 3
(poor, a relative byte set for rating 3), Patience 4 (impatient), Resources 16 (vastly wealthy). Before the edit the
same tab shows 3, 20, 10, 19, 9 and 7.

Test Smoke's Profile tab (`shots/start/manager.png`, `shots/edited/manager.png`) shows the twelve values of the table
and the plain bytes that have no number on screen:

| Field | Before | After | Profile before | Profile after |
|---|---|---|---|---|
| coaching_style 0x12 | 5 | 18 | Fitness-based | Technique-based |
| attacking 0x0e, directness 0x13 | 4, 2 | 18, 2 | patient and defensive style | attractive attacking style |
| pressing 0x1f, offside 0x1c, marking 0x1a | 5, 1, 1 | 18, 18, 18 | Other: - | closing down, offside trap, man-marking |
| preferred_formation 0x43 | 4 | 7 | 4-3-3 | 4-1-2-1-2 |
| unknown_15 | 4 | 20 | | no change on the tab |

### A database: edited bytes reach the save of a new game

A copy of the game folder with 22 bytes of Arsène Wenger's non-player row changed in `staff.dat` (`game-db`), and the
clean folder as control. `tests/fixtures/fixtures.py make` starts a new game in each (Arsenal, the steps of the smoke
run) and saves it on the first day. The schema check dumps both saves.

- Each plain byte reaches the save as it is: attacking 3, business 14, coaching_style 2, directness 19, discipline 4,
  unknown_15 11, interference 17, marking 16, offside 17, patience 6, pressing 2, resources 12,
  working_with_youngsters 9, preferred_formation 9. The control keeps the 3.9.68 values where the database gives
  one. Where it holds 0 the control has a filled value: business 3, interference 17, patience 12, resources 11. So
  interference proves nothing here (17 in both), and the other three prove that a database value replaces the fill.
- The relative bytes do not keep the typed rating. Wenger (current ability 190) was given the ratings coaching
  goalkeepers 19, coaching outfield 5, judging ability 6, judging potential 3, man management 11, motivating 13,
  physiotherapy 7 and tactical knowledge 8. 0x538ac6 gives 0, −70, −65, −80, −40, −30, −60 and −55. 0x539490 then
  adds 40 to each value but −80 (judging potential), which lies outside the band it averages, so that the mean of
  the rest is about −5. The save holds 40, −30, −25, −80, 0, 10, −20 and −15, and the profile shows 20, 15, 15, 8, 19,
  20, 16 and 17.

So a database edit of one relative rating keeps its place against the person's other ratings, but the number the
game shows depends on all eight and on the current ability. An editor of a save writes the relative value itself
and gets the rating it wants, until the game calls 0x539490 again: the daily staff update does so after a change of
the current ability (0x5d3525), which moves the edited values back towards a mean of −5.

## 0x539490, in short

For a staff member with non-player data, `staff_normalise_non_player_attributes` 0x539490 reads the eight relative
values (0x53a8b0). It widens a band around 0 (40, 50, and so on, 0x53950a..0x5395ac) until at least six values lie
in it, takes their mean, and adds −5 − mean to each of them, held to −125..125 (0x5395c8..0x539631). It runs this
twice (0x539716). In the first pass only (0x539637 tests the pass), positive values outside the band are cut when
their sum is over 28: each loses (sum − 28) / count, with a floor of 0 (0x539633..0x539714). For a physio
(club job +0x3d or nation job +0x28 of 10) every relative value but physiotherapy is held to at most −80, and
physiotherapy to at least 0 (0x539664..0x5396aa). It is called at a new game (0x538b20), by the daily staff update
(0x5d3525) and for regens (0x7a5ddd, 0x7a6752, 0x7aba86).

## Open points

- 0x15: its one known reader is the job candidate score (0x69d867), which compares it between candidate and
  hirer, as it does for seven named bytes. No screen shows it, and this slice has no proof run of an appointment that changes with it, so it stays
  unnamed. A later slice can prove it with a hiring run from a save with the byte changed.
- The chairman's Man Handling in the edited save is −128, below the −125 that 0x539490 holds values to. It shows
  rating 3 on the day of the load, and may change at the next call of 0x539490.
- The 8 staff pointers at 0x23 were already named (`staff`) and are not part of this slice.
