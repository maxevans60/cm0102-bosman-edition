# The second drift in long games: Anticipation, Decisions and keepers (issue 115)

Read in `clean-3968/cm0102.exe` 3.9.68 and measured on 12 December 2026, branch `claude/086-s3-drift2`. This note follows `2026-12-11-long-game-goals.md` (section 4, "second cause"). Evidence and tools: `run-logs/086-s3-drift2/` (not in the repo). The test build with the step log is on branch `claude/086-s3-drift-log` (not for main).

## In plain words

When a player retires, the game gives his record to a new young player (the regen). The regen keeps most of the old player's attributes. Two kinds of change then add up from one generation to the next, even with `regen_fixes` on:

- Outfield players lose Anticipation and Decisions. The regen takes away a random part of the old player's values to make him younger. A career gives back only about half of that. So each generation starts lower than the last.
- Keepers gain Anticipation and Decisions, and their Reflexes fall while their Handling rises. A step for keepers at the regen gives back more than the cut takes. Old keepers lose Reflexes each year, and the regen keeps that loss.

A 100-day test cannot show their cost in goals, because the effect is inside its noise (section 5). Four long games with the fix give 0.06 to 0.10 more goals a match from the 2020s than four games without it (section 7). The drift and its cause are proved. The effect on goals is likely, but four games on each side do not prove it. If it is real, it is about a quarter of the fall, so another cause remains. The new rule option `regen_fresh_skills` gives each regen fresh values for these attributes from the spread of a new game, as `regen_fixes` does for Positioning. Then nothing is carried from one generation to the next.

## 1. What drifts

Long game England 2001 to 2050, turbo 6, `regen_fixes` on, seed 1 (`run-logs/086-s1-goals115/x/s1-on-leg*`). Mean stored value of the players at clubs, 2002 against 2049 (the saves of July):

| Group | Anticipation | Decisions | Handling | Reflexes |
|---|---|---|---|---|
| Outfield, 18 or less | -34 to -50 | -31 to -44 | | |
| Outfield, 24 to 29 | -25 to -46 | -21 to -40 | | |
| Keepers, 24 to 29 | -16 to +14 | -20 to +2 | +4 to +31 | +1 to -28 |

The stored value is relative to CA. A rise of 20 moves the shown value by about 2 (10 + 0.05 (2r + CA), `2026-10-21-goalkeeper-attributes.md`).

The same record (player row) passes from player to player. A record whose birth year changes between two yearly saves holds a new regen. `tools/decomp.py` splits the change over the 48 years into the change inside careers and the change at the regen (players at clubs):

| Attribute | Group | In careers | At the regen |
|---|---|---|---|
| Anticipation | outfield | +16.3 | -29.0 |
| Decisions | outfield | +19.8 | -30.0 |
| Anticipation | keepers | +18.0 | +11.7 |
| Decisions | keepers | +8.8 | +10.8 |
| Handling | keepers | +23.1 | +3.1 |
| Reflexes | keepers | -27.3 | -0.7 |

So for outfield players the regen takes away more than careers give. For keepers both add up. Handling and Reflexes change in careers, mostly from age 35 (Handling +2.6, +5.7, +7.5 a year at 35, 36 and 37), and the regen keeps them.

## 2. How each step was measured

A test build logs the change that each step makes to Anticipation (+0x1e), Decisions (+0x24), Handling (+0x2a), Positioning (+0x39) and Reflexes (+0x3a), for keepers (+0xf 15 or more) and outfield players (`src/recomp_rt/win/drift_log.c` on the log branch):

- the regen cut: the old player's row at the start of 0x7abac0 against the row when 0x7abac0 calls 0x538ec0 (0x7acf9b)
- the normaliser 0x538ec0 and the normaliser 0x538bc0 at the regen (calls 0x7acf9b and 0x7acfa1)
- `regen_new_player` (the Positioning roll of `regen_fixes`)
- the player part of the daily staff update 0x5ce2d0, from its start 0x5d393e to the call of 0x538bc0 at 0x5d5772
- that call of 0x538bc0 (3 times a year for each player)
- the training update 0x8b2be0.

The same game as above (seed 1, `regen_fixes` on) played 2001 to 2013 with the log. Its saves are equal to the saves of the game without the log (players and goals of 2006/07 and 2011/12), so the log changes nothing. Mean change per event over 10 seasons (the new game and the first season left out):

