# Why goals dry up in long games (issue 115)

Read in `clean-3968/cm0102.exe` 3.9.68 and measured on 11 December 2026, branch `claude/086-s1-goals115`. This note follows `2026-12-07-long-game-goals.md` and corrects it where the two differ. Evidence and tools: `run-logs/086-s1-goals115/` (not in the repo): `runs/` the long games, `x/` the goals and players read from each save, `dose/` and `ui/` the 100-day tests, `read-*.md` the code readings, `tools/`.

## In plain words

In a long game, defenders slowly get better at Positioning, one generation after another, and nothing ever brings it down. Old defenders gain Positioning each year after 31. When a player retires, the new young player (the regen) takes over his record and keeps that Positioning. So each career starts where the last one ended. After 20 to 40 seasons most defenders have high Positioning, and goals fall from about 2.85 to 2.0 a match. They close down attackers so well that teams get fewer shots. Matches end 0-0, 1-0 and 1-1 far more often.

The rule option `regen_fixes` (0.8.0) gives each regen a fresh Positioning, so a new game made with it keeps most of its goals (about 2.6 a match in the 2040s). A smaller fall remains, about 0.3 goals a match by the 2040s. Its cause is not proven yet. For a game already made without `regen_fixes`, the new Repair button (rule option `long_game_repair`) puts every player's Positioning back to the spread of a new game, in the same order. In a test on a 2018 save, it took goals from 2.52 back to 2.94 a match.

## 1. The long games

Turbo 6 with the match engine on (`RECOMP_TURBO=6`, `RECOMP_FULL_PLAY=1`), England, 2001 to 2050, seeds 1 to 4, `regen_fixes` off and on. Goals a match in the four English leagues, then the share of matches with 0 or 1 goal, then draws:

| Run | 2000s | 2010s | 2020s | 2030s | 2040s |
|---|---|---|---|---|---|
| seed 1 off | 2.84, 21%, 24% | 2.53, 28%, 26% | 2.23, 35%, 28% | 2.05, 40%, 30% | 2.00, 41%, 30% |
| seed 2 off | 2.80, 23%, 23% | 2.45, 30%, 26% | 2.29, 33%, 27% | 2.03, 40%, 30% | 1.91, 44%, 31% |
| seed 3 off | 2.92, 20%, 23% | 2.47, 29%, 26% | 2.28, 34%, 27% | 2.06, 39%, 29% | 1.93, 43%, 31% |
| seed 1 on | 2.89, 21%, 23% | 2.73, 24%, 24% | 2.76, 23%, 24% | 2.71, 24%, 25% | 2.69, 26%, 25% |
| seed 2 on | 2.86, 21%, 23% | 2.73, 24%, 24% | 2.70, 25%, 24% | 2.73, 25%, 25% | 2.55, 27%, 26% |
| seed 3 on | 2.94, 20%, 23% | 2.91, 21%, 23% | 2.71, 24%, 25% | 2.68, 26%, 26% | 2.55, 28%, 26% |
| seed 4 on | 2.95, 20%, 23% | 2.78, 23%, 24% | 2.67, 25%, 25% | 2.66, 26%, 26% | 2.51, 29%, 26% |

Seed 4 with `regen_fixes` off stopped in 2007/08 with the box Database.cpp 13126 (stack 0x53b4ac, 0x6b4fc3). It is a separate fault, fixed in its own session.

The stored Positioning of defenders at clubs (mean, CA 30 or more; the shown value 10 + 0.05 (2r + CA) in brackets): seed 1 off goes -8.6 (13.6) in 2001, -1.4 (14.4) in 2010, 9.0 (15.4) in 2020 and 30.0 (17.5) in 2049. Seeds 2 and 3 off reach 28.6 and 29.7 in 2049. With `regen_fixes` on, the four seeds stay between -7.7 and -5.5 (13.7 to 13.9) in 2049.

