# Names the game finds records by (editor slice G8)

Spec: `2026-12-15-bosman-editor-full-spec.md`, Q687. Bosman Editor slice 3 deleted Southampton from a database, and the next new game showed the box index.cpp 5809. Grimsby Town, Tiverton Town and Frickley Athletic gave no box. This note says which names the game needs, and why the schema lists them as hashes.

## Where the box comes from

`set_key_ids` 0x601a40 (index.cpp, ported in `src/cm3/key_index.c`) runs at each load of a database and of a saved game (0x52d8fa in the load 0x528540).

1. It sets 1,282 key ids to -1 (0x601a4a..0x603864).
2. It matches the name at +4 of each row of six tables against fixed chains of names. The compare is `_stricmp` 0x951c50 in the C locale, so only A to Z fold. The loops:
   - colours at 0x60386c
   - nations at 0x60420d (chain FUN_0060d810)
   - club comps and nation comps, without the 127 reserve rows, at 0x604241 (chain FUN_0060efd0)
   - continents at 0x604278
   - staff comps at 0x604347 (chain FUN_006115e0)
   - clubs, national teams included, at 0x604378 (chain FUN_006146b0)
3. Each row stores its number in the key id of the first equal name of each chain. A key id can have more than one name, for example "China" and "China PR".
4. It checks 1,263 key ids at 1,264 sites (0x6043ac..0x60ba80, `cmp [id], edi` with edi -1). Vasco da Gama (0x9d0354) is checked twice. For each key id still at -1, it calls 0x60d780 with a label. 0x60d780 pushes 0x16b1 (5809) at 0x60d7c3 and shows the box.

Southampton is the key id 0x9d0260. 0x60aa1b checks it and calls 0x60d780 with the label "SOUTHAMPTON". After the box the load goes on with the key id at -1.

Step 1 does not reset two key ids, 0x9d0260 (Southampton) and 0x9d0474. Their value in the file is -1, so the first load of a run shows the box. A later load in the same run keeps the row of the earlier load and shows no box. For the editor this changes nothing: a new game starts a new run.

`src/recomp_rt/win/season_load_check.c` reads the same chain of competition names. It refuses a saved season game that has no season part and lacks one of them.

### Names in another language

When the names are in another language, `[0x9b5984]` holds the language and step 2 does not read the rows. At 0x603c52 the game opens the English language file eng.lng, then matches the English names of its rows against the same chains (0x603c89 on) and jumps to the checks at 0x6043a9. A row of the language file is a record: a nation, comp or continent by record number, a club through the map `[0xae23fc]` (`season_english.c`). So in another language the game finds Southampton through eng.lng, not through club.dat.

