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

## What could still pay

fill_shortlist_slot runs its candidate loop (0x83fa1a..0x840a81) at least 345 million times in 60 days, once for
each call of 0x8cca10 (0x83fecb), and 278 - 46 - 24 - 19 = about 189 s of the 436 s stay in the loop's own code and
its small callees. A host copy of the loop's filters (0x83fa25..0x8400da) is the only step with a chance of more
than 5 %. It needs a hook in the middle of the translated function (an `INSNS` entry of tools/recomp at 0x83fa25 that
can jump to L_840a81) and either host copies or callbacks of about 15 callees, among them utils_random 0x90cfc0
(0x83fff4, 0x840049), whose calls must stay in the same order. I don't know how much of the 189 s is the loop's own
code. Count the iterations and time the callees in one probe run before that work starts.
