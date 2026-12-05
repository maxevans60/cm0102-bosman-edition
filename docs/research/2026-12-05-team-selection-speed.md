# Team selection speed (issue 76, 5 December 2026)

Track G of the speed work: `MATCH_MAN::pick_team` 0x6dbc50, `match_man_assign_players_to_positions` 0x6e2000 and
`match_man_score_player_for_role` 0x6e2f20. Code: `src/recomp_rt/win/teamsel.c`. Evidence: `run-logs/speed-teamsel/`
(outside the repo).

## Method

- Benchmark: the July 2002 save with all nations (`run-logs/0.8.0-joint/s2001-leg0.sav`), bench.py, 60 game days or
  a season (365 days), each step at the same time as its reference, under `/usr/bin/time -l`. Cycles are the main
  number.
- The program must lie next to its `seasons/rules.tsv` (rules_report_check.rules_table). A program copied to another
  folder plays with no rules table. Its 60 days end with another save: the turbo-off save 7d9536e2... of this track and of
  track C comes from such a run; the runs of run-logs/speed-bench, with the table, gave 244cbd02.... Its season stops in October 2002 at "call to 0, which is not a
  recompiled function (from 0x6848fb)" (League::update_for_date 0x6847c0, after the MLS play-off). The runs below
  that cite a season had the table.

## The scoring function

0x6e2f20 is cdecl with 15 arguments (the callers pop 0x3c, 0x6e248b) and gives the score of one player in one place in
eax. arg 1 is the staff record (0x6e2f24), arg 2 the player data (0x6e2f70), arg 3 the pick (its +0x19, +0x1f, +0x35
and +0x19e are read at 0x6e3931..0x6e39ee), arg 4 the position mask (0x6e308c), arg 5 the flags, arg 6 the club and
arg 9 the floor of an early end (0x6e3ad9, 0x6e3bf8). It reads the condition (0x62c590), fatigue (0x62c3d0), injury
(0x62ed70), reputation (0x5407e0), form (0x7c1e30, 0x7c1950), contract (0x4cf5a0, 0x4cf5f0), work permit (0x8c7560)
and the judge's view of the ability (0x6e86d0).

0x6e2000 places the players by rounds (0x6e22ea..0x6e2556, at most 10000): each free player is scored for each place
(0x6e2406) and the player in that place again (0x6e2482). A second loop (0x6e2611..0x6e2a81) scores in the same way
(0x6e26ec, 0x6e295f), and a swap loop (0x6e2b60..0x6e2ea8, at most 100 passes) scores pairs of players in each
other's places. 0x6e2000 also calls itself (0x6e2b50).

## Probe (60 days, turbo 3, no rules table)

| Measure | Value |
|---|---|
| Calls of 0x6e2f20 | 54,163,654 (about 900,000 a game day) |
| Picks (pick_team) | 17,230 (about 3,100 calls a pick) |
| Time inside the calls | 19.2 s of a 142 s run, 354 ns a call |
| Calls inside a pick | 46,970,009 |
| Repeats of the 15 arguments inside one pick | 24,525,135 (52%), every one with the same eax |
| Calls by return address | 0x6e2964 29.7 M, 0x6e26f1 14.0 M, 0x6e2d10 3.9 M, 0x6e2db6 and 0x6e2e28 2.5 M each, the rest under 1 M |
| Static memory written (50,000 calls compared) | only 0xae1080 (12,287 calls), 0xae2428 (329), 0xae24c0 (12) |

Inside one pick the inputs do not change: the check below ran the recompiled code on 28.8 million repeats and found the
same eax, ecx, edx, saved registers and x87 top and control word each time.

## Step 1: a memo inside one pick (not the same game)

A call whose 15 arguments and x87 top equal an earlier call of the same scope (the outermost call of pick_team or of
0x6e2000) gives the earlier eax, ecx and edx and runs no code.

