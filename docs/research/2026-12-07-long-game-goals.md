# Goals in long games (issue 115)

Read in `clean-3968/cm0102.exe` 3.9.68 and measured on 6 and 7 December 2026, branch `claude/fix-082-c`. Evidence and tools: `run-logs/fix-082-c/` (`tools/goals.py`, `tools/attrs.py`, `tools/transplant.py`, `tools/tactics.py`, `exp115/result.txt`, `goals115/`). No fix is built here: issue 115 is its own release (Max, 6 December).

Update 11 December: `2026-12-11-long-game-goals.md` has the long games, the main growth step (0x5d4d52, +5 or +10% a year past 31), the match engine path, the other theories and the repair of an old game (rule option `long_game_repair`). It corrects the growth steps and the line "Nothing helps a game that was made without it" below.

## Result

The cause is the growth of the Positioning attribute of defenders over the generations of new players. It is a fault of the original. A start save with only the Positioning spread of a long game drops from about 3.0 to about 1.6 goals a match within 100 days. The rule option `regen_fixes` (0.8.0, issue 129) stops the growth in a game made with it on. Nothing helps a game that was made without it.

## Method

- Goals per match come from the fixture parts of a save, `fixtures_<year>.tmp`: a count, then records of 0x4f bytes, with the competition id at +0, the home and away goals at +0x43 and +0x44, and -1 for a match not played. The game keeps the fixtures of the last 50 seasons. Friendlies and national competitions are left out. A season starts on 1 July.
- Attributes come from `player.dat` (70 bytes a row: CA +5, positions +0xf to +0x19, 42 attribute bytes from +0x1b in alphabetical order, `2026-10-21-goalkeeper-attributes.md`), joined to the staff rows at a club. The group of a player is GK when the goalkeeper byte is 15 or more, else FW, DF or MF by the same rule. Positioning (+0x39) is stored relative to CA. The shown scale is x = 10 + 0.05 (2r + CA) (0x544380), which is about the rating for x up to 20.
- AI formations come from `tactics.dat` (`Tactics::write_to_save` 0x8995d0): AI blocks and presets of 0x18e3 bytes, then club records of 0x91 bytes with the tactic index word at +0 (`Tactics::set_club_tactic_index` 0x8967d0).

## Measurements

### The forum saves (normal match engine)

The AEK game is a 2001 game played on 0.6.2 without `regen_fixes` (the forum saves of January 2041 and August 2142). The Thrasivoulos game is a 2001 game made with `regen_fixes` on (load log of `run-logs/forum-1225-europa/v081`). Its save holds the seasons from 2105 only. All club matches of each save:

| Decade | AEK: matches | goals a match | 0 or 1 goal | draws | Thrasivoulos: matches | goals a match | 0 or 1 goal | draws |
|---|---|---|---|---|---|---|---|---|
| 2000s | 10,347 | 2.41 | 31% | 23% | | | | |
| 2010s | 12,162 | 2.30 | 33% | 25% | | | | |
| 2020s | 10,335 | 2.16 | 37% | 26% | | | | |
| 2030s | 10,400 | 1.93 | 43% | 30% | | | | |
| 2040s | 10,620 | 1.84 | 45% | 30% | | | | |
| 2050s | 10,549 | 1.69 | 50% | 33% | | | | |
| 2060s to 2090s | 42,118 | 1.61 to 1.82 | 46 to 54% | 29 to 34% | | | | |
| 2100s | 10,520 | 1.38 | 61% | 38% | 4,722 | 2.58 | 29% | 23% |
| 2110s | 10,604 | 1.60 | 54% | 34% | 10,617 | 2.55 | 29% | 25% |
| 2120s | 10,641 | 1.65 | 51% | 34% | 10,707 | 2.63 | 27% | 24% |
| 2130s | 10,721 | 1.66 | 51% | 33% | 10,592 | 2.22 | 38% | 28% |
| 2140s | | | | | 10,699 | 2.39 | 33% | 25% |
| 2150s | | | | | 6,693 | 2.42 | 31% | 23% |

The Greek top division alone in the AEK game: 2.62 goals a match in the 2000s, 2.02 in the 2030s, 1.70 in the 2050s, 1.50 in the 2120s; draws from 24% to 37%.

