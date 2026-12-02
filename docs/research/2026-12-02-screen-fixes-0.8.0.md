# Screen fixes (0.8.0 slice 18: issues 60, 82, 83, 103, 105, 118)

Original: `clean-3968/cm0102.exe` 3.9.68. Every address is in the original. "Code" marks a fact from the code (Ghidra dossiers in `funcmap-work/dossiers/`, the translated instructions). "Inference" marks a conclusion that no run proved: no game ran in this slice.

Each change is display only: no game memory is written, no random draw is made. Every change has an option whose default is today's look. With an option off, no code of this document runs, except two getter wraps that only remember a value.

## 60 Bigger text, side bar text

- Text size. The 59 size, baseline, cursor and line height constants of the font engine are listed in `2026-10-16-hd-text.md` (line draw 0x5e5160, text width 0x5e5ad0, text height 0x5e5cd0, text box 0x5e6d80). `tools/recomp/text_size.py` turns them into `rt_text_size(v)`. With `text_size = large` in widescreen, v is multiplied by 1.2 (9, 10, 14, 16, 18, 20, 22 become 11, 12, 17, 19, 22, 24, 26). Read once at start, as the display mode: the same save plays another day, like another display mode (Q152; the 0.5.1 research measured it). The bitmap fonts ("Traditional") keep their size. Inference: lists lose rows (about 1.2 times the text height), screens with fixed rows may clip. Not run.
- Side bar text. Function 0x75db00 (`menubar_build`, Menubar.cpp) builds the side bar. Code: its labels (0x804100), cell buttons (0x8040a0) and widgets (0x55f990) pass font 1 (see the dossier: `0xc, 1` and `0x1021, ..., 0x2c, 1`). With `side_bar_text = large` in widescreen mode (classic mode keeps font 1, because the side bar is 90 pixels wide there) the runtime changes font 1 to the largest of the fonts 3 (14 pixels), 2 and 1 in which the text takes at most two lines of 127 pixels (the item area, 81 of 800 pixels, is 129 wide at 1280), before the original runs, for calls whose return address is in 0x75db00 to 0x7615d0 up to 0x7615d0, which takes in `menubar_add_separator` 0x761260 and the Change Player menu 0x7612c0 (`menubar_add_change_player_menu`). Popup items (widget style 0x10 or 0x1000010) keep their font. Seen in a game: every item has font 3 at normal text size; with `text_size = large`, "Competitions" does not fit in font 3 and has a smaller one. The width of a text is the game's own (0x5e5ad0).

## 82 Match rating colours

- Player Ratings view. 0x722ed0 makes seven widgets per row (number, two card boxes, name, event, rating, goals), team 0 first, and keeps the number label of row 0 in node slot 0xd (0x7ff270 call at 0x7230c5). 0x723350 sets the rating text of widget base + 5 + 7 per row to `"%d"` of the byte at record + 0x35 (record = match summary + 0x190 + team * 0x625 + row * 0x49), and leaves it empty for a substitute (row 11 or more) whose byte +0x32 is 0x80 or more (0x723636). Code: both dossiers. After 0x723350 the runtime writes the colour at widget + 0x78 (the field `columns.c` already writes for conditions) and sets the same text again.
- Tactics screen, Match Rating view. Function 0x8ab150 gives the rating byte (+0x1b of the 0x1be record) in al. Code: disassembly. The runtime remembers it and colours the next label of font 2 whose text is that number, only while the tactics screen builds.
- Bands: 1 to 4 red, 5 and 6 amber, 7 light green, 8 and more bright green (the colours of the condition bands). Option `rating_colours`, off.

## 83 Smaller card icons

Code: 0x722ed0 gives each team 8 columns with the weights 14, 1, 5, 1, 70, 21, 7, 7. The two card boxes are labels in column 2 (weight 5), and 0x723350 sets them to the flags 0x20030 and 0x40030 (a whole box, or two halves). With `card_icons = small` the runtime gives column 2 the weight 3 and the gap after it (column 3) the weight 3, so each box is 40 percent narrower at the same row height (a portrait card) and the total width stays. Option `card_icons`, normal.

## 103 Assist icons

- Code: `player_search_record_scouted_club_match` 0x7bd310 copies fields of the same 0x49 record into the ten-match ring of the player search: goals (+0x21 to ring +0x16), conceded (+0x22 to +0x18), assists (+0x27 to +0x17), yellow cards (+0x2c), red cards (+0x2d) and rating (+0x35).
- Confirmed (2 December 2026, dossiers): record +0x27 is the assists count. `CONTRACT_MANAGER::update_after_match` 0x4ca6d0 pays `record[+0x21] * contract[+0x10]` (goal bonus) and `record[+0x27] * contract[+0x14]` (the second bonus field, the assist bonus of `STAFF_CONTRACT::set_bonus` 0x85f7d0). A third payment, with contract[+0x18], happens when the record byte +0x22 is non-zero (and a local flag is 1); the pseudocode multiplies it by +0x27 again. Read that as the clean sheet bonus and treat it as unproved: the function map calls ring byte +0x18 "goals conceded". `PlayerStats::record_match` 0x7c0d70 adds +0x21 to stat 2 (goals) and +0x27 to stat 6, which `compare_players_by_assists_then_name` 0x487360 sorts as assists.
- Display: a new column after the name (weight 8). Its labels are made after the build and updated after each 0x723350, as the condition column of `match_columns`. The text is "A" for each assist up to 3, then "Ax4" and so on, in light cyan. Option `assist_icons`, off.

## 105 Goal difference column

- Code: the league table of 0x491380 is an area of 11 columns (area create 0x491c27, weights 4, 2, 16, 0 or 4, then 4 for each of seven number columns). Columns 4 to 10 are Pld, Won, Drn, Lst, For, Ag, Pts: heading labels at 0x491c64 to 0x491e3a (Ag at 0x491dfe, strings 0x990b3c to 0x990ae8) and row labels at 0x4921bc to 0x492325 (For at 0x4922ab, Ag at 0x4922e5). The Overall, Home and Away views share this code (inference: only one row loop was found).
- With `goal_difference = on` the area gets 12 columns (the weight of Pts is repeated), the widgets of column 10 move to 11, and a GD heading and a GD cell (For minus Ag, from the two label texts that the build made) are made in column 10 after the Ag label. The data, the sort and every decision stay. Option `goal_difference`, off. Works in classic and widescreen (the club column loses about 7 percent of its width).

## 118 Squad list in three columns

Code: the squad list 0x456900 shows its Position(s) view (node slot 7 bit 1) as one area of 8 columns made at 0x45ae41, two halves of 4. The call at 0x45ae41 is shared by the single-area views of the list (others set other column counts), so the runtime tests the column count 8 and the view flag bit 1 of node slot 7 before it changes the call. After each player: `add ebx, 4` (0x45c013), `cmp ebx, 4` (0x45c016), `jle 0x45cae7`, else the next row with ebx 0 (0x45c01f). With `squad_columns = three` in widescreen, the area create gets 12 columns (the weights of the second half repeated) and `rt_squad_edge()` replaces the 4 of the `cmp`, so a third player stands in each row at columns 8 to 11. Inference: the click ids, the order and the scroll are by area row and button data, so they need no change. Not run.

## Not built

Nothing of the six issues is left out. Every behaviour above is unproved in a run: see `lead-notes/not-tested-0.8.0/s18.md`.