| Step | Group | Events | Anticipation | Decisions | Handling | Positioning | Reflexes |
|---|---|---|---|---|---|---|---|
| Regen cut | outfield | 3,917 | -13.9 | -13.9 | 0 | 0 | 0 |
| 0x538ec0 at the regen | outfield | 3,917 | -4.3 | -3.8 | -0.3 | -6.2 | -4.1 |
| 0x538bc0 at the regen | outfield | 3,917 | +4.2 | +3.9 | 0 | +5.2 | +3.6 |
| Regen cut | keepers | 296 | -13.6 | -13.3 | 0 | 0 | 0 |
| 0x538ec0 at the regen | keepers | 296 | +24.7 | +24.4 | -0.1 | +21.7 | +0.1 |
| 0x538bc0 at the regen | keepers | 296 | +0.8 | +0.9 | +0.2 | +0.8 | +0.2 |
| Player part, per call | outfield | 191,722 | +0.14 | +0.14 | 0 | +0.10 | -0.21 |
| Player part, per call | keepers | 20,753 | +0.14 | +0.15 | 0 | 0 | -0.26 |
| 0x538bc0 yearly, per call | keepers | 20,753 | +0.01 | +0.01 | +0.13 | +0.01 | +0.13 |
| Training, per call | keepers | 108,692 | 0 | -0.03 | +0.02 | -0.03 | -0.03 |

Full tables: `run-logs/086-s3-drift2/per-event.txt`. Per player and year, the steps add up to -0.44 Anticipation for outfield players and +0.96 for keepers. Those rates are higher than the 48-year means (-0.26 and +0.62), because the drift slows as the values move away from the middle.

## 3. Outfield players: the regen cut is larger than a career's growth

1. The regen 0x7abac0 gives the new player the row of the old one (0x7abb1f..0x7abb38) and subtracts a random amount by the new age: rand(40) from Anticipation and Decisions under 18 (0x7accbc, 0x7acccf), rand(20) at 18 to 23 (0x7acd24, 0x7acd37), rand(10) at 26 to 28 (0x7ace0a, 0x7ace1d). Measured: -13.9 for each.
2. The normalisers at its end (0x538ec0, then 0x538bc0) move the near cells of the player as a group. They take about 4 off and give about 4 back. Net, the new player starts 13.9 lower than the old one ended.
3. During a career, Anticipation and Decisions grow only when CA grows, until the peak age: if rand(step) > rand(100), add rand(step) (0x5d50ab..0x5d50df, 0x5d50e2..0x5d5112). Measured +0.41 a year each. Past the peak nothing lowers them and nothing raises them.
4. The yearly normaliser 0x538bc0 keeps the mean of the near cells at -20. A fall of Anticipation raises the others by about 1/14 of it, so it does not pull Anticipation back.

So each generation ends lower than it started. Over 48 years careers gave +16 and the regens took -29.

## 4. Keepers: the keeper step at the regen and the Reflexes of old keepers

Anticipation and Decisions:

1. The regen cut is the same as for outfield players (-13.6, -13.3).
2. 0x538ec0 then runs its keeper step, for a keeper byte of 20 only (0x5393fb..0x539404): s = (Anticipation + Decisions + Positioning) / 3 (0x53941d..0x53944f) is subtracted from all three (0x539451..0x53945d). The three are usually well below 0, so s is negative and all three rise. Measured: +24.7, +24.4 and +21.7 at the regen for keepers, against -4.3, -3.8 and -6.2 for outfield players. Positioning rising like the other two shows that the keeper step causes it. It is the only write of 0x538ec0 to these bytes that acts on keepers alone.
3. Net, a new keeper starts about 11 higher than the old one ended. His career adds about +0.45 a year (step 3 of section 3).
4. With `regen_fixes`, `regen_new_player` rolls Positioning again (-22.0 on average), so only Anticipation and Decisions keep the gain.

Handling and Reflexes:

