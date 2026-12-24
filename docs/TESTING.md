# How the Bosman Edition is tested

This page explains how we test CM 01/02: Bosman Edition. The first part is the test framework of December 2026: what runs on each change, each night and before a release, how to read the results, the switches, the measured times and the traps. The second part describes each older test in detail.

Every fault that a test finds is fixed at its cause and tested again. A guard that only hides an error box is not a fix.

## Two kinds of fault

A loud fault is an error box, a crash line or a stalled league. The game itself says that something is wrong.

A silent fault leaves the game running on wrong data. Examples are the wrong clubs in a division, an age or a history year that is one year off, or a league of 14 that should have 16. No box appears. Only a comparison with real facts finds it.

The framework has a tool for each kind:

| Layer | Finds | Tools |
|---|---|---|
| Speed | everything, sooner | test turbo, checkpoint fan-out, fork children, the profile-guided build |
| Loud checks | boxes, crashes, stalls | the soak checks, `box_report.py`, `box_triage.py` |
| Early checks | bad data on the day it goes bad | the daily checks (`RECOMP_CHECKS`) |
| Truth checks | silent data faults | the reference tables, the state audit, the cross-season audit, the rules report |
| Path coverage | screens, human actions, the match engine | the monkey manager, full-play legs, the coverage build |
| Memory | what broke, where and how it was fixed | the fault register `docs/faults/faults.tsv` |

## On every change

Run these three while you build a feature or a fix.

1. Ask the change planner which season legs the change reaches: `python3 tests/seasons/test_plan.py plan <base>..<head> --map <map.json> --games 3`. Play the legs and commands that it prints. When it prints "RUN EVERYTHING", play the nightly sweep for the change. `tests/seasons/test_plan.md` explains the map and how to make it again.
2. Run `ctest` in the build folder. Every test must pass.
3. Run the same-save check (`tests/smoke/smoke_run.py --same-save`, see "Same-save checks" below) when the change must not change the game. That covers every speed step and every option that is off.

A change to the season code that finds a nation, club or competition by name also runs `python3 tests/smoke/language_draws_run.py <cm0102_recomp> <game folder>` (four new games of about a minute: English, French, Portuguese and a forced failed draw). Add `--database <October 2026 folder>` for the club moves of a new game in English and Italian. In another language the records hold translated names, so read an English name with `season_english_name` (`season_english.h`), not from the record. A change to a nation rename or a key id match also runs `python3 tests/smoke/renamed_nation_load_run.py <cm0102_recomp> <game folder>` (about 3 minutes): a Danish and an English game saved after the 2002 rename of Yugoslavia must load with no box (issue 288).

A change to a save part, a record table or `packaging/schema.json` also runs `ctest -R schema`. Among those tests, `schema_walked` reads injury.dat, discipline.dat and transfer.dat of the test save schema-cp-2008.sav through the walked parts of the schema file, with no game, and checks the links between their records (GE4). `schema_save_names` adds names to that save and has the game load it and play a season at turbo 6 with the daily checks on (GE2, about 5 minutes). Both skip when the test save is missing (`FIXTURES_DIR`).

Script input and background matches: a script step that gives input (a move, a click, a key) waits while a background match of the day plays (user32.c, `bg_hold`). So the input comes at the same state of the day on a slow or busy machine. `RECOMP_SCRIPT_BG_HOLD=0` turns the wait off. `RECOMP_TEST_BG_SLOW=<us>` sleeps before each background step, as a slow machine. The `--match` run `bg-slow` uses it.

A fix of a fault also gets its replay: the save before the fault, played on the fixed build past the date of the fault. Add a row to the fault register (`docs/faults/README.md`).

## Every night

The nightly run plays on the Mac while no one works. The current script is `run-logs/night-run/run.sh` (outside the repo). Each part writes into its own keep folder. The parts are:

1. The turbo 6 sweep with chains. Make new-game checkpoints for a few start years, then play every season from 2001/02 to 2026/27 at `RECOMP_TURBO=6` with `RECOMP_CHECKS=1`. Each leg hands its July save on to the next leg (`--handoff`), so the legs form chains of real play.
2. The full-detail sweep. The same seasons with the turbo off and the daily checks on, from the same kind of chains. This is the game that a player plays.
3. The full-play legs. A few seasons with the match engine on, `RECOMP_FULL_PLAY=3` at `RECOMP_TURBO=5`, for example 2022 to 2025, so that the World Cup, the Euros and the Club World Cup meet the engine.
4. The monkey seeds. `monkey_run.py` from some checkpoints with several seeds, so that the human manager's screens and actions run.
5. The truth audits. `tests/audit/state_run.py --years 2001-2026 --audit` makes a new game of each start year with the state dump and audits it against the reference tables. `tests/audit/cross_season.py` then compares the players of each pair of start years.
6. The rules report expected files. `tests/seasons/rules_report_expected_run.py <program> <game folder> --out <folder> --games 3 --max-seasons 4` plays each expected file of `tests/seasons/rules_report_expected` again. A NEW line fails.
7. The box report over every folder of the night, against the fault register (see "How to read the results").

The commands of the two sweeps, with `P` the program and `G` a clean game folder:

```
python3 tests/seasons/fanout_run.py $P $G --checkpoints <ckpt> --keep <mk> \
    --new-checkpoints 2001,2008,2016,2022 --first 2001 --last 2026 --games 8
python3 tests/seasons/fanout_run.py $P $G --checkpoints <ckpt> --keep <fan> --first 2001 --last 2026 \
    --handoff --keep-going --games 6 --env RECOMP_TURBO=6 --env RECOMP_CHECKS=1 --report <report.md> --label <text>
python3 tests/seasons/box_report.py <fan> --faults docs/faults/faults.tsv --out <boxes.md> --new-rows <new-rows.tsv>
```

For the full-detail sweep, leave out `--env RECOMP_TURBO=6` and use a checkpoint folder of its own. A turbo 6 leg and a turbo-off leg play different games, so their handed-on saves must not mix.

A weekly sharded sweep (`tests/seasons/sweep.py`, plan `tests/seasons/sweep_plan.tsv`) adds other nation sets. It costs about 1.7 times the CPU of the all-nations sweep. It finds faults that depend on the nations loaded, for example the forms of the Brazilian state championships. It also suits a run of one nation over many years after a fix: Italy takes 73 CPU seconds a season against 382 for all nations.

## Before a release

A release needs all of these on the release head:

- the nightly set above, with no NEW row in the box report
- a turbo 6 sweep with chains from 2001 to 2026, and a full-detail chain over at least 2016 to 2026
- the same-save set against the build of the last release
- `ctest`, the smoke tests in both modes, the rules report and the format-row check
- the platform checks and the package checks of the release script, with the Mac build signed and notarised (`MAC_SIGN_ID`, `MAC_NOTARY_PROFILE`)
- the dry run of `tools/release/make_release.sh`
- the Bosman Editor tests on the schema file (Q652): `make_release.sh` checks at the start that the Bosman Editor folder exists, then builds its command line program from `--editor-dir` (default `$BOSMAN_EDITOR_DIR`) and runs each ctest test of Bosman Editor that reads its own copy of the schema on `packaging/schema.json`, before the file goes into the downloads. It stops when a test fails, when the build fails, when no test reads the schema and when the folder is missing. Tests that skip for want of a file are named in the output. `--skip-editor-tests` or `BOSMAN_EDITOR_SKIP=1` skips the step with a warning. `make_release.sh --check-editor` runs the step alone, and ctest `schema_editor_check` tests it with a made-up folder
- `tools/release/update_dry_run.sh`: the update step with Sparkle's `sign_update` and a test key, then the check tool. The dry run of `make_release.sh` also writes the update files with the keychain key into `build/release-<version>/update-preview`
- the update check and notice (game updates U2) on each platform: `ctest -R update` (the check against a local test site signed with a test key), `tests/update/update_game_run.py <game> <clean files> <out> --sign-test build/update_sig_test` (the notice in the game; step times of `RECOMP_SCRIPT` count from the last wait), and in a linux/amd64 container `tests/update/update_wine.sh` (the Windows build) and `tests/update/update_linux.sh`. `RECOMP_UPDATE_URL` (a local address only) and `RECOMP_UPDATE_KEY` are the test switches (Q668)
- Update now on Windows (game updates U4): `ctest -R update_install`, then `tests/update/update_now_files.py --exe build-win/cm0102_recomp.exe --game <clean files> --sign-test build/update_sig_test --out <folder> --zlib` (an old and a 0.9.9 test installer and a test site) and in a linux/amd64 container `tests/update/update_now_wine.sh` (install, a changed download, a "No" at the permission prompt, the mark of an update that did not end, the update itself). Test switches, with a local `RECOMP_UPDATE_URL` only: `RECOMP_UPDATE_FILES` (the download address) and `RECOMP_UPDATE_TEST_DENY=1` (wine has no permission prompt)
- Update now on the Mac (game updates U3): `ctest -R update_mac_bundle` (Sparkle in a small app, the Info.plist keys, a test build fails `check_package.py`). End to end, before a release that changes the update code: `tests/update/update_mac_run.py build --work <dir> --game <clean files> --sign-test build/update_sig_test --sdl2-arm64 <sdl2>/mac-arm64` with `MAC_SIGN_ID` and `MAC_NOTARY_PROFILE` set (two notarised test builds, 0.8.4 and 0.9.9, that trust a test key), then `update_mac_run.py run --work <dir> --out <folder>`. It opens a real window: the game offers 0.9.9, Sparkle's window installs it, the app starts again and Gatekeeper accepts it, in a window and in full screen. A changed .dmg is refused. On each change of `update_now_mac.m`: `update_mac_run.py quick --work <dir> --out <folder>` (about a minute, no notarisation: a small app with the same Sparkle code updates itself, refuses a changed .dmg, and waits for the quit while a game is open). `MAC_UPDATE_TEST_KEY`, `MAC_UPDATE_TEST_URL` and `MAC_UPDATE_TEST_USER` make a test build of `make_app.sh`; `make_release.sh` stops while one is set

