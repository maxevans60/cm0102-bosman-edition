# Native AI transfer search: slice N-select (issue 76, 6 December 2026)

Plan: `2026-12-06-native-shortlist-plan.md`. Branch claude/native-select. Code: `src/recomp_rt/win/native_select.c`.
Evidence: `run-logs/native-shortlist/runs/sel-*` (outside the repo).

## Functions

- match_man_score_player_for_selection 0x6e6340, cdecl (staff, mask, flags, club, a5, viewer), 2706 instructions.
  The team selection and the transfer search call it (about 450,000 calls a game day in the test save).
- Injury::get_fatigue 0x62c3d0, thiscall (staff index), ret 4. A pure leaf that 0x6e6340 calls up to 7 times. It
  joins the native set (`native_set.h`).

The other callees stay recompiled (`nx_call`) or go through `c_` when they are in the set: 0x62c590, 0x4cf5f0,
0x4cf5a0, 0x5407e0, 0x5b7d20, 0x54c8e0, 0x7c1e30 (float result), 0x7c1950, 0x6e86d0, 0x62ed70, 0x7c6830, 0x54cdb0,
0x5444a0, 0x547d30, 0x547d60, 0x547840, 0x547810, 0x8c7260 and 0x8c7560. The injury lookup 0x62ed70 (it calls
0x62c680, which can append to injury_history.tmp and calls utils_random) is called exactly where the original calls
it.

## Method

Each instruction of the generated C was read and translated. Points that the checks found:

- 0x6e639d: the condition 0x62c590 is read when flags & 0x800 is clear or flags & 0x210000 is set.
- 0x6e72d3: the third argument of 0x7c6830 is the nation pointer with its low byte replaced by the nation's +0x77
  byte (`mov al, [eax + 0x77]`), not the pointer.
- The file has `#pragma STDC FP_CONTRACT OFF`. Clang on arm64 fuses `a * b - c` into one multiply-add by default.
  The x87 rounds each operation, so a fused result can cross an integer step of `_ftol` (seen at 0x6e705c).
- The function writes its own argument slots (a1, a2, a4, a5 and a6; a5 is an int at some times and a float32 at
  others). The native code keeps a mirror of each slot and writes the five slots at each return.
- The frame bytes. With only the decisions native, the 60-day end save differed from the base. The native code now
  leaves the bytes the original leaves: the four saved registers, every local of B + 0x11 .. 0x5c in its last
  written value (the temporaries B + 0x48 .. 0x5c only where the path wrote them), and below B the 20 bytes of each
  `_ftol` call (return address, ebp, both control words, the 64-bit result; as `ftol_host` in crt.c). n_0062c3d0
  writes its return address and argument as the original caller does. The end save then equals the base.

## Checks

All runs: s2001-leg0.sav, PGO build, `RECOMP_NATIVE_ONLY=6e6340,62c3d0,90cfc0`. utils_random 0x90cfc0 must be in
the list: with it outside, a utils_random call from a recompiled callee in the parent (native) side is not logged
(user32.c logs only in the child), and the check stops on the count of random calls.

| Run | Days | Every | Result |
|---|---|---|---|
| sel-d4 (0x62c3d0 every call) | 2 | 1 | 0x62c3d0: 397,903 of 397,903 equal |
| sel-e2 | 2 | 20 | 0x6e6340: 27,798 equal, then a difference at call 555,961 (see below) |
| sel-k10 | 10 | 200 | 0x6e6340: 21,325 equal, 0x62c3d0: 12,798 equal, then a difference at call 4,265,001 (see below) |
| sel-ctl1 (control) | 2 | 20 | the same difference at call 555,961 |
| sel-ctlk (control) | 10 | 200 | the same difference at call 4,265,001 |

Both differences are one heap byte: call 555,961 (day 194 of 2002) at 0x7582031f (0x80 against 0xb0), call
4,265,001 (day 199) at 0x7001a2dc (0xff against 0x14). The control runs put the recompiled function itself in the
native slot (a temporary build, `SEL_CONTROL=1`, not committed): they stop at the same call with the same byte. So the
differences come from the check mode, not from the native code. My guess at the cause: the call reaches 0x62ed70,
whose callee 0x62c680 can append to injury_history.tmp, and the parent and the child of a check run at the same time
against one file system. One run with slower native code (trace prints) passed call 555,961, which fits a race. I
have not proved it.

