# Native shortlist fill (issue 76, slice N-fill, 6 December 2026)

Plan: `docs/research/2026-12-06-native-shortlist-plan.md`. Code: `src/recomp_rt/win/native_fill.c`.

## Method

Each function was translated from the listing of its generated C (`build-pgo/recomp/gen`), instruction by
instruction, with the patches of the build tools kept: the loan rules of `rule_loans.py` (0x83fdca, 0x83fde4,
0x843a54), the inflation patches of `inflation.py` (0x83fc13, 0x83fc4c, 0x8403e1..0x840443, 0x840cd2) and the two
prefetch hooks at 0x83fa25 and 0x83fa28 (`rt_shortlist_prefetch`, `rt_future_flag_prefetch`, which read the row count
at [esp + 0x8c]; the native code writes that word once per position list).

A script over the listing (`run-logs/native-shortlist/fill/tools/stackflow.py`, outside the repo) followed esp
through 0x83f3a0, listed the stack slots that a path can read before the function writes them, the slots whose
address goes to a callee, and the sp and return address of each of the 119 calls. Three slots can be read before a
write on some path: [esp + 0x2c] (the out of 0x840d80), [esp + 0x44] and [esp + 0x7c] (the out of 0x84b6f0). The
native code starts these three from the frame's bytes. [esp + 0x48] is written as a byte at 0x840803..0x840878 and
read as a word at 0x84087c (the argument of 0x864550 and 0x5968d0): its upper bytes are the stand-in manager of
0x600e90 from 0x83f613, and the native code keeps them.

Arguments that the original builds from registers with stale upper bytes are passed with the same bytes where the
native code knows them (0x846920 at 0x840668 and 0x8408b4, 0x844780 at 0x840682, 0x6e6340 at 0x83f833, 0x84af00 at
0x8405a2). Where the upper bytes come from a register that a native callee does not define (0x846920 at 0x8408e5 and
0x840c37, 0x843d97; 0x69d1b0 at 0x840127; 0x84b230 at 0x83f68c; 0x83bd00 at 0x83f8c2), the callee reads only the
low byte or word (checked in each callee: `mov al, byte [ebp + 0x14]`, `movsx eax, byte [esp + 0xb8]`, `movsx eax,
word [esp + 4]`; 0x84b230 never reads its second argument), so only stack bytes below esp differ.

## Functions

| Function | Instructions | Native |
|---|---|---|
| fill_shortlist_slot 0x83f3a0 | 2048 | yes |
| shortlist_position_mask_to_index 0x83bd00 | 92 | yes (through the turbo wrapper) |
| shortlist_manager_max_fee_for_squad_status 0x84b230 | 69 | yes (through the inflation wrapper) |
| add_shortlist_entry 0x8423f0 | 256 | yes; a failed malloc or realloc stops the program |
| club_wants_player 0x843800 | 505 | yes |

## Checks

Save s2001-leg0.sav, evidence in `run-logs/native-shortlist/fill/` and `runs/fill-*` (outside the repo).

- 0x83bd00, 0x84b230, 0x8423f0 (`RECOMP_NATIVE=check`, 2 days): 184,914, 1,133 and 442 root calls equal; end save
  md5 66b2ad03 as the base. 0x843800 had no call in these 2 days and is not checked yet.
- 0x83f3a0 (check, every call): the first 33 root calls are equal (193,223 random calls). Call 34 (game day 194 of 2002)
  stops at 0x7001a2dc, slot +0x13 of another slot of the club, which update_staff_status 0x843e10 (event 3, called
  at 0x83f968) writes. A pass-through build, whose n_0083f3a0 only runs the recompiled o_0083f3a0, stops at the same
  call and byte, so the difference is between the forked child and the parent, not in the native code. Not solved:
  the pump of the window (RECOMP_WORK_PUMP=0), the hot copies (RECOMP_HOT=original) and the file offsets are not
  the cause.
- Without the fork: two 60-day runs with `RECOMP_NATIVE=on`, one with the pass-through (end save md5 42efe9e7, the
  base) and one with all five functions native, logged each of the 31,396 calls of 0x83f3a0 (game day, slot, club,
  excluded staff, eax, slot +0xf, +0x13, +0x24, the random pool pointer and offset 0xde1f60, 0xde1f5c and the C
  library seed 0xad6c30 after the call). The two logs are equal.
- The end save of the native run differs from the base (4fd54c4e against 42efe9e7, the same in two runs). The
  decisions of 0x83f3a0 and the random stream are the same, so the difference comes from bytes that later code
  reads but that no decision of the fill writes: the stack bytes below esp that the native code leaves other
  (counted by the check as leftovers, up to 1,064 bytes below the entry esp).

The check of the random stream needed a change in user32.c: the wrapper of 0x90cfc0 logged a random call only in
the child, so a root that calls the recompiled 0x90cfc0 (0x90cfc0 not in RECOMP_NATIVE_ONLY) showed 0 random calls
in the parent. The wrapper now also logs in the parent when 0x90cfc0 is not native.

## Cycles