For 0.8.1 the dry run used `--no-run-set`. The chained sweeps took the place of the 34-row release set of 0.7.1, which the second part of this page still describes. Max approves every publish.

## How to read the results

Start with the box report. `tests/seasons/box_report.py <folders> --faults docs/faults/faults.tsv --out <report.md>` reads every log under the folders. It collects five kinds of line:

- a message box, `recomp: message box from 0x<address>: ...`, with its stack
- a season change net line, `recomp: season change net: ...`
- a fatal line of the runtime, for example `recomp: call to 0, which is not a recompiled function (from 0x51f968)`
- a failed daily check, `recomp: check failed: <name>: <detail>`
- a failed draw, `recomp: <module>: <file> <year>: FAILED (<why>), the cup ends`

A failed draw ends one cup and the game plays on, so no box, exit code or stall shows it. Every verdict of a run fails on the line: the fan-out, soak, sweep, fork, monkey and full-play results (`failed draw`), `rules_report_check.py --run` and every script that uses its `run()`, `--league-advance` and a report check of a leg folder (both read the `stderr.txt` beside the report), and the box report. A `--keep-going` fan-out still hands the leg's save on to the next year. The test is `failed_draw_test.py` (ctest `season_failed_draw`).

It groups the lines by kind, address and text, largest group first. Each group gets its first run, season, game date, stack and a sample log. The Register column gives the id and status of a known fault, or NEW. `--new-rows <draft.tsv>` writes draft register rows for the NEW groups.

Then triage each box of a turbo run. `tests/seasons/box_triage.py <run folder> --program <program> --game <game folder> --keep <folder>` replays the leg from its checkpoint with the turbo off and the same seed. A control replay keeps every switch of the first run. The mark is one of:

- `real`: the replay with the turbo off shows the same fault
- `turbo only`: only the control replay shows it
- `not reproduced`: neither replay shows it

The box report reads `triage.tsv` into its Triage column. A `turbo only` box can still point at real bad data. The 2011 box of `Database..cpp 17353` was turbo only, but its cause was in the setup data and needed a fix.

Last, update the fault register. `docs/faults/README.md` gives its columns and how to add a row. Every new fault gets a row, a test and, if one fits, a daily check.

A program that loads the save of a later season, such as a chain leg, writes its rules report from that season on. Reports from before 0.8.3 also hold two parts of earlier seasons with the state at the load. The `repeats edition` and `parts` lines of the format-row check on such a report are false. The test is ctest `season_report_part`.

The fan-out keep folder holds `fanout.tsv` (one line a leg: result, seconds, first box, and whether the save matches the next checkpoint), `run-info.json` (the program, switches and seed) and one folder per leg. A leg that fails keeps its user folder. A leg that passes deletes it (300 MB each).

## The switches

Every switch below is a test aid. The program reads it once at the start, and it is off by default. Off, the game is the same as without it.

### Runtime switches

`RECOMP_TURBO=<level>` is the test turbo. It changes the game: the market keeps moving, but clubs sign fewer players. Each level adds steps to the one below:

| Level | Adds | Transfers against turbo off |
|---|---|---|
| 1 | each club runs its shortlist and bids on one day in 7, spread by club id | 77% |
| 2 | a cap of 48 rows on each position list that the shortlist search reads | 55% |
| 3 | player offers only to the clubs whose day it is, background matches on one day in 7, a capped staff search list | 55% |
| 4 | no background matches, a cap of 512 rows, the Tier A instant result for simulated matches, a cheap team selection for them | 53% |
| 5 | three blocks of the daily staff pass (moods, injuries in training, offers of a player) on the staff member's day only | about 54% |
| 6 | the offers loop sees at most 128 clubs whose day it is, the position lists are sorted on one day in 7 | 43% |

The code and the measurements of each step are in `src/recomp_rt/win/turbo.c`.

`RECOMP_CHECKS=1` runs the 19 daily checks once a game day. `RECOMP_CHECKS=x<hex mask>` runs some of them. A failure prints `recomp: check failed: <name>: day <d> of <year>: <detail>`. The checks only read memory and cost under 0.3% of a day. The list and the fault behind each check are in `docs/research/2026-12-05-daily-checks.md`.

`RECOMP_FORK=<days>:<children>[:<seed>[:<step>]]` makes one game into many. At the first human turn `days` game days after the load, the program forks `children` copies with copy-on-write memory. Each child gets its own seed, folder and log. Script: `tests/seasons/fork_run.py`. Mac and Linux only.

`RECOMP_RESEED=<days>:<seed>` gives the same new random state as a fork child with that seed, without a fork. Use it to replay one child.

`RECOMP_FULL_PLAY=<level>` keeps the match engine in the season jump. Level 1 decides as in normal play, the game that a player on holiday plays. Level 2 sends the lower divisions to the quick engine. Level 3 plays one match in 4 of each competition with the full engine, plus every match of a human's club. Levels 2 and 3 change the game. Research: `docs/research/2026-12-05-full-play.md`.

`RECOMP_MONKEY=<seed>` lets the human manager act at random each game day through the real screens: bids, contracts, tactics, training, job applications, news answers and screen visits. `RECOMP_MONKEY_ACTIONS=<n>` sets the actions a day. Script: `tests/seasons/monkey_run.py`, with `--replay` to play the same seed twice.

`RECOMP_FA_REVIEW_LOG=1` prints one line for each FA review of a national team manager after a competition (`MANAGER_MANAGER::review_national_team_performance` 0x6a5610): the competition, the expectation, the grade, the table places and the FA confidence before and after. It does not change the game. Script: `tests/seasons/fa_review_run.py` checks the South American, African and Asian lines (issue 282); `--keep-faults` plays with `RECOMP_ORIGINAL_FAULTS=keep:fa_verdicts` and must fail.

`RECOMP_RULES_SET=key=on,key=2` puts rule options on in a loaded or new game (a test aid, rules.c; keys as in settings.txt). `RECOMP_HOLIDAY_LOG=1` logs each move to the reserves and each national pick that meets a manager on holiday (holiday_rules.c). Script: `tests/seasons/holiday_rules_run.py` (the four holiday rule options, each on and off; `national` plays a new game and takes about 20 minutes). `tests/seasons/holiday_offers_run.py` (about 4 minutes) plays the holiday settings and `holiday_loan_listed` with the native predictor 0x84af00 (the default `RECOMP_NATIVE=on`): `RECOMP_TRANSFER_LOG=1` also logs each holiday answer of the predictor ("holiday predict", "holiday loan"), and `RECOMP_TEST_LIST=loan` puts every odd squad slot on the loan list. A change to `native_bids.c` also runs it with `RECOMP_NATIVE=check RECOMP_NATIVE_ONLY=84af00 RECOMP_NATIVE_EVERY=10 ... --only below,loan` (about 5 minutes): every checked call must be equal.

