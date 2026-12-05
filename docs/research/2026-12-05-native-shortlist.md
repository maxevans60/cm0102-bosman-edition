# Host copies in the shortlist search (issue 76, 5 December 2026)

Track C of the speed work: host C copies of `Shortlist_Manager::fill_shortlist_slot` 0x83f3a0 and its hot callees,
checked against the recompiled code. Evidence: `run-logs/speed-native/` (outside the repo).

## Method

- Benchmark: the July 2002 save with all nations, 60 game days on holiday, seed 1. Each step ran at the same time as
  the recompiled code (`bin-base`), under `/usr/bin/time -l`. Seconds vary by 10 to 30 % with the load of the Mac
  (18 cores, 6 of them fast), so the cycles of the game process are the main number.
- Check mode: `RECOMP_HOT=check` runs the host copy and the recompiled code from the same state on every call and
  stops at the first difference in the registers, the stack bytes the call writes and the static memory.

## Results

| Step | Cycles against the recompiled code | End save | Kept |
|---|---|---|---|
| Date::days_since 0x54cdb0 and days_to_end_date 0x85fa00 | -2.3 % (head run), -2.7 % and -2.2 % (two earlier runs) | equal | on the branch, under the 5 % bar |
| get_future_transfer 0x8cca10, the case with no future transfer | a further -0.4 % | equal | no |
| Prefetch in the candidate loop of 0x83f3a0 (two commits) | -29 %, then a further -3.7 % | equal | yes |
| value_player_for_club 0x840d80, score_staff_for_job 0x69d1b0 | not built (see below) | | no |

The check run of the head binary played the 60 days with 603,859,889 checked date calls and no difference, and its
end save has the same md5 as the recompiled code (7d9536e2...). The save md5 differs from the 244cbd02... of
`run-logs/speed-bench`: the base binary of this track gives 7d9536e2... too, so the difference comes from the run
folder, not from the copies.

## The date copies

`Date::days_since` 0x54cdb0 (thiscall, a Date of 8 bytes by value, ret 8) gives this - arg in days. A Date holds the
day of the year (int16) at +0 and the year (uint16) at +2.

- 0x54cdb3..0x54cdf7: the first call sets bit 0 of 0xae2418, the static date 0xae2470 and an atexit entry
  (0x94627a). The copy leaves that call to the recompiled code.
- 0x54ce05..0x54ce29: years equal. ecx = (arg.day > this.day), no call.
- 0x54ce2f and 0x54cebd: years differ. It calls 0x417c10, which copies this to 0xae2470 and the static date to
  [esp0 - 8], and leaves ecx = 0 (0x417c15 overwrites its own push).
- 0x54ce4f..0x54cead (arg year above): subtracts the days of the years this.year - 1 to arg.year - 2. The year is
  (si - 1) & 0xffff, so a year 0 counts 65535 first.
- 0x54ced9..0x54cf34 (arg year below): adds the days of the years arg.year to this.year - 1.
- 0x54cf3a: the static year becomes arg.year. 0x54cf41..0x54cf57: edx = this.day - arg.day, eax = the sum + edx.

`STAFF_CONTRACT::days_to_end_date` 0x85fa00 pushes today ([0xae2c94], [0xae2c90]) and calls 0x54cdb0 with
ecx = this + 0x2d, the end of the contract.

A contract with no end date has year 0, so the original counts about 2000 years one by one. The copy counts the leap
years in one step: y % 4 == 0 and (y % 100 != 0 or y % 400 == 0), as the code's tests at 0x54ce5c..0x54ce98 give.
ecx ends as the last year, or 0x190 when that year reached the % 400 test.

The self-test (ctest `qsort6`, `RECOMP_QSORT_TEST`) runs 16,384 calls: years 0 to 65535, both orders, equal years,
negative days and 6,000 random pairs from year 0 to 3000. Two faults put into the copy (the year 0 step and the
% 400 count) gave 602 and 5,355 differences.

## The future transfer copy (not kept)

`TRANSFER_MANAGER::get_future_transfer` 0x8cca10 (thiscall (player, out), ret 8): when bit 0x10 of
[[this + 0x86e] + id * 8] is clear (0x8cca4c), it builds an empty LLIST (0x68d020), destroys it (0x68d040) and
returns 0. The copy of that case passed its self-test, but it saved only 0.4 % of the cycles. The code is kept in
`run-logs/speed-native/hot_shortlist-with-ft.c.txt`.

