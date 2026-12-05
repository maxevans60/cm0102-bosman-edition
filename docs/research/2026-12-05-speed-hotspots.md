# Hot spots outside the shortlist search (issue 76, 5 December 2026)

Track D of the speed work: the time of a whole season outside `Shortlist_Manager::fill_shortlist_slot` 0x83f3a0 and
its callees (track C), plus the save load and the save write. Evidence: `run-logs/speed-hotspots/` (outside the repo).

## Method

- Saves of the 2002/03 season with all nations, played on from the July 2002 save with the -O1 build of
  origin/main: 16 October 2002, 14 January 2003, 14 April 2003 and 22 June 2003.
- Profile per phase: `sample` of the whole process while it loads the save, plays 12 days (25 days from June, over
  the season change of 22 June) and writes the end save. August is the 60 s profile of `run-logs/speed-bench`.
- Call counts: a build with `-finstrument-functions` and a counter outside the repo counted the calls of every
  function in 12 days of October.
- Cost of a pure call: a probe runs the recompiled function twice on each call (the second time from the same
  registers). The extra cycles are its true cost. The `sample` self time is not reliable at the leaves (track C).
- Steps: the 60 days of the July 2002 save, the step and `RECOMP_HOT=original` at the same time, under
  `/usr/bin/time -l`. Cycles are the main number.

## Profile per phase

Inclusive share of the main thread. October to June include the start of the program, the load and the save.

| Function | Aug | Oct | Jan | Apr | Jun-Jul |
|---|---|---|---|---|---|
| shortlist search 0x83f3a0 (track C) | 72.3% | 38.9% | 43.2% | 34.6% | 61.6% |
| try_add_player_to_club_shortlist 0x842e10 | 10.3% | 13.3% | 19.8% | 16.1% | 15.0% |
| CONTRACT_MANAGER::daily_update 0x4c7ac0 | 6.1% | 7.6% | 14.9% | 8.3% | 10.6% |
| game_daily_staff_update 0x5ce2d0 | 8.1% | 8.7% | 9.2% | 11.0% | 7.6% |
| MATCH_DAY::play_matches 0x6b4360 | 5.9% | 7.7% | 4.4% | 8.2% | 2.1% |
| SimulatedStats::play_daily_matches 0x84be20 | 0.8% | 5.5% | 5.6% | 6.9% | 0.0% |
| MATCH_MAN::pick_team 0x6dbc50 | 3.9% | 6.6% | 4.5% | 7.5% | 1.2% |
| database_get_reputation_scope 0x5408c0 | 4.9% | 3.2% | 3.9% | 3.2% | 4.7% |
| shortlist_manager_is_compensation_deal 0x84b6f0 | 1.6% | 2.0% | 3.2% | 2.3% | 2.1% |
| Finance::get_transfer_budget 0x598800 | 0.9% | 1.4% | 1.7% | 1.4% | 1.2% |
| front end before the load 0x81b890 | | 11.4% | 7.6% | 10.7% | 4.4% |
| intro sound wait in game_main_day_loop 0x5cccd0 | | 13.9% | 9.0% | 13.0% | 5.3% |
| load_game_data 0x82a9c0 | | 0.9% | 0.7% | 0.8% | 0.4% |
| save_game_data 0x82e430 | | 0.6% | 0.8% | 0.8% | 0.3% |

- The save load takes about 1.3 s and the save write under 1 s. They are not hot spots.
- The season change has no work of its own above 2%. `PlayerStats::archive_player_stats` 0x7c5fe0 is 2.0%.
  In July the market work (0x83f3a0) is 62% of the time.
- `CONTRACT_MANAGER::daily_update` 0x4c7ac0 and `game_daily_staff_update` 0x5ce2d0 spend most of their time in
  `add_player_to_club_shortlists` 0x842c00, which calls 0x842e10 for each club (loop 0x842d97..0x842df5).
- `try_add_player_to_club_shortlist` 0x842e10 spends 16 to 20% of its time in value_player_for_club 0x840d80
  (track C). In 5 days of January, 78% of its 12.9 million calls end at the test of the club's market record
  (0x842f44, 0x842f4e). The doubling probe gives these calls 2.6% of the cycles.