1. Past the peak (33 for keepers, 0x5d3a9e..0x5d3aeb), from 35 on, the decline block of the daily update adds rand(step) to Reflexes, with the CA step of the call, which is negative there (0x5d4cb9..0x5d4cd0). Measured -0.26 a call over all keepers, -0.77 a year.
2. The keeper step of 0x538bc0 (0x538e7d..0x538e97) takes half the sum of Handling and Reflexes from both. So a fall of Reflexes by 2d becomes Reflexes -d and Handling +d. Measured +0.38 a year for both.
3. The regen does not touch Handling or Reflexes (the cut has no write to them, and the keeper steps keep their difference). So each old keeper's loss passes to the next.
4. Training (0x8b2be0) moves them too (-0.45 Reflexes and +0.24 Handling a year in 2003 to 2013), but its levels have limits, so that part stops (`run-logs/086-s1-goals115/read-yearly.md` section 10).

Keepers' other near cells (Crossing, Dribbling and so on) fall from about -33 to -53 at the same time. The yearly normaliser keeps the mean of the near cells at -20, so a rise of Anticipation and Decisions pushes the others down.

## 5. What it costs in goals

Not proven by the 100-day tests. From the 11 December dose tests (`start.sav`, 100 days, about 590 English league matches): the outfield shift of 2049 gives 2.94 goals a match, the keeper shift 2.89, against 3.06 with no shift. But three control runs of the same save, with half the players' Positioning moved at random by 2 or 3, gave 2.96, 2.96 and 2.99 (`run-logs/086-s1-goals115/review2/`). So one such run has a noise of about ±0.05, and both shifts are inside or at the edge of it. Section 7 compares whole long games instead.

## 6. The fix: rule option `regen_fresh_skills`

Off by default. A rule option of a new game (Rules tab, row "Fresh skills for regens", `bosman_rules.dat` id 43).

On, `regen_new_player` (`src/recomp_rt/win/regen_rules.c`) gives every new player, after 0x7abac0 and its normalisers:

- Anticipation and Decisions from the spread of the 2001 data for his age: outfield 18 or less, 19 to 23, 24 or more, and keepers at all ages
- for a keeper, also Reflexes from the 2001 spread, and Handling as its negative (as the keeper step leaves it). With `goalkeeper_fix` on, which keeps the two apart, Handling gets a roll of its own. That spread also comes from `start.sav`, which was made with `goalkeeper_fix` off, so there Handling is close to the negative of Reflexes. Two rolls of their own can give a keeper both high values (Reflexes +58 and Handling +66), which the 2001 data does not hold. The unit test checks the roll. No game with both options on has been played, so I don't know what this path does to keepers over a long game.

The spread is every player of `start.sav` (July 2001, English leagues), the lowest value, each twentieth and the highest (`tools/spreads.py`). The age is the one that 0x7abac0 stores in staff +0x18 after the call of 0x53ab90 at 0x7ac761 (`real_players.c`). Two draws of the game's random numbers a value, as in `regen_fixes`.

Why a roll and not a smaller cut: the cut acts on what the old career left, and the career growth depends on how the player's CA grows. No fixed cut balances them for every player. The roll removes the link between generations. A career still changes the values, but that change ends with the career.

Checks:

- Unit tests: `tests/seasons/test_regen_rules.c`, `tests/rules/test_rules.c`, both pass.
- Same-save, option off, against the build of `claude/086-s1-goals115`: start, prematch, new game and match all PASS (`run-logs/086-s3-drift2/samesave/`).
- Review by a fresh agent: no must-fix. It found that the first version tied Handling to Reflexes with `goalkeeper_fix` on, and that the label was too close to "Regen fixes". Both fixed.

## 7. Long games with the fix

Four games England 2001 to 2050, turbo 6, `regen_fixes` on and `regen_fresh_skills` on, seeds 1 to 4 (`run-logs/086-s3-drift2/runs/s?-fresh`, extracts in `x/`). They are compared with the four games of 11 December with `regen_fixes` on only (`run-logs/086-s1-goals115/x/s?-on-leg48`). Goals a match in the four English leagues:

| Decade | Fix on, mean of 4 | Fix off, mean of 4 | Difference by seed (1, 2, 3, 4) |
|---|---|---|---|
| 2000s | 2.90 | 2.91 | +0.01, +0.03, -0.01, -0.07 |
| 2010s | 2.75 | 2.79 | -0.04, +0.04, -0.18, +0.01 |
| 2020s | 2.81 | 2.71 | +0.05, +0.13, +0.11, +0.12 |
| 2030s | 2.76 | 2.70 | +0.06, +0.07, +0.13, 0.00 |
| 2040s | 2.66 | 2.58 | 0.00, +0.12, +0.15, +0.06 |

