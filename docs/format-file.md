# The format file

A database folder can hold a format file, `formats.tsv`. It gives competition formats that replace the rules table rows of their competitions. Bosman Editor writes the file (Q672). The game reads it in a new game on that database. This page is the contract between the two. The reader is `src/recomp_rt/win/season_rules.c` (`season_rules_formats_apply`) and `season_formats.c`. It also gives competition squad rules, from version 2 the foreign player rules of nations, and from version 3 created competitions. The tests are ctest `season_rules` (`tests/seasons/test_season_rules.c`, `format_checks`, `format_v2_checks` and `format_v3_checks`), `season_subs` and `season_nation` (the squad and foreign player rules of a file), `season_format_file_check` and `season_format_agree` (the format check).

## Versions

Line 1 gives the format version. This page gives versions 1, 2 and 3. Version 2 (G5) adds the foreign player rules of a nation: four columns and nation rows (the section "Foreign player rules" below). Version 3 (G6) adds created competitions: two columns and the rows of a league or cup that the game does not hold (the section "Created competitions" below). This game reads all three. Bosman Editor writes version 3 only for a database that holds a created competition, so a file of an earlier game stays of version 1 or 2. Every later version of the game reads every earlier version of the file, and plays it as this page says. A change in what a file means, or in what an earlier game can read, gets a new version number. An earlier game refuses a file of a later version. The checks of a later game (G4) can still refuse at a new game a file that this game accepts. They never stop the load of a save.

## Where the game looks

The game reads `formats.tsv` from the folder of the data that a new game loads:

- a folder of `Databases` in the save folder (the Database choice on Setup Game, `database = folder:<name>`): the folder that holds the 20 `.dat` files
- the folders `Data-3.9.60` and `Data-3.9.65` of the game folder for those databases
- the game's own `Data` folder for the 3.9.68 data
- the folder of the test switch `RECOMP_DATA_DIR`

Write the name in lower case: on Linux the game finds no other spelling. With no file the game plays the same game as before, decision for decision (the same-save check).

## The text

UTF-8 text with tabs, one row a line, with no byte order mark. A line may end in `\r\n`. The last line must end in a line break.

- Line 1: exactly `#bosman-formats`, a tab, the version `1`, `2` or `3`, a tab, the number of rows in digits, and nothing more.
- Line 2: the 30 column names of the rules table, in its order: `id season nation comp_file comp tier name clubs up down subs_used bench playoffs split format clubs_text up_text down_text subs_used_text bench_text playoffs_text split_text format_text real_season foreign work_permit registration windows notes sources`. Version 2 adds 4 more at the end: `squad_non_eu squad_foreign sign_non_eu sign_foreign`. Version 3 adds 2 more after those: `record form`.
- Then the rows. Each row has exactly 30 fields in version 1, 34 in version 2 and 36 in version 3. A field holds no tab and no line break.

Each field has the meaning and the limits of the same column of the rules table (`tools/seasons/make_rules.py` gives them in its docstring):

- `id`: not empty, and no two rows of the file have one id. It need not match an id of the rules table.
- `season`: the start year of the season, 2001 to 2099 (2003 for 2003/04).
- `tier`: a number, or `cup`, `super_cup`, `state_1`, `international`, `national_teams`, `world`, `nation`, `na`.
- `clubs`, `up`, `down`, `subs_used`, `bench`: a number from 0 to 100000, or `na`, `unknown`, `not_held`, `see_each`, `as_cl`, `text`.
- `squad_non_eu`, `squad_foreign`, `sign_non_eu`, `sign_foreign` (version 2): `na` in a competition row. In a nation row, `keep`, `none` or a number in digits: 0 to 20 for the two `squad_` columns, 0 to 50 for the two `sign_` columns.
- `record`, `form` (version 3): empty in a row of a competition that the game holds and in a nation row. In the row of a created competition, its record and its form (the section "Created competitions").
- The other columns are text. Write in them what a rules table row of that competition holds. The game does not read the texts `foreign`, `work_permit`, `registration` and `windows`.

The file is at most 4,194,304 bytes.

## Which competition a row replaces

