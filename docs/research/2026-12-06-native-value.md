# Native AI transfer search: slice N-value (issue 76, 6 December 2026)

Plan: `2026-12-06-native-shortlist-plan.md`. Code: `src/recomp_rt/win/native_value.c`. Evidence: `run-logs/native-shortlist/`
(outside the repo), runs `valck-*`, `valinj-*`, `valwat-*` and `valcyc-*`.

## Method

Each function is translated from the generated C of the PGO build (`build-pgo/recomp/gen`), one instruction at a time,
with the addresses in comments. The jump tables (0x841fc0, 0x841fd4, 0x841fe8 with 0x842000, 0x842018, 0x842030 with
0x842064) and the double constants come from the exe. Leaf calls use the original's esp and return address.

## Round 2 (merge of claude/native-shortlist 3676be182)

The check framework now undoes the child's file writes. With that change, the open difference of round 1 (the byte at
0x7001a2dc on day 201) no longer comes back: it came from the framework.

All six functions now write the original's stack words, because later code reads stack bytes that calls leave (open
item 85):
- the pushes, with the kept registers taken from `cpu`;
- the return address and argument words at each call (a native callee does not write them);
- the frame locals of 0x840d80, in the original's order;
- the frame of each `_ftol` call (return address, ebp, both control words and the qword result).

Callees get the original's ebx, esi, edi and ebp (`kept_set`). The random call gets the original's ecx (this).

A 10-day bisect with RECOMP_NATIVE=on (`v10-l1`, `v10-l2`, `v10-l3`) found two causes of another md5: 0x544410
(its `_ftol` frame) and 0x6e86d0. 0x544520, 0x544590 and 0x7f7490 alone already gave the base md5.

| Run | Setting | Result |
|---|---|---|
| `v10-n1` | 10 days, on, 0x840d80 alone | md5 409aeddc, the same as off |
| `v10-n2` | 10 days, on, all six | md5 409aeddc |
| `vck-n3` | 10 days, check, 1 in 300 | no difference; 0x840d80 25,431 roots, 0x6e86d0 36,695, 0x544520 20,557, 0x544590 17,857, 0x544410 982, 0x7f7490 337 |
| `v60-chk` | 60 days, check, 1 in 1000 | no difference; 0x840d80 44,415 roots, 0x6e86d0 101,492, 0x544520 36,581, 0x544590 28,878, 0x544410 3,416, 0x7f7490 259; md5 42efe9e7. 75 calls of 0x840d80 left other bytes at esp - 102..-97 |
| `v60-onn` / `v60-off` | 60 days, on (all six) and off, same build, same time | md5 42efe9e7 for both; cycles 0.872 and 0.903 x 10^12 (-3.5 %) |

## Functions

| Function | State | Check |
|---|---|---|
| non_player_attribute_rating 0x544410 | on | 158,784 roots equal |
| staff_is_transfer_listed_or_requested 0x544520 | on | 45,876 roots equal |
| staff_is_loan_listed 0x544590 | on | 19,405 roots equal |
| match_man_judge_player_ability 0x6e86d0 | on | 50,843 roots equal |
| SCOUT_MANAGER::is_player_shortlisted 0x7f7490 | on | 449 roots equal |
| Shortlist_Manager::value_player_for_club 0x840d80 | on (round 2) | see round 2 |

The leaf counts come from run `valck-i`: 10 days, `RECOMP_NATIVE_EVERY=300`, with utils_random 0x90cfc0 on. No
difference, end save md5 35ba9b548c53df197cc0fe6a6a1e50f8.

## Points for every native writer

- clang contracts `a * b + c` into one fused multiply-add on arm64 by default. The x87 rounds after each operation, so
  the results differ in the last bit (run `valck-f`: a fee of 24719 against 24720). The file has
  `#pragma STDC FP_CONTRACT OFF`. Before it, `n_00840d80` held 27 fused instructions.
- The check logs the random calls of the native side only in `n_0090cfc0`. Put 0x90cfc0 into `RECOMP_NATIVE_ONLY`, or
  every random call of a recompiled callee counts as missing (run `valck-d`).
- 0x6e86d0, 0x544410 and 0x544520 / 0x544590 write their own argument slots (cdecl, so these are above the esp after
  the return). The native versions write them too.

## Leftover stack bytes

- Entry esp - 601..603 and - 605..607 (track S3): 0x7f7490. 0x7f759c reads the dword at its frame + 0xc. 0x7f7598 and
  0x7f75b8 wrote only its low byte. It pushes the dword as the first argument of 0x7f6cd0, which reads only the low
  byte (0x7f6cd0: mov dl, byte ptr [esp + 4]). The two ranges are the two cases of the 8-byte alignment at 0x840d83.
  These bytes change no decision. `n_007f7490` also writes the byte and reads the dword back, so it passes the same
  bytes.
- Entry esp - 1885..1887 and - 2001: I don't know the reader. A walk of the call tree by esp offsets (reads of
  `[esp + n]` and `[ebp - n]` only, error box paths left out) finds none. Reads through a pointer to the stack are
  not covered.
- Also found: 0x7c1e30 (a callee of 0x6e6340, slice N-select) loads a float at its frame + 0x10 (0x7c20d8, 0x7c2101,
  0x7c211b) whose upper three bytes no code wrote when 0x7c3920 gives 0 at 0x7c1feb. It loads its frame + 0x18 at
  0x7c20a6 with no write before it when 0x7c3920 gives 0 at 0x7c204f. Both can change the float result.

## The difference of round 1 (resolved in round 2: the check framework)

With 0x840d80 native and its callees recompiled (`RECOMP_NATIVE_ONLY=90cfc0,840d80`, one call in 300), call 5,550,601
on day 201 of 2002 writes other bytes at 0x7001a2dc (0xff against 0x14) and 0x757e7ba8 (0x60 against 0x30). The
call takes the AI branch (flags 0x5902, scout search over the coaches at club + 0x1b3), then kind 5 (0x84144c).

- In run `valwat-b`, 0x757e7ba8 was other after the call of match_man_score_player_for_selection 0x6e6340 at
  0x84119c. In run `valwat-a` (a build without the register fix) both sides had the same value there, so that watch
  may have printed another call with the same player and esp.
- At that call, dumps of both sides are equal: ebx, esi, edi, ebp, eax, ecx, edx, the eight x87 registers, the
  status and control words, the 4 KB below esp and the frame of 0x840d80 (runs `valck-n`, `valck-o`, `valck-p`,
  `valck-q`, `valck-r`, with each of these written as the original has it).
- So I don't know the cause. The two addresses are not on the game stack. Host state of the runtime (the heap lists of
  heap.c, the memos of hot_spots.c and hot_loops.c) is outside g_mem and is not compared by the check.

The code gives callees the original's ebx, esi, edi and ebp, so that their pushes leave the original's bytes.


## Cycles of round 1 (leaves only, before the stack words)

60 days at the same time (runs `valcyc-on`, `valcyc-bs`), under a load of about 24:

| Build | Cycles (x 10^12) | Seconds | End save md5 |
|---|---|---|---|
| `bin-base`, native off | 0.770 | 342.6 | 42efe9e78531f6f6548bdc9c0c09d81d |
| the five leaves and 0x90cfc0 on | 0.796 | 355.0 | 7e6ebef99c09d6c52ba43733bd7bed9d |

The leaves alone cost 3.4 % more cycles: they are small, and each entry from recompiled code goes through the
wrapper and the adapter. The md5 differs. The 10-day check of the same set found no difference other than stack bytes
below esp, so the leftover bytes are the likely cause; no decision log was compared.
