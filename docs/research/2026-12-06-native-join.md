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

## Cycles, first round

60 days from s2001-leg0.sav, two pairs, each pair run at the same time (load 22 to 23):

| Build | Cycles | Seconds | md5 |
|---|---|---|---|
| bin-base, native off | 836,337,863,621 | 342.6 | 42efe9e7 |
| this branch, native join on | 909,448,252,051 | 367.0 | bb0e466b |
| this branch, native off | 866,401,678,428 | 319.0 | 42efe9e7 |
| this branch, native join on | 867,546,151,493 | 319.3 | bb0e466b |

The md5 with native join on differed from native off after 2 days already (f92ec620 against 66b2ad03), while the
check found every call equal: the native code left other stack bytes below the esp, and later code reads them.

## The stack image (second round)

The native code now leaves the stack words that the original leaves:

- The frame FR .. FR + 0xff is a local copy, loaded from g_mem at the entry, written where the original writes
  (every write of the listing, 315 sites, with its address in a comment), refreshed after the callees that write
  into it (the Dates at FR + 0x90 and FR + 0x98, the sub_days result at FR + 0x44, the STAFF_CONTRACT at
  FR + 0xa0), and written back at each return with the pushed ebp, ebx, esi and edi and the SEH record.
- Below FR: the arguments and the return address of every call (also before a call that goes straight to a
  native function, and before the four leaf copies), and the _ftol frames (return address, ebp, the two control
  words and the fistp qword; all 25 _ftol calls are at FR).
- The kept registers at each call are the original's ebx, esi and edi (a callee pushes them), with ebp the frame
  pointer. A tracker over the listing gave their values per call site. The ones that need care: bl holds the
  squad status in ebx from 0x847172 on, `mov si` and `mov di` keep the upper halves, and at 0x8497c5 esi is
  [FR + 0x1c] or the contract club or the staff by the path.
- fs:[0] points at the frame's SEH record while the body runs, as in the original: the callees with an SEH frame
  (key_nation_club_in_season 0x669bd0 and others) push it. Without this, about 6 % of the calls left 2 bytes of
  other stack.

With these, the slot that 0x848e89 reads without writing it first ([FR + 0x58], when the club is the staff's
contract club) holds the same bytes as in the recompiled game.

## Checks and cycles, second round

Build of claude/native-shortlist 3676be182 with this slice, 60 days from s2001-leg0.sav:

| Run | Cycles | Seconds | md5 |
|---|---|---|---|
| native off | 875,236,060,233 | 405.7 | 42efe9e7 |
| native join on | 893,602,330,070 | 428.4 | 42efe9e7 |
| check, every call | 6,177,810,644,708 | 5498.7 | 42efe9e7 |

The md5 with native join on equals native off. The 60-day check: 848,110 of 848,110 calls equal, no leftover stack bytes in any call. The
two 60-day runs ran with a 1-minute load of 31 to 35, so the cycle difference (2 %) is noise. The function runs
about 14,000 times a game day and is a small part of a day; its use is as a callee of the native callers.
