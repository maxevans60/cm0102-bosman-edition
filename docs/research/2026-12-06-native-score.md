# Native AI transfer search: slice N-score (issue 76, 6 December 2026)

Plan: `2026-12-06-native-shortlist-plan.md`. Code: `src/recomp_rt/win/native_score.c` (part 1) and
`src/recomp_rt/win/native_bids.c` (part 2). Evidence: `run-logs/native-shortlist/runs/score*` (outside the repo).

## Method

Each function is written from the generated C of the claude/native-shortlist build (one x86 instruction a comment),
with the jump tables and float constants read from the exe. The file headers list the reads and writes of g_mem.

- x87: every step in double in the original's order, with `#pragma clang fp contract(off)` so that the compiler
  makes no fused multiply-add. `_ftol` is `n_ftol`. The compares set the emulator's status word with `fcompare`
  where the original's eax keeps the status word (`fnstsw ax`) in its upper bytes.
- The pow call of score_staff_for_job (0x69d737, `_CIpow` 0x945ff0) runs recompiled: the operands go on the x87
  stack as the original has them. The emulated `fyl2x` path need not give x * x exactly, so it is not done in C.
- Pure leaves outside the set run inline: 0x547790, 0x5477d0, 0x547810, 0x547840 (the club's and the viewer's
  likes and dislikes), the comparator 0x7c6d40 and bsearch 0x946464 (the same probes in the same order), and
  Date::set 0x549f70 with its constant arguments (23, 6, 2003: day [0x9b8454] + 23, not a leap year).
- Every other callee outside the set runs recompiled through `nx_call` with the original's esp, return address, ecx
  and arguments. Where the original pushes a whole register whose low byte it set (0x85fc50, 0x5968d0, 0x4cc490,
  0x843e10), the native code passes the same whole value.
- Stack bytes read by callees are written at the original's addresses: the stand-in Staff record of 0x69d1b0 for
  0x5407e0 (esp + 0x2c), and in make_club_bids the date at esp + 0x3c, the objects at esp + 0x44, + 0x88 and + 0xd8,
  the word at esp + 0x2e and the pointer at esp + 0x34.
- eax: the whole register as the original leaves it, also where callers read only al. passes_work_permit_check
  0x84b180 keeps the caller's upper bytes at 0x84b18e, so it starts from cpu.eax.

score_staff_for_job reads [esp + 0x10] at 0x69ea71 as a nation. The code stores a nation there at 0x69e5e2 only
when it finds one; else the last scratch value stays. Every non-human path ends its job block with the store of
staff +0x5b - 10, and the human path (0x69d44e) stores nothing, so the native code starts from the caller's stack
value. With a nation on every staff record the case does not happen in play.

is_vacancy_candidate 0x69fc60 has a host copy in `hot_loops.c`. The native version runs only where the wrapper
calls `NATIVE_OR`: on the error box path (a node or data of 0) and with `RECOMP_HOT=original`.

make_club_bids sets the original's ebx, esi, edi and ebp before each call (`SYNC` in `native_bids.c`) and puts the
caller's back at the return. A recompiled callee pushes these registers, and later game code reads such leftover
stack bytes (open item 85). Without it, 10 days with only 0x84a020 native ended with another save md5; with it,
the md5 is the base one.

## Functions and checks

| Function | Check run | Root calls checked equal | Calls in the run |
|---|---|---|---|
| score_staff_for_job 0x69d1b0 | 10 days, 1 in 300 | 25,339 | 7,601,630 |
| get_language_fluency 0x7c6830 | same run | 8,704 | 2,610,964 |
| is_vacancy_candidate 0x69fc60 | 10 days, 1 in 300, RECOMP_HOT=original | 239,781 | 71,934,215 |
| passes_work_permit_check 0x84b180 | 10 days, 1 in 200 | 353,820 | 70,763,945 |
| is_compensation_deal 0x84b6f0 | same run | 90,785 | 18,156,857 |
| predict_selling_club_response 0x84af00 | same run | 4,300 | 859,994 |
| make_club_bids 0x84a020 | see below | 20 | |

Leftover stack bytes (below the esp after the return): 0x69d1b0 at esp - 692 to - 1 (its frame, the pushes of its
callees, `_ftol`); 0x7c6830 at esp - 76 to - 4; 0x69fc60 at esp - 532 to - 513 (its pushes and the list step's
return address); 0x84b180 at esp - 68 to - 1; 0x84b6f0 at esp - 588 to - 1; 0x84af00 at esp - 576 to + 35 (+35:
the original uses its own argument slot esp + 0x20 as a scratch word, 0x84af9d, 0x84b05a). No check counted a
difference elsewhere.

