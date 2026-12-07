# Native match engine and match days on several cores: plan (issue 76, 6 December 2026)

Team N2 of the speed work. Branch `claude/native-match` from `claude/night-all` (08d0a315). Evidence:
`run-logs/native-match/` (outside the repo). Spec 0.8.0 "Speed (76)" and its Q23 (Max, 12 November 2026: independent
work on more cores with a fixed seed per task) apply.

## Goals

- A. A native engine and team selection with the same decisions as the recompiled code. Check mode
  `RECOMP_NATIVE_MATCH=check`. Proof: the 60-day end save md5 of `RECOMP_FULL_PLAY=1` equal to the base.
- B. The matches of a day on several cores. `RECOMP_MATCH_THREADS=<n>`, default 1 (the game of A). A run with n
  threads gives the same game as a run with 1 thread in the per-match seed mode.

## Facts this plan uses

- Size. The call tree of `MATCH_DAY::play_matches` 0x6b4360 holds 1,575 functions and 397,457 instructions, with 323
  indirect calls (`run-logs/native-match/callgraph.py` over the generated code of night-all). `run_match_steps`
  0x6b98c0: 1,216 functions, 307,667 instructions. `MATCH_MAN::pick_team` 0x6dbc50: 1,003 functions. Most of each
  tree is cold (news, errors, the heap). A native copy of the whole tree is not possible in one day. The native set
  is the hot part, and native code calls the recompiled function for the rest.
- The PGO profile of the bench builds (`run-logs/speed-pgo/prof/game.profdata`) comes from runs with the season
  jump, so the engine did not run. `f_007103e0` (the player turn) has a function count of 0 in it, and
  `o_006b98c0` 33,579 (quick matches only). So the PGO build compiles the full engine as cold code.
- The fixture loop. `play_matches` plays the matches that are left at the end of the day through
  `start_next_background_match` 0x6b5a70 and `step_background_match` 0x6b5ce0 (its loop from 0x6b4383). The other
  path (0x6b49db..0x6b4c28) makes the engine (operator new 0xf63b at 0x6b4a4d, constructor 0x6b7e50), asks
  `match_day_can_quick_simulate` 0x6b66a0 (0x6b4ae3), calls `init_match` 0x6b7f20 (0x6b4af2) and `run_match_steps`
  0x6b98c0 (0x6b4b11) until it gives 2, makes the match stats (0xd7a bytes, 0x6b4b30), records them (0x7293f0 on
  [0xb6b7c0], 0x6b4bf9), then frees the engine (0x6b97a0, 0x6b4c07). Results go to the fixtures later, in
  `match_day_apply_match_result` 0x6b5f00 (0x6b4ec3).
- Random numbers. `utils_random` 0x90cfc0 takes words from one pool at 0xaa2454 (pointer [0xde1f60], offset
  [0xde1f5c], C library seed [0xad6c30]). `match_numbers.c` already gives the background matches of a match day a
  second stream (pointer, offset and seed swapped in around 0x6b5a70 and 0x6b5ce0). Per-match streams use the same
  swap.
- Global state that blocks threads (`2026-12-06-parallel-day.md`): `cpu` and `fpu` are globals of `rt.c`, the SEH
  chain is at g_mem address 0, the heap lists of `heap.c` and the statics of the runtime hooks are host state, and the
  engine keeps its current object in a global: `compare_action_order` 0x6bd840 reads [0xb67a64] (0x6bd84e).

## Decision 1: B runs the matches in forked workers, on the recompiled code

Threads in one process need per-thread `cpu`, `fpu`, SEH slot, heap and hook statics in every generated function and
runtime file. Processes have all of these per worker already. So B uses `fork()`, as `fork.c` does, and does not wait
for the native engine. Native functions from A run in the workers too.

The per-match seed mode (`RECOMP_MATCH_SEEDS=1`, on by itself when `RECOMP_MATCH_THREADS` is above 1):

1. Start, in the game process, in fixture order. The wrap of `play_matches` starts every match that is left (the
   work of 0x6b5a70: squads, engine, `init_match`, team selection). Each start takes the numbers of its own stream.
   The stream of fixture k starts at a hash of the main stream state when the match day is built (as
   `match_numbers.c`), the date and k. The state of the stream after the start is kept per fixture.