### Attribute drift

Stored values (r), mean of the players at clubs:

| Save | DF Positioning | DF Marking | GK Handling | GK One On Ones | Consistency (all) | Versatility (all) | outfield CA 125 or more |
|---|---|---|---|---|---|---|---|
| start.sav, July 2001 | -20.7 | -18.9 | -1.1 | -1.1 | 11 to 12 | 6 to 10 | 18% |
| yeovil.sav, August 2002 | -12.3 | -11.9 | | | 12.2 | 9.9 | |
| AEK, January 2041 | 12.8 | -5.3 | 22.9 | 16.1 | 17 to 19 | 16 to 18 | 28% |
| AEK, August 2142 | 47.8 | -2.7 | 45.1 | 51.0 | 17 to 20 | 16 to 20 | 28% |
| Thrasivoulos, October 2156 (`regen_fixes` on) | -8.2 | -1.8 | 48.7 | 53.6 | 20 | 20 | 32% |

On the shown scale the defenders' Positioning goes from 11.6 (2001) to 19.3 (2142). The other drifts (Consistency, Versatility, the keepers' Handling and One On Ones, CA) are as large in the Thrasivoulos game, whose goals stay normal. So they are not the cause.

### The experiment (cause)

`start.sav` (England, 14 July 2001), 100 days on holiday, seed 1, the same build. In `pos` each player's Positioning takes the value of the same quantile of his group in the AEK 2142 save, on the shown scale (DF 11.56 to 19.32, MF 10.74 to 13.32, GK 12.54 to 15.60, FW 10.31 to 12.87). Nothing else changes. `creat` and `poscreat` add the rule option `creativity_marking_fix` (a `bosman_rules.dat` part added to the save; the load log shows it on). English league matches (589 to 591 a run):

| Run | Premier | First | Second | Third | 0 or 1 goal | draws |
|---|---|---|---|---|---|---|
| control | 2.94 | 3.23 | 3.11 | 2.91 | 17 to 22% | 20 to 25% |
| pos | 2.00 | 1.55 | 1.47 | 1.49 | 43 to 60% | 28 to 38% |
| creat | 2.94 | 3.13 | 2.86 | 2.88 | 17 to 23% | 19 to 29% |
| poscreat | 1.32 | 1.22 | 1.24 | 1.11 | 57 to 69% | 39 to 47% |

The Positioning spread alone gives the drought and the draws. The two runs of each setup with the same seed gave the same results.

### Long games at turbo 6 (in progress)

Four seeds, England, 2001 to 2042, `RECOMP_TURBO=6` with `RECOMP_FULL_PLAY=1` (the match engine in the season jump), `regen_fixes` off and on: `run-logs/fix-082-c/goals115/s<seed>-<off|on>`, started at about 23:30 on 6 December. A season takes about 20 minutes at a load of 50 to 90, so the runs end on 7 December. The first season gave 2.97, 3.01 and 2.90 goals a match in the Premier, First and Third Divisions, as the turbo-off runs above. The checkpoint saves of July 2010, 2020, 2030 and 2040 hold the fixtures of every earlier season. Read them with `tools/goals.py <save> "<division>"` and `tools/attrs.py <save>`, then play one season of each with the turbo off to check the turbo (step 3 of the plan). Delete each save after it is read.

## How the drift comes about

- `PLAYER_REGEN::regenerate_as_youth_player` 0x7abac0 makes a new player in the player data of a retired one. Anticipation and Decisions lose a random amount; Positioning (+0x39) does not (`2026-12-02-regen-rules-0.8.0.md`).
- The daily staff update 0x5ce2d0 adds 0 or 1 to Positioning each year over 32 (0x5d54a7 to 0x5d54b9, limit 125 at 0x5d61d0), and at 30 to 32 for a keeper, sweeper, defender or anchor below 15 (0x5d5713 to 0x5d5740).
- So each career adds to the Positioning of the next player in that record, and the defenders of the whole game move up generation by generation.
- `database_player_initialisation` 0x535a80 and the second calls of 0x538ec0 and 0x538bc0 (regens 0x7acf9b, 0x7acfa1; daily 0x5d5772) move One On Ones, Throw Ins and the keepers' Handling and Reflexes. The Thrasivoulos game shows that these do not cut the goals.

