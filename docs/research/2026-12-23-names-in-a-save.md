# Names in a save (editor research GE2)

Date 2026-12-23. Original: `clean-3968/cm0102.exe` 3.9.68, virtual addresses, read in code. This research feeds the
app slice that edits names in a save (Bosman Editor E2). Tools: `tools/save/edit_names.py` (the edit),
`tests/schema/save_names_check.py` (the game runs), `tests/schema/save_check.py` (the save against the game's memory).
Schema: the new save keys `index_part` and `name_rows` (`tools/schema/make_schema.c`, `put_save_names`).

## Result

- A save holds the three name tables as whole tables: `first_names.dat`, `second_names.dat` and `common_names.dat`,
  60 bytes a row, the same layout as in a database. A person's name is three row numbers in `staff.dat`.
- The row count of each table is in the save's own `index.dat`. The load reads that many rows and adds none.
- A save can take a name that the database did not have. The new row goes after the last row of its table, with its
  own row as its id and the nation -1, and the count in `index.dat` goes up by one. The game loads such a save with no
  box, plays a turbo season with the daily checks and no check line, and writes the new rows and links into each later
  save.
- A change to a name that a row already holds needs only the link in `staff.dat`.
- One limit for the app: the game also keeps "name refs" of people in many save parts. A name ref holds the three
  name row numbers, the staff row and the birth date, and the game finds the person again by comparing the row
  numbers. A rename leaves the old refs with the old row numbers (section 6).

## 1. The name tables

| Offset | Type | Field | Evidence |
|---|---|---|---|
| 0x00 | text, 51 bytes | name | read and written whole, 60 bytes a row (0x550860, 0x550950) |
| 0x33 | s32 | id, its own row | the save writes a name link as this value (staff 0x52e434, 0x52e44e, 0x52e468; officials 0x52e128, 0x52e142) |
| 0x37 | s32 | nation | the name index 0x539750; below 0 or past the last nation is no nation |
| 0x3b | s8 | count, the weight of random name picks (the schema names it u8) | 0x539750 sums it per nation with movsx (0x539907, 0x53990e); 0x539b90 |

Links to the tables:

- `staff.dat` +4 first, +8 second, +0xc common. The load makes them pointers (0x532718 to 0x532777): a value below 0
  gives no row, any other value gives `table + value * 0x3c` with no upper bound check. The three tables are one block
  (0x529f07 to 0x529f4c), so a link at or past the count points into the next table, or past the end for common
  names.
- `officials.dat` +4 first, +8 second (0x5321d8).
- A staff row with no first, second or common name gets the first blank common name at the load (0x52d52e,
  0x53a5b0).
- `scout_manager.dat` holds copies: the scout of each search (+0x170, +0x174, +0x178) and each search result (+0,
  +4, +8). These are name refs (section 6).

## 2. The row counts: the save's index.dat

- A save holds `index.dat`, in the layout of `database.index_header` and `database.index_entry` of the schema. In
  `schema-cp-2008.sav` the header is (127, 16), and the name entries are `first_names.dat` table id 13 with 60,226
  rows, `second_names.dat` 14 with 143,325 and `common_names.dat` 15 with 18,130, each with offset 0 and format 1.
- The load of a save is `load_database_from_stream` 0x524d10, which calls `load_database` 0x528540. It sizes each
  table from the count of its entry (name tables at 0x52997b, 0x52999e, 0x5299c1). The manager rows are
  `16 - header[1]` (0x52898d), and 0x52c682 adds them to `header[1]`. A save has `header[1] = 16`, so the load
  adds no manager rows. In the runs of section 5 the game's name tables after the load have the counts of
  `index.dat`.
- `db_files_read_names` 0x550860 checks that the entry has format 1 (0x550872). Another format gives an error box
  and ends the game (0x5508c5, 0x5508e3). Then it reads count rows of 0x3c bytes, with `zread` 0x932c30 (0x550906)
  from a save or `fread` 0x945bfe from a file, and returns 0 when the rows read are not the count. The size of the
  part is not read, and bytes after the count are not read.
- A failed read does not stop the load cleanly. `load_database` stops reading tables and returns 0 (0x52c6bf,
  0x52c6c7), and `load_game_data` does not test the result (0x82abf7). The load goes on and fails later in another
  reader: in the run of section 5 the box comes from `MONTH_RATINGS::load_from_disk` 0x767b20 after its own read
  fails (0x767caa).
- `save_database` 0x52dad0 writes each whole table and its entry: the count of the table (first names 0x52ec1f), the
  offset 0 and the format 1 (0x52ec32, 0x52ec3d), then the rows with 0x550950 (0x52ec50).
- Other tables keep the same rule. The part of table id 16 (`nation_comp.dat`) holds `reserve_nation_comps` more
  records after its count, which go to the reserve rows (0x52bbd4). The new check of `tests/schema/save_check.py`
  passes for every table of `cp-2008.sav`, `start.sav` and `ofc-2008-old-setup.sav` read without the game, and of
  the edited save in the game run of section 5.

## 3. Where the rows of a save come from

- A new game: the rows of the database, then the reserved rows of `real_new_players` when the option is on (nation
  -3208032, `src/recomp_rt/win/name_rows.c`), then 16 rows for the human managers. The manager rows are made at the
  load of the database (0x52a9d3, the loop 0x52add4 to 0x52aee0, each row blank with the nation -1 and the weight 1).
- The game never adds a name row while it plays. The readers of the counts (0x528080 free, 0x528540 load, 0x52dad0
  save, 0x539750 name index, the picks 0x539b90, 0x539c60, 0x53a0e0, 0x53a1b0 and 0x90e0a0, and the blank common
  name searches 0x527240, 0x532e00, 0x535a80, 0x53a5b0) read the rows from the start. None reads a row by its place
  from the end in a loaded save.
- The name index of each nation (0x539750) is made again at each load (`load_game_data` 0x82a9c0 calls it at
  0x82b801) from the rows whose nation is from 0 to the last nation. A row with the nation -1 is in no run, so it
  changes no nation's run. The picks over a whole table (up to row 32,767 in 0x539b90, 0x539c60, 0x53a0e0 and
  0x53a1b0, any row in 0x90e0a0) can still give an added name to a new player.

