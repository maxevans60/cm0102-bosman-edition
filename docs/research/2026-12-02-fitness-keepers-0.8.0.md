# Fitness and goalkeepers (0.8.0 slice 29)

Read in the disassembly of `clean-3968/cm0102.exe`. Code: `src/recomp_rt/win/fitness_keepers.c`, `tools/recomp/fitness_keepers.py`.

## Fitness

- `key_nation_club_in_season` 0x669bd0 says if a club's season is on, from its nation's dates in the table 0xb63d60. A club of a nation that is not selected gets the dates of the row 0xb63e38.
- `Injury::update_player_fitness` 0x62c680 uses the answer at 0x62c976..0x62c9ab. Out of season the days are first days without training, then days of return: the match fitness and the condition fall, then rise. 0x62ca4f and 0x62cb18 draw random numbers there. In season every day is a day of recovery (0x62cb35).
- `Injury::init_squad_fitness` 0x62a920 (from `game_run_to_start_date` 0x5cc850) takes condition away at the start of the game from a club out of season (0x62a9a1..0x62a9d4).
- With the option on, both treat the club as in season. Players do not lose fitness in the close season, and players of clubs in nations that are not selected do not lose it in their own spring.
- Contracts, transfers and the close-season injury test 0x62ce30 also call 0x669bd0. They do not change.

## Goalkeepers

- `database_player_initialisation` 0x535a80 makes the stored bytes: 10 x rating - CA, halved. It then calls 0x538ec0 and 0x538bc0 (0x538a62, 0x538a68). Regens (0x7acf9b, 0x7acfa1) and the daily update (0x5d5772) call them too.
- For a goalkeeper, 0x538bc0 (0x538e7d..0x538e97) and 0x538ec0 (0x539406..0x53941b) take half of Handling + Reflexes from both. The two bytes then add up to 0, so a keeper who is good at both gets the same pair as one who is average at both.
- With the option on, this step does not act. The step for Anticipation, Decisions and Positioning in 0x538ec0 (0x53941d..0x53945d) stays.

Both functions were run in an emulator on 400 goalkeepers of the original database with a CA of 60 or more (blank attributes filled at random; no game was started):

| | Mean Handling | Mean Reflexes | Mean of the pair: SD | Handling to Reflexes correlation | Shown pair to database pair correlation | Shown pair, mean |
|---|---|---|---|---|---|---|
| Original | -1.7 | 1.3 | 0.3 | -1.00 | 0.62 | 13.0 |
| Option on | -1.3 | 3.6 | 16.6 | 0.31 | 0.83 | 13.2 |
| Option on, 20 more daily runs | -1.0 | 3.9 | 16.4 | 0.30 | 0.83 | 13.3 |
| Option on, 5 more passes of the regen calls | 2.7 | 8.0 | 21.2 | 0.42 | 0.79 | 13.6 |

The mean stays at the original's level, so no other shift is needed. A constant shift of 30 at each call of 0x538ec0 was also tried. It lowers the mean of the pair to -26, and it would act again at each regen.

The bytes are made at a new game, so the option acts on the goalkeepers of the database and on regens.
