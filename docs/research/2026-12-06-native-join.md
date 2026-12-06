# Native AI transfer search: slice N-join (issue 76, 6 December 2026)

Plan: `2026-12-06-native-shortlist-plan.md`. File: `src/recomp_rt/win/native_join.c`.

## Function

Shortlist_Manager::staff_interest_in_joining_club 0x846920. thiscall (this, staff, club, check_wages, mode,
squad_status, out_reasons), ret 0x18, float result in st0. 3829 instructions, 5 jump tables (0x849c58, 0x849c74,
0x849c90, 0x849ca4, 0x849cb8). The native version follows the original block by block, with the original's
addresses as labels and in comments. The file header lists the reads and writes of g_mem.

## Method

- Each block of the listing was translated in order. A small script walked the control flow and mapped every
  `[esp + n]` access to its frame offset, so that slots used with two sizes are kept apart: [FR + 0x5c] is a float
  and later a double, [FR + 0x6c] is a dword and later a double (0x8496af reads the low half), [FR + 0x24] holds
  this and later temporaries, and [FR + 0x1c] is read at 0x849126 from its write at 0x847ea2.
- Register halves that the original keeps: `mov di, word ptr [club + 0x80]` leaves the club pointer in the upper half
  of edi, and 0x847a9a stores the whole register. The char argument of get_language_fluency is pushed as edx, whose
  upper bytes are the high word of _ftol at 0x847eb5 and the contract club at 0x848f8c. The native code passes the
  same values.
- Callees: c_ for the set functions, nx_call for 0x54a110, 0x54cdb0, 0x4b02e0, 0x4ca470, 0x4a4850, 0x5444a0,
  0x4cbb60, 0x669bd0, 0x85e410, 0x864550 and 0x5968d0, each with the original's esp and return address. The four pure
  preference leaves 0x547d30, 0x547d60, 0x547810 and 0x547840 have static copies in the file (slice N-job may add
  them to the set; the copies avoid a merge conflict).
- x87: double arithmetic in the original's order. The file sets `#pragma STDC FP_CONTRACT OFF`. Clang on arm64
  fuses `a * b + c` into one fma by default, which rounds once where the x87 rounds twice. The first check run
  stopped on call 1 with a difference in the last bit of st0 for that reason. Every native file with x87 sums needs
  the same pragma (or `-ffp-contract=off` in the build).

## Checks

| Run | Days | Root calls checked | Result |
|---|---|---|---|
| RECOMP_NATIVE=check, ONLY=846920, every call | 2 | 27,741 | all equal |
| the same after the leaf copies | 2 | 27,741 | all equal |
| the same, 60 days | 60 | 848,110 | all equal; end md5 42efe9e7, as native off |

About 14,000 calls a day, so every call is checked. No random calls in this subtree.

## Cycles

60 days from s2001-leg0.sav, two pairs, each pair run at the same time (load 22 to 23):

| Build | Cycles | Seconds | md5 |
|---|---|---|---|
| bin-base, native off | 836,337,863,621 | 342.6 | 42efe9e7 |
| this branch, native join on | 909,448,252,051 | 367.0 | bb0e466b |
| this branch, native off | 866,401,678,428 | 319.0 | 42efe9e7 |
| this branch, native join on | 867,546,151,493 | 319.3 | bb0e466b |

The gain is below the noise of a loaded Mac. The function runs about 14,000 times a game day, so it is a small
part of a day even when recompiled. The native code matters as a callee of the native callers (fill_shortlist_slot,
allocate_transfer_budget, try_add_player_to_club_shortlist), which can then call it without leaving native code.

The md5 with native join on differs from native off, already after 2 days (f92ec620 against 66b2ad03). The check
finds no difference in any call from the same start state, so the cause is stack bytes: the leftover bytes below
the esp that later recompiled code reads (S3 found such reads under 0x842e10, a caller of this function), or the
slot read below.

## Leftover stack bytes

Every call leaves other bytes below the esp after the return (about 136 bytes a call), because the native code keeps
its locals in C variables and does not push the callee arguments of its own leaf copies.

## Open case: a read of a slot this call did not write

At 0x848e89 the original divides by the float at [FR + 0x58]. That slot is written only at 0x847dc4 / 0x847dd5, on
the path where the club is not the staff's contract club. When the club is the contract club (0x84875a) and the
contract club has a nation, 0x848e89 runs without that write and reads whatever an earlier call left at that stack
address. The native code reads the slot from g_mem, so a check run matches. It also writes the slot where the
original does, so an earlier call of this function leaves the same bytes. With RECOMP_NATIVE=on, other native
functions whose frames cover that address leave other bytes than the recompiled code would, and the result can
change there. The check cannot see this, since both sides start from the same stack.
