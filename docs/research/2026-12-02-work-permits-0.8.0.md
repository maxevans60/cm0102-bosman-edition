# No work permits (0.8.0 slice 25, issue 212)

Read in the code of cm0102.exe 3.9.68.

| Address | What it does | With the option on |
|---|---|---|
| 0x8c7560 `player_needs_work_permit` | (player, club, flag). 1 when the club's nation has the permit group (+0x76 is 14), the player is not of the EU (0x53d740) and, with flag 0, holds no permit. 33 calls | 0, except at the four calls below. No player: the original runs |
| 0x8c7950 `is_work_permit_granted` | The decision. Called after 0x8c7560 (0x8c38b0, 0x8c7690, scouts 0x7b3e20 and 0x7b62a0) or from 0x84b180 | Not reached |
| 0x84b180 | The shortlist check of computer clubs. Asks the nation, 0x53d740 and 0x8c7950 itself. Three calls | 1 for a player with a nation |
| 0x8c6eea in 0x8c6e60, 0x8c7e5d and 0x8c7fa3 in 0x8c7e20, 0x8bf62a in 0x8bf400 | Keep the list of permits (+0x93a): new game, a move, a loan of the database | Unchanged |

The list stays because 0x8c7330 gives a player the nationality of the club's nation when his entry is five years old,
and 0x8c6e60 does the same at a new game. With an empty list, players in the United Kingdom would never get it, and
would count against the non-EU limits for ever. The list by itself refuses nothing and sends no news: the pick scores
(0x6e2f20, 0x6e6340) and the contract screen (0x87cd90) ask 0x8c7560 after they find an entry.

The Brexit rule is in the wrap of 0x8c7560 (season_kind_nation.c). The option comes first. The July news of that rule
is not sent with the option on.