## How the match engine turns it into fewer goals

- `MATCH_PLAYER::calc_match_attributes` 0x6ec010 makes the match value of Positioning (+0xcd) from the player byte.
- `MATCH_PLAYER::calc_ratings` 0x6eecb0 stores trunc(max(2, pen/3 + value + 4)) in the byte +0x110 (0x6ef604 to 0x6ef644). The value is 1 + 0.05 v^2.2, so it grows faster than the attribute (`2026-12-02-creativity-marking-0.8.0.md`).
- `MATCH_PLAYER::roll_current_ratings` 0x6f44a0 rolls the current Positioning +0x10a as the larger of two random draws below +0x110 (0x6f44f9 to 0x6f4526).
- +0x10a is read by `CM3_MATCH_ENGINE::choose_marking_target` 0x6bc030 (0x6bc34c, 0x6bc38e), `sum_cell_opponents` 0x6bcbd0 (0x6bcc72), `get_opposition_challenge` 0x6c87e0 (0x6c8c76 and seven more reads to 0x6c9393), `MATCH_PLAYER::move_to` 0x6f09f0 (0x6f0b49, 0x6f310f, 0x6f3815), `get_marking_rating` 0x6f4600 (0x6f463a), and the off-ball moves 0x713fc0 and 0x714d40 (0x714806 to 0x715f74). A higher roll gives the defending side more and better challenges and marking, so fewer moves reach a shot. The exact formula of each read is not yet written down.
- The byte +0x110 has no upper limit. A sum of 128 or more reads as a negative number at 0x6f44f9, so a defender with a very high Positioning gets a small or no roll. In a drifted game this wrap still weakens the highest defenders; `creativity_marking_fix` stores 127 there, so the drift then cuts goals further (pos 1.6 against poscreat 1.2).

## The four causes named on the forum

| Candidate | Verdict | Evidence |
|---|---|---|
| Regen Positioning | Proven | The experiment above; the drift in the AEK saves; normal goals in the Thrasivoulos game with `regen_fixes`. |
| Creativity read as Reflexes | Real, but not a cause of the drought | 0x6eda39 jumps past the store for CA 125 or more, so [esp + 0x28] keeps Reflexes from 0x6ed95f (0.8.0 doc). `creat` against control: no fall in goals. The share of outfield players with CA 125 or more grows from 18% to 28 to 32%, but the Thrasivoulos game has 32% with normal goals. |
| AI teams all play 5-3-2 | Not proven | Formation families of the club records: 2002 4-4-2 37%, 5-3-2 22%; 2041 4-4-2 27%, 5-3-2 26%; 2142 4-4-2 34%, 5-3-2 22%; Thrasivoulos 2156 (normal goals) 5-3-2 32%, 4-4-2 28%. No shift to 5-3-2 goes with the fall in goals. |
| More draws | A result, not a separate cause | Draws rise with the fall in goals (AEK Greek top division 24% to 37%) and in the experiment (20 to 25% to 28 to 38%). |

## Fix options (not built)

1. Keep `regen_fixes` as the fix for new games. Say in its Options text and in the notes that it keeps goals up in long games. Proof needed: the turbo runs above, `regen_fixes` on against off by decade.
2. A repair for a running game, as a rule option off by default that can be switched on in a loaded game: at each season change, a player whose Positioning is above the 2001 spread of his group takes it back toward that spread (for example to the same quantile), so an old long game recovers in one or two seasons. It changes the player data, so it must stay off by default and pass the same-save check off.
3. Cap the daily growth of 0x5ce2d0 (0x5d54a7, 0x5d5713) at the 2001 spread. Smaller effect, and it does not touch the regen inheritance, so it is a supplement to 1, not a fix alone.
4. Leave `creativity_marking_fix` as it is, but warn in its text that in a long game made without `regen_fixes` it lowers goals further.

Not recommended: a cap of the match rating +0x110 below 127 or a smaller power in 0x6eecb0. That changes the match engine of every game, not the cause.
