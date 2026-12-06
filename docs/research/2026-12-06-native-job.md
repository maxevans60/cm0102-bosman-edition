# Native AI transfer search: slice N-job (issue 76, 6 December 2026)

Plan: `2026-12-06-native-shortlist-plan.md`. File: `src/recomp_rt/win/native_job.c`. Evidence: `run-logs/native-shortlist/`
(outside the repo), runs `job-*`.

## Functions

| Function | Instructions | Native |
|---|---|---|
| staff_interest_in_job_at_club 0x844780 | 2502 | yes |
| staff_dislikes_club 0x547d30 | 18 | in C inside native_job.c (g_), not in the set |
| staff_favours_club 0x547d60 | 18 | the same |
| staff_is_favoured_by 0x547810 | 18 | the same |
| staff_is_disliked_by 0x547840 | 18 | the same |

The getters were first rows of `native_set.h`. In the set, each recompiled call to them (about 3.4 million a day)
goes through the set's wrapper, so they now stay recompiled for other callers and are done in C here. They only
read memory.

## Method

- 0x844780 is translated in the original's order, with the addresses of each block in comments. The frame base is
  E = ((sp - 4) & ~7) - 0x2ec. Every call passes the original's esp at the callee's entry and the return address.
- Stack slots that stay in g_mem: the name buffer at E + 0xec (database_format_staff_name 0x53dba0 writes it; the
  inline strcmp loops compare it with "Dario Gradi", "Pat Nevin" and "Kevin Keegan" at 0xa82604 .. 0xa82620, so the
  three calls stay as they are) and the STAFF_CONTRACT at E + 0x9c (0x85e410 builds it, 0x864550 uses it). Date
  operator= 0x417c10 at 0x844c9a writes only the frame, so the native code copies the date in C.
- The SEH record (fs:[0]) is not written. The original restores it before each return.
- Float locals kept as float32 in the frame by the original ([E + 0x60], 0x74, 0x84, 0x88, 0x8c) are float
  variables. The value stored with `fst dword` at 0x844af5 and 0x844b11 goes on unrounded, as in the original.
- `#pragma STDC FP_CONTRACT OFF`: clang on arm64 fuses `a * b + c` into one fma. The first check run stopped on
  the last bit of st0 (0x846233, `gap * K + 1`) until the pragma was in place.
- The x87 stack is empty at every call of the original, so no call needs x87 set-up.
- Recompiled callees (nx_call): 0x53dba0, 0x4b02e0, 0x85e410, 0x864550 (inflation wrapper), 0x597db0 (inflation
  wrapper). Set callees (c_): 0x53d980, 0x53b900, 0x4cf5f0, 0x8cca10, 0x5407e0, 0x5a0590, 0x5986b0, 0x5409b0,
  0x7c6830.

## Checks

| Run | Functions | Days | Root calls checked | Result |
|---|---|---|---|---|
| job-gc1 | the four getters as set rows, 1 in 50 | 10 | 683,617 of 34,180,765 | equal |
| job-mc2 | 0x844780, every call | 10 | 644,214 of 644,214 | equal |
| job-mc60 | 0x844780 with the C getters, 1 in 10 | 60 | 302,947 of 3,029,468 | equal, md5 42efe9e7.. as base |

## Cycles (60 days, s2001-leg0.sav, PGO)

0x844780 runs about 64,000 times a game day. The callees outside this slice stay recompiled, so this slice alone
gains little.

| Run | Build | Native | Cycles | Seconds | md5 of the end save |
|---|---|---|---|---|---|
| job-cyo4 | claude/native-job | on (0x844780) | 906,075,017,945 | 384.6 | 42efe9e78531f6f6548bdc9c0c09d81d |
| job-cyf4 | claude/native-job | off | 907,829,118,924 | 496.7 | 42efe9e78531f6f6548bdc9c0c09d81d |
| job-cyo2 | claude/native-job | on | 914,464,672,530 | 376.9 | 42efe9e78531f6f6548bdc9c0c09d81d |
| job-cyb2 | bin-base | off | 845,950,695,595 | 352.1 | 42efe9e78531f6f6548bdc9c0c09d81d |

Each pair ran at the same time. With native on, the cycles are 0.2 % lower than with native off in the same build
(job-cyo4 and job-cyf4), which is within the noise. Against bin-base, the job build is about 7 % slower even with
native off (job-cyf3 889.4 G against job-cyb3 828.7 G). The gap comes with the build, because native is off in
job-cyf3. The N-join runs show the same gap (join-of60 against join-bs60). The md5 is the same in every run.

## Leftover stack bytes

Every checked call leaves other stack bytes below the esp after the return (job-mc2: 63,970,289 bytes in 644,214
calls, esp - 1304 to esp - 1). They come from:
- the frame of 0x844780 (0x2ec bytes plus the alignment). The native code keeps its locals in C and does not write
  the SEH record, the saved registers or the scratch slots.
- the stack bytes of the callees that the native code does not call, such as _ftol 0x945640 and the four getters.
The end save md5 is the same as with native off, so no later read depends on these bytes.