So with `regen_fixes` off, goals fall from about 2.85 to 1.9 to 2.0 a match by the 2040s, and matches with 0 or 1 goal double. With it on, goals fall from about 2.9 to 2.5 to 2.7. Section 4 explains the rest of that fall.

## 2. How Positioning grows

The daily staff update 0x5ce2d0 runs the player part on 3 days a year (0x5d38f9..0x5d3938). Every step below is in that part. None lowers Positioning (+0x39).

1. Peak age (0x5d3a9e..0x5d3aeb): 31 for a player with a sweeper byte of 15 or more or any defender byte. Other outfield players peak at 28 to 30.
2. The main step, 0x5d4d52..0x5d4dac. It runs only in the decline block, past the peak (at peak + 2 half the time, from peak + 3 always). Gates: the defender byte (+0x11) above 15 + rand(5), and Positioning below 100. Then p = max(p + 5, trunc(1.1 p)). A defender with 20 in the defender byte always passes. Players who are not defenders never pass.
3. Small steps: +rand(2) at 33 and 34 (0x5d54b9, gates on Professionalism and Work Rate), and +rand(2) at 30 to 32 below 15 (0x5d5740).

Measured in the long games, the stored value of a defender grows by 2.6 at 32, 8 at 33, and 13 to 15 a year from 34. A full defender career adds about 23. Midfielders and forwards gain about 0.

The regen 0x7abac0 gives the new player the record of the retired one. It takes away part of Anticipation and Decisions, but it keeps Positioning, the position bytes and most other attributes. The normalisers 0x538ec0 and 0x538bc0 at its end move Positioning only when it is not the player's highest relative attribute. Measured: retired defenders -6.7, their regens -6.8 on average. So a defender record stays a defender record, and each career adds its growth to the next.

Our port with `regen_fixes` off runs this code as the original. With it on, `regen_new_player` rolls Positioning again after 0x7abac0 in the 2001 spread (`regen_rules.c`).

The 7 Dec note named only the +0/+1 steps. The +5 and +10% step at 0x5d4d52 is the main one.

## 3. From Positioning to fewer goals

- `calc_match_attributes` 0x6ec010 makes the match value +0xcd = 0.1 (2P + C - 0.6 pen + T), with C = CA/2 + 80, then v = 1 + 0.05 u^2.2 (0x6ed7c8..0x6ed8cf).
- `calc_ratings` 0x6eecb0 stores +0x110 = trunc(max(2, pen/3 + v + 4)) as one byte (0x6ef604..0x6ef644).
- `roll_current_ratings` 0x6f44a0 rolls +0x10a = max(rand(s), rand(s)), s = signed byte +0x110.

For CA 120, shown Positioning 10, 12, 14, 16, 18 and 20 give +0x110 = 5, 7, 13, 21, 34 and 50, and a mean roll of 2.7, 4, 8, 13, 22 and 33. So the roll grows about 12 times from 10 to 20. The byte wraps only from about shown 22.5, so the wrap plays no part in a drifted game.