A row names its competition in `comp_file`:

- one file of the original's class without `.cpp`, such as `eng_prm`, or two or more with `;`, such as `wc_oceania_league;wc_europe_league`
- for a competition with no class in the original (`new` in the rules table), its one key: `new_` and its comp in lower case with `_` for a space (`new_conference_league`), or the key of `new_cup_keys` in `season_rules.c` for the new cups (`new_bra_nordeste`, `new_tur_super`). The game then takes `nation` and `comp` from the rules table, whatever the file holds there. The key of a new cup in `new_cup_keys` never changes. The other keys come from the `comp` text of the rules table, so a release that renames such a competition must first give it a fixed key in `new_cup_keys` (slice 21).

`comp_file` `new` is not allowed. `comp_file` `na` is a nation row: allowed from version 2, and only as the section "Foreign player rules" says. Every file that a row names must be a competition of the rules table, except the key of a created competition in version 3 (`user_` and more, the section "Created competitions"). Only a file of version 3 can create a competition.

The rows of one competition are the rows with the same files, in any order (`a;b` and `b;a` are one competition).

## What the game does with it (Q673)

Let Y be the start year of the game: the season of the database, or the later season that the Custom tile starts. For each competition that the file names:

1. The rules table rows of that competition with a season of Y or later make way for the rows of the file. The rows of earlier seasons stay.
2. A row of the file with a season of Y or later counts from its season.
3. A row of the file with a season before Y counts from Y, when it is the latest row of its competition at or before Y. Any earlier row is left out. So one file fits a database of any year.
4. After the last row, the after-table rule holds: the last row stays.

Two rows of one competition and one season are both kept, in the order of the file, as the rules table keeps the rows of a stage.

Bosman Editor writes a row of the database's year for each competition, so a row counts from Y. A competition whose first row of the file is after Y keeps no row from Y until that row: the game then uses the rules table row of the season before Y.

The file counts only in a game that reads the rules table: a start year after 2001/02, or changing rules on. A 2001/02 game with changing rules off plays the original's formats, and the log says that the file is not used. The changes reach a game as the rules table does: with changing rules on, at each season change. With changing rules off the game keeps the rules of its start season, which the file can change.

## What version 1 changes and what it does not

The game reads from a row of the file every value that it reads from a rules table row: the counts (`clubs`, `up`, `down`, `subs_used`, `bench`), the names, and the texts that the season code reads at run time.

The squad rules of a competition are its `subs_used` (the substitutes used) and its `bench` (the named substitutes). From Y on, the game takes both from the file's rows of the competition. A season after the competition's last row takes that row's counts (the after-table rule), and a count of `unknown` keeps the count of a season before Y, as in the rules table. The tie rules table (`tools/seasons/tie_rules.tsv`), which gives the counts of some cups and continental competitions by season, gives none to a competition of the file from Y on. When the file's first row of the competition comes after Y, the seasons from Y to that row take the counts of the rules table's last row before Y, and the tie rules table gives none to them either. The match engine holds at most 9 in each count, so the game plays a larger count as 9 (`SEASON_SUBS_MAX`, `season_subs_rule.h`). These rules hold in versions 1 and 2.

The structure of a league comes from a table that the build makes from the texts of the rules table (`season_league_table.c`: meetings, halves, zones, play-off places, split, calendar). For a league of the file, the game keeps the structure of the rules table row in force at Y for every season from Y on. A league's class holds a largest count of clubs (`season_size_caps` in `season_size_wraps.c`, from `tools/recomp/league_sizes.py`; the Premier League holds 20). The format check refuses a row with more clubs than that (below).

So version 1 changes a league's clubs and its promotion and relegation counts, and the league keeps the shape it had at Y, in this game and in every later one. A later version of the file that takes the shape from its texts gets a new version number. Cups and continental competitions keep the forms of their build-time tables.

## Foreign player rules (version 2)