`tests/smoke/right_click_run.py <program> <game folder> --keep <folder>` (about a minute) right-clicks a name on the squad screen with `right_click_menu` on and off (issue 263).

`RECOMP_STATE_DUMP=<folder>` writes TSV files of the game state at the data load, the first human turn and each season start and end. `tests/audit/state_audit.py` reads them.

`RECOMP_TURKISH_NAMES=0` takes the Turkish spellings of people, clubs and stadiums out of a Turkish game. A season with and without it must play the same game: the saves may differ only in stored memory addresses. `tests/turkish/turkish_run.py ... names` takes screenshots of the names.

Texts that the game keeps in a save or compares later stay English in a Turkish game (`tr_keep_english`, `turkish_text.c`) and show in Turkish when drawn. A scan of a Turkish save for every Turkish text of `data/turkish/text.tsv` must find none of that list (0.8.14 wrote "Hazırlık Kupası" into the friendly cup). `turkish_save_repair` turns the 0.8.14 texts back after a load, in every language, but only for the texts of two or more words. Friendly Cup, Friendly League, Player Search, Staff Search and the shortlist sentence are always repaired. Overview, No Training and Short List (names that a player can type) are repaired only when the save holds at least 4 of them (the default schedules hold several), so a schedule or short list that the player named himself stays. The one-word names (General, Fitness, Tactics, Skill, Shooting, Gk, Unused) are also names in the name files and are NOT repaired: a save of 0.8.14 shows Genel, Kondisyon, Taktik, Yetenek, Şut, KL and Boş for the default schedules in an English game. `tests/turkish/lang_diverge.py <program> <game folder> <out> <save|-> <days> [--new-game <year>] [--env K=V]` plays the same start in English and Turkish on holiday and compares the saves (the differing byte ranges with their text). Test switches: `RECOMP_TURKISH_NATION=0` (a Turkish new game keeps England as the default nation), `RECOMP_CLEAR_DAY_STACK=0` (turns off the stack clearing that is on by default since 0.8.16: the day function 0x697c40 reads the local [esp+0x2b] at 0x6984ad. Two places set it, 0x697f25 and 0x6989d0, and the club loop (jl at 0x69ab64) does not set it again for each club, so the first club reads 0 after the clearing and later clubs read the value of an earlier club; the same-save check against a build before 0.8.16 needs it off, and that is the one expected difference) and `RECOMP_TEST_ZERO_ALLOC=1` (new game heap blocks start with zeros). With `RECOMP_TURKISH_NATION=0` and the default stack clearing, a 25-day new game plays the same in English and Turkish (shown in 0.8.16 with a hash of every 5000th random call, 14520 hashes equal).

The Turkish people have one table for each database (`data/turkish/people/<database>.tsv`, the names of `seasons_table.c`; `tools/turkish/make_people.py` makes C tables with no pointer from them). A person is found by the stored names and the stored birth day and year of the database that the game plays (a later database stores the birth year shifted, so there is no shift in the match). A database that the game does not know takes the table of 3.9.68. `ctest -R turkish_people` finds every row of every file; `tests/turkish/turkish_run.py ... people` shows the Fenerbahçe squad of 2012 and the Beşiktaş squad of 2025 (database December 2025, from the player search; run it once with `RECOMP_TURKISH_NAMES=0` to see which names change).

`RECOMP_TURKISH_WIDTHS=<file>` (any Turkish run) writes the width in pixels of the English and of the Turkish text of every row of `data/turkish/texts.tsv` in each font 0 to 7, as the game measures it; `python3 -I tools/turkish/width_report.py <file> --font 5 --over 25` lists the short texts whose Turkish is wider by more than 25 px. `RECOMP_TEXT_CUT_LOG=1` names the real cuts, with the box x and y; `RECOMP_TEXT_BOX_LOG=1` logs the width, box, font and place of every text box. `python3 -I tools/turkish/text_width.py <file> <font> <text>...` gives the width of a text from the dump (within 1 px for 97 percent of the texts in fonts 1 to 5).

A Turkish game must play the same match as an English game with the same seed (display only). The engine decides on the English commentary lines: the game loads `events_eng.cfg` as in English, and `turkish_events.c` puts our Turkish line in for the draw only (the G line while the commentary 0x6d7b00 runs, the R line for the report 0x6d8d10). The two width calls that decide (0x6d7d8c and 0x6d7f07, the test "narrower than 300 pixels" that goes to the name formatter 0x6db2d0 and its random draw) measure the English part of the line. `RECOMP_PROBE_RND=1` writes a line each time the random pool pointer changes at a commentary step. `python3 tests/turkish/same_match_run.py <program> <game folder> <out folder> 1,2,3` (`ctest -R turkish_same_match`, about fifteen minutes) plays the Basel friendly of `prematch.sav` in English and in Turkish for each seed and needs the same lines and the same saved game. Any new text that the engine measures, counts or tests (a width, a length, a part count, a first letter) before it draws must be measured on the English text in the same way.

`RECOMP_TURKISH_SCREEN=0` takes the Turkish screen texts (data/turkish/texts.tsv: texts of the C code, competitions, nations) out of a Turkish game; `RECOMP_TURKISH_DRAWLOG=1` logs each drawn text as "turkish shown" or "turkish plain". The texts are drawn only: a text box and a width call get the whole Turkish text, a message box of the host gets UTF-8. `tests/turkish/turkish_run.py ... screens` takes the Options box, Choose Season, game list, Best XI and Compare players. To make the table again: `python3 -I lead-notes/turkish/names-ui/repo_texts.py data/turkish src/recomp_rt/win`, then `cmake --build build`. The Turkish name of a competition by season is `data/turkish/comp_eras.tsv` (`python3 -I tools/turkish/make_eras.py <comp-real-names.tsv> <Seasons/names.tsv> data/turkish/comp_eras.tsv`): it is shown by the game season of the game date and changes no English name. `turkish_run.py ... eras` starts a season game in 2004 and 2012 and shows the league name of each in Turkish, then games of England, France, Sweden and Russia in 2001 and 2010 and opens the Competitions menu. A text that two competitions share (Premier League, Primera División, Division 2) has one row per game file key in comp_eras.tsv: the Turkish display reads the file of the record that holds the drawn text, else the only such competition that the game holds. A menu entry with spaces round it gets the Turkish of the text between them.

`RECOMP_TEST_CHAIN_FAIL=<chain file>` (for example `new_acn_qual`) stops that chain cup's group draw after its first group, as a draw that finds no club does. The game removes the fixtures of the half-made cup again (`season_orphan_fixtures.c`).

`RECOMP_NATIVE` comes with the native code of the AI transfer search, the match engine and the daily passes, when it lands. `RECOMP_NATIVE=off` will give the recompiled code, and `RECOMP_NATIVE=check` will run both and compare every write, random call and result.

### Build switches

`-DRECOMP_COVERAGE_BUILD=ON` builds a game with coverage marks, in its own build folder. In that build, `RECOMP_COVERAGE=@/coverage.txt` writes the coverage of each leg. The marks cost 3 to 4% of a day, so other builds have none. The change planner's map comes from this build.

`-DRECOMP_PGO=<file.profdata>` builds with a clang profile. `tools/pgo/make_profile.sh` makes the profile with a counting build (`-DRECOMP_PGO_GEN=ON`). The PGO build plays the same game and is 14 to 17% faster with the turbo off. A stale profile is safe: it changes the code layout, never the meaning of the C.

`-DRECOMP_OPT=<flags>` sets the optimisation of the recompiled code. The default is `-O1`. `-O2` with the profile gives about 1.5% more. `-O3` without a profile gives 1.5% and the same game.

### Release environment

`MAC_SIGN_ID` names a "Developer ID Application" identity in the keychain. `tools/mac/make_app.sh` signs the app and the .dmg with it. `MAC_NOTARY_PROFILE` names a notarytool profile. With it, the script notarises and staples the .dmg. `make_release.sh` passes both to the package check. Without them the signature is ad hoc.