- Match play is 6 to 15% from October to April. `match_man_score_player_for_role` 0x6e2f20 (3,784 instructions,
  25 callees) is most of `pick_team`. `CM3_MATCH_ENGINE::compute_side_phase_strengths` 0x6c0c60 (1,249
  instructions with x87 code) is most of the match itself.
- Outside the shortlist search, no function's own code is above 3% of the main thread in any phase. The time is in
  many small functions called very often. The counting build made 3.9 billion calls of recompiled functions from
  16 October 2002 before it stopped (between the 7th and the 12th day), among them `_ftol` 0x945640 516 million
  times, `CONTRACT_MANAGER::get_contract` 0x4cf5a0 234 million, `database_is_staff_foreign` 0x53d980 155 million
  and `Date::Date` 0x54a110 137 million.
- The counting build stopped with "call to 0, which is not a recompiled function (from 0x6848fb)", in
  League::update_for_date 0x6847c0. The -O1 build played the same 12 days to the end. I don't know the cause.

## The start of each run

Each run of the game waits about 35 s before the load. 15 s of it is the intro: the game plays its sounds and
waits in a loop while they play (0x5cce15..0x5cce35 calls `SoundPlayer::is_slot_playing` 0x84cc80 and
`pump_messages` 0x68d520). The SDL dummy audio driver plays them in real time. With `sound = off` in settings.txt
the runtime opens no device, GetStatus says "not playing" (dsound.c), and the settings screen comes at 5.6 s in
place of 20.6 s. The end save of 12 days of October is the same (md5 62a03826...). `tests/seasons/soak_run.py`
now writes `sound = off` for its legs, so every leg of a soak or fan-out starts 15 s sooner.

The other 13 s are the fixed waits of the load steps (`tests/fixtures/fixtures.py` LOAD_STEPS: 8.2 s and 8.5 s
after the settings screen, then 1, 4 and 5 s). They are not changed here.

## Files and clocks during the game days

Track F found about 9% of the cycles of a 60-day run in system calls (`stat`, `open`, `gettimeofday`,
`mach_absolute_time`). A trace of the file calls (`RECOMP_TRACE`, 2 days of October) and the profiles give:

- The game opens about 750 files a game day, all part files of the user folder: "player stats history.tmp",
  injury_history.tmp, match_stats_matches.tmp, "computer events1.tmp", "staff history.tmp" and ban_history.tmp.
  The save write opens temp_save_file.sav 265 times.
- Most of these opens are FILE_LLIST::add_node 0x58e340. It opens the file ("ab" at 0x58e36f, "r+b" at 0x58e4c4 and
  0x58e5bf), appends a node and closes it. One caller is the injury query: Injury::get_player_injury 0x62ed70 calls
  Injury::update_player_fitness 0x62c680 (0x62edfc). When an injury is over, that calls Injury::end_player_injury
  0x62e700, which appends the injury to injury_history.tmp (0x62e7bd). So the file work is a write of game data.
- In 12 days of January with sound off, CreateFileA is 0.54% of the main thread and the close 0.13%. ReadFile and
  WriteFile are 0.34% and 0.22%. The path lookup (folder_names.c) already keeps the names of each folder. A file
  kept open between the opens of a day, as `files.c` does at the season change, would save at most the 0.7% of the
  opens and closes. That is under the 5% rule, so it is not built.
- `gettimeofday` and `mach_absolute_time` come from the waits of the intro, not from the days. The game waits in
  loops that call pump_messages 0x68d520 (PeekMessageA reads SDL_GetTicks) and `time` 0x947299: for its sounds
  (0x5cce15) and for its logos, 1.5 s (0x5ccfcc) and 2.5 s (0x5cd056). With sound on they were 6 to 10% of the
  profiles of 12 days. Sound off (`soak_run.py`) removes the 15 s of the sounds. The 5.5 s of the logos stay.

## Step 1: database_get_reputation_scope 0x5408c0 (`src/recomp_rt/win/hot_spots.c`)

`database_get_reputation_scope` 0x5408c0, cdecl (viewer, person), gives 0 to 4. It calls `database_is_staff_foreign`
0x53d980, cdecl (person, nation, flag), at 0x540910 and 0x54092f. value_player_for_club 0x840d80 and
`database_get_staff_reputation_for_viewer` 0x5407e0 call 0x5408c0 about 600 million times in 60 days, and it makes
almost all calls of 0x53d980. Both only read game memory.