A nation row gives the foreign player rules of a nation from its season on. Its `comp_file` is `na`, its `comp` is `nation rules`, its `nation` is the nation's name in the rules table (`England`, `Republic of Ireland`), and its `tier` is a tier of the limits above. The game does not read the tier of a nation row (the rules table's nation rows hold `na`, `nation`, `international` or `0`). The four columns hold its rules. Each value is a number, `none` (no limit), or `keep` (the rule of the season before stays):

| column | the rule |
|---|---|
| `squad_non_eu` | the players not of the EU or EEA in the match squad (the eleven and the named substitutes) of a fixture of the nation's first division |
| `squad_foreign` | the foreign players in that match squad |
| `sign_non_eu` | the players not of the EU or EEA that a club of the nation may hold when it signs another |
| `sign_foreign` | the foreign players that a club of the nation may hold when it signs another |

The words are those of the nation rules (`tools/seasons/encode_rules.py`, `season_nation.h`), and the game applies them as it applies the nation rules of the rules table:

- A match squad number changes a limit of the game's own rule for the nation, in the first division only. `none` takes the limit away in every competition of the nation. The game adds no limit of a kind that its rule for the nation does not hold: England holds a non-EU limit of 3, Croatia a foreign limit of 4, Finland none (the fillers of the restriction lookup 0x8cf6b0, `docs/research/2026-10-16-foreign-and-tactics-positions.md`). So `squad_foreign` 3 for England changes nothing, and `squad_non_eu` 2 makes its limit 2. A `squad_non_eu` number with `squad_foreign` `none` turns a foreign limit into a non-EU limit (Croatia from 2013/14). The format check refuses a match squad number that the game never uses for the nation (code `kind`): a `squad_foreign` number for a nation without a foreign limit, and a `squad_non_eu` number for a nation with no limit. For a nation with a foreign limit, the game uses `squad_non_eu` only in the seasons whose `squad_foreign` is `none`, in the rules table or the file. The check does not follow the seasons, so it takes such a number. The kinds of the nations:

| Kind | Nations |
|---|---|
| non-EU limit (`squad_non_eu`) | Denmark, England, France, Germany, Greece, Norway, Portugal, Spain, Sweden |
| foreign limit (`squad_foreign`, or `squad_non_eu` with `squad_foreign` `none`) | Argentina, Australia, Brazil, Croatia, Japan, Poland, South Korea, Turkey, United States |
| no match squad limit (`none` only, the two signing columns take numbers) | the other nations of the list below |

The kinds come from the fillers that the restriction lookup 0x8cf6b0 calls (`season_nation_squad_kind` in `season_nation.c` cites each address). Russia's filler 0x7ec950 sets a foreign limit only for its second tier, so Russia's first division holds no limit.
- The signing numbers are the caps of the nation's transfer rules (`TRANSFER_RULES` +0x13 and +0x14). Portugal's own non-EU limit of its two top divisions goes only with `sign_non_eu` `none`.
- Only the nations of the game's nation rules have rules objects: Argentina, Australia, Belgium, Brazil, Croatia, Denmark, England, Finland, France, Germany, Greece, Holland, Italy, Japan, Northern Ireland, Norway, Poland, Portugal, Republic of Ireland, Russia, Scotland, South Korea, Spain, Sweden, Turkey, United States, Wales. The format check refuses any other nation (code `nation`).

For each nation that the file names, from Y on the nation rules of the rules table give no foreign player value, and the file's rows give them, each from its season (a row before Y counts from Y when it is the latest of its nation at or before Y, as for a competition). The values of the seasons before Y stay. So a nation row of Y with four times `keep` keeps the rules that the nation has at Y - 1 for every later season. The one exception is Poland: its rules table gives a separate rule of 2015/16 to 2018/19 to its cup and second division (`season_nation_comp_squad` in `season_nation.c`), and from Y a file with a Poland row replaces that rule too. A nation row counts by the season of the rules table's rows of its nation. For the Republic of Ireland after its calendar move, that is the game season less one, as for its competition rows, so a row copied from the rules table keeps its seasons. The windows and the work permit rule stay those of the rules table. A file holds one nation row of a nation in a season. The game reads the rows of the nation rules as the rules table's: at a new game, at a load and at each season change, and only in a game that reads the rules table (the section above).