The update key (game updates spec, Q658) is the keychain item of Sparkle's `generate_keys` for the account in `src/recomp_rt/win/update_key.h`. The public key is built into the game by `tools/release/set_update_key.sh`. `make_release.sh` stops before any build when the two differ. `tools/release/get_sparkle.sh` fetches Sparkle's tools into `build/sparkle-<version>`. After a publish, commit the update files in `site/` and push main. `tools/release/update_files.py check --site https://maxevans60.github.io/cm0102-bosman-edition/ --online` checks the published files with the game's key.

## Measured times

All on this Mac (M5 Max, 6 Super cores, 12 Performance cores, 36 GB), one all-nations season, the PGO build:

| Run | Time | Same game as 0.8.0? |
|---|---|---|
| 0.8.0 release, one game alone | about 40 min | yes |
| turbo off, one game alone on a quiet Mac | 896 s | yes |
| turbo 6, one game alone on a quiet Mac | 153 s | no, 43% of the transfers |
| full play level 3 at turbo 5 | about 918 s, on a loaded Mac | no |

Many games at once:

- Turbo 6 gives the most seasons an hour at 9 games: 145. A 25-season sweep takes about 11 minutes on a quiet Mac. `fanout_run.py` allows at most 6 games (`MAX_GAMES`, the speed brief of 5 December 2026), and `--games auto` is held to that limit. Only `--max-games` raises it, when the lead gives the Mac to one run. With 6 games the 0.8.4 final sweep took 43 minutes on a loaded Mac.
- Turbo off gives 23 seasons an hour at 13 games. A 25-season sweep takes about 67 minutes on a quiet Mac.
- On a busy Mac a turbo 6 sweep of 2001 to 2026 took 20.6 minutes at 8 games, and a turbo-off sweep 96 minutes at 12 games.

Under heavy load macOS parks most of the Super cores: it runs on only 2 or 3 of the 6, so about 13 or 14 cores do the work. More games than that only make each game slower. `--qos split` was measured slower and is off by default.

## Traps

- A program needs its `seasons/` folder next to it. Without it the game plays with no rules table and crashes (a call to 0 from 0x51f968 or 0x6848fb). `rules_report_check.rules_table()` stops such a run.
- A leg that starts from a new game never sees a stall. Stalls such as the OFC Champions League 2020 or the Copa do Nordeste 2022 came only in handed-on legs. So every sweep needs chains (`--handoff`).
- Make the checkpoints again after any fix to setup data. An old checkpoint holds the old state, so the fix does not show.
- A checkpoint goes with its `.shapes` file (`cp-<year>.sav.shapes`). It holds the format-check notes, which a save does not keep. Copy both, or the format check reports false failures.
- Sample shares mislead. A function with 20% of a profile can give much less when it gets faster. Measure every speed step by the cycles or seconds of a whole run, with the base run at the same time.
- Compare end saves by md5 only from a save made on holiday, for example `run-logs/0.8.0-joint/s2001-leg0.sav`. Two runs from a new-game checkpoint saved at a human turn gave different saves.
- The scripts `fanout_run.py`, `box_triage.py`, `sweep.py` and `state_run.py` still hold their own load gate of 24. The machine rule is now 32 (see "Machine limits" below).
- After you change a file of `tools/recomp/` that the translation reads (an INSNS or PATCHES table such as `no_unprotected.py`), delete `build/recomp/recomp.stamp` before the build. Without it the build keeps the old translated C, and the compile stops with a message about the old call (0.8.6, F526) or, worse, builds the old patch.
- Never stop games by name. Each game's PID is in `<leg folder>/game.pid`.

---

# Each test in detail

The sections below describe each test, including the tests from before the framework that still run.

## Code tests

Small test programs check single parts of the code, such as the options file, the season rules tables, the cup draws and the heap. They run with `ctest` in the `build/` folder.

They run at each change and at each merge. The pass rule is that every test passes.

## Same-save checks

The original game picks its results partly from where its data sits in memory. A new screen or option can move that data and so change later matches, even when the player makes the same clicks. Our rule is that a feature must not change the game, except for the team that the player picks.

A same-save check plays the same clicks twice, once with the option on and once with it off. Then it compares the two saves. It also plays one run again to show that the result repeats. The checks start from a saved game at the start of a season, from a saved game before a match, and from a new game.

The script is `tests/smoke/smoke_run.py --same-save`, with `--match` for the match check. `tests/smoke/same_save_views.py` checks the screens. With `RECOMP_SMOKE_KEEP=<folder>`, a check that fails keeps its work folder there, with each run's user folder and stderr.txt, and prints the path.

The file speed-ups have their own runs. The path lookup keeps each folder's names until the folder changes (`RECOMP_FOLDER_CACHE=0` turns it off). The season change keeps the player stats history file open (`RECOMP_KEEP_FILES=0` turns it off). A new game keeps it open too, in "Player histories" and in the last "Initialising game data" (item 151), with the same switch. Both switches are read once and are on by default. The run `files-off` turns both off. The same-save runs end before a season change, so a run across a season change with both switches on and off compares the saves too. The game day speed-ups of 0.6.2 (open item 110) have no option either. Calls through an address use a cache in front of the search of the call table (`RECOMP_CALL_CACHE=0` turns it off), and the CRT call _ftol 0x945640 runs as host code with the same stack bytes and registers (`RECOMP_FTOL=original` turns it off, `RECOMP_FTOL=check` runs both on each call and stops at the first difference). The run `host-loops-off` turns both off with the host qsort and hot loops. The host copies of item 151 (the index of 0x7ae350, 0x600a50 and 0x53a610, `hot_loops.c`) are hot loops too: `RECOMP_HOT=original` turns them off and `RECOMP_HOT=check` runs both on each call. The history sort of item 151b (`qsort6_insert.c`: a list in order that gets one new row) is part of the host qsort: `RECOMP_QSORT_SORTED=0` turns it off alone, `RECOMP_QSORT=original` (in host-loops-off) turns off the whole host sort, and `RECOMP_QSORT=check` compares each sort with the recompiled qsort and prints how many sorts each path did. The Mac build also links the game with ThinLTO (`-DCM0102_LTO=OFF` turns it off); the same-save set with `--ref-build` against a build without it proves that it keeps the game.

The speed of the machine must not change the game either. In the original, the background matches of a match day play one engine step in each pass of the screen loop, between clicks and while a commentary line waits, and they take numbers from the one random pool that the rest of the game uses. So a busy machine played another game (open item 155). The runtime gives the background matches their own pointer, offset and C library seed (`match_numbers.c`, original-faults group `match_numbers`). `tests/smoke/match_timing_run.py` plays the match check at full speed and with a throttle that stops the game for short times, and every save must be the same. It runs by hand, at most two games at once. The match set with `RECOMP_ORIGINAL_FAULTS=keep:match_numbers` and `--ref-build` shows that nothing else changed. The load steps of the tests wait for the settings screen before they click on it (`fixtures.LOAD_STEPS`): steps on a fixed time from the window opening missed it on a slow machine, and that run played with another option. With the fix, the Basel friendly of the match check has an event early in the second half that opens the tactics screen, so the match steps answer it (`smoke_run.MATCH_EVENT`). Runs that keep `match_numbers` play the original's match and leave these steps out (`MATCH_STEPS_ORIGINAL`). The tactics screen moves memory blocks with `match_columns` off, so the match check accepts `LAYOUT_PARTS` for `columns-off`.

Long holiday runs can differ when their pace differs, even with the same seed and steps. So compare long runs only when they ran at the same pace, and repeat a run that differs before treating it as a fault.

Some reads of the original take memory that nothing set, so the game followed the memory layout (open item 138b). Since 0.6.2 each such read takes a defined value (`src/recomp_rt/win/layout_reads.c`): the captain's scale, the match players' unset fields, the daily staff pass's local [esp+0x70] (until then kept as the original's behaviour, open item 85), the simulated fixtures' flags, the database loans' morale, the place masks of a 23-place national squad, the ids of new random officials, a flag of the missed-training records, the new slots of the contract table, a new contract, the levels of a training schedule and a flag of the fitness incident records. These fixes change the game by decision. `RECOMP_LAYOUT_FIXES=keep` turns them all off, and `keep:<groups>` some of them (captain, players, daily, stats, loans, squads, officials, training, contracts, schedules, fitness). The same-save set with `keep` set for every run must equal the reference build from before the fixes. The ctests `layout_reads`, `layout_reads_kept`, `layout_reads_names` and `layout_reads_check` test them.