## 4. How a save takes a new name

The rule that `tools/save/edit_names.py` follows, and that the schema's `name_rows` note states:

1. If a row holds the same text, link the person to that row.
2. Else, if the table has reserved rows (nation -3208032), write the next free reserved row, as the game does. A
   table with no free reserved row takes no new name: the reserve code takes the last 16 rows as the managers' rows
   (`name_rows_find`), so a row after them would break its search.
3. Else add a row after the last row: text, id = its row, nation -1, weight 1. Raise the count of the table's entry
   in `index.dat` by one. The part grows by 60 bytes.

The app changes the container entry size of the part as well (the save header, `save.entry.size`). It does not
change the weight of existing rows in a save: that changes the names of new players in the running game.

## 5. Proof runs

Logs and saves: `/Users/max/Projects/cm0102/run-logs/ge2/`. Build of `ea9ed963c` plus this slice (no game code).

The edit of `schema-cp-2008.sav` (`names-check/check.txt`), four Arsenal players:

| Staff | Kind | Before | After |
|---|---|---|---|
| 1297 | second | Adebayor (row 123788) | Shearer, a row the table holds (row 34968) |
| 4830 | second | Almunia (row 110850) | Almunianne, new row 143325 |
| 23635 | first | Kyle (row 17666) | Kylezz, new row 60226 |
| 34821 | common | none (row 0) | Nacer Bazé, new row 18130 |

