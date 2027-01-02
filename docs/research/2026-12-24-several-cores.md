# The game day on several cores: matches and transfer market (issue 76)

This page goes on from `2026-12-06-nm-par.md` (match days on several cores). Code: `src/recomp_rt/win/match_par.c`,
`market_par.c`, `market_clubs.c`, `market_daily.c`, `native_fill.c`, `tools/recomp/multicore.py`.

Everything is off by default. Off, the program plays the game of the base, byte for byte (proof below). On, the results
differ from the one-core game, but they follow the game's rules and repeat exactly from a seed for any number of workers.

## Switches

- `RECOMP_MATCH_THREADS=<n>`: as before. It now also plays the simulated matches on the workers.
- `RECOMP_MARKET_THREADS=<n>`: the two loops of the AI transfer search run in n worker processes. macOS 14.4 or later on
  Apple silicon only. On other systems the switch does nothing.
- `RECOMP_MARKET_CHECK=1`: counts the writes of the market workers and compares each call of 0x548da0 with the original.

In a network game both switches rest, because both sides must make the same decisions.

## A fault of the match workers: virtual players

`VIRTUAL_STAFF::fill_fixture_squads` 0x90d2f0 tops a short squad up with made-up players. For a match that nobody watches
(-2) they always sit in the same 50 rows of three tables, 25 a side (0x90e760: 0x90e7d8, 0x90e88c). The original plays
such matches one after the other, so each match has the rows to itself.

The seed mode started all 32 matches of a batch in the game process before the first engine ran. So every short squad of
the batch played with the virtual players of the last squad that was filled. On one day of a test career this changed 20
of 63 matches, 17 of them in the score. The result still repeated for any n, so the md5 checks did not show it.

Now each match fills its own rows in its worker, and the rows go with the match to its finish.

## Match workers: other changes

- The start of a match (the squads, the engine and `init_match` 0x6b7f20 with the team selection) runs in the worker. This
  is the next step that `2026-12-06-nm-par.md` names.
- A batch holds 512 matches, not 32, so a day forks once. A slot of the arena is 512 KB.
- `SimulatedStats::play_daily_matches` 0x84be20 plays its matches on the workers too. The sites are 0x84c339 and 0x84c4e3.
  The function never sets the word +0x38 of the fixture on its stack, which the match reads as the rule for extra time
  and penalties (0x6bfeb1, 0x6bff82). In the seed mode the word is 0.
- `FILE_LLIST::add_node` 0x58e340 is a noted call: the end of an injury writes to `injury_history.tmp` (0x62e7bd).
- A match that a worker cannot play (a file call, a full list, a worker that ended) plays in the game process. Before, it
  stopped the run.
- The memo of team selection scores (`teamsel.c`) runs in the seed mode.

## Transfer market

The workers are forked once a game day with `g_mem` shared, so they see the live memory. In a worker the memory is
read-only, and a write makes a private copy of the page. The game process waits while a job runs. A worker only computes.
The game process applies the results in the original order. An item that a worker cannot decide goes back to the game
process, which runs the original code for it at its turn.

- `fill_shortlist_slot` 0x83f3a0 (`native_fill.c`): the rows of the candidate lists, in pieces of 256.
- `add_player_to_club_shortlists` 0x842c00 and 0x842e10 (`market_clubs.c`): the clubs, in pieces of 32.
- `staff_pick_favoured_team_mate` 0x548da0 (`market_daily.c`): not on the workers. It does the plain reads first.

Each candidate takes its random numbers from a stream of its own, so n does not change the result.

With the switch on, the functions of `native_held` run native. They change 2 bytes in 9 days of play: a word of a record
of `staff history.tmp` that the game writes from its stack without setting it.

## Changes that also run with the switches off

- 21 more functions of the match engine have native copies by `tools/native/native_tr.py` (`nmatch_pass.txt`).
- The usual path of `random` 0x90cfc0 is a leaf function.
- A game in play keeps its three history files open (`files.c`). A day of 63 matches opened them 580 times.

## Proof

The save is a 2010/11 career in October 2014 with a big database (410 MB). The runs have no window
(`RECOMP_SEASON_JUMP`, `RECOMP_FULL_PLAY=1`, `RECOMP_FIXED_CLOCK=1`). "Base" is `043ae827`.

| Run, 3 days | End save md5 |
|---|---|
| base | 506d38ef4e880dba9b09661c31c45795 |
| this branch, switches off | 506d38ef4e880dba9b09661c31c45795 |
| this branch, 8 match and 8 market workers | 86be0fa138ab05b7b9453b8eca6e345b |
| this branch, 3 match and 3 market workers | 86be0fa138ab05b7b9453b8eca6e345b |

The same code on 0.8.13 played 108 days, with the January window. Switches off gave the save of the released app
(eb195207...). 8 + 8 and 5 + 3 workers gave one save (a04ca017...).

## Measures

MacBook Air M2, the same save, on 0.8.13. Seconds for each game day:

| Run | Released app | 8 + 8 workers |
|---|---|---|
| 5 days, no window | 5.97 | 1.5 |
| 108 days, no window | 8.14 | 2.0 |

The market after 108 days, three seeds on each side:

| | One core | Workers | Difference of the means |
|---|---|---|---|
| Moves | 5,331 to 5,354 | 5,294 to 5,378 | 0.0% |
| Transfers | 3,022 to 3,055 | 3,031 to 3,118 | +0.9% |
| Loans | 824 to 841 | 799 to 846 | -1.5% |
| Money spent (£ million) | 1,821 to 1,889 | 1,833 to 2,052 | +3.0% |
| Clubs that bought | 1,170 to 1,189 | 1,161 to 1,200 | -0.3% |

## Limits

- No full season, and no real network game.
- Only one Mac (M2). The Windows and Linux builds are not made or run.
- The market part needs `minherit`, `mach_vm_remap` and `os_sync_wait_on_address`. Linux needs another way to share the
  memory.
- The background match of 0x6b4387 and the human's watched match keep the original path.

## Sources

Some steps were read against the Rust port of the game (github.com/CM0102-Rust/CM0102, MIT) and checked at the addresses.
