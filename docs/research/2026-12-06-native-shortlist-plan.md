# Native AI transfer search: plan (issue 76, 6 December 2026)

Goal: run the AI transfer search as host C ("native") with the same decisions as the recompiled code, so that a
full-detail season (turbo off) drops from about 896 s towards 300 s. Brief: lead-notes, "native AI transfer search".
Evidence: `run-logs/native-shortlist/` (outside the repo). Branch: claude/native-shortlist, from claude/night-all.

## The native set and its call tree

Instruction counts come from the generated C of claude/night-all (`build/recomp/gen`). The tool is
`run-logs/native-shortlist/tools/sizes.py`, and its output is `sizes.txt`. "rand" counts the utils_random 0x90cfc0
call sites in each function. Callees outside the set stay recompiled and are called with `nx_call`.

| Function | Instructions | rand | Main callees |
|---|---|---|---|
| Club loop (game_main_day_loop 0x5cdc97..0x5cdd83, recompiled) | | 2 | 0x844540, 0x83a730, 0x84a020 |
| update_club_shortlist 0x83a730 | 28 | 0 | 0x844660, 0x83cb40, 0x83b6e0 |
| assess_club_squad 0x83cb40 | 3136 | 4 | 0x600a50 x23, 0x6e6340 x8, 0x69d1b0 x5, 0x849ce0 x5, 0x4cf5f0 x7 |
| allocate_transfer_budget 0x83b6e0 | 483 | 2 | 0x83f3a0, 0x846920, 0x85fa00 |
| fill_shortlist_slot 0x83f3a0 | 2048 | 15 | 0x4cf5a0 x15, 0x600a50 x10, 0x840d80, 0x69d1b0, 0x846920 x4, 0x844780, 0x5407e0 x2 |
| value_player_for_club 0x840d80 | 1332 | 1 | 0x5408c0 x6, 0x6e6340 x3, 0x6e86d0 x3, 0x945640 x22 |
| score_staff_for_job 0x69d1b0 | 1666 | 0 | 0x945640 x106, 0x53d980 x6, 0x54a110 x5, 0x7c6830 |
| staff_interest_in_job_at_club 0x844780 | 2502 | 0 | 0x53b900 x8, 0x945640 x23, 0x7c6830 x2 |
| staff_interest_in_joining_club 0x846920 | 3829 | 0 | 0x544590 x7, 0x945640 x25, 0x53d980 x3 |
| match_man_score_player_for_selection 0x6e6340 | 2706 | 0 | 0x945640 x44, 0x62c3d0 x7, 0x7c1e30 x4 |
| make_club_bids 0x84a020 | 889 | 6 | 0x4cf5a0 x8, 0x600a50 x5, 0x85fc50, 0x5968d0, 0x843e10 x2 |
| update_staff_status 0x843e10 | 355 | 0 | 0x83f3a0, 0x842180, 0x417c10 x3 |
| add_player_to_club_shortlists 0x842c00 | 166 | 0 | 0x842e10 (contract pass; track N3 owns it) |
| try_add_player_to_club_shortlist 0x842e10 | 795 | 1 | 0x840d80 x2, 0x846920 x3 (track N3) |
| Leaves (Database, contract, human manager, finance, transfer, injury, Date) | 24 to 164 each | 0 | |
| utils_random 0x90cfc0 | 79 | 1 (itself) | rand 0x946a04 |

The full transitive tree from the three roots holds 419 functions (`calltree-full.txt`). The set covers the
functions above. Everything else, such as Finance::get_max_wage 0x5968d0, set_to_desired_contract 0x85fc50 and the
LLIST helpers, stays recompiled for now.

Shares (S4 study, turbo off, a season): the club loop 43.9 %, fill_shortlist_slot 42.5 % (all callers), the contract
pass 0x4c7ac0 19.3 %. Track C timed fill_shortlist_slot at 64 %, value_player_for_club at 11 % and
score_staff_for_job at 6 % of 60 days, all inclusive.

Memory: the functions read the staff records at [0xae23bc] + id * 0x6e, the contracts through get_contract 0x4cf5a0
([0xae2d0c] + id * 0x4f, [[0xae1050]] + link * 0x50), the club records at [0xae23b4] + id * 0x245 and the shortlist
slot tables at [Shortlist_Manager + 0xdc]. They write the slots, the shortlist pair arrays (0x8423f0), the staff
squad status, the random state (0xde1f60, 0xde1f5c, 0xad6c30) and the static Date scratch (0xae2470). Each native
writer lists the exact reads and writes of its function in the file header.