## Cycles (60 days, run at the same time)

| Build | Cycles | End save md5 |
|---|---|---|
| bin-base (native off) | 834,708,013,604 | 42efe9e78531f6f6548bdc9c0c09d81d |
| this branch, RECOMP_NATIVE=on (ONLY=6e6340,62c3d0) | 890,505,299,790 | 42efe9e78531f6f6548bdc9c0c09d81d |
| this branch, native off | 892,448,491,404 | 42efe9e78531f6f6548bdc9c0c09d81d |
| this branch, RECOMP_NATIVE=on (pair with the line above) | 882,059,219,350 | 42efe9e78531f6f6548bdc9c0c09d81d |

The same build gains 1.2% with the slice on. A build of a helper branch is 5 to 8% slower than bin-base with the
native code off (the N-job, N-join and N-fill runs show the same), so the comparison against bin-base mixes in that
build difference.

## Leftover stack bytes

After the frame write, the check counts leftover bytes only from esp - 1195 to esp - 101, in the frames of the
recompiled callees (sel-k10: 21,325 calls, 639,600 bytes). Before the frame write they reached esp - 1. I don't know
which callee frame bytes differ or why. The 60-day end save is the same as the base with them.

## Round 3 (merge of claude/native-shortlist 0ab01ffe2)

New native functions (all in `native_select.c`, rows in `native_set.h`):

| Function | Kind | Paths left to the recompiled body |
|---|---|---|
| PlayerStats::get_stat 0x7c1e30 | thiscall, 4 words, st0 | null player (a box) |
| player_stats_get_record_value 0x7c2150 | stdcall, 3 words, st0 | null record, field 19 or above 22 (a box) |
| PlayerStats::get_category_record 0x7c3920 | thiscall, 2 words | null player, category outside 1..6 (a box) |
| 0x7c1950 | thiscall, 1 word | null player (a box) |
| Injury::get_condition 0x62c590 | thiscall, 2 words | null player (ax 0 with the caller's upper eax) |
| TRANSFER_MANAGER::find_work_permit 0x8c7260 | thiscall, 1 word | none; bsearch 0x946464 stays recompiled |

0x62c590 is wrapped in columns.c (column 1) and 0x7c3920 in season_nl_stats.c (column 2: the wrapper changes the
answer only for the call from 0x445f96, which no native code makes). Both wrappers now call `NATIVE_OR`.
Injury::get_player_injury_status 0x62c400 stays recompiled: picker.c wraps it.

The stack image follows the round 2 rules: the pushes with the kept registers, the frame words that the original
writes (0x7c2150 its integer operands at [G] and [G + 4]; 0x7c1e30 the byte and the three floats at F + 0x10 ..
0x18), the call words before every call, the `_ftol` frame of 0x62c590, and the original's ebx, esi, edi and ebp at
each call of 0x6e6340 and of the new functions (`kept_set`). 0x7c1e30 reads [F + 0x10] and [F + 0x18] from g_mem
when 0x7c3920 gives 0 for category 4 or 5, as the original reads what earlier calls left there. 0x6e6340 now calls
0x62c590, 0x7c1e30, 0x7c1950 and 0x8c7260 through `c_`.

| Run | Setting | Result |
|---|---|---|
| `s3on60` / `s3of60` | 60 days, all native on and off, same build, same time | md5 42efe9e7 both; cycles 0.840 and 0.945 x 10^12 (-11.1 %) |
| `s3onA60` / `s3onS60` | 60 days, all on, and all on with the six new functions skipped, same time | md5 42efe9e7 both; cycles 0.729 and 0.755 x 10^12 (-3.4 % for the six) |
| `s3ck10` | 10 days, check, 1 in 300, all native | no difference; md5 409aeddc. Roots checked: 0x7c1e30 31,438, 0x62c590 15,404, 0x7c1950 9,567, 0x8c7260 752, 0x7c3920 76, 0x7c2150 7, 0x6e6340 2 (most calls now come from native callers) |