The rules table's own nation rows stay rows of the table; a nation row of the file is no row of it. A nation's row of the rules table whose `comp_file` is a file (`argentina_rules`) is a competition row: the game reads no rule from it.

## Created competitions (version 3)

A created competition is a league or cup that the game does not hold: it has no class in the original, no def in the game and no row in the rules table. Bosman Editor creates one in two parts:

- the record: one competition record at the end of `nation_comp.dat`, after the last nation competition, with `index.dat` given the new count. No other record moves. The record holds the competition's nation (+0x5d, the row of `nation.dat`) and its long name (+4), and its level (+0x69) is lower than the level of every division of the nation. Its id (+0) is its place among the competition records: the club competitions of `club_comp.dat`, then the nation competitions of `nation_comp.dat`.
- the rows: rows of the format file with `comp_file` the competition's key.

The rows of a created competition:

- `comp_file`: the key, `user_` and then 1 to 40 lower-case letters, digits or `_` (`user_highland_cup`), alone in its field. No key of the game starts with `user_`. A file holds at most 16 keys.
- `nation`: the nation's name in the rules table (`Scotland`). The rules table must hold the nation rules and a league of the nation (a confederation such as `UEFA` is no nation), and with a database (`--check-formats --database`, and a new game) `nation.dat` must hold the name.
- `tier`: `cup` for a cup. For a league, a number above every tier of the nation's leagues in the rules table, in every season that the row counts. No two created leagues of one nation have one tier in a season. A key stays a cup or a league in all its rows.
- `record`: the record's long name in the database, the same in every row of the key. The game finds the record by the nation and that name, byte for byte in code page 1252 (the database's text). Exactly one record of `nation_comp.dat` must hold them, and no two keys may name one record. The name must not be a name that the game finds a competition of its own by: a name of the needed names (`needed_names` of `packaging/schema.json`, the names that `set_key_ids` 0x601a40 matches, with A to Z equal to a to z), or the record name of a competition that the game adds (the Conference League and the other new competitions). Such a name would give the game's own competition the created record.
- `form`: the form of the competition.
- A created league: `clubs` 2 to 21, or `not_held`. `up` and `down` 0 or `na`, `playoffs` and `split` `na` or `none`: a created league has no promotion, relegation, play-off or split. Its clubs are the clubs whose division (club +0x57) is the record: at least `clubs` of them, and none in the division of another record by its group or zone tag (club +0x60). They are clubs of no division of the database, or clubs that Bosman Editor creates for it. The database does not show where a club was before, so the check finds a club of a built-in division only by its tag. Bosman Editor must not offer a club of a built-in division for a created league (G6-D13).
- The rows of one key follow the rules of the section above: the latest row at or before a season gives that season, the last row holds after it, and a row before Y counts from Y when it is the latest of its key at or before Y. A key has one row in a season. A created competition has no row of the rules table, so a key whose first row comes after Y holds no season until that row.

The rows of created competitions are no rows of the rules table that the game reads. A 2001/02 game with changing rules off does not use the file (the section above), so it holds no created competition. This game finds each record at a new game and writes a log line for each created competition (`recomp: format file: created competition <key> (record <id>, ...)`), and makes no object for it.

## When the game refuses the file

At a new game, the game refuses the whole file and plays the rules table alone, with a line in its log (`recomp: format file <path> refused, ...`) and one message box, "Competition Formats", before the game starts, when the reader finds a fault or the format check below finds one. The box names the first fault and the number of faults; the log has a line for each (`recomp: format file <path>: line <n>, row <id>: <code>: <text>`). The reader refuses a file when:

- line 1 or line 2 is wrong, a row does not have 30 fields (34 in version 2), the number of rows is not that of line 1, or a value breaks a limit above
- an id is in two rows
- a row has `comp_file` `new`, names no competition, names a file that the rules table lacks (in version 3 a key of `user_` is a created competition, which the format check checks), or names a new competition together with another file
- in version 3, a row that is not of a created competition holds a `record` or a `form`
- a row has `comp_file` `na` in version 1; from version 2, a nation row whose `comp` is not `nation rules`, that names no nation, or whose four values break the limits above, a competition row with a value other than `na` in the four columns, or two nation rows of one nation and season
- a rules table row of Y or later holds a competition of the file and also one that the file does not name (`wc_oceania_league;wc_europe_league` when the file names only `wc_oceania_league`). A row of the file must name every file of the rows it replaces.
- the file holds a NUL byte, cannot be read, or is larger than 4,194,304 bytes