Open item 188 is not fixed yet. A run of a same-save check can stop on the assert box of `Match_Stats::write_match_record` 0x729820 (match_stats.cpp line 342, a null stats record) when it records a match (`record_match` 0x7293f0). The box shows only in runs with fixes kept, at high load, and item 186 stopped in the same place on earlier builds. A same-save run that stops there is a failure of item 188, and the release waits for its fix.

The checks run before each merge of game code and again on the merged build. The pass rule is equal saves. Five files can differ only when the option opens a screen that the off run does not open, because that moves memory. We record each such case and tell Max. Any other difference stops the merge until we find the cause.

Some changes alter the game by decision. Since 0.6.2 (Q48), the history rows of editions after the start date are removed in every game. This changes the first-season holders and so the play of a new game. The reference run `history-q48-off` plays the same game with that fix off (`RECOMP_HISTORY_AFTER_START=off`). The checks use it this way:
- `season-code-off` must equal `history-q48-off` in every part.
- In a new game, `rules-on` plays with the fix off and must equal `history-q48-off` except in the accepted rules-on parts. The run `rules-on-q48` plays the shipped default (changing rules on, fix on) and must equal the same run of `--ref-build`.
- In start.sav and prematch.sav, `history-q48-off` may differ from `normal` only in `index.dat` and `nation_comp_history.dat`, and there only by the 3.9.68 row of the Copa América 2001, which goes when the game plays its own final. In any other saved game it must equal `normal`. In a new game it is a reference run only.

The runs, parts and rows are in `q48_runs`, `Q48_SAVE_PARTS` and `Q48_SAVE_ROWS` in `smoke_run.py`.

Two runs hold for the base game only (start 2001/02, changing rules off). `season-code-off` starts every game in 2001 and writes no season part, so it equals the game without the switch only in the base game. `kinds-base` proves that the base game calls no rule kind, and every season game calls them. With `--custom-db`, a season data set that the game knows (for example December 2025) starts in its own season, so the normal game is a season game. The check first reads the start year and the changing rules from the part `bosman_season.dat` of the normal save. They must equal the season that the data set gives (`expected_season`, from `docs/research/rules-0.6.0/databases-signatures.tsv`), or the check fails. When that season is not the base game, the check prints `n/a` for those two runs (`BASE_GAME_RUNS`, open item 153). A check whose runs are all `n/a` fails. Without `--custom-db` the check compares them as before. ctest `same_save_base_game` checks this rule. Any other difference still fails, and a check that compares no run fails. The effect of the fix itself is checked by the history checker (`tests/seasons/future/history_check.py`).

With `--custom-db`, the Setup Game screen names the data set. The game with the season code on writes the name of a data set that it knows ("3.9.68 data"). The game with `RECOMP_SEASON_CODE=off` writes the folder name. A text that differs moves the memory of the original's text engine, so the saves of `season-code-off` and `history-q48-off` differ in many parts, though no decision differs. The run is then `n/a` when the Setup Game pictures of the two runs differ and every difference lies inside the label box (`SETUP_LABEL_BOX` in `smoke_run.py`). A difference anywhere else, such as the season text, equal pictures with different saves, or a missing picture, still fails. The check reads the picture of a new game only. `--save` dumps no Setup Game picture, so there `season-code-off` is always compared.

With `--custom-db` and a `formats.tsv` in the folder, a new game with changing rules on plays the file against the rows of the rules table, and the game refuses it with a box when it has no table. In a season game (a data set of another start year) every run gets the table, because the game reads the format file whatever changing rules says. In a base game only `rules-on-q48` and its reference run with the table of the build (`seasons/rules.tsv` beside the program; `format_table` in `smoke_run.py`). `rules-on` is defined with no table (item 257), and with a table it differs from `history-q48-off` in most parts by design, so it is `n/a` and not played. Without `--ref-build`, `rules-on-q48` is played but has nothing to compare with, so no changing-rules run is compared. A run with the table must also log "format file:", else it fails. A data set whose format file the checker refuses (G4-22 holds a row of 22 clubs for a league of 20) still gives the box, as it must.

## Start-season soaks

A soak plays a new game with all nations loaded, the manager on holiday and the quick result engine. Changing rules are on unless the row says off.

Every soak plays through a World Cup and a European Championship, with their qualifiers and every season change between them. It starts in season Y and stops at about 1 September after the later of the next World Cup and the next European Championship that it reaches. A tournament played in June or July of year Y comes before a start in Y and does not count. The November 2022 World Cup counts for a 2022 start. Euro 2020 was played in 2021, so a 2016 start runs to September 2021. A 2001 start runs to September 2004. The table of end points is `ENDS` in `tests/seasons/gate_run.py`, and the spec `docs/specs/2026-11-12-release-tests-0.7.1-spec.md` lists it.

Each soak saves near each 1 July. A new copy of the program loads that save and plays on. The pass rule is no error box, no stall and a save and load that work at each July. The release set below holds these soaks. A fix that touches a season change gets the same run to the same end point.

Each tile plays the database that the start screen gives it: 3.9.60 for 2001, our own Summer 2002, 2004 and 2006 databases, and the season databases for the other years.

## Full play

Full play uses the match engine, as a player sees it. It runs five starts across the eras: 2002, 2006, 2013, 2021 and 2025, with all nations. Each goes to the same end point as the soaks, with the same save and load near each 1 July.

The script is `tests/seasons/full_play_run.py`. It runs at each release. The pass rule is the same as for the soaks. It stays outside the 12-hour release set.

## Long games

Long games find faults that build up over many seasons. They play in the background set of the release set (see "The background soak" below): a Tier A game to 2300 and a full-world game from 2025 to 2100. They run when the machine has free time and do not hold back a release. A fault that they find goes on the open items of the next release.

## Date jumps

A date jump starts a new game in a far year, with every date of the database moved to that year. It needs an Update Team or Custom database. The test variable `RECOMP_START_SEASON` takes a start year up to 2099. With the date jump switch `RECOMP_DATE_JUMP=1` it takes a year up to 2300. The program reads the switch once at the start, and it is off by default. The same-save set proves that the switch changes nothing in a game of the normal start years (run `date-jump-on`). The season code itself has no year limit: its hooks, rules and save parts work in every year (ctest `future_2300` and `season_part` step them to 2301).

## The release set

From 0.7.1 a release passes a fixed set of 34 games that 10 games on the Mac finish in about 12 hours or less (spec `docs/specs/2026-11-12-release-tests-0.7.1-spec.md`). The list is `tests/seasons/future/run_set.tsv`. `tests/seasons/future/run_set.py` plays it several games at a time. A full-world season takes about 63 minutes with 10 games on the Mac, and a Tier A season about 7 minutes. The first timed run of a release measures the real time of each row.

The full-world rows (tier `world`) are a new game with Select All, the manager on holiday and the quick result engine. Each gets the history checker and the health checks on every save. It gets no Tier B limits, because those need decades of saves. Each row plays one seed. The seed comes from the release version: version 0.M.P gives M*10+P, so 0.7.2 gives 72. It stays fixed within a release, so a fix replay plays the same game, and the next release plays other games. `run_set.py --seed 72` sets it for every row.

| Rows | Settings | Seasons | Protects against |
|---|---|---|---|
| 8 spine soaks `sp2001`, `sp2004`, `sp2008`, `sp2012`, `sp2016`, `sp2021`, `sp2024`, `sp2026` | Plain Select All, each to its end point. Together they play every season from 2001/02 to 2029/30 once, in the real calendar. | about 33 | faults of the running seasons: a squad with one player in 11 slots (item 187), the Date box of 2024 (131), a Champions League place from 7th (206), the CONCACAF windows of 2023 and 2024 (214, 215), the Club World Cup 2025 (197), a Mexican Libertadores winner (219), the 24-team finals (217) |
| 18 tile rows `t2002` to `t2025` (every start that is not a spine row) | Select All with all six extra divisions, a new game through the first season change with the July save and load | about 22 | first-season faults of each database: European entrants of the first season (items 100, 222), rows held twice at the start (189, 176), missing history (197), a box at the new game (123), an extra division that the data does not fit (224) |
| 3 database rows `db3960`, `db3965`, `db3968` | 2001 on 3.9.60, 3.9.65 and 3.9.68 with all six extra divisions. 3.9.65 and 3.9.68 play to September 2004. 3.9.60 plays to September 2002, because its spine soak plays on to 2004. | about 8 | item 224 (line 656 on 3.9.60, line 643 on 3.9.65), item 123 |
| 2 rules-off soaks `off2001` (3.9.68 data to September 2004), `off2016` (to September 2021) | Plain Select All, changing rules off | about 8 | club cups on national match days with rules off (items 157 to 162), item 102 |
| 1 date jump `jump2098` | A new game in 2098 through the season change of 2100/01 | 3 | the non-leap year 2100, the World Cup 2099 (item 169) |
| 2 Tier A rows `ta2001` (2001 to 2060), `ta2026` (2026 to 2066) | Tier A, all nations, legs of 10 seasons, a checkpoint save each decade | 99 Tier A seasons | decade faults (items 201, 183, 218, 102, 194). Their checkpoint saves are the start of a fix replay. |

