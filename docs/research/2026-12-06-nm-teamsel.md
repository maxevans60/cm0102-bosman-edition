# Native team selection (issue 76, slice A4, 6 December 2026)

Slice A4 of the native match plan (`2026-12-06-native-match-plan.md`, Decision 2). Branch `claude/nm-teamsel`.
Evidence: `run-logs/native-match/teamsel/` (outside the repo).

## What is hot

`sample` of a full-play day (level 1, turbo off, October 2002, `run-logs/speed-fullplay/fp1-60-sample.txt`, the
subtree tool of A3): `MATCH_MAN::pick_team` 0x6dbc50 takes 8.6% of the main thread. Inside it:

| Function | Inclusive | Self |
|---|---|---|
| match_man_assign_players_to_positions 0x6e2000 | 7.1% | 0.2% |
| match_man_score_player_for_role 0x6e2f20 | 7.5% | 3.1% |
| _ftol 0x945640 (most calls from 0x6e2f20) | 0.9% | 0.9% |
| PlayerStats::get_stat 0x7c1e30 (N3's set) | 1.1% | 0.3% |
| match_man_judge_player_ability 0x6e86d0 (N1's set) | 0.8% | 0.3% |
| formation_get_position_mask 0x5b7d20 | 0.4% | 0.4% |
| Injury::get_condition 0x62c590 | 0.3% | 0.1% |
| pick_team 0x6dbc50 | 8.6% | 0.0% |

So the work is in 0x6e2f20 (its body and the 71 calls of _ftol in it) and in its callees. pick_team itself has no
self time. Its wrappers (`season_pick_rotation.c`, the duty test at the return addresses 0x6dc7b6, 0x6dc7d5 and
0x6dcbce) change the game, so a native pick_team would have to repeat them. This slice leaves pick_team in the
recompiled code.

## The method: native code from the generated code

0x6e2f20 is 3,784 instructions (0x6e2f20..0x6e62d7, with three jump tables at 0x6e4f53, 0x6e5c1f and 0x6e5e4a)
and 114 calls. The rule of the plan asks for the same stack words below esp. The memo of track G changed the save
through these bytes (`2026-12-05-team-selection-speed.md`), and the callees push the registers of 0x6e2f20, so the
native code must keep every register of the original at each call.

A hand copy at that level is the recompiled code again. So `tools/recomp/native_from_gen.py` writes the native
function from the generated C of the recompiled one, and changes only what costs time without a change of
behaviour:

- x87. The generated code keeps the x87 registers in the global `fpu` (each `fpush`, `ST(i)` and `fpop` is a load
  or store with an index). The script follows the jumps and finds the depth of the x87 stack at each instruction
  (it stops if two paths meet at other depths). Each register is then a local double `x<depth>`. The locals start
  from the physical registers and go back to them, with the top and the status word, before each call and at the
  return. So the x87 state after the function is the original's, stale registers too.
- _ftol 0x945640. Each of the 71 calls is inline, with the stack words of `ftol_host` in `crt.c` (the return
  address, ebp, the two control words, the 64-bit integer), eax and edx.
- Calls into the native set (`native_set.h`) go through `c_XXXXXXXX`, so N1's and N3's native callees run
  directly when they merge (0x4cf5a0, 0x4cf5f0, 0x5407e0, 0x62ed70, 0x6e86d0, 0x7c1e30 and others).
- The entry and the return follow the calling rule of `native.h`. An unwinding through a call stops the program.

The integer code stays instruction by instruction, so the writes, the registers and the stack bytes are the
original's by construction. The compiler folds the flags as in the generated code.

Files:

- `src/recomp_rt/win/nteamsel_6e2f20.c`, `nteamsel_6e2000.c`: written by the script (`native_from_gen.py <fn_*.c>
  <address> 15 <out> 7c1e30`; 0x7c1e30 leaves its float result on the x87 stack).
- `native.h`: the NFN macros take up to 15 arguments. `native_stubs.py` reads two-digit counts.
- `native_set.h`: 0x6e2000 (column 1: `call_up_news.c` wraps it with the test switch of O260 A15 and the memo
  scope) and 0x6e2f20 (column 2: `teamsel.c` wraps it, but its memo and cheap score run only at test turbo 4,
  and native mode is off at any turbo level).
- `teamsel.c` and `call_up_news.c` call `NATIVE_OR` where they called the recompiled body.

## Proof

All runs: `bench.py` from `run-logs/0.8.0-joint/s2001-leg0.sav`, 60 days, the PGO build of this branch (mix
profile, -O2). Bench folders `run-logs/speed-bench/nm-teamsel-*`.

| Run | Switches | Result |
|---|---|---|
| chkB | `RECOMP_FULL_PLAY=1 RECOMP_NATIVE=check RECOMP_NATIVE_ONLY=6e2f20 RECOMP_NATIVE_EVERY=2000` | 54,367 of 108,732,817 root calls of 0x6e2f20 checked equal, no leftover stack byte, ecx and edx equal; end 188f875c... |
| chkC | `RECOMP_FULL_PLAY=1 RECOMP_NATIVE=check RECOMP_NATIVE_ONLY=6e2f20,6e2000 RECOMP_NATIVE_EVERY=200` | 753 of 164,242 roots of 0x6e2000 and 83,209 of 16,641,694 roots of 0x6e2f20 (the calls from outside 0x6e2000) equal, no leftover stack byte; end 188f875c... |
| chkA13 | `RECOMP_NATIVE_ONLY=6e2000 RECOMP_NATIVE_EVERY=20` | 5,958 roots equal, then a stop at root 132,381 (day 241 of 2002, memory 0x7001a2dc) |
| ctlA13 | the same with `RECOMP_NATIVE_CONTROL=1` | the same stop: see "The open fault of the check" |
| on1 / off1 | `RECOMP_FULL_PLAY=1`, `RECOMP_NATIVE=on RECOMP_NATIVE_ONLY=6e2f20,6e2000` / off | both 188f875c0e4338d1a702e093385fd30c |
| on-nofp / off-nofp | no full play, on / off | both 42efe9e78531f6f6548bdc9c0c09d81d |
| on2 | full play, on, the head of the branch | 188f875c0e4338d1a702e093385fd30c (off2: the same) |

188f875c... is also the end save of the switch-off base of slice A1 (`nm-core-off1`).

The check counts no leftover stack byte below esp in any checked root. So the native functions leave the stack
as the original does, and the reader of the bytes that the memo of track G changed sees the same bytes.

## The open fault of the check

The check forks a child that runs the recompiled function. The parent and the child share host state outside
g_mem. This slice found and fixed two parts of it in the check (`native_check.c`, `files.c`, `user32.c`):

- Files. At root 132,361 of 0x6e2000 (from select_euro_registered_players 0x85aae0, return address 0x85acda) the
  code appends 48 bytes to a file and keeps the file position in game memory (0x757b2705, 0x3ae0c0 against
  0x3ae0f0). The child's write moved the end of the shared file. Now the child notes the size of each file before
  its first write, and the parent cuts the file back and puts back the offsets of the open and kept handles before
  its own run. The parent now waits for the child before its native run.
- Random calls. With `RECOMP_NATIVE_ONLY` without 90cfc0 the parent logged no random call of the recompiled
  utils_random, so a root with random calls stopped at the count. `user32.c` now logs them in the parent too.

One stop is still open: root 132,381 of 0x6e2000, day 241 of 2002, memory 0x7001a2dc (0x17 in the parent, 0xff
in the child). `RECOMP_NATIVE_CONTROL=1` (new: the parent runs the recompiled function too) stops at the same
place with the same bytes, with and without `RECOMP_KEEP_FILES=0`. So the cause is host state that the two
processes share, not the native code. I don't know which state it is. The on runs give the end save of the
switch-off runs, with and without full play.

## Measures

Cycles: `time -l` of bench.py counts the Python process only, so the table gives user seconds of the whole run.
Each pair ran at the same time.

| Pair, 60 days | Native on | Switch off | Gain |
|---|---|---|---|
| full play (on1, off1) | 503.9 s | 509.2 s | 1.0% |
| full play, head (on2, off2) | 425.9 s | 432.2 s | 1.5% (off2 started a minute later) |

The gain is small. The native functions remove the x87 traffic, the _ftol calls and the dispatch of calls, but
the integer code of 0x6e2f20 stays as the recompiler wrote it, and most of the time of team selection is in that
code and in the callees (`sample`: 3.1% self in 0x6e2f20 against 7.5% inclusive). The callees of N1's and N3's
sets (0x4cf5a0, 0x4cf5f0, 0x5407e0, 0x62ed70, 0x6e86d0, 0x7c1e30) run natively through `c_` when their branches
merge.

The memo of track G skipped 52% of the calls of 0x6e2f20 inside a pick, but changed the save through the stack
bytes below esp. A memo that is the same game would have to write the bytes that each skipped call and its
callees write. The native 0x6e2f20 writes its own bytes, but its recompiled callees write theirs, so a memo needs
the callees native too, or the reader of the bytes.

## Not done

- pick_team 0x6dbc50: no self time, and its runtime wrappers decide by return addresses inside it.
- The small getters 0x5b7d20, 0x62c590 (wrapped by `columns.c`) and 0x7c1950: under 0.5% each.
- The reader of the stack bytes that the memo changed. The native code writes the same bytes (the check counts no
  leftover byte), so no reader sees a difference.
