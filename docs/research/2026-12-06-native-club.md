# Native AI transfer search: the club slice (issue 76, 6 December 2026)

Plan: `2026-12-06-native-shortlist-plan.md`. Code: `src/recomp_rt/win/native_club.c`. Evidence (outside the repo):
`run-logs/native-shortlist/runs/club-*`.

## Functions

| Function | Instructions | Notes |
|---|---|---|
| update_club_shortlist 0x83a730 | 28 | The root of the club loop (0x5cdd15). Column 5 = 1 (tier_a.c). |
| shortlist_manager_release_club_slot_targets 0x844660 | 75 | Uses ecx (the Shortlist_Manager) for its call of 0x843e10. Gives 0. |
| find_club_shortlist_entry 0x849ce0 | 50 | |
| count_slots_with_bids 0x844540 | 91 | Column 5 = 1 (turbo.c). |
| update_staff_status 0x843e10 | 355 | Recursive, SEH frame, LLIST at esp0 - 0x1c. The frame words and fs:[0] are written as the original writes them. |
| allocate_transfer_budget 0x83b6e0 | 483 | Column 5 = 1 (turbo.c). eax at its end is the original's value on every path. |
| assess_club_squad 0x83cb40 | 3136 | Its lists live in its frame at the original addresses, because 0x6e2000 and 0x541f90 get pointers to them. |

Method: each function was read from the generated C of the claude/native-shortlist build, one block at a time, with
every stack offset worked out from the pushes before it. x87 code computes in double in the original's order;
values on the x87 stack across `_ftol` stay in C doubles. `#pragma STDC FP_CONTRACT OFF` keeps clang from fusing.

Points that the check found or that the code depends on:
- The kept registers. A recompiled callee pushes ebx, esi, edi and ebp in its prologue, and code below reads stack
  bytes that it did not write first. The native code sets these four registers to the original's values before the
  calls into a recompiled subtree (`kept_set`), and each native function puts the caller's values back at its return.
- Byte locals that the original pushes as whole dwords (the counts at esp0 - 0x8b4 + 0x14, 0x40, 0x58, 0x6c) stay in
  g_mem, so that their upper bytes are the original's.
- Dates that callees write into the frame land on other locals (0x48, 0x6c, 0x78 of assess_club_squad); those locals
  stay in g_mem.
- The upper bytes of some pushed words come from the registers that a recompiled callee left (0x83df0b, 0x83edf3,
  0x83ee07): the native code takes them from `cpu` after the call. 0x83b6e0 returns `(eax & 0xffff0000) | status`
  after a failed interest test; with a native 0x846920 the upper half is the native function's cpu.eax.

## Check

10 days from s2001-leg0.sav, every root call checked (run `club-c10c2`): 0x83a730 2301 of 2301 equal (14.9 million
random calls), 0x843e10 2987, 0x844540 98541, 0x849ce0 570714, no difference. 0x83cb40 and 0x83b6e0 run under
0x83a730 in that run.

60 days (run `club-chk60`, the code of this commit): 0x83a730 12180 of 12180 root calls equal (72.1 million random
calls), 0x843e10 12466 of 12466 checked, 0x844540 29798 (one in 20), 0x849ce0 66854 (one in 50), no difference. The
end save md5 is the base's (42efe9e7).

Two faults of the check itself (not of the native code) had to be fixed first, in a local patch that the lead holds
(`lead-notes/native-club-check-patch.diff`):
- The child of a check writes the game's files: fill_shortlist_slot reads and appends to injury_history.tmp, and
  files.c opens files by path, so the parent then read what the child wrote. A pass-through test (the native entry
  calling the recompiled function) failed at the same call. The patch notes the old bytes of each write of the child
  and puts them back, and runs the child before the native side.
- With utils_random out of the native set, the parent did not log the random calls of recompiled callees. The patch
  logs them in user32.c when 0x90cfc0 is not native. With 0x90cfc0 in the set every random call of the game is a
  root and the check takes hours a day, so RECOMP_NATIVE_EVERY cannot keep every 0x83a730 call checked.

## Cycles

60 days from s2001-leg0.sav, PGO build, two games at a time:

| Run | Cycles | End save md5 |
|---|---|---|
| base (bin-base) | 848.2 G | 42efe9e7 |
| this build, the slice on | 920.2 G | 42efe9e7 |
| base again | 841.2 G | 42efe9e7 |
| this build, native off | 913.0 G | 42efe9e7 |
| this build, only 0x83a730's tree on | 920.2 G | 42efe9e7 |
| this build, only 0x849ce0 and 0x844540 on | 923.8 G | 42efe9e7 |

The end save is the same as the base in every run. Against its own build with the native code off, the slice is
within noise (on / base 1.085, off / base 1.085): the time of the club loop is in fill_shortlist_slot and the
functions below it, which other slices make native. This build is 8.5 % slower than bin-base with the native code
off, so the cause is the build (the PGO profile against this tree, or the local check patch), not the slice.

## Leftover stack bytes

0x83a730 leaves on average 135 bytes below esp that differ (esp - 3336 to - 2): the locals that the native code keeps
in C (the scalars of assess_club_squad and allocate_transfer_budget, the arguments of calls to native functions) and
the return addresses that direct native calls do not write. 0x849ce0 leaves its saved registers (esp - 16 to - 1).