How to read the table:

- Each seed pair is two different games. With the option on, the new players take extra random draws, so the random stream differs from the first regen on. A pair does not show the same game with and without the fix.
- In the 2000s and 2010s, when few regens play, the fix can do little. There the 8 differences have a mean of -0.03 and a standard deviation of about 0.07 (seed 3 in the 2010s differs by -0.18). So a mean of four seeds has a standard error of about 0.04.
- Against that error, the 2020s difference of +0.10 is about 2.8 standard errors, the 2030s +0.06 about 1.8 and the 2040s +0.08 about 2.2. The decades of one game are not independent, so these three do not add up to one stronger result.
- 10 of the 12 differences from the 2020s are higher than 0, and two are 0.

The drift of the skills and its cause are proved (sections 1 to 4, and the skills below). The effect on goals is likely but not proved by four games on each side. If it is real, the fix gives back about a quarter of the fall from 2.91 to 2.58. Goals still fall to 2.66 by the 2040s with the fix, so another cause remains. I don't know what it is (section 8 lists the drifts that remain).

Skills in the games with the fix (seeds 1 and 2, players at clubs with CA 30 or more, `tools/byage.py`):

| Group | July 2001 | 2049, fix off (seed 1) | 2049, fix on (seeds 1 and 2) |
|---|---|---|---|
| Outfield Anticipation | -25.7 | -42.7 | -25.8, -26.0 |
| Outfield Decisions | -28.4 | -34.6 | -27.2, -27.7 |
| Keeper Anticipation | -16.5 | +16.2 | -4.7, -6.4 |
| Keeper Decisions | -18.9 | +3.2 | -9.0, -9.0 |
| Keeper Handling | -1.6 | +34.2 | +1.8, +2.5 |
| Keeper Reflexes | +1.1 | -31.3 | +0.7, +0.2 |

The outfield values stay at the 2001 level in every age group (Decisions 18 or less -32.3 against -31.7, 19 to 23 -29.0 against -30.7, 24 or more -26.2 against -26.2). Keeper Handling and Reflexes stay at the 2001 level. Keeper Anticipation and Decisions rise about 12 and 10 until about 2020, then stay level (seed 1: -6 and -13 in 2020, -5 and -9 in 2050). In the 2001 data, keepers of all ages have the same mean Anticipation (-15 to -18), but in the game a keeper's career adds about 0.45 a year. Each regen starts at the 2001 level, so the mean of all keepers settles one career's growth above it. That is a fixed level, not a drift.

All eight games finished with no error box.

The builds differ in more than the fix. The games without the fix ran on the build of `claude/086-s1-goals115` of 11 December, about 20:48 (near ff6335053). The games with the fix ran on 1dcd65a3c plus the fix. Between them, only the option `long_game_repair` was added, and it is off in all eight games. Neither build has the Champions League draw change of F525 (304a7fbc6), so it does not touch this comparison. Since the merge onto main 26a05e22f, a game with the fix also has F525. No long game has been played on that build.

## 8. Other drifts seen, not fixed here

- Outfield Reflexes fall too (-33 to -54 for defenders by 2049), from the same decline step as keepers (0x5d4cb9). The match engine reads Reflexes in place of Creativity only for a CA of 125 or more (`2026-12-02-creativity-marking-0.8.0.md`). I don't know what this costs in goals.
- Bravery and Versatility reach 20 for nearly every outfield player by about 2025 (means 13 and 11 in 2002, 19.9 and 19.8 in 2049). Throw Ins rise by about 20. These grow in careers and pass to the regen. I did not trace the steps.
- In `youth_pool.c`, a regen with no nation in the pool (`nation < 0`) calls 0x7abac0 and returns before `regen_new_player`. Such a regen gets neither the Positioning roll of `regen_fixes` nor the fresh skills. I did not count how often this happens.

## 9. Advice for players

- New long game: switch on `regen_fixes` and `regen_fresh_skills` (Rules tab, new game).
- A game already made without them keeps its drift. `long_game_repair` mends Positioning only.
