# No foreign player limits (0.8.0 slice 7, issue 73)

Read in the code of cm0102.exe 3.9.68. Earlier work: `2026-10-16-foreign-and-tactics-positions.md`.

| Address | What it does | With the option on |
|---|---|---|
| 0x8cf6b0 | Fills the 42-byte restriction record of a fixture through the nation's rules object (vtable +0x1c): +0 to +2 foreign, +3 to +5 non-EU, 0xff none, +0x16 and +0x17 age. Two callers: 0x8cf7e0 and the player status 0x4849f0 | +0 to +5 become 0xff. The age rule stays |
| 0x8cf7e0, 0x8cf880, 0x6dbc50, 0x6e8910, 0x7260f0, 0x45ccf0 | Read that record: the check of a team sheet, the pick of a computer club, the box before a match, the Next Match tab | Unchanged code, no limit |
| 0x8e8560, 0x8e8800 | Base `can_sign_player` (codes 0x14 and 0x15) and `can_make_offer` (0x14): caps +0x13 and +0x14, with Turkey and Spain by division. Then the windows | 0x53d980 answers 0 in them |
| 0x666d40, 0x666e20 | Japan: five foreign players (0x11) | the same |
| 0x7d3ef0, 0x7d4040 | Portugal: 6, 5 or 4 non-EU players (0x15) | the same |
| 0x859780, 0x859850 | Spain: non-EU signings (0x15) | the same |
| 0x8ce990 at 0x8cec7b | `can_club_bid_for_player`: no foreign player for a Turkish club outside the top division (0x28) | the same at this call |
| 0x53d980 | 1 when the person is foreign to the nation. 74 calls | 0 at the 28 calls above, else unchanged |

The rules objects of all 28 nations and of Europe are in their vtables (`can_make_offer` +0xc, `can_sign_player` +0x10,
fill +0x1c). The other overrides of the two checks (Argentina 0x40a860, Belgium 0x424d30, France 0x5c1830, Germany
0x5e00e0, Italy 0x661520 and their offer checks) test windows, divisions and counts of signings, then call the base.

European cups: the object of Europe uses 0x5832c0, which writes no limit. The registration of 25 players
(0x85a9b0) does not ask for a nationality in its function; it stays.

Left alone: the Basque clubs (0x53d7f0, codes 0x19 and 0x1a), players of one nation who do not go abroad (0x27),
under-21 bytes +6 and +8, loan rules, work permits. These are not limits on a number of foreign players.

The caps +0x13 and +0x14 are not changed, so nothing of the option is in the rules objects. The July news of a nation's
limits is not sent with the option on.