The six extra divisions are the English Conference, the German Regionalliga, Serie C2, the Spanish Segunda B, the Portuguese Second Division B and the Swedish Second Division. Select All sets none of them. The first three are clicks on the Select League(s) screen. The other three come from the test switch `RECOMP_TEST_EXTRA`.

The columns of `run_set.tsv` that the set needs: `database` (`tile`, `3.9.60`, `3.9.65` or `3.9.68`), `extras` (`none`, `all` or names joined by commas) and `last` (a season, or `tile` for the season before the end point of the start). After leg 0 the runner reads the save of the new game. It finds the database by the club names of its `club.dat` and the extra divisions by the flag of each nation record (the competitions of the extra divisions are in every save). A row whose save does not hold the data or the divisions that the row names fails with "wrong game", so a wrong setting cannot give a false pass.

For each leg the runner runs the history checker (`tests/seasons/future/history_check.py`) on the save and keeps one save a decade. Its check `draw-date` reads the next draw of every international competition in the save and fails on a date outside its real year (issue 207). `tests/seasons/intl_idle_load_run.py` loads a save whose finals wait for the idle year 2200 and checks that they move to their next editions; its case player loads the save of issue 207 (test-fixtures/issue207-2030.sav, 0.7.2). `tests/seasons/mls_old_tables_run.py` plays the same save past the MLS All-Star game of 2030 (F341). A Tier A game skips the check of real results. A Tier B game also gets the Tier B limits: a national side with no manager for more than a season, a game day twice as slow as in the first seasons, and a save that would pass 4 GB before 2300. It starts no game below 100 GB of free disk. Each game ends with pass or fail. `run_set.py --list` shows the rows with the seed.

The release script (`tools/release/make_release.sh`) lists the set with the seed of the release, runs `run_set.py --verify` on the folder of the run with that seed, and runs online release test 1 (`tests/online/release_mac_run.py`). It stops unless every game passed on the same game code with a clean program, the seed matches, and the checker finds no fault on the kept saves. `make_release.sh --check-set --run-set <folder>` is a dry run that reads the set and runs the check, with no build. ctest `future_run_set` tests the script without a game, and `run_set.py --set quick` plays short games that test it, including a 3.9.60 game with all extra divisions and a 3.9.68 game.

The other release checks do not change: the smoke tests in both modes, the same-save set, the rules report, the screen and data sweeps, the Windows and Linux checks and online release tests 2 to 4.

### The per-fix check

Each fix gets these checks, in this order:

1. The fix's replay: the save before the fault, played with the fixed build to the end of that row. The fix's log line must fire.
2. The same-save set against the main build.
3. h-r2001-e: the rules report of the base game from 2001 to 2027 with England.
4. One fresh Opus review. A second review runs only when the first finds a real problem.
5. A full rerun of every release row whose saves or logs show the fix's trigger. The fix session gives a scan for the trigger. When no scan is possible, every row with the same start, database and rules setting reruns.

Release rows take 7 hours or less each, so a full rerun fits in one night. Every failure is still fixed and retested before the release.

### The background soak

Two games play only while the Mac is idle, from the release build on (`--set background`):

- `bg2300`, a Tier A game from 2001 to 2300, with its checkpoint save each decade
- `bg2100`, a full-world game from 2025 to 2100

They are not part of `--verify` and do not hold a release. A fault that they find goes on the open items of the next release, with its save. Faults of the years 2070, 2074, 2096 and 2222 came to light only in runs this long.

The scripts keep the Tier B, late and weekly tiers for one fix. The rows of 0.7.0 that were release checks (Tier A rows of seven starts with three seeds, the date jumps to 2198 and 2298, the Tier B games from 2001 and 2025, and the late games) are in `tests/seasons/future/run_set_legacy.tsv`, which only the ctest reads. A later release can copy a row back to `run_set.tsv`. The test-only weekly market (`RECOMP_TEST_MARKET_WEEKLY=1`, `market_weekly.c`) lets the AI transfer market of the day loop run on Mondays only. It is not the shipped game. ctest `market_weekly` checks the day rule from 2001 to 2301.

## Tier A runs

A Tier A run reaches a far year quickly. It plays only the competitions: the calendar, draws, entrants, league tables, season changes, history, finances, retirements, new players, contracts, and save and load. It skips the AI transfer market, background matches, new injuries and AI manager moves (sackings). Tier A has no AI sales. So a Tier A step, which is not original code, acts when an AI club fills all 50 squad slots. The club lets its weakest players over 21 go until 37 remain. Tier A has no AI signings either. So an AI club of a played league with fewer than 15 players runs the original's market for itself until it has 15 (open item 92: without it some MLS clubs fell to 1 to 4 players, and the All-Star game stopped the run). This adds about a fifth to the time of a year. Each match gets an instant result from the two sides' reputation, so the stronger side wins more often. The test switch is `RECOMP_TIER_A=1`. The program reads it once at the start, and it is off by default. The same-save set proves that the switch changes nothing when it is off.

A Tier A year takes 4 to 6 minutes with all nations on the M5 Max at load 6 to 12, about 7 times faster than the normal game at the same load. The time does not grow from 2013 to 2066. The save grows by about 9 MB a year.

The script is `tests/seasons/soak_run.py` with `--env RECOMP_TIER_A=1`, and `--checkpoints 10` to keep one save per decade. Tier A counts as the same as the normal game when both play 10 years from the same start, database and seed, and each July save agrees on editions, dates, hosts and entrant rules. The script is `tests/seasons/future/tier_a_compare.py`. Winners can differ. The history checker then reads each checkpoint save.

## Memory and big saves

A game with all nations uses more memory each season. The heap now has room for about 2 GB of game data. A code test (`tests/recomp/test_heap.c`) fills a small heap and checks that it still serves new blocks.

Saves can now be up to 4 GB. A save that would be larger stops with a clear message and keeps the earlier save. `tests/smoke/big_save_run.py` makes a save above 3 GB and loads it again, checks a season part above 2 GB, and checks the clean stop above 4 GB. It needs about 12 GB of free disk for a short time. These checks run at the merge of a memory or save change and in the long games at each release.

A save holds at most 999 parts. The game keeps a temporary file for each season, so the temporary files of one type go into one merged part. `tests/seasons/save_parts_run.py fill` adds temporary files until a save holds 990 and 999 parts, then saves and loads twice. Each save must hold at most 200 parts and every added file. `tests/seasons/save_parts_run.py old` loads a save of 0.6.0, 0.6.1 or an earlier 0.6.2 build, saves and loads twice, and checks that every temporary file of the old save is still there. These checks run at the merge of a save change.

Every game keeps the club records history and the fixtures of the last 50 seasons (open item 192), so a game with all nations stays below 4 GB to 2300. `tests/seasons/history_trim_run.py` loads a Tier A save of July 2061 and plays one season. Each club's list must then hold at most 50 seasons in order, the history file may grow only for clubs with fewer than 50, the Club History list of every club must build, and the save must hold the fixtures of the last 50 years and no older ones. The check runs at the merge of a change to these files. The same-save run `history-keep-all` turns the trim off.

## Screen sweeps and smoke screenshots

The screen sweep opens the tables, results, fixtures, schedule and history of every competition, once each season. The data sweep reads each competition from memory at the start and end of each season. It looks for dates outside the season and for empty tables where the rules give clubs. The scripts are `tests/seasons/screen_sweep_run.py` and `tests/seasons/data_sweep_run.py`. They run at each release.