60 days, one call in 1,000, all but 0x84a020 and 0x69fc60 native, after the stack writes of the bid helpers: every
check equal. 0x69d1b0 45,607 of 45,606,683; 0x7c6830 16,121; 0x84b180 383,507 (no leftover bytes now); 0x84b6f0
105,128 (no leftover bytes); 0x84af00 5,024 (leftovers in 811 calls, esp - 576 to - 32, inside its recompiled
callees). End md5 42efe9e78531f6f6548bdc9c0c09d81d, the base one.

make_club_bids: the check logs the random calls of the parent only from native utils_random, so a check of
0x84a020 needs 0x90cfc0 in RECOMP_NATIVE_ONLY. Then every random call inside the recompiled callees runs the native
utils_random, which does not write the original's stack bytes (its pushes, `_ftol`). The game reads such bytes
later: 10 days with only 0x90cfc0 native end with md5 2ea2e8fb6410abcd8d7f560f72944caf, against
409aeddced8496cae3b1b6889ad19244 for the base. So the check of 0x84a020 stops at call 21 (game day 194 of 2002, a
byte at 0x7001a2dc), after 1,465 random calls that are equal in argument, result and order. The proof of 0x84a020
is the save md5 with RECOMP_NATIVE=on (below). A check of 0x84a020 needs a utils_random that writes the original's
stack bytes; that is a change of `native_utils.c` for the lead.

## Same game and cycles

10 days, RECOMP_NATIVE=on, s2001-leg0.sav: the base md5 409aeddced8496cae3b1b6889ad19244 for 0x84a020 alone and for
the whole slice (the seven functions).

60 days, RECOMP_NATIVE=on with the whole slice: md5 42efe9e78531f6f6548bdc9c0c09d81d, the same as bin-base. The first
version of predict_selling_club_response 0x84af00 ended with cd6b6a1279492620c766c191d5163a1f (a difference from
about day 10): it did not write its pushes and the scratch word that the original keeps in its own loan argument
slot (esp + 0x30 of its frame, 0x84af9d..0x84b0e7). Later game code reads those leftover bytes. The native version
now writes them, and 0x84af00 alone gives the base md5 again. The other functions alone gave the base md5 over 60
days before that change.

Cycles, 60 days, two games started together (`cycles elapsed` of `/usr/bin/time -l`, in 10^9):

| Run | Native | Other | Change |
|---|---|---|---|
| part 1 (0x69d1b0, 0x7c6830, 0x69fc60) on, the same program off | 847.8 | 887.1 | -4.4 % |
| part 2 (0x84a020, 0x84b6f0, 0x84af00, 0x84b180) on, the same program off | 854.5 | 853.3 | +0.1 % |
| whole slice on, bin-base | 868.3 | 834.0 | +4.1 % |
| whole slice on, bin-base (again) | 816.6 | 789.2 | +3.5 % |
| this program off, bin-base | 838.4 | 774.3 | +8.3 % |

The program of this branch with the native code off is slower than bin-base by more than the slice gains, though no
recompiled function changed (the same flags and profile; the new files add code only). Two games on this Mac (load 12
to 23, other helpers' games) differ by several per cent between runs, so only the pairs from one program are a fair
measure: part 1 gains about 4 %, part 2 nothing yet. Part 2 gains little because its time is in its recompiled
callees (0x8e5d60, 0x843e10, the transfer manager), and 0x84b180 and 0x84b6f0 are small.

## Second round (merged native-shortlist 3676be182)

- score_staff_for_job: the pow call 0x945ff0 runs in C as the runtime computes it (y * log2(x), round to nearest,
  exp2 - 1 + 1, ldexp by the truncated power; x = 0 gives 0), with the original's stack words. Its leaf calls go
  through c_ with the original's ebx, esi, edi and ebp, and the function writes its SEH record (fs:[0] points at it
  while it runs) and its pushes. get_language_fluency writes its pushes and sets the kept registers before 0x4cf5f0.
- make_club_bids: its SEH record and fs:[0] as the original (the destructor 0x8e5710 returns fs:[0] in eax), the
  SEH state words, its pushes, and the original's ecx at the six random calls (utils_random writes it at sp - 4).
- predict_selling_club_response: the return addresses and arguments of its calls of native leaves (a native callee
  does not write them; with the leaves native and without them, 60 days ended with md5 4fe5bb08).
- Checks: make_club_bids 60 days, every call: 287,100 of 287,100 equal, 43,555,792 random calls. 10 days, 1 in 300:
  0x69d1b0 25,339, 0x7c6830 8,704, 0x84b180 235,880, 0x84b6f0 60,523, 0x84af00 2,867, all equal.
- 60 days, the same program: the slice with the 23 leaves and utils_random on: 753.7 against 839.6 (10^9 cycles)
  off, -10.2 %, md5 42efe9e78531f6f6548bdc9c0c09d81d both. The leaves alone on: 865.6 (another pair of runs).