- 0x5408c0: 0 when the records at [+0x39] are equal or have the same nation at +0x53, 2 when the nations
  [+0x1a] are equal or 0x53d980 gives 0 for the viewer's nation, 3 when it gives 0 for the nation of the viewer's
  club, then 3 or 4 by the sum of the two 16-bit values at [[viewer+0x61]+9] and [[person+0x39]+0x80] against
  0x36b0 (0x54095d..0x54096f). The movsx at 0x540961 leaves ecx.
- 0x53d980: 1 for no nation. 0 when the person's nation [+0x1a] or second nation [+0x1e] is the nation. It writes
  the person's nation over its own nation argument (0x53d9a5). Then the tests of the nation ids at 0x9cf2e4,
  0x9cf45c, 0x9cf510, 0x9cf3e4, 0x9cf2dc, 0x9cf224, 0x9cf3f4, 0x9cf360 and 0x9cf4f0 (0x53d9cf..0x53daac).
- The copy writes the same stack words: the pushes of 0x5408c0 and 0x53d980, the arguments, the return addresses
  0x540915 and 0x540934 and the overwritten argument. It leaves the same eax (upper bytes included), ecx and edx.
- The path of the nation at 0x9cf434 (0x53daae) calls 0x53d740, 0x4cf5a0 and 0x549f70. Before it writes, the copy
  tests the two nations that 0x53d980 can get ([viewer+0x1a] and [[viewer+0x39]+0x53]) and runs the recompiled
  0x5408c0 when either has that id. The rule wrapper of 0x53d980 (`foreign_limits.c`) acts at other return
  addresses only.

| Run, 60 days, sound off | Seconds | Instructions | Cycles | End save |
|---|---|---|---|---|
| step 1 | 589.9 | 2,427.2 x 10^9 | 1,443.7 x 10^9 | 244cbd02... |
| `RECOMP_HOT=original` | 621.2 | 2,554.2 x 10^9 | 1,533.4 x 10^9 | 244cbd02... |
| `RECOMP_HOT=check` | 734.7 | 3,869.1 x 10^9 | 1,844.3 x 10^9 | 244cbd02... |

The step saves 5.8% of the cycles and 5.0% of the instructions. A second pair of runs gave 5.7% and 4.9% (525.3 s
against 556.7 s). The check run compared 607,214,613 calls with no
difference, and 27,960,125 calls ran the original. The end save equals the recompiled code and the -O1 run of
`run-logs/speed-bench`. A first version kept the stack writes in a list until it knew it could finish: it saved only
2.2% of the cycles and ran 3% more instructions.

## Why the other steps stop

The rule of the speed tracks stops a step that gains under 5%. Step 1 gave 5.8% for a function that the profiles put
at 3 to 5% inclusive, because it also removes the calls of 0x53d980.

- try_add_player_to_club_shortlist 0x842e10: the early ends cost 2.6% (doubling probe). To skip them, a host loop of
  0x842c00 must still give the stack bytes of the last call, which depend on the path of
  `human_manager_is_human_club` 0x600a50. The rest of 0x842e10 is 795 instructions with 20 callees.
- is_compensation_deal 0x84b6f0: the doubling probe gives it 3.0% of the cycles of 5 days of January. With its
  callees 0x8d0780, 0x868210, 0x867d30, 0x8d0a70 and 0x544670 it is about 900 instructions. Two of them carry rule
  wrappers (0x868210 in `no_unprotected.c`, 0x4d0c60 in `inflation.c`), and 0x8d0780 and 0x8d0a70 can show an
  error box (0x5e8290). A copy can save less than the 3.0%.
- Match play: 0x6e2f20 and 0x6c0c60 are too long for a copy with a short proof.
- Small functions (0x4cf5a0, 0x54a110, 0x417c10, 0x456740): their own code is a few instructions. A host copy keeps
  the cost of the call, which is the cost.

The time outside the shortlist search is the cost of the calls of the recompiled code, spread over many small
functions. A change of how the recompiled code makes calls would act on all of it. That is outside this track.