## Why the other steps stop

A probe (not committed, `run-logs/speed-native/probe.diff`) timed the functions over the 60 days (436 s):

| Function | Calls | Inclusive time |
|---|---|---|
| fill_shortlist_slot 0x83f3a0 | 31,526 | 278 s (64 %) |
| value_player_for_club 0x840d80 | 44,946,558 | 46 s (11 %) |
| score_staff_for_job 0x69d1b0 | 44,042,173 | 24 s (6 %) |
| get_future_transfer 0x8cca10 | 345,674,345 | 19 s with the probe's own cost |

- A host copy of a function saves only the time of its own code: its callees still run as recompiled code.
  value_player_for_club spends most of its time in match_man_score_player_for_selection 0x6e6340 and
  database_get_reputation_scope 0x5408c0, and score_staff_for_job in _ftol 0x945640 (106 calls in its code) and
  PlayerStats::get_language_fluency 0x7c6830. The time of their own code is under 5 % of the game.
- The `sample` profiles are not reliable for this code. The 60 s profile put days_since at 13.8 %, and the copy saved
  2 to 3 %. In the whole-run profile, the "self" time of 0x83f3a0 sits at the return addresses after its calls
  (for example after the calls of 0x8c7560 and 0x8cca10), so it belongs to the callees. Measure a step by the cycles
  of a whole run.

## The candidate loop: a probe, then a prefetch

A second probe (not committed: `run-logs/speed-native/probe_loop.c.txt` and `probe_loop_edit.py`, which edits the
generated o_0083f3a0) read the clock at each call site of 0x83f3a0 and at the labels 0x83fa25 (the loop head),
0x8400da (the end of the filters) and 0x840a81 (the next row). It counts the time between them as the loop's own
code or as its callees. cntvct_el0 went backwards on this Mac, so the probe reads mach_absolute_time (about 6 ns a
read, 8.2 billion reads in a run).

| 60 game days | Loop passes | Filters 0x83fa25..0x8400da, own code | Filters, callees | Whole run |
|---|---|---|---|---|
| without the prefetch | 748,718,659 | 181 s | 115 s | 622 s |
| with the first prefetch | 748,718,659 | 65 s | 80 s | 446 s |

181 s of own code for 749 million passes is about 240 ns a pass, for about 100 instructions of the original. The
code waited on memory: each pass reads a staff record of 110 bytes at [0xae23bc] + id * 0x6e (0x83fa37..0x83fa47),
its contract link at [0xae2d0c] + id * 0x4f (0x83fb44..0x83fb53, and get_contract 0x4cf5a0 at 0x4cf5bc..0x4cf5c9),
and the contract at [[0xae1050]] + link * 0x50 (0x4cf5d5..0x4cf5dd), for a staff id from the row [rows + row * 12]
(0x83fa30). The rows end at [esp + 0x8c] (0x83f9fc..0x83fa07).

`tools/recomp/shortlist_prefetch.py` puts a call of `rt_shortlist_prefetch` (hot_dates.c) at the loop head
(0x83fa25, edx = the rows, ecx = the row). For the row 8 on it prefetches the link and the staff record; for the row
4 on the contract and the records that the staff record points to: +0x61 (read at 0x83fb39 and 0x83ff42), +0x39
(0x83fbb8, 0x83fc56) and +0x1a (0x83fb63, 0x83ff66). A prefetch loads a cache line and gives the program nothing, so
the game cannot change. `RECOMP_PREFETCH=off` turns it off in the same program, and `RECOMP_PREFETCH=<near>,<far>`
sets the distances (4,8 and 8,16 gave the same cycles).

| 60 game days, at the same time | Cycles | Seconds | End save |
|---|---|---|---|
| the first prefetch, on / off (same program) | 1.050 / 1.488 x 10^12 (-29 %) | 436.5 / 643.2 | equal |
| the pointed-to records too, against the first prefetch | -3.7 % | 397.0 / 410.4 | equal |