Whether a file is refused depends on Y and on the rules table of the game, so a check of a file names the start year. A 2001/02 game with changing rules off does not use the file (above) and shows no box.

## The format check

The format check (G4, `season_format_check.c`) has the shape rules of the build-time tool `tools/seasons/make_format_table.py` (`check_file` there is the reference; ctest `season_format_agree` compares the two). It looks at each row of the file that counts (a row before Y that is not the latest of its competition does not count) and at each file of its `comp_file`. T is the rules table row that the game plays that file's structure from: the row of the latest season at or before Y that holds the file, else the latest at or before the row's own season. When the file holds two or more rows of one competition and season (the stages of a season), the second is compared with the second row of T's season, and so on. Each fault has a code word, which a later version keeps. Version 2 adds the codes `nation` and `kind`, version 3 the codes `user`, `record` and `name`:

| code | the fault |
|---|---|
| `file` | a fault of the reader (the list above). It stops the check: no other fault is listed. |
| `tier` | the row's `tier` is not T's: a league stays at its tier, a cup stays a cup |
| `size` | a league row of fewer than 2 clubs |
| `cap` | a league row of more clubs than the league's class holds |
| `text` | the play-off, split and season texts of a league row are not those of any league row of that file in the rules table, so the game does not know their shape |
| `shape` | the shape key of the row (`docs/research/2026-12-01-format-shapes.md`) is not one that T's key plays: the row asks for a play-off, split, calendar or other form that the league does not play from Y |
| `places` | the direct places (`up` plus `down`) are more than the clubs; T's last promotion play-off place is below the last club; or the direct and play-off places together are more than the clubs |
| `zones` | the league plays zones and the clubs are not the clubs of its zones |
| `split` | the league splits its table and the clubs are more than its sections hold |
| `nation` | a nation row (version 2) names a nation whose foreign player rules the game does not hold (the list above) |
| `kind` | a nation row (version 2) gives a match squad number of a kind that the game's rule for the nation does not hold (the kinds above) |
| `user` | a row of a created competition (version 3) breaks a rule of its key, nation, tier, record column, league columns or rows (the section "Created competitions") |
| `record` | with a database: the database holds no record of the row's nation and record name, or two; two keys name one record; a created league has fewer clubs of its record than its row; or a club of a created league is in another division by its tag. A new game whose database cannot be read gets this code with line 0 |
| `name` | with a database: the record name is a name that the game finds a competition of its own by |

A created league also gets `size` (fewer than 2 clubs) and `cap` (more than 21). A created competition gets no other code of the table above. The codes `record` and `name` need the database: `--check-formats` gives them only with `--database`, and a new game always checks them with the folder of its data. Bosman Editor takes a code that it does not know as a fault.

A nation row gets only the checks `nation` and `kind`: the reader checks its values. A league is a file of the format table of kind league. Cups and other competitions keep the forms of their build-time tables, so only `tier` counts for them. A new competition (`new_conference_league`) and a row of two or more files get no league checks. The texts that set a league's shape are `playoffs`, `playoffs_text`, `split`, `split_text`, `real_season` (as its calendar: one year, two years or a transition), whether `up_text` or `down_text` names a play-off, and the codes `not_held` and `unknown`. So Bosman Editor may change a league's clubs, `up` and `down` and their texts, and its names, as long as it keeps those texts of a rules table row of the league. The shape that a set of texts gives can depend on the season (a play-off form of one season), and the check uses the season of the row. The calendar also reads the row's id: a few rows are a transition season by their id (`SHORT_TRANSITIONS` in `tools/seasons/encode_leagues.py`), so a row with a new id in their place can get another calendar and another shape.