The smoke test plays a fixed set of clicks through the main screens in the classic and widescreen modes. It compares each screenshot with a reference picture. The script is `tests/smoke/smoke_run.py --mode classic` or `--mode widescreen`. It runs at each merge and at each release. The pass rule is no error box and pictures that match. When a change draws something new on purpose, we look at the picture and record a new reference.

## Online play

Network games (0.7.0) have their own tests. The two-game run (`tests/smoke/network_run.py`) starts a host game and joining games on this Mac with timed clicks, and compares the joiners' screens with the host's. It runs at each change of the network code, also under wine with the Windows build. The server tests in `server/` run against a local copy of the lobby and relay.

Every coordinate on the network is a classic one (item 212), so a host and a joiner may use different modes. `tests/smoke/network_display_run.py` plays the two-game run four times, with the host and the joiner each in Classic mode or Widescreen mode. When both use the same mode, the joiner's screens must equal the host's. When they differ, the joiner's screens must equal those of the run whose host used the joiner's mode. `tests/smoke/network_drag_run.py` plays four games of its own in the same four pairs of modes, to the first news. The joiner drags a player on its tactics screen. The player must move to the place of the drop, and the pitch after the drag must be the same under a host in either mode. Both run at each change of the network or display code.

The games of a network run meet on this Mac's LAN address. When the network drops, the system removes that address and both games lose their connection. The scripts check every half second that the address is still there, and a run in which it went away fails with "the test address went away during the run", so it is not taken for a fault of the game. ctest `address_watch` tests the check.

Before the release, four release tests run (spec Q29). Their scripts are in `tests/online/`. Each script waits for room on the machine, and for any network run of another worktree to end, because two network runs on one Mac collide on port 6667. Each one adds a line to `run-logs/s9-tests/results.tsv`. While several sessions test network play, each run that hosts a network game goes through `the maintainer's notes`, which lets one host at a time use port 6667.

Test 3 starts its workflow with a push of the branch `online-ci-test` (`github_join_run.py --push`), because GitHub starts a manual workflow only from the default branch, and `main` belongs to the 0.6.0 work. It needs no secret: the Mac puts the AppImage and a zip of the Windows program with its game folder on a draft release, which only people with write access see, and deletes it after the run.

| Test | Script | Pass rule |
|---|---|---|
| 1. Two and four games on this Mac through the real lobby and relay | `release_mac_run.py` | Each two-game run with 1 and 3 joiners through the relay passes. Without the relay in the build the script runs the lobby and LAN runs and reports STAGE. |
| 2. Dropped (Q45): the Windows 11 virtual machine joins a game on this Mac | `vm_join_run.py` (kept, not run) | This Mac's Parallels Desktop edition refuses `prlctl resume`, `start` and `exec`, which need the Pro or Business Edition. Test 3's GitHub Windows machine covers a real Windows machine. |
| 3. GitHub's Windows and Linux machines join a game on this Mac | `github_join_run.py --push`, `remote_join.py`, `.github/workflows/online-release-join.yml` | Both joiners pass their checks and their screens equal the host's within 2 colour levels. |
| 4. A four-player game through a World Cup, a Euros and every season change between them | `season_net_run.py` | The host plays a network game from 2001 to 1 September 2004 with the match engine on, one season a leg. Each leg restores the last save, and three joiners take their clubs back with their passwords. Leg 0 also has a drop and rejoin and a game of another version. The last leg ends with a host quit. No box, no stall, every division moves on. |

`tests/online/match_day_run.py` measures the traffic of a match day with two human managers. It passes when both games ran, the joiner made its manager and the host played a match. Its figures are in the network research note, section 16.

Results:

| Date | Test | Build | Result |
|---|---|---|---|
| 2026-10-27 | 4, short check: 1 leg of 3 days, England, LAN, local lobby (`--days 3 --legs 1`) | online-0.7.0 8b7b21bd | Leg 0 passed every check: four human managers with passwords, join3's drop (lobby 3 online) and rejoin with its password (4 online), the box of a game of version 0.0.1 that names the host's version, the host's holiday and its save after 3 game days. The restore leg then restored the save and Player Two took Barnsley back with the password. The quit leg waits for slice 6. |
| 2026-10-29 | 2 | | Dropped (Q45): `prlctl resume` answered "The command is available only in Parallels Desktop for Mac Pro or Business Edition". |
| 2026-10-27 | 3 | | Not run: the workflow is not on GitHub (a push waits for Max), and the build has no relay. |

| 2026-10-28 | Match day, two human managers, LAN | online-0.7.0 8b7b21bd | Measured days 16.7.01 to 19.7.01: 72 KB a minute to the joiner, one 6.2 KB screen for each of its clicks (research note section 16). FAIL as a match day: the joiner's own friendly did not start, and the host waited on Latest Scores. Open. |

| 2026-10-28 | 1, stage before slice 5 | online-0.7.0 8b7b21bd | STAGE: the lobby run (local copy) and the four-game LAN run pass. Against the real server the lobby run failed: the game's lobby client of this build speaks only `http://`, so the script now uses the local copy until the build has slice 5. |
| 2026-10-28 | 4, short check: 2 legs of 10 days, England, LAN, local lobby | online-0.7.0 8b7b21bd | STAGE: every check passes in both legs (the new game with the drop by kill, the rejoin and the version box; then the restore, where all three joiners took their clubs back with their passwords). The quit leg waits for slice 6, the relay for slice 5. |