60 days from s2001-leg0.sav, `RECOMP_NATIVE=on RECOMP_NATIVE_ONLY=83f3a0,83bd00,84b230,8423f0,843800` against
bin-base, each pair run at the same time (load 25 to 45):

| Pair | Native | Base |
|---|---|---|
| 1 | 860.9 G | 821.5 G |
| 2 | 868.4 G | 831.3 G |
| 3 (fill marked hot, not kept) | 863.4 G | 822.3 G |

The slice alone takes about 5 % more cycles than the base. Its callees all stay recompiled and are reached through
nx_call, so this slice removes only the emulation of the fill's own 2,048 instructions; the native file also has no
profile for PGO. Against the pass-through build in the same mode (the native framework on, the fill recompiled),
the native fill took 849.6 G against 866.9 G. The gain comes when the callees of the other slices are native.

## Leftover stack bytes

The frame of 0x83f3a0 (0x114 bytes below the aligned ebp) and the argument words of its calls are not written as
the original writes them: the native code keeps its locals in C. The check counts these bytes as leftovers.

## Round 2: the stack image (merged with claude/native-shortlist at 3676be182)

The three functions with a frame (0x83f3a0, 0x8423f0, 0x843800) now write the original's stack image: the pushes
of the prologue (ebp, the SEH record with fs:[0] pointing at it during the body, ebx, esi, edi), every store to a
local, the return address and arguments of each call (also of the calls to native functions), the words of each
_ftol call (crt.c ftol_host), and ebx, esi, edi and ebp at each call as the original has them, so that each callee
pushes the same words. ecx is passed as the original has it where it is known; after a native callee it is not known
(no native function gives its ecx), so the word that utils_random pushes can differ there.

Results, 60 days from s2001-leg0.sav in one build:

| Run | End save md5 | Cycles |
|---|---|---|
| native off | 42efe9e7 | 880.8 G |
| the five fill functions native (`RECOMP_NATIVE_ONLY`) | 42efe9e7 | 867.0 G |
| all 55 functions native | edbaaf5c | 771.7 G |
| all native but the fill slice (`RECOMP_NATIVE_SKIP`) | edbaaf5c | 769.3 G |

The fill slice keeps the end save of the native-off game. The all-native save differs with and without the fill
slice, so that difference comes from another slice. The check of 0x83f3a0 over 10 days: 5,354 of 5,354 root calls
equal, 22,055,078 random calls, 7 calls with 20 leftover bytes (esp -639 to -633).

All callees of the fill outside the native set (0x85fa00, bsearch, 0x8d0040, 0x4d0c60, 0x4d42d0, 0x4d1600, 0x8ce990,
0x754740, 0x864550, 0x5968d0, 0x7875e0, 0x587220, 0x669340, 0x85e410) still run recompiled through nx_call; the
callees in the set go to the native code directly.

The 60-day check of the five functions (every root call) ran 2 hours, the limit of bench.py, and reached game day
222 of 2002 (about 29 days) with no difference; the check stops at the first difference, so all calls up to there
were equal.

## Round 3: speed (merged with claude/native-shortlist at 0ab01ffe2)

The bridged callees of the fill, timed in a 10-day all-native run (calls, wall time of the call with its subtree):

| Callee | Calls | ms | Owner |
|---|---|---|---|
| 0x85fa00 days to the contract end | 53,778,759 | 1,753 | leaves |
| 0x8d0040 TRANSFER_MANAGER buy check | 1,656,447 | 562 | fill |
| 0x4d1600 asking price | 207,289 | 286 | N3 |
| qsort 0x945333 (from 0x8423f0) | 4,532 | 193 | fill (crt.c host sort) |
| bsearch 0x946464 | 857,342 | 132 | fill (bsearch6.c host) |
| 0x8ce990 | 145,526 | 38 | N3 |
| 0x669340, 0x85e410, 0x864550, 0x5968d0, 0x7875e0, 0x754740 | 9 to 5,902 | under 1.2 each | fill |
| 0x4d0c60, 0x4d42d0, 0x587220 | 0 | 0 | fill |

The fill's own cold callees are left recompiled. 0x8d0040 (0.8 % of the run) has virtual calls into the transfer
window objects and message texts; it is the one warm callee left. qsort and bsearch already run as host code.

A sample of 30 s puts n_0083f3a0 first by own time (2,165 samples), with rt_shortlist_prefetch 442. The prefetch
matters: 10 days all native took 157.4 G cycles with it and 260.0 G with RECOMP_PREFETCH=off. Other distances
(8,16 and 6,24) gave no gain over 4,8.

The native code keeps g_mem in a local in each function: the build has no strict aliasing, so the compiler loaded
g_mem again after each store. 10 days all native: 173.1 G against 177.4 G, same end save.

60 days in one build (bin-fill-8): all native 823.3 G cycles, md5 42efe9e7; native off 965.5 G, md5 42efe9e7
(-14.7 %, at a load of about 30). The check of the fill slice over 10 days: 0x83f3a0 5,354 of 5,354 calls equal,
0x8423f0 190 of 190, 0x83bd00 417,871 checked (the check rate), all equal.