- Load (`save_names_check.py`): the game loads the save in 30 s with no box and no load repair line, and saves at
  day 0. Its save holds 60,227 first, 143,326 second and 18,131 common rows, the three new rows with their text and
  id, and the links of all four players.
- Memory (`save_check.py`, `save-check-names.log`): after `load_game_data` the game's tables hold 60,227, 143,326 and
  18,131 rows and every field of every row equals the save. PASS, with the new index check.
- Season: the edited save is the checkpoint of a fan-out leg, 2008/09 at `RECOMP_TURBO=6` with `RECOMP_CHECKS=1`.
  400 s, no box, no check line. The July 2009 save holds the same rows, texts, ids and links.
- A part shorter than its count (`--short-part`): the box "Memory Allocation Error: Unable to allocate requested
  memory." from 0x767d3c, a later reader (section 2), and no save. An app never writes such a save.
- A wrong id in an added row (`--bad-id`, id = row + 1000): the game loads the save, and its save gives each of the
  three players the wrong id as his link (144325, 61226, 19130). So the id of an added row must be its row.
- In the game: `start.sav` (Arsenal, 14.7.01) edited the same way: Henry (1981) gets the second name Shearer (a row
  the table holds), Vieira (7418) the new second name Vieirassonne, Bergkamp (7888) the new first name Dennijsz and
  Pires (342) the new common name Robbie Pirèsz. The game loads it with no box. Its squad screen lists "Shearer, T" and
  "Vieirassonne, P", and Vieira's profile shows "Patrick Vieirassonne" (`run-logs/ge2/ge2-squad.png`,
  `ge2-profile.png`, steps in `explore/steps.txt`).

## 6. Name refs: what a rename does not reach

`fill_staff_name_ref` 0x7e4920 writes a name ref: the first, second and common row (the +0x33 of each row,
0x7e49d7 to 0x7e4a09), the staff row and the birth date. `database_staff_matches_names` 0x53e990 finds the person of
a ref: it takes the staff row and compares its three row numbers with the ref (0x53ea21 to 0x53ea64). A ref whose
numbers differ does not match. A name link of the person that is NULL is not compared, and a staff row with neither
player nor non-player data (+0x61 and +0x69 both 0) never matches (0x53ea0a to 0x53ea16).
`database_format_name_from_ids` 0x53e140 writes a name from the three numbers in the ref and does not read the
person. About 300 call sites use these two functions (histories, records, awards, injuries, contracts, the scouts).

- A scan of `schema-cp-2008.sav` for 16 bytes equal to (first, second, common, staff row) of a staff row finds
  20,496 refs in `club records.dat`, 125 in `injury_history.tmp`, 106 in `injury.dat`, 99 in
  `past_year_awards.tmp`, 2 in `scout_manager.dat`, and refs in the competition history files.
- After the season the July save holds refs of players 1297 and 4830 in `club records.dat` and
  `club records history.tmp` with the new row numbers (46912, 34968, 0 and 18596, 143325, 0). The game writes new
  refs from the person's current names.
- The four players had no refs with their old numbers, so the runs do not show an old ref. From the code, an old
  ref keeps the old name in its screen and no longer finds the person.

For the app: after a rename, a ref with the person's staff row and his old three numbers shows the old name. The app
can change such refs to the new numbers where it knows the part's layout (`scout_manager.dat` in the schema). The
layouts of `club records.dat`, the injury files and the history files are not in the schema. I don't know if a ref
that no longer matches has an effect beyond its screen.

## 7. Schema growth

Two keys of `save`, growth within schema version 1 (`tests/schema/version_check.py` passes):

- `index_part`: the part `index.dat`, its 22 entries, and the rule of section 2.
- `name_rows`: the three tables, `id_is_row`, `manager_rows` 16, `reserved_nation` -3208032, and the rule of
  sections 3 and 4.

`tests/schema/save_check.py` checks both keys in each save it reads: each part's rows equal its count, the name
tables have format 1, each id equals its row, and no staff or official link is at or past the count.