The game keeps the language files in step with the database. At the end of the data load of a new game, `season_lng.c` (`season_lng_fit_temp`) writes each language file again in the database's row order when its counts differ from the database's, when it has rows past them, or when the English name of a row in eng.lng is not the name of the record of that row (`season_lng_rows.c`; only the two Fenix rows, neighbours that hold each other's name, do not count). It finds each record's row by its English name. So after a delete the counts differ, the files are written again, and the rule for the database rows holds in every language. Slice 3 proved this with an Italian new game and a French load on a folder with 50 people and 6 clubs deleted.

The fit test compared only the counts until 17 December 2026. An edit that keeps every count, such as a delete and a create in one write, left the old files in place, and each later row then read the name of another record. The test now also compares the English name of each row with its record, byte for byte, so such an edit writes the files again. So does a rename at equal counts: the renamed record then has its own (English) name in every language. The base game still writes none: its only rows whose names differ are the two Fenix clubs (rows 3980 and 3981), neighbours that hold each other's name.

## Key ids with names but no check

The chains set 1,280 key ids. 17 of them are not checked at load. The schema lists them with the reason "code". Their readers (every reference outside 0x601a40 in the exe):

| Key ids | Names | Reader | With no row |
|---|---|---|---|
| 0x9cf198, 0x9cf1bc, 0x9cf1f4, 0x9cf1f8, 0x9cf1fc | colours Red 4, Green 5, Cyan 1, Cyan 2, Amber | compares at 0x5405b7, 0x54063b, 0x540677, 0x540683, 0x5405ff | no match |
| 0x9cf82c..0x9cf838 | Northern Irish Group A to D | compares at 0x78d8cf..0x78d8f9 | no match |
| 0x9cf8fc | the Turkish writers' cup (two names) | none | nothing |
| 0x9cfaa8, 0x9cfab0 | Belgian First and Second Division Player of the Year | none | nothing |
| 0x9d01e0 | Godoy Cruz (two names) | 0x4097a8 stores the row in a table of the Argentine second division (0x4093f0, `ArgSecond::init_relegation_averages` in the function map) | -1 goes into that table |
| 0x9d029c, 0x9d02a0 | Elgin City, Peterhead | 0x7f2aae and 0x7f2ade write to the club row without a check, only when the year is 1999 (0x7f2a89) | not reached: a game starts in 2001 |
| 0x9d03cc, 0x9d03d0 | C.P. Mérida and its B side | none | nothing |

Godoy Cruz is the one case where a missing row reaches code that uses it. It is listed so that an app refuses it, the same as the checked names.

## The other lookups by name

The season code of the Bosman Edition also finds records by name. These include:
- club moves (`season_clubs.c`)
- history rows (`season_history.c`)
- Nations League and international tables (`season_nl.c`, `season_intl.c`, `season_gold_cup.c`, `season_wcq26.c`)
- club records (`season_records.c`)
- B and reserve teams (`season_*_second.c`)
- academy sides (`season_cups_more.c`)
- cup holders (`season_club_cups.c`)

Every one of them skips a name that it does not find, and some write a log line. For example, `season_history.c` has `if (!c) continue;` and `season_nl.c` logs "no nation ... in the data". None of them shows a box or stops the game, so a deleted record changes only that rule. The rules table (`rules.tsv`) finds its rows by file, not by name. So the schema lists none of these names.

## Why hashes

The chains hold the names as addresses into cm0102.exe (`src/cm3/key_ids_table.c`). The port reads the text from the player's own exe (`include/exe_image.h`), because the repo holds no data of the exe. `schema.json` is in the repo and in every download, so it holds no names either. Each name is the first 16 hex digits of SHA-256 of its windows-1252 bytes after A to Z become a to z. An app folds and hashes a row's name the same way and compares.

`make_schema --exe <cm0102.exe>` builds the list from `key_ids_table.c` and the exe, which are the same sources that the game uses. It stops when two tables set one key id, when a name can never set its key id, or when a name is longer than 256 bytes. Without the exe, the build writes no `schema.json`, and `make_schema --check` compares everything except `needed_names` and says so. The release passes the exe, so its check is complete.

## Tests

The ctest `schema_needed` runs `tests/schema/needed_names_check.py` with the Python of `RECOMP_PYTHON`. It:
- reads the checks and the chains from the exe's code with objdump and compares them with `needed_names`. This part uses the reader of `tools/research/gen_key_ids.py`, which also wrote `key_ids_table.c`, so it is not independent of the table.
- runs the original's load (0x528540) in the emulator of tests/diff, which is independent of that reader. With the shipped data, every key id holds a row whose name is in its entry. With every name of the six tables changed, the load shows 1,264 boxes. With only the listed names changed it shows the same 1,264, so no checked key id has a name that the list lacks. With only Southampton changed it shows one box.
- checks that Southampton is listed and that the three clubs that slice 3 deleted with no box are not
- reads each shipped data set through the schema and finds a row for every "load" entry

It passes on 3.9.68, 3.9.60, 3.9.65, October 2026 and September 2012. A schema without `needed_names` fails. So do a missing entry, a wrong reason and a changed hash.
