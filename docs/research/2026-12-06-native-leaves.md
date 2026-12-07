# Native AI transfer search: the leaves (issue 76, 6 December 2026)

Slice N-leaves of the plan `2026-12-06-native-shortlist-plan.md`. Code: `src/recomp_rt/win/native_leaves.c`. Evidence:
`run-logs/native-shortlist/` (outside the repo), runs `lv-*`.

## Method

Each function is a translation of its generated C (`build-pgo/recomp/gen`), one x86 instruction at a time, with the
addresses in comments. The file header lists the reads and writes of g_mem of each function.

- The stack image. Each native path writes the stack words that the original writes on that path: the pushes of
  the kept registers, the locals it sets, and the arguments and return address of each call. The game reads some
  of these words later below esp. With only 0x53b900 native and its saved esi (at esp - 0x204) left out, the
  10-day end save differs from the base; with that word written, it is equal. The values of the pushes are
  cpu.ebx, cpu.ebp, cpu.esi and cpu.edi at the entry. Before a call, the native code sets them to the original's
  values at that call, so the callee pushes the same words, and puts them back after it. Native callers of these
  functions in other slices must do the same.
- 0x53d980 writes its second argument word (0x53d9a5), above the esp after the return.
- eax: some functions return a byte or a word in al or ax. The native code gives the same upper bits as the
  original (0x5986b0, 0x5fea50, 0x5408c0, 0x5407e0; in 0x5407e0 two paths take them from the reputation pointer,
  0x540815 and 0x540871).
- The rare paths run the recompiled body `o_` with the same esp, return address, arguments and registers. The
  native code decides this before it writes anything outside the stack. These paths are the assert paths, a club
  that club_get_linked_b_team 0x540a50 can link (0x4cf5f0, 0x5a0590), a club with no manager (0x53ca90), a player
  with offers (0x8cca10 flag 0x10, 0x8c5cf0, 0x8c5e40), the permit list search (0x8c7560), the nation [0x9cf434]
  (0x53d980), a negative day count and the first call of the Date functions.
- 0x540a50 is 1076 instructions and can write [club + 0x244]. The native code tests its three early exits (no
  nation, [club + 0x244] = 0, a nation other than the three with B teams). These come before any write, and the
  native code then writes the call's arguments and return address only.

## The wrappers (column 5 of native_set.h)

| Function | Wrapper | Column 5 | Why |
|---|---|---|---|
| 0x5408c0 database_get_reputation_scope | hot_spots.c | 2 | an exact host copy. n_ calls the inner 0x53d980 directly at 0x540910 and 0x54092f: the rule of foreign_limits.c acts only at other return addresses (foreign_limit_call) |
| 0x600a50 human_manager_is_human_club | hot_loops.c | 2 | an exact host copy of the common path. n_ does that path and runs o_00600a50 for the others. It also ticks the window pump, as the wrapper does |
| 0x53d980 database_is_staff_foreign | foreign_limits.c | 1 | the rule of no foreign limits |
| 0x8c7560 player_needs_work_permit | season_kind_nation.c | 1 | the rule of no work permits and the Brexit rule |
| 0x5fd210 HUMAN_MANAGER::is_on_holiday | quick_result.c | 1 | the quick result returns 1 at the match sites |
| 0x5986b0 Finance::get_wealth_band | inflation.c | 1 | the inflation of the balance |

For column 1 the n_ function is the inner function only.

## Functions and checks

The 23 functions: 0x4cf5a0, 0x4cf5f0, 0x53ca90, 0x53b900, 0x5409b0, 0x5a0590, 0x5986b0, 0x8cca10, 0x8c5cf0,
0x8c5e40, 0x8c7560, 0x62ed70, 0x54c8e0, 0x54c5b0, 0x417c10, 0x600e90, 0x5fd210, 0x5fea50, 0x53d740, 0x53d980,
0x5407e0, 0x5408c0, 0x600a50.

Check runs of the final code (commit 337503bb0), save s2001-leg0.sav:

| Run | Set | Every | Days | Result |
|---|---|---|---|---|
| lv-chkG | all but 0x62ed70, with 0x90cfc0 | 200 | 3 | no difference; 0 leftover stack bytes in every function |
| lv-chkH | 0x8c5cf0, 0x53ca90, 0x5409b0, 0x600a50, 0x600e90, 0x5fd210, 0x5fea50, 0x5986b0, 0x54c5b0 | 1 | 2 | no difference; 0 leftover bytes; end save equal to the base |

Root calls checked in lv-chkG: 0x4cf5a0 371,959; 0x4cf5f0 73,167; 0x8cca10 90,991; 0x8c7560 93,570; 0x5407e0
62,552; 0x417c10 48,836; 0x53b900 44,534; 0x54c8e0 39,693; 0x53d980 30,388; 0x53d740 23,443; 0x5a0590 13,276;
0x8c5e40 7,154; 0x54c5b0 4,508; 0x5408c0 3,281; 0x5986b0 2,407. In lv-chkH every root call: 0x54c5b0 697,466;
0x5986b0 302,162; 0x8c5cf0 58,814; 0x5409b0 36,406; 0x600a50 17,488; 0x53ca90 3,647; 0x5fd210 1,799; 0x5fea50
1,767; 0x600e90 373.

The first version (commit 93ec79d40, without the stack image) passed a 10-day check run with every 200th root
call (lv-chkF, stopped by the 2-hour limit of bench.py): 877,924 checks of 0x4cf5a0 and from 34 (0x600e90) up for
the others, all equal.

0x62ed70: 3,677 root calls checked equal (lv-chkA, every 200th). The check cannot cover it further: the injury
update 0x62c680 that it calls can write a disk file (FILE_LLIST::add_node 0x58e340). The child and the parent of
the check then both write the same open file, and the check stops at a difference that the native code does not
cause. The native function only calls 0x62c680 and reads two words after it.

## The end save and the cycles

60 days, RECOMP_NATIVE=on with the 23 functions against bin-base, run at the same time:

| Run | Seconds | Cycles | End save md5 |
|---|---|---|---|
| lv-on6b (native) | 504.5 | 880,037,766,588 | 42efe9e78531f6f6548bdc9c0c09d81d |
| lv-bs6b (base) | 494.6 | 905,986,528,594 | 42efe9e78531f6f6548bdc9c0c09d81d |

The end save equals the base. The cycles are about equal (2.9 % fewer in this pair; the pair of the first version
gave 0.4 % more). Called from recompiled code, each leaf still goes through the bridge (wrapper, adapter), which
costs about as much as the leaf. The gain comes when the callers are native.

## Notes for the check

utils_random 0x90cfc0 must be in RECOMP_NATIVE_ONLY when a root calls the random function through recompiled code
(0x62ed70 through the injury update 0x62c680). The user32.c wrapper logs a random call only in the child of the
check. Without 0x90cfc0 native, the parent logs none, and the check stops at "the count of random calls".