`RECOMP_TEAMSEL=check` (60 days, turbo 3, with the rules table): 54,220,121 calls, 28,884,848 repeats checked, 14,443
of them with all of .data and the heap compared, no difference. The written static words are scratch: 0xae1080 is
never read, 0xae24c0 is read at 0x54c96b only after Date::sub_days 0x54c8e0 writes it, and 0xae2428 at 0x54cd70 only
after 0x54cc30 writes it.

The memo still changes the game. The end save of 60 days differs, with the turbo off (5dfa2b74... against
7d9536e2...) and at turbo 3 (1df8ef98... against cfd442c1...). The cause is the stack below esp: a run that let the
recompiled code make every repeat and then put back the stack bytes below esp gave the memo's save (1df8ef98...), and
a run that put back the x87 registers instead gave the recompiled code's save. Some later code reads stack bytes that
a skipped call would have written. The first call and its repeat take different paths (their unused x87 registers
differ), so a copy of the first call's stack bytes gave yet another save. I don't know which function reads them.
One variant (a scope of a game day with a table that filled each day) gave the recompiled code's save at turbo 3,
and I don't know why.

So the memo is a test step, at `RECOMP_TURBO=4` only. There is no same-game step for normal play.

| Run, at the same time | Cycles | Seconds | Gain |
|---|---|---|---|
| 60 days: turbo 3 / turbo 3 with the memo (no rules table) | 351.8 / 330.2 x 10^9 | 106.2 / 101.9 | 6.1% |
| Season: turbo 3 / turbo 3 with the memo (speed-all, rules table) | 1,528.9 / 1,393.7 x 10^9 | 451.1 / 419.4 | 8.8% |

The `sample` profile gave 0x6e2f20 22.8% of a turbo 3 day, and half of its calls are repeats, but the memo saves less
than half of that: a repeat finds its data in the cache, so it costs less than the average call.

A scope wider than one pick is not sound: the pick (arg 3) of a later match can have the same address with other
contents. A test scope of 7 game days stopped at the duplicate test of pick_team (match_man..cpp 1225, 0x6dd421).

## Step 2: a cheap score for instant results (turbo level 4)

Track B2's level 4 (branch claude/speed-turbo4) gives each quick match the instant result of tier_a.c from the two
clubs' reputations (quick_simulate_match 0x6beeb0). The quick argument of init_match 0x6b7f20 comes from
match_day_can_quick_simulate 0x6b66a0 (0x6b4ae3..0x6b4af2). The picks of such a match change no result, so inside
that init_match 0x6e2f20 gives 4 x the original's fit value (the table 0xa15cfc, -150 to 100, by the fit of
position_keys.h) plus the current ability (player data +0x05), and 0xffffd8f0 for no staff or no player data, as
the original does at 0x6e2f61 and 0x6e2f76. pick_team still tests each player (injury, bans, eligibility, duty,
rotation), so the eleven can all play. The picked players still get the appearance, the man of the match 0x6d0f80
and the reputation update 0x6d1cc0.

| Season from July 2002, at the same time | Cycles | Seconds | End |
|---|---|---|---|
| level 4 of track B2 (`RECOMP_TEAMSEL=original`) | 1,285.4 x 10^9 | 356.4 | code 0, no box |
| level 4 with the memo and the cheap score | 1,100.0 x 10^9 (-14.4%) | 312.7 | code 0, no box |

In that season 88.1 million calls took the cheap score and 167.0 million went to the memo, which skipped 78.7 million
of them. The other calls come from picks outside a quick match and from the other callers of 0x6e2000 (the shortlist
0x83d512, 0x83d636, 0x83d7f9, the national squads 0x76d047 and others). They decide transfers and call-ups, so they
keep the original's score.

## Not built

- A reuse of a club's last selection: pick_team 0x6dbc50 is 1,800 instructions with 7 calls of utils_random 0x90cfc0
  and writes into the pick and the match objects. A reuse would have to repeat its availability tests.
- A lower cap on the swap passes of 0x6e2000 (100 at 0x6e2ea5) or its rounds (10000 at 0x6e2797) needs a change of
  the generated code. The swap loop makes about a fifth of the calls (0x6e2c2f..0x6e2e28).
