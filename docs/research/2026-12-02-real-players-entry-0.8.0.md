# Real new players: entry (0.8.0 slice 33, issue 208)

Original: `cm0102.exe` 3.9.68, virtual addresses, read in the code. Code: `src/recomp_rt/win/real_players.c`, `real_players_rule.c`, `youth_pool.c`, `youth_club_lists.c`, `season.c`. The list: `2026-12-02-real-players-0.8.0.md`. The names: `2026-12-02-name-rows-0.8.0.md`.

## The original

| Address | What it does |
|---|---|
| 0x7abac0 | Makes a new player in the slot of a retired person. Takes the first pool entry (+0x3c: player row, nation +4, second nation +8). A nation under 100 players can change (0x7abcd7). Languages come from the nations (0x7c6930). At the end the two picks of a club (0x7ad0e0 at 0x7acea2, 0x7ad590 at 0x7acf4f), then 0x538ec0 and 0x538bc0. |
| 0x7a6f10 | Signs a person for a club (staff, club, ret 8): first free place of the 50 (+0xd7), value, contract end, contract. The age is staff +0x18. Returns 0 with no place. |
| 0x7875e0, 0x7a8ba0 | A club with a human manager gets the news of the new player (0x7acec9 to 0x7aced6). |
| 0x540a50 | (club, &first, 1): not 0 for a club with a second team or a second team itself; first is 0 for a second team. 0x7ad0e0 leaves those out. |
| 0x535a80 | The load of a new game, for each person. Mental bytes +0x56 to +0x5d: 0 is drawn (0x535ea4 to 0x5360bd), then +0x5c and +0x5d change by nation +0x76 (0x5360cd). Positions, sides and feet: 0x536ef4 to 0x537640. Unknown attributes: 0x537675 to 0x537b90. |
| 0x538a02 to 0x538a5c | The last loop of 0x535a80 converts 18 attributes, vector places 14 to 31 of 0x53a610: value x 10 less CA (+5), from -200 to 200, halved. The others keep 1 to 20. Then 0x538ec0 and 0x538bc0 (0x538a62, 0x538a68). |
| 0x7ac4ee, 0x7ac504 | Reputations of a new player under 20: home rand(750) + 250 + 20 CA, world rand(20) + 1 + 5 CA, current home + rand(50). 20 and older: 30 CA (0x7ac001) and 15 CA. |
| 0x549ef0, 0x9b8448 | A Date: day from 0, year, and +4 is 1 when the day counts 29 February. The 3.9.68 staff have 0 there. |
| 0x537bb0 to 0x537bd0 | A goalkeeper (+0xf 20) with +0x2e below 8 gets rand(6) + 5 there. |
| 0x8b3640, 0x8b3c50, 0x8b49b0 | Training stays with the player row: manager +0x651d, 6 bytes a row, progress in the nibbles of +3 to +5. 0x538ec0 and 0x538bc0 take it off and put it back. Position training: +5 bit 0x10 and the rows at +0x6521 by staff id. |

## The change (only with `real_new_players` on)

- Before 0x7abac0: the due player with the highest PA (then the lower list row) takes the new player. Due: his entry season is later than the start season, and the running season (from 1 July) is his entry season or one of the two after it. A new player who keeps a nation from an empty youth pool is left alone. His nation goes into the pool entry, and nation +0x88 is raised for the call, so the nation does not change.
- With no retirements almost no new players come through (the option `retirements = none`), so almost none of the list joins.
- In the call both picks of a club give none.
- After the call and the regen fixes: names, birth date, age, nations, mental bytes, player bytes as the load makes them with `attr_ca`, both normalisations with `attr_ca` in +5, then the entry CA (at most PA), PA and the reputations. Then 0x7a6f10.
- Before the normalisations the training entry becomes that of a new game and the position training rows of the slot go, so nothing of the retired person stays.
- The clubs and nations of the list that a start database lacks take the other nation names.
- Unknown attributes take the rule at 0x537b0f (rand(7) + CA / 10 - 3). The load first copies from a similar player of the database, but no person of a running game has database bytes.
- The corrections of the reputations for single ages (0x7ac015 to 0x7ac1a0 and others) are left out.
- Club: long name and nation, then the other names. Names compare without case and accents. With 50 players, or with no club found: a club of his nation with a place, a division first, then the reputation nearest to 50 x CA, no second team.
- Before the first new player after a new game or a load, the list is compared with all persons of the game: same names (or common name) and birth date, a day more or less, and 1 January as unknown. A match is closed for good.
- A player with no place in those three seasons is dropped. A start in his entry season or later gives no late entry.

## Save part `bosman_real_players.dat`, version 1

Little endian, only with the option on and at least one key. +0 version, +4 length, +8 count, +12 zero, +16 count keys of 8 bytes: FNV-1a 64 over first, second, common name and birth date, each followed by a tab. Keys, not row numbers, so a later list can have other rows. A later version adds after the keys: this one keeps its version and bytes. Damaged: the game is not loaded, as for `bosman_rules.dat`. The original and older builds skip the part.

## Test aid

`RECOMP_REAL_PLAYERS_NOW=1`: every listed player is due. Up to 250 free agents a day go through 0x7abac0 as retired persons (0x7a8350). The birth year moves so that each has the age of his entry. `RECOMP_REAL_PLAYERS_LOG=1` logs each entry. `tests/seasons/real_players_check.py` checks a save against the log and the list.