The strongest read is `sum_cell_opponents` 0x6bcbd0 (0x6bcc72, with `get_marking_rating` 0x6f4600). Each marker adds a pressure p = 1.7 (marking roll - attacker's Off The Ball roll), and `decide_ball_action` 0x7109f0 sets the space word to about -0.56 n p². The shot score adds 1.2 x space (0x711509), and the gates at -20, -50 and -100 shut off the shot bonuses. `get_opposition_challenge` 0x6c87e0 also lets more defenders reach a challenge when the roll is high (0x6c8c76 to 0x6c9393).

Measured with a shot log (a test build only, branch `claude/086-s1-shots-log`): `start.sav`, 100 days, the same 2,000 matches with the Positioning of every defender raised by k. These are all club matches of the save (league, cups, reserves and the few foreign matches), so k = 0 gives 2.22 goals a match. The figures in the next paragraph and in section 5 count only the 590 or so matches of the four English leagues, which give 3.06 for the same run:

| k | shots | on target | goals | goals per shot on target |
|---|---|---|---|---|
| 0 | 16.37 | 8.00 | 2.22 | 0.278 |
| +20 | 15.20 | 7.18 | 1.91 | 0.266 |
| +35 | 13.91 | 6.40 | 1.70 | 0.265 |
| +50 | 13.02 | 6.06 | 1.60 | 0.264 |
| +70 | 12.51 | 5.69 | 1.44 | 0.254 |

High defender Positioning cuts the shots and the shots on target. The keeper saves only a little more. In the English leagues, +35 for each group gives 2.02 goals a match for defenders, 2.57 for midfielders, 2.85 for forwards and 2.97 for keepers (control 3.06). One run has a noise of about ±0.05 (section 5), so only the defenders and midfielders are clear. Defenders are the group that counts, and they are the group that grows.

## 4. Other theories

| Theory | Verdict | Evidence |
|---|---|---|
| Regen Positioning of defenders | Proven, main cause | Sections 1 to 3; the repair test in section 5 |
| Outfield Anticipation and Decisions fall | Not proven | They fall in all long games (the regen cut at 0x7abac0): by 5 to 9 stored points in 2025 and 15 to 19 in 2049. The same shift on `start.sav`: 3.00 (2025 size) and 2.94 (2049 size). That is inside the noise of section 5 (2.96 to 3.06) |
| Keepers improve | Not proven | Keepers gain about 20 in Anticipation, Decisions and Handling by 2025, and 23 to 32 by 2049, while Reflexes fall by 30. The same shift on `start.sav`: 2.91 (2025 size) and 2.89 (2049 size). That is at the low edge of the noise of section 5 (2.96 to 3.06) |
| AI teams all play 5-3-2 | Not supported | 7 Dec: no shift to 5-3-2 goes with the fall in goals |
| Creativity read as Reflexes | Not a cause | 7 Dec: the `creativity_marking_fix` test gives no fall |
| Referees | Not a cause | `renew_officials` 0x79cee0 replaces old officials with a new strictness (+0x25) of mean 12.25 against 11.25 in the file. That moves once, until about 2030, then stays level. No byte drifts after |
| Injuries | Not a cause | Injury Proneness (+0x2d) passes unchanged to each regen and nothing grows it. injury.cpp has no term on the year |

With `regen_fixes` on, goals still fall from about 2.9 to 2.55. The first reading of these tests put that on the two shifts above, against the control of 3.06. Three control runs added later (section 5) give 2.96 to 2.99, so a 100-day test of one shift cannot separate it from the noise. What causes the smaller fall: I don't know. It needs longer tests, in a later issue.

## 5. The repair: rule option `long_game_repair`

Off by default, and only for a running game. In a running single-player game, the Rules tab of the Options box shows a Repair button on the row "Long game repair (Positioning)". It shows in every such game, made with or without `regen_fixes`. It asks first, with the game's own confirm. On Yes:

1. The rule option is on for this game from then on, and the save keeps it (`bosman_rules.dat`, id 42). A game keeps its other rule options from start to end. This is the one that a running game can switch on, once.
2. `regen_long_game_repair` (`regen_rules.c`) takes every player that a staff record holds, in three groups: keepers, defenders (sweeper, defender or anchor byte 15 or more) and others. For each player d = Positioning - reference, the reference being the mean of 11 other relative attributes (Crossing, Dribbling, Finishing, Heading, Long Shots, Marking, Off The Ball, Passing, Penalties, Tackling, Vision). Within each group the players are sorted by d. Each gets reference + the d at the same place in the spread of a new game (`start.sav`, July 2001). So a player keeps his rank and his other attributes, and the group gets the spread of 2001.
3. From then on, new players get the fresh Positioning of `regen_fixes`.

A new game never starts with the option on. Its settings.txt line does nothing, and on the start screen the row shows "Game only" in place of On and Off (`rule_next_word` in `rules.c`). A new game needs no repair, and `regen_fixes` already gives new players the fresh Positioning.

The spread comes from all 7,214 players that a staff record holds in `start.sav`. That save loads the English leagues only, so 5,166 of them are at English clubs, 1,694 at clubs of other nations and 354 at no club. The repair uses the same spread for every nation. To check it, the mean d of the save with every league loaded (`allleagues.sav`, 74,305 players): defenders 6.1 against 6.7, others -5.9 against -6.4, keepers 15.2 against 21.2. So the spread fits outfield players of other nations, and it gives keepers of a game with every league loaded a little more Positioning than their own 2001 spread. Keepers' Positioning moved goals the least of the four groups (section 3).

The reference leaves out Anticipation and Decisions because they move with age and at each regen.

Tests (100 days, the four English leagues, about 590 matches):

| Save | No repair | Repair |
|---|---|---|
| `start.sav`, July 2001 | 3.06, 19%, 22% | 2.97, 22%, 22% |
| seed 1 off, July 2018 | 2.52, 29%, 26% | 2.94, 20%, 23% |

On `start.sav` the repair moves each group's mean Positioning by less than 1 stored point (England: defenders -0.11, keepers -0.71, others -0.03). About half of the players change, by 2.9 points on average. To measure the noise, three more runs of `start.sav` gave half of the players a random change of 2 or 3 points up or down, with no direction. They gave 2.96, 2.96 and 2.99 goals a match (0 or 1 goal: 22%, 18%, 19%). So 2.97 after the repair is in the same range, and 3.06 for the unchanged save is at the high end of it. Five runs of nearly the same save give 2.96 to 3.06, so one run has a noise of about ±0.05. Evidence: `review2/` in the evidence folder.

The in-game repair and the save tool (`tools/repair.py` in the evidence folder) give the same values. After one game day, 12 rows differ, against 9 rows that the game itself changes in one day with no repair. With the option off, the same-save checks (start, prematch, new game, match, against the main build) give equal saves.

## 6. How the test tools made this possible

The forum saves of the 7 Dec note were deleted, and a real long game takes days to play by hand. Each step here used a tool that the project already had:

- Repeatable games. `tests/fixtures/fixtures.py play` loads a save, runs scripted clicks with a fixed seed and saves after a set number of days. The same input always gives the same save, so a difference between two runs comes from the change, never from chance. The dose tests (section 3), the drift tests (section 4) and the repair tests (section 5) are all such runs. The same scripts clicked the Repair button and its confirm in the game.
- Long games with no person. `tests/seasons/soak_run.py` plays a game for 50 seasons at turbo 6 with the match engine on, with a save each year or each 10 years, eight games at a time. That gave the goals by decade with `regen_fixes` off and on, and the yearly growth of each defender.
- Save tools. `tools/save/savfile.py` and the fixture reader of `tests/seasons/future/history_check.py` read the goals of every match and the attributes of every player from a save, and write a changed player part back. The dose tests raise the Positioning of one group in a copy of `start.sav` and nothing else.
- Hooks in the recompiler. One instruction hook (`INSNS`, as in `tools/recomp/widescreen.py`) at 0x72A5B8 logged the shots of each match in a test build. It showed that the lost goals are lost shots. The hook stays on a test branch.
- Same-save checks. `tests/smoke/smoke_run.py --same-save` and `--match`, against the main build, prove that the new option changes nothing while it is off.
- Unit tests (`tests/seasons/test_regen_rules.c`, `tests/rules/test_rules.c`) for the repair values, the sort and the rule that a running game can switch on, and the full `ctest` set.

## 7. Advice for players

- New long game: switch on `regen_fixes` (Rules tab, new game).
- Old long game made without it: save a copy first, then Options box, Rules tab, Repair. Save the game to keep the repair.