The branch head (date copies and both prefetch commits) against the recompiled code, at the same time: 0.964 against
1.497 x 10^12 cycles (-36 %), 329.2 s against 531.4 s, the same end save (7d9536e2...).

The check runs (`RECOMP_HOT=check`) of both versions found no difference in 603,859,889 date calls and gave the same
end save.

With the prefetch, the loop's own code is 65 s of the 446 s probe run, and part of that is the probe's own clock
reads. That is under the 15 % that the lead set for a host copy of the filters, so the copy was not built. Such a
copy would still have to call about 15 recompiled callees, among them utils_random 0x90cfc0 (0x83fff4, 0x840049)
in the same order.

## Other loops (second probe)

A third probe (not committed: `run-logs/speed-native/loops/probe_funcs.c` and `probe_funcs_edit.py`) timed seven
functions, their loop heads (labels that a jump from a higher address reaches) and their call sites, over 60 game
days with the prefetch of 0x83fa25 on (368 s run, 5.7 billion clock reads). The time from a loop head to the next
head or return counts for that head.

| Loop (head) | Passes | Own code | Callees | Share of the run | Step |
|---|---|---|---|---|---|
| add_player_to_club_shortlists 0x842c00, clubs (0x842d97) | 107,192,880 | 2.9 s | 61.5 s | 17 % | prefetch, kept |
| value_player_for_club 0x840d80, club staff (0x841030) | 186,365,354 | 6.4 s | 24.8 s | 8 % | none |
| value_player_for_club 0x840d80, club staff (0x841103) | 127,875,146 | 4.0 s | 12.3 s | 4 % | none |
| score_staff_for_job 0x69d1b0, no hot loop (body) | 44,042,173 calls | 13.3 s | 23.4 s | 10 % | none |
| update_staff_status 0x843e10 (head at 4) | 601,280 | 0.0 s | 66.9 s | (fill_shortlist_slot) | none |
| daily staff pass 0x5ce2d0, staff (0x5ce33c, counted at 0x5ce3f6) | 6,539,913 | 1.3 s | 27.4 s | 8 % | prefetch, 0.2 %, not kept |
| CONTRACT_MANAGER::daily_update 0x4c7ac0, staff (0x4c7de0) | 6,587,460 | 0.4 s | 24.2 s | 7 % | prefetch, 0.2 %, not kept |
| SimulatedStats::play_daily_matches 0x84be20 (head 9) | 12,803 | 0.0 s | 21.7 s | 6 % | none |

- 0x842c00 walks all clubs ([0xae2d1c], counted to [0xae235c]) for one player and calls
  try_add_player_to_club_shortlist 0x842e10 with the club record [0xae23b4] + id * 0x245. 0x842e10 reads the
  manager at club + 0xcf through human_manager_is_human_club 0x600a50. At 0x842d97 `rt_club_loop_prefetch` loads
  the club record of the club 8 on (up to +0xd2) and the manager record of the club 4 on.
- The loops of 0x840d80 read the 7 staff pointers of one club at club + 0x1b3 (0x84102a, 0x8410fd). The callers ask
  for one club many times in a row, so these records stay in the cache. The time is call cost and code.
- The staff loops of 0x4c7ac0 (ebx += 0x6e at 0x4c9d31) and 0x5ce2d0 (ebp += 0x6e at 0x5d586b) take about 4 µs a
  staff member, nearly all in callees. A prefetch of the contract and of the records at +0x61, +0x39 and +0x1a
  four and eight members on gave 0.2 % fewer cycles.
- 0x84be20 spends its time in the match engine (1.7 ms a pass). It does not wait on memory.

| 60 game days, at the same time | Cycles | Seconds | End save | Check run |
|---|---|---|---|---|
| club loop prefetch against the head before | 0.951 / 1.002 x 10^12 (-5.1 %) | 417.4 / 433.6 | equal | no difference |
| staff loop prefetch against the club loop prefetch | 0.947 / 0.949 x 10^12 (-0.2 %) | 366.2 / 366.2 | equal | no difference |

The branch head (date copies, the prefetch of 0x83fa25 and of 0x842d97) against the recompiled code, at the same time:
0.892 against 1.436 x 10^12 cycles (-38 %), 267.1 s against 423.8 s, the same end save (7d9536e2...).