Where the two checkers can differ: the build-time tool reads some play-off texts with the row's own clubs (a text that names no direction: the top half plays up), and the C checker reads them with the clubs of the table's row. For a row of 1 to 5 clubs the tool then also gives `shape`; both refuse the row. The tool reads a new play-off text that it knows, where the C checker refuses any text that the table does not hold (`text`). The tool's `--check-file` has the reader's rules for values, the row count and repeated ids, with the same line numbers, but not the reader's rules for competitions (an unknown competition, `comp_file` na or new, the files of a joined row). The game's report is the contract.

The check never stops the load of a save.

## The command line

Bosman Editor calls the game's program (Q638: it holds no copy of the game's code). The program runs a command and opens no window. `--game <folder>` comes first when the game folder is not the default. The game folder must hold `cm0102.exe` and `Seasons/rules.tsv` (the download has both).

`cm0102_recomp [--game <folder>] --check-formats <formats.tsv> --year <Y> [--database <folder>] [--out <report>]` checks a file for a new game from the start year Y. `--database` gives the folder of the database (the folder of `index.dat` and the `.dat` files) and adds the checks `record` and `name`; a folder that cannot be read ends the command with exit code 2. The report goes to `--out`, else to the standard output. Use `--out` on Windows, where the program has no console. The report is UTF-8 text with tabs, one line each:

```
#bosman-format-check	1
fault	<line>	<id>	<code>	<text>
result	pass|refused	<number of faults>
```

`<line>` is the line of the file (0 for the whole file; for a wrong row count, the line where the rows end), `<id>` the row's id (`-` for none and for every `file` fault). The text is for a person and may change; the code does not.

`cm0102_recomp [--game <folder>] --play-formats <database folder> --work <folder> [--nations all|england] [--out <report>]` plays a test season: a new game (Arsenal, changing rules on) on a copy of the database folder with its format file, with all nations (the default) or England, on holiday at the test turbo with the daily checks on for 400 game days from the first day, through the season change, and then a save. The work folder must be new or empty. It gets the game's user folder (`user/`) and its log (`game.log`). On Windows, a start with no stderr handle (from Explorer, or a program that passes none) runs the command again as a child, with NUL for each missing handle, so the log still gets the game's messages. On a busy Mac all nations took 35 minutes and England 4 minutes. The report:

```
#bosman-format-play	1
format	<a log line of the format file>
box	<a message box>
check	<a line of the daily checks>
result	pass|fail	<boxes>	<check lines>	saved|nosave
```

It passes when the game saved and showed no box and no check line. A refused format file shows its box before the game starts, and the test season fails and ends there. Until the test season ends, the file at `--out` holds an `error` report. A game that crashes or stops in a check leaves that report, and its exit code is then any code. So a reader takes every exit code other than 0 as no pass, and a report with no `result` line as a fail.

Each command ends with exit code 0 for pass, 1 for refused or fail, and 2 when it cannot run (a missing file or folder, a bad argument, no rules table). With 2 the report holds a line `error<TAB><text>` and then `result<TAB>error<TAB>0`. A later version of a report keeps these lines and may add lines of other first words; a reader skips lines it does not know. A change in what a line means gets a new number on line 1.

## The save

A game made with a format file keeps the file's text and Y in the save part `bosman_formats.dat` (format in `season_formats.c`). A loaded game takes its formats from that part, never from the folder, so a change to the file does not change a game that runs. A save that holds no such part loads with the rules table alone.

A load checks less than a new game, so that a later version of the game still loads the save. It refuses only a damaged part, a part of a later version, or a text with the faults of the first two points above, the forms of `comp_file`, the forms of the nation rows and the `record` and `form` of rows that are not of created competitions. A game before version 2 refuses the part of a game made with a file of version 2, and a game before version 3 the part of a game made with a file of version 3; each stops its load with a message box. A load leaves out a row of a competition that its rules table lacks, and it does not check the rows of two files. It keeps every row of a created competition. The record of a created competition is in the save's `nation_comp.dat` part, as every record is, so a load does not need the database folder. The format check never stops a load. A refused part stops the load with a message box.