2. Engine, in workers. The game process forks n workers. A worker takes the next fixture from a shared counter,
   sets the fixture's stream, runs `run_match_steps` 0x6b98c0 to the end on its own stack, and writes the bytes that
   the match changed into a shared result block. Before the next fixture it puts back every page it wrote, so each
   match starts from the same memory, whatever worker runs it. Memory that the engine takes from the heap in this
   step comes from an arena per fixture at a fixed address (fixture slot times the arena size), so the addresses do
   not depend on the worker.
3. Merge and finish, in the game process, in fixture order. It writes each match's changed bytes, then sets the
   main stream back as it was before step 2, then does the rest of 0x6b5ce0 (stats, 0x7293f0, the engine's
   destructor), then the day goes on as before.

With 1 thread, step 2 runs in one worker. Each match starts from the same memory in every case, so n threads give
the same game as 1 thread by construction. The proof is the end save md5 of 1, 2 and 8 threads.

Checks of B (`RECOMP_MATCH_THREADS_CHECK=1`): a byte that two matches change is a conflict. The check lists them with
the address. Stack bytes, the SEH slot, [0xb67a64] and the stream words are expected; any other conflict is a fault
to study (for example a counter that two matches add to). Every arena block must be free when the batch ends, else
the run stops with a report. A worker that meets an error box, an unwinding or a fatal line stops the run.

Not in step 2: team selection, the squads and the stats. They stay in the game process. If the start step is more
than a fifth of match time after this slice, a later slice moves `init_match` into step 2 with the same rules.

## Decision 2: A is native code in the hot part, checked per match

- Files: `src/recomp_rt/win/nmatch.h` (the rules), `nmatch_check.c` (switch and check), one file per original
  source file: `nmatch_eng.c` (match_eng.cpp), `nmatch_pl.c` (match_pl.cpp), `nmatch_man.c` (match_man.cpp).
  Names: `nm_XXXXXXXX` for a native function, `nmc_XXXXXXXX` to call one. N1 has `native.h` with `n_` and `c_`; these
  names do not meet it.