| 2026-10-29 | 3, GitHub's Linux and Windows machines | online-0.7.0 7d60ee73 with slice 9 (05e55d19) | Both joined the Mac's game `00S9-CI` through the live lobby and relay (https://online.cm0102bosman.co.uk): each ended with code 0, joined through the relay, sent its 4 clicks, and its three screens equal the host's within 2 colour levels (the Mac's picture decode rounds otherwise; Windows and Linux are equal). The packages came from a draft release, deleted after the run; no secret. The run reported FAIL on two faults of its own checks (a tolerance of 0, and two joiners on one relay address counted once); both are fixed, and the same data passes. Run 40927613267. |

| 2026-10-29 | 4, the full run: 2001 to 4 September 2004, England, 10 legs of 120 days and a quit leg | online-0.7.0 6f12558e with slice 9 | PASS. Legs 0 and 1 over the LAN with a local lobby (leg 1 on slice 6's build with the send fix, after leg 1 on the earlier build found the "scrman 2480" box), legs 2 to 10 through the relay and the live lobby. Each leg: the three joiners took their clubs back with their passwords; every division moved on; the run crossed the World Cup 2002, the Euro 2004 and the season changes of 2002, 2003 and 2004. Quit leg: the host saved at its quit, and each joiner showed "The host left the game", then the start screen. Two test faults fixed on the way: Go on Holiday sits higher in the menu of a manager with no club (the board sacked the host in 2004), and the first quit leg's host stayed on Manager Status after Finish for 10 minutes with two joiners "Waiting" (not seen again in the second try; open). |

| 2026-10-30 | 4, the quit leg 10 times through the live relay | online-0.7.0 877cac08 (slice 5's relay close, slice 6's hold of the other joiners' packets) | 10 of 10 PASS: no hang, the host saved at its quit, and every joiner showed "The host left the game", then the start screen. On slice 6's build before these fixes, 1 of 5 passed (2 with "The connection to the host was lost", 2 with the hang after Finish). |

<!-- s9 results -->

## Platform checks

The game ships for Mac, Windows and Linux. At each release the release script builds all three packages. The Windows build runs its smoke test under wine on the Mac. The Linux build is made and checked in a linux/amd64 container. Then `tools/linux/arch_check.sh` runs the AppImage on a current Arch image with Mesa, under X11 and Wayland, with a graphics renderer (the other Linux checks use the SDL dummy drivers). Each platform runs the smoke test in both screen modes and a season change with a save and load.

The Windows setup has a Season databases box (issue 266). ctest `installer_sections` makes a setup of a small game folder with makensis and checks that the season zips are a section of their own. `tests/packaging/installer_paths.sh <bottle> <work folder>` runs setups in a CrossOver bottle made for the test: a new install with the box ticked and unticked, an update over 0.8.3 with the box unticked (the old zips stay), an update with it ticked, and the uninstall. It runs at each change of `packaging/windows/installer.nsi`.

## Speed benchmark

The speed benchmark measures two numbers for one build on one machine. Every speed change (issue 76) compares its numbers with the numbers of the build before it.

- **New game:** a game of 2001/02 with all nations, from Start New Game to the first human turn. The number is the sum of the progress steps of the game (`RECOMP_PROGRESS_LOG`), in seconds.
- **Holiday:** four weeks of holiday with the match engine on, from a fixed full-world save of 1 September 2001. The number is the time between the first and the fifth game date line of the screen log. The load of the save and the write of the next save are not in it.

The script is `tests/seasons/speed_bench.py`. Each part plays three games one after the other. A part passes when every game ends with code 0 and no error box, and the longest game is less than 5 percent above the shortest. A part that fails the spread gives no number. Repeat it when the machine is quiet. Every game adds a line to `bench.tsv` in the keep folder, with the time, the platform, the build label and the 1-minute load at the start and end. The script starts no game while the load is 20 or more. ctest `speed_bench` tests the script without a game.

The fixed save comes from `--make-save`. It plays a new game with all nations, goes on holiday and saves after 60 game days. Make it once with the build of the first "before" numbers, keep it with its SHA-256, and play every later build on that same file. A faster build may play the same days differently, so a save from a later build is another save.

Steps on the Mac:

1. Build the commit to measure. Use `build-slot.sh` and `-j4`. Close other test games if you can: a load above 10 makes the spread rule fail.
2. Make the fixed save once: `python3 tests/seasons/speed_bench.py build/cm0102_recomp <clean game folder> --keep <run-logs/0.8.0-speed/save> --make-save --label <commit>`
3. Run both parts: `python3 tests/seasons/speed_bench.py build/cm0102_recomp <clean game folder> --keep <run-logs/0.8.0-speed/<commit>> --save <fixed save> --label <commit>`
4. Copy the two medians into the table below with the commit, the date and the load.

Steps on Windows (not run yet, to do when a Windows machine is free; the spec asks for a spot check, not for every change):

1. Use a real Windows 10 or 11 machine with Python 3.10 or later. A wine run on the Mac measures wine, so it gives no Windows number.
2. Unpack the release zip of the Windows build and the clean game files into one folder. The program is `cm0102_recomp.exe`.
3. Copy `tests/`, the fixed save and `seasons/rules.tsv` from the zip to the machine. Keep the folder layout of the repo, because the script reads `tests/seasons`, `tests/smoke` and `tests/fixtures`.
4. Run the same two commands as on the Mac with the `.exe` path and a keep folder on a local disk. The script has no load check on Windows. Close other programs and stop the virus scanner for the folder, and write that in the label.
5. The fixed save is the Mac file. If the Windows game refuses it, make a Windows save with `--make-save` and keep it as the Windows fixed save with its SHA-256.

Steps on Linux:

1. Use a real Linux machine, not the amd64 container on the Mac, which runs under emulation. Give the machine's CPU model in the label.
2. Build with `tools/linux/make_appimage.sh` on that machine or unpack the AppImage with `--appimage-extract`. The program is `AppRun` or `usr/bin/cm0102_recomp`.
3. Set `SDL_VIDEODRIVER=dummy` and `SDL_AUDIODRIVER=dummy`. The script sets both, so no display is needed.
4. Run the same two commands as on the Mac. The script checks the load with `os.getloadavg()`, which Linux has.

Numbers (seconds, median of three):

| Date | Platform and machine | Commit | Load | New game | Holiday | Note |
|---|---|---|---|---|---|---|
| 2026-11-13 | Mac, M5 Max | 3c6af155 (trial, one run each) | 18 to 29 (new game), 18 to 20 (holiday) | 709 | 432 | Trial under the 0.7.2 test games. Not a before number. |

## Rules source checks

The season rules come from a table with one row per competition and season. `tools/research/rules_lint.py` checks that every filled fact has a source. `tests/seasons/rules_report_check.py` compares the competitions that the game holds each season with that table. `tools/release/rule_changes_report.py` writes the list of rule changes for players, and marks each real club count that the league code of the game cannot hold. `tests/seasons/rule_changes_report_check.py` tests it. All three run at each change to the rules and at each release. The pass rule is no missing source, no difference and a passing test.

The rules table is one file per nation, plus `continental.tsv` for the continental and international competitions (0.7.4, L18). The cup table is one file per nation in `tools/seasons/cup_formats/`.

`tests/recomp/test_tie_away_goals.py <cm0102.exe>` (0.8.3) builds the original's tie result 0x51f2f0 alone and plays six made-up ties through it. It shows that the away goals rule reads the 90 minute goals, so extra time goals never decide on away goals (the 2015 J1 final rule, F414).

The format-row check (0.7.4) is the `--formats` mode of `rules_report_check.py`. It plays season jumps with changing rules on from the starts 2001, 2010, 2016 and 2025 to 2027/28, every nation and every extra division, four games at once. The game writes the shape key that it built for each competition and season. The check compares it with the shape key of the row's real form in the format table (`tools/seasons/make_format_table.py`). It fails on any row whose shape differs, accepts only the rows marked accepted under L5, and lists the open rows of each item with its slice. An open row excuses a form that differs. It never excuses a failed form (`form:failed`). A slice runs it over its own nations with `--nations`. The shape keys, the calls that the shape code makes and the commands are in `docs/research/2026-12-01-format-shapes.md`.

## Database checks

The duplicate check, `tests/seasons/history_duplicates_check.py`, lists the history rows that a season database holds twice. The game clears the extra copies when it loads the database. `tests/seasons/season_history_run.py --duplicates` checks that no copy is left in the game.

Some history rows of the season databases are one year off against the other rows of their competition (open item 233: the Norwegian league before 2008, the Irish league before 2003, the Swedish Cup 2002 to 2007 and others). `tools/seasons/history_years_check.py` lists them with a reference each in `docs/research/history-years/wrong-rows.tsv`, and the game corrects them at the database load (`ctest -R season_history_years_table` checks the C table). `tests/seasons/history_years_run.py` starts the October 2018, December 2025 and October 2026 databases and checks rows of the Norwegian league, the Swedish Cup, the Irish league and the World Cup.

Other rows hold a wrong club or are missing (issues 145 and 165). `docs/research/history-rows/` gives each corrected row with its source, and every season game applies them at the database load (`ctest -R season_history_rows_table` checks the C table). `tests/seasons/history_rows_run.py` starts four season databases, a 2001 game with changing rules on and the base game, and reads the rows of each save. The base game must hold none of the added rows.

Our own season databases have two more checks. `tools/seasons/own_db/duplicates.py check <database>` fails while any player is listed twice (same nation, matching names and birth dates, or the same full name at one club). `tools/seasons/own_db/long_test.py` plays a holiday from July 2001 to 1 September 2004 on the database, with a save each 1 July that the next step loads. `tools/seasons/own_db/save_check.py` then checks each save: big clubs keep full squads, and no player or name appears twice. The pass rule is no error box and every check passes.

We also check nation names in every database, such as Yugoslavia, the Netherlands Antilles and Kosovo. Draws and qualifying pools must pick only nations that exist in that season.

## After-load sweeps

Many faults show only after a saved game loads. An after-load sweep reads each season module for data that the save does not keep, or that a load does not rebuild or clear. Each suspect place gets a test that saves before the risky moment, loads, and plays on. These sweeps run at each release that adds season code. The July save and load in the soaks and full play repeat this check on every run.

## Reviews

A fresh reviewer reads each change before it merges. A small fix gets one fresh review. A new slice of work gets two. Each problem found is fixed before the merge.

## The rules we keep

### Every failure is fixed

Every failure that any test finds is fixed before the release (decision O151). Each fix needs a passing retest and a same-save check. We do not ship a known issue or move a failure to a later version.

### Run length

Every holiday or soak run, and every retest of a fix that touches a season change, goes on to the end point above (decision O166).

### Machine limits

These limits hold for every session on the Mac:

- at most 16 test games run at one time
- no new game starts while the 1-minute load is 32 or more (Max, 6 December 2026, up from 24)
- builds go through `build-slot.sh`, with 3 slots by default
- no new game starts below 100 GB of free disk, or while the lead's file `run-logs/HOLD` exists

A test that fails only under heavy load runs again alone before we treat it as a fault.

### Release approval

When every test passes, we write a test report for the release. Max reads it and approves every release himself.