## The framework (commit ef7f09414)

- `native.h`: the calling rule. `n_XXXXXXXX(sp, ra, ecx, args)`, where sp is the original's esp at entry and ra is
  the original's return address. `c_XXXXXXXX` calls a set function, and `nx_call` calls a recompiled one with the
  original's esp, so that callee stack bytes land where the original puts them. `n_ftol` stands for _ftol 0x945640.
- `native_set.h`: the set table (arguments, pops, float result, wrapped). `tools/recomp/native_stubs.py` writes
  `native_stubs.c` from it: weak stubs, the adapters `a_` and the RT_WRAPs. 19 set functions already have a runtime
  wrapper in another file (inflation, foreign limits, work permits, tier A, turbo, hot loops). Those wrappers now call
  `NATIVE_OR(hex)` where they called `o_hex()`. Native code reaches them through their wrapper, so the wrapper
  logic (options, return-site rules) stays.
- `native_check.c`: `RECOMP_NATIVE=off|on|check`, `RECOMP_NATIVE_ONLY`, `RECOMP_NATIVE_SKIP` and
  `RECOMP_NATIVE_EVERY`. The check runs at each root, an entry from recompiled code into the set. Steps:
  - g_mem becomes read-only, then fork().
  - The child runs the recompiled function. The parent runs the native one, and both note every page they write.
  - The check compares every byte of those pages, the random calls (argument and result, in order), eax or st0, the
    x87 top, and ebx, esi, edi, ebp and esp.
  - Stack bytes below the esp after the return are leftovers. The check counts them and takes the recompiled values.
    Any other difference stops the run with exit code 86 and a report line.
  - The parent then takes the child's stack pages and registers, so a check run plays the recompiled game.
- `native_utils.c`: utils_random 0x90cfc0 and rand 0x946a04, the first leaf. Check over 2 days with 1 call in 1000
  checked: 9,210 checks, no difference, 3.3 ms a check.

## Slices and owners

The slices run in parallel (lead decision of 6 December: the fill_shortlist_slot subtree and the club loop roots go
at once). Each helper works in its own worktree branch cut from ef7f09414, in its own file
`src/recomp_rt/win/native_<group>.c`. The leaves land first in each merge round.

| Slice | Functions | File |
|---|---|---|
| N-leaves | 0x5408c0, 0x5407e0, 0x53d980, 0x53d740, 0x53ca90, 0x53b900, 0x5409b0, 0x4cf5a0, 0x4cf5f0, 0x600a50, 0x600e90, 0x5fd210, 0x5fea50, 0x5a0590, 0x5986b0, 0x8cca10, 0x8c7560, 0x8c5cf0, 0x8c5e40, 0x62ed70, 0x54c8e0, 0x54c5b0, 0x417c10 | native_leaves.c |
| N-fill | 0x83f3a0, 0x83bd00, 0x84b230, 0x8423f0, 0x843800 | native_fill.c |
| N-value | 0x840d80, 0x6e86d0, 0x544410, 0x544520, 0x544590, 0x7f7490 | native_value.c |
| N-score | 0x69d1b0, 0x7c6830, 0x69fc60, then 0x84a020, 0x84b6f0, 0x84af00, 0x84b180 | native_score.c, native_bids.c |
| N-select | 0x6e6340 | native_select.c |
| N-job | 0x844780 | native_job.c |
| N-join | 0x846920 | native_join.c |
| N-club | 0x83a730, 0x844660, 0x83b6e0, 0x843e10, 0x844540, 0x849ce0, 0x83cb40 | native_club.c |
| N3 (other track) | 0x842c00, 0x842e10 and their callees | its own |

## Proof per slice and at the end

- Each slice: a check run of 60 days (`RECOMP_NATIVE=check`, `RECOMP_NATIVE_EVERY` only for leaves called millions
  of times a day, with every root call checked for the club loop roots) with no difference. Cycles against the
  base build run at the same time (bench.py, s2001-leg0.sav, 60 days, PGO). The end save md5 with RECOMP_NATIVE=on.
- At the end: a full season with the turbo off alone, a same-game fan-out of 2001 to 2026 with RECOMP_CHECKS=1, and
  ctest.
- Where the md5 differs, the cause is stack leftover bytes. The check report lists the leftover counts and the esp
  offsets per root.