- Calling rule (the same as N1's): `RET nm_XXXXXXXX(uint32_t sp, uint32_t ra, uint32_t ecx, args...)`. sp is the
  esp at entry as the original has it, ra the return address. Calls to recompiled code go through `nmx_call(f, sp,
  ra, ecx, k, args)` with the sp and ra of the original, so the callee's stack bytes land where the original puts
  them. x87 work in double in the original's order; `_ftol` 0x945640 truncates. Every `utils_random` 0x90cfc0 call
  goes to the recompiled function (it is N1's), in the same order with the same argument.
- Switch: `RECOMP_NATIVE_MATCH=off|on|check`, off by default. `RECOMP_NATIVE_MATCH_ONLY` and `_SKIP` take address
  lists. Roots are the entries from recompiled code: `run_match_steps` 0x6b98c0, `init_match` 0x6b7f20 and
  `pick_team` 0x6dbc50. In check mode each root call forks a child that runs the recompiled function. The parent runs
  the native one. The check compares every byte written outside the stack, the random calls in order, eax and the
  kept registers. Leftover stack bytes below esp are counted and listed; the parent then takes the child's state, so
  a check run plays the recompiled game. `RECOMP_NATIVE_MATCH_EVERY=<n>` checks one root call in n.
- Order of work (by the full-play profile of `2026-12-05-full-play.md`): the action order (0x6bd760, the qsort
  0x945333 with `compare_action_order` 0x6bd840), `update_offside_lines` 0x6c3aa0 with `get_position` 0x717410, then
  `find_best_pass_receiver` 0x6c6a30, the player turn 0x7103e0 (`decide_ball_action` 0x7109f0, the off-ball moves
  0x714d40 and 0x713fc0), `compute_side_phase_strengths` 0x6c0c60, `quick_simulate_match` 0x6beeb0, and team
  selection (`pick_team` 0x6dbc50, 0x6e2000, `match_man_score_player_for_role` 0x6e2f20). Leftover stack bytes: the
  memo of 0x6e2f20 changed the save through them (`2026-12-05-team-selection-speed.md`), so the native copies write
  the stack words that the original writes below esp where a later reader needs them, or the slice says which
  bytes differ and why.
- A step that gains under 5 % of a full-play run is kept only when a later step needs it.

## Decision 3: a PGO profile with the full engine

A same-game step: profile runs with `RECOMP_FULL_PLAY=1` merged with the profile of the bench, so the engine is not
cold code. Proof: the same end save (PGO changes no semantics). This slice also gives the base of every other
measure, as the native slices change the code that PGO sees.

## Measures

- Full play: `bench.py <name> <program> run-logs/0.8.0-joint/s2001-leg0.sav 60 RECOMP_FULL_PLAY=1`, the PGO build
  (`-DRECOMP_PGO=<profdata> -DRECOMP_OPT=-O2`), cycles from `/usr/bin/time -l`, the base of `claude/night-all` run at
  the same time.
- End: a full-play season alone at `RECOMP_MATCH_THREADS=1` and at 8, and a full-play fan-out of 2018 to 2025 with
  `RECOMP_CHECKS=1`.

## Slices and helpers

Each helper (opus) works in its own worktree on a branch from `claude/native-match`, with the speed brief and this plan.
Game threads: at most 6 for N2 in all, taken through `run-logs/native-match/game-slot.sh` (a game with n workers
takes n slots). No new game at a 1-minute load of 24 or more or while `run-logs/HOLD` exists. N1 has first call.

| Slice | Branch | Work | Proof |
|---|---|---|---|
| P | `claude/nm-pgo` | PGO profile with full play | same end save, cycles |
| B1 | `claude/nm-par` | per-match seeds, workers, merge, checks | 1, 2 and 8 threads same md5; conflict list |
| A1 | `claude/nm-core` | `nmatch.h`, check mode, action order, offside lines, get_position | check over 60 days |
| A2 | `claude/nm-pass` | `find_best_pass_receiver` 0x6c6a30 and callees | check over 60 days |
| A3 | `claude/nm-turn` | player turn 0x7103e0 subtree | check over 60 days |
| A4 | `claude/nm-teamsel` | `pick_team` 0x6dbc50, 0x6e2000, 0x6e2f20 | check over 60 days, end save |

A2 to A4 write against the rules above and take A1's files when A1 merges. The lead reviews and merges each slice,
measures it against the base, and notes it to the main session.

## Not done in this plan

- No change to N1's functions (the shortlist set, `utils_random` 0x90cfc0) or N3's (0x5ce2d0, 0x4c7ac0).
- No thread-local `cpu` and `fpu` in the generated code.
- The human's watched match keeps its screens and the main path.

## Results of the first merge (6 December, 23:00)

The branch holds v0.8.1 main, N1's framework (6658698f3), B1 (`match_par.c`), the PGO doc and A1 to A4. N2 uses N1's
framework (`native.h`, `RECOMP_NATIVE`), not the `nmatch.h` of this plan (coordinator, 6 December). The slice docs
are `2026-12-06-nm-pgo.md`, `nm-par.md`, `nm-core.md`, `nm-pass.md`, `nm-turn.md` and `nm-teamsel.md`.

Not a proof: these runs went through a time wrapper script (`run-logs/native-match/bin/*/timed`), and the program looks for its rules table next to argv[0], so they played with no rules table (stderr: "rules table: none"). Their md5s compare runs of that game with each other only. The proofs with the table are in the section "0.8.2 merge candidate".

60 days, full play, PGO profile `run-logs/native-match/pgo/mix.profdata`. The Mac had a load of 30 to 68, so the
seconds are rough. Evidence: `run-logs/native-match/bench/r1-*.out` and `run-logs/speed-bench/nm-r1-*`.

| Run | End save md5 | Wall s | Cycles x 10^12 |
|---|---|---|---|
| main and N1, switch off (`nm-base2`) | 4b449092... | 943 | 1.428 |
| this branch, switch off | 4b449092... | 975 | 1.487 |
| `RECOMP_NATIVE=on`, ONLY the 18 N2 functions | 4b449092... | 802 | 1.311 |
| `RECOMP_NATIVE=on`, ONLY N1's 55 functions | 4d60a9ad... | 741 | 1.214 |
| `RECOMP_NATIVE=on`, all | 4d60a9ad... | 817 | 1.199 |
| `RECOMP_MATCH_SEEDS=1`, 1 worker | ec200fb4... | 1,628 | |
| `RECOMP_MATCH_THREADS=4` | ec200fb4... | 545 | |
| seed mode, 1 worker, N2 native on | ec200fb4... | 710 | |

- The 18 N2 functions give the same game. N1's set at 6658698f3 does not (reported to N1).
- The seed mode gives one game at 1 and 4 workers, and with native code.
- With the switch off the branch retires 2.7 % more instructions than main and N1. The cause is likely the wraps of
  the hot N2 functions (0x717410 has 1.8 billion calls in 60 days), which test the switch at each call.
- Per function the native gains are small: A1 about 5 %, A2 1.6 %, A3 0, A4 1 to 1.5 %. Most engine time is memory
  work, which native code does not remove. The next steps are B2 (team selection in the workers) and A5 (machine
  translation of the whole engine subtree, so that the copies call each other directly).

## 0.8.2 merge candidate (7 December)

Branch `claude/native-082`: `claude/release-0.8.2` (4ebe003dd, then ac5854d23) with N1's native transfer search
(149a3f443), N2's 18 engine and team selection functions (A1 to A4) and B1 (`match_par.c`). Not in it: A5 (the
generated engine tree, about 2 %), B2 and every N3 function (coordinator, 7 December).

Changes for the release:

- Native code is on by default: `RECOMP_NATIVE` unset runs the native code, `RECOMP_NATIVE=off` the recompiled code
  (`native_check.c`). The unit test `qsort6` sets `RECOMP_NATIVE=off`, as it checks the hot copies of `hot_loops.c`
  against the recompiled code.
- 21 functions of N1's set are held back by default (`native_held` in `native_check.c`): 0x69d1b0, 0x69fc60,
  0x6e6340, 0x6e86d0, 0x8cca10, 0x8c7560, 0x8c5cf0, 0x8c5e40, 0x5408c0, 0x5407e0, 0x53d980, 0x53d740, 0x544590,
  0x544410, 0x544520, 0x53ca90, 0x53b900, 0x5409b0, 0x4cf5a0, 0x4cf5f0, 0x600a50. `RECOMP_NATIVE_ONLY` or
  `RECOMP_NATIVE_SKIP` replaces the list.
- The PGO profile of the Mac build: `run-logs/native-match/pgo/n082.profdata`, trained on this branch with native on.

### The fault of the held functions (for the 0.8.3 work on `claude/native-shortlist`)

Symptom: a continuous full-play season from `run-logs/0.8.0-joint/s2001-leg0.sav` (365 days, `RECOMP_FULL_PLAY=1`,
`RECOMP_CHECKS=1`, rules table loaded) ends with save md5 436dfac7... with all native code on, and 38e452f3... with
the recompiled code. Both are repeatable (two runs each). No box and no failed check in either.

- The same days in segments through a save and a load (60 days, then 150, then 155) give one md5 per segment for
  off, all on and N2 only (86bc6899..., d1066983..., 11090d5d...). So the cause is state that a save and a load reset:
  host state, heap layout or leftover bytes outside the saved objects.
- N2's 18 functions alone: 38e452f3... (equal). N1's 61 alone: 436dfac7....
- N1's set in thirds: the shortlist functions (0x83a730..0x84b230) alone and the rest (0x600e90..0x90cfc0, with
  utils_random) alone are equal. The middle third (the 21 above) gives 7e3dd85f....
