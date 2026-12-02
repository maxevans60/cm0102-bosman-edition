# Rule options: save part, Rules tab (0.8.0 slice 5)

Original: `clean-3968/cm0102.exe` 3.9.68, virtual addresses. Code: `src/recomp_rt/win/rules.c`, `save_part.c`, `options_screen.c`, `database.c`.

## Save part `bosman_rules.dat`

Little endian, 136 bytes, in the save container beside the parts of the game (docs/research/2026-10-17-season-save-part.md).

| Offset | Size | Field |
|---|---|---|
| +0 | 4 | format version: 1 |
| +4 | 4 | length of the part: 136 |
| +8 | 128 | one byte for each id of `rules_list.h`: 0 off, else the value |

- The part is written only when a byte is not 0. A save with every rule option off has no such part.
- No part: every rule option off.
- An unknown id or value counts as off and goes back into the next save. So do the version and the bytes after +136 of a later version.
- The part is damaged when its size is below 136 or above 1 MiB, its bytes end early, its version is 0, or its length is below 136 or above its size. The load is then refused with a box before the original runs.
- A build before 0.8.0 loads such a save without its rule options. The save it makes has no part.

`zopen` 0x9326e0 opens a part by its exact name (0x93293b), and the load 0x82a9c0 extracts only `*.tmp` (0x82acbc), so the original skips the part, as it skips `bosman_season.dat`. The part goes in after `save_fifa_transfer_rules` 0x8395b0, before the save renames its file (0x82f684). It is read before 0x82a9c0 runs.

## Life of the values

- `create_game` 0x828110: the options of that moment. A create that fails turns them off.
- `load_game_data` 0x82a9c0: the part of the save. `free_game_data` 0x82ff40: all off.
- The database load 0x524d50 runs before the game is made: code there uses `rule_data_value`. Start New Game 0x81ce00 loads the data again when `load_all_players` or `real_new_players` is not as at the last load (`rules_data_stale`).
- A network host makes or loads its game through the same two functions. A joiner runs only `run_network_client` 0x7fdc00 and no game, so every rule option is off in its program.

## Screens

- `Area::layout` 0x403350 gives an area a scrollbar (0x403600) when it shows fewer rows than its last row + 1. `Area::set_scroll_row` 0x403320 sets +0x1fc, the first row of the next draw (read at 0x403661 and later). The first row of now is +0xb96, the scrollbar flag +0xbed. The save list of the file dialog (0x58f7c0) is such an area.
- The menu builder 0x5ed300 fills rows from the left and centres a last row that is not full. Setup Game has 9 items again, as in the original, in 5 rows of 78 pixels to y 535.
