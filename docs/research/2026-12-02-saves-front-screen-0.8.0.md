# Saves on the front screen (0.8.0 slice 19, issues 77 and 78)

Method: disassembly of `clean-3968/cm0102.exe` (capstone), the Ghidra dossiers of 0x58f7c0 and 0x5ed300. Addresses in hex.

| Function | Address | What it does | What we change |
|---|---|---|---|
| setup_build_setup_game_screen | 0x81bab0 | Fills 9 menu items (0xd4 bytes each, id at +0xcc, ids 1 to 9) on its stack and calls the menu builder at 0x81bcc5. | Nothing here. The wrap of 0x5ed300 (database.c, from 0.6.0) makes the grid. Slice 5 made it nine cells in five rows of 78 pixels. Slice 19 makes it ten. |
| gui_add_menu_buttons | 0x5ed300 | Puts the items in a grid, row by row, columns taken from argument 5. A last row that is not full is centred (the item loop of the Ghidra code: items left < columns). | The call from the start screen gets count 10, rows 5. Item 8 is the new button, item 9 is Extras, so items 0 to 7 keep their cells and click points. |
| setup input | 0x81bd70 | Item id 3 opens the load list (0x81ca55). A pending choice is read when 0xb77c84 is not 0: 0xdd6be0 = 4 or 5, path string at 0xdd6be4 (0x81c4c0..0x81c53a), then load_game_data. | The wrap handles the new id 0x7d50: it sets the two globals, sets 0xb77c84 = 1, and calls the original with item -1. |
| open_file_dialog | 0x58f500 | Stores 14 arguments as screen parameters and allocates three 0x104 byte strings with operator new 0x944cf1 (0x58f556, 0x58f57a, 0x58f5bc). | Nothing. |
| file_dialog_build | 0x58f7c0 | Lists the files of a directory search (file_find_first 0x4c0aa0, FindFirstFileA) in the order of the find, one row each, no sort. | Nothing. The order comes from the find (files.c). |
| file_dialog_input | 0x58ff80 (tail 0x590901..0x59093a) | On a valid choice frees two strings, sets 0xdd6be0 = parameter 12 and 0xdd6be4 = the path string, returns -9. The path is `_makepath` 0x945b13 (0x59087e): folder, backslash if missing, name. | Nothing. |
| load_game_data | 0x82a9c0 | Loads a save. The runtime wrap (season.c) refuses a damaged season part or a newer version with a box before the original runs. | Nothing. The button meets the same checks as a choice from the list. |

## Decisions

- Order (78): a find of the mask `*.sav` returns its names newest first (time of last change, then name). Other masks keep the folder order. The Save dialog and the Delete dialog use the same find, so they also list newest first. No option: the spec names none, and the order is display only.
- Button (77): "Restore Last Saved Game", the first cell of the fifth row, next to Extras. The text is fixed (no save name in it), so a different save changes no text in memory. With no loadable save the text is grey and the id is 0, as the original greys Network Play.
- The newest save is the first name of the same find that ends in .sav, is not `temp_save_file.sav`, is not a folder, fits the path string of the dialog (0x104 bytes, folder and backslash included), has the archive header that the list tests (check_saved_game_file 0x838e10 via 0x9331c0: 12 bytes, first dword 1 to 4, second dword 0x16) and is not refused by the load wrap (season.c `season_save_refused`: no season part with a lost key competition name, a damaged season part, damaged rule options). The build of Setup Game asks with a pure read that changes no state. The click asks again with the news fields of the season part, which only `season_change_part_read` can read and which sets game state, so that test runs at the click (the load that follows sets the state again) and never while a game runs. With none the button is grey.
- Why the refusal test: a load that returns 0 from 0x82a9c0 with neither 0xdd7134 nor 0xdd7138 set ends in the box and exit(-1) at 0x81c60f..0x81c67d (0x81c54b..0x81c67d). The season.c wrap returns 0 for a damaged or newer part, so the button must not queue such a save.
- A save that fails inside the original's own load (a damaged body, another database) meets the same exit as a choice from the list. The button adds no check for that.