- The 21 in groups of 6, 6, 6 and 3: each group alone is equal. The first two groups together (0x69d1b0, 0x69fc60,
  0x6e6340, 0x6e86d0, 0x8cca10, 0x8c7560, 0x8c5cf0, 0x8c5e40, 0x5408c0, 0x5407e0, 0x53d980, 0x53d740) give
  436dfac7..., the all-on md5. The last two groups together are equal.
- So the fault needs at least one function of 0x69d1b0..0x8c7560 and one of 0x8c5cf0..0x53d740 native at the same
  time, probably a native caller that calls a native callee directly (`c_`) and leaves a word other than the
  original does, which only a later read of leftover memory sees. I don't know which pair.

Evidence: `run-logs/native-match/e082/` (season-*, b150-*, c155-*) and `run-logs/native-match/n1-part-*`,
`n1-ab-*` (the address groups).

### Fault F371: the native utils_random and the draw guard's hook

The first fan-out of the candidate (a183bfe97) stopped in leg 2019 after 240 s with code 87: "recomp: native:
0x90cfc0: the random hook is set". The Champions League draw guard (`season_uefa_qual.c`) sets `win_random_hook`
around the draw 0x585290, and `n_0090cfc0` (`native_utils.c`) stops on a set hook. The fix is in the wrap of
`user32.c` (339c3c2a9): while the hook is set, the wrap calls the recompiled `o_0090cfc0`, then the hook. The ctest
`random_hook` (`random_hook_test.c`) calls the wrap with the hook set and native code on. It fails with the wrap of
a183bfe97 (the program stops with the line above, `run-logs/native-match/random-hook-red.txt`) and passes at
339c3c2a9. Row F371 of `docs/faults/faults.tsv`.

Audit of the 0.8.2 native set for hooks and guard state (grep of `native_*.c`, `nmatch_*.c`, `nteamsel_*.c` and the
generated `nmatch_pass.c` for hooks, `getenv`, rule and option reads, and `native_fatal`):

- `n_0090cfc0` reads `win_random_hook`: the only native function that reads a guard's hook. Fixed above for calls from
  recompiled code. A native caller (`c_0090cfc0`) still stops on a set hook. The hook is set only inside the draw
  0x585290, which calls no native function.
- No native function reads `getenv`, a rule option or an original-faults switch. The turbo and tier A wraps read
  `[ebp + 8]` and the row count `E + 0x8c` (`native_fill.c` writes both), and `native_check.c` turns native code off
  under `RECOMP_TURBO` and `RECOMP_TIER_A`.
- Every native function stops (code 87) when an unwinding (`rt_unwinding`, a longjmp or a jump to an exception
  continuation of the original) passes a native frame. A runtime guard that resumes an older frame of the original
  from inside a callee of native code would stop there. No run of the proofs met it.
- Other stops are the original's own error paths (no price 0x84b0eb, no open slots 0x83b7e1, divide errors 0x83fef9
  and 0x8400bc, bad jumps, a failed malloc or realloc, a pow result 0x94bcb9, `is_player_shortlisted` 0x7f74a3 and
  0x7f7534, exit at 0x71599a) where the original shows a box or ends.

### Proofs of the candidate (7 December)

Build of 339c3c2a9 (the game code of the head; later commits change only test code and docs), `-O2` with
`run-logs/native-match/pgo/n082.profdata`, ctest 236/236 at 78972be75. Every run loaded the rules table (7106 rows)
and played from `run-logs/0.8.0-joint/s2001-leg0.sav` with `RECOMP_FULL_PLAY=1`. Evidence: `run-logs/native-match/h082/`
and `g082/`.

| Run | md5 of the end save | Result |
|---|---|---|
| 60 days, default (native on) | 86bc6899455384c144ceb5f61b3aa601 | equal |
| 60 days, `RECOMP_NATIVE=off` | 86bc6899455384c144ceb5f61b3aa601 | |
| Season, default, checks, two runs | 38e452f3f346eca95fefb6f75d8f29a3 | equal to off (season off: 38e452f3, two runs on a183bfe97) |
| Season, seed mode, 1 worker, checks | 7def924c5459e050a0de8a9bae3c2062 | equal |
| Season, seed mode, 8 workers, checks | 7def924c5459e050a0de8a9bae3c2062 | |
| Fan-out 2018 to 2025, default, checks | | PASS: 8 legs ok, no box, no failed check |

The 60-day pair, run at the same time (load about 3 to 8): off 319.3 s wall, 294.4 s user, 1.249 x 10^12 cycles;
default 267.5 s wall, 242.6 s user, 1.034 x 10^12 cycles (17.2 % fewer cycles). Seed mode seasons: the engine took
550.6 s of wall time at 1 worker and 93.0 s at 8; the seasons took 1,672 s and 1,264 s.
