# Save parts for Bosman Editor (slice 3)

Date 2026-12-09. Original: `clean-3968/cm0102.exe` 3.9.68, virtual addresses. Spec: Bosman Editor, slice 3.
Code: the save part records in `src/cm3/database.c` (section "Save part records"), the sections in
`tools/schema/make_schema.c`, the check in `tests/schema/save_check.py`.

## Result

- `schema.json` now describes four more save parts: `Preferences.dat`, `finance.dat`, `contract.dat` and
  `scout_manager.dat`. Each field below names the code that reads or writes it.
- The schema version stays 1 (Max, 9 December): slice 3 ships in 0.8.3, which is not published, so version 1 may
  still change and `tests/schema/released/schema-v1.json` is the new file. `editor_version` is "0.1.0", the first
  Bosman Editor release that reads version 1.
- The version rule changed so that a later layout is an addition, not a break. A table or part whose save layout is
  not known leaves its key out; the file holds no null. Within one version a release only adds keys, records, tables,
  table ids, parts and sectioned parts, and may reword notes. Only the top level, `save`, `records`, `tables`,
  `types` and `sectioned_parts` gain keys; a record, field, section or sectioned part keeps its keys, and its keys
  must be ones an app knows. Each save part and table id belongs to one table. `tests/schema/version_check.py` checks
  this, and the rule is in the file's own `about` text (`VERSION_RULE` in make_schema.c).
- The finance table's `save.old_bytes` tells an app which fields hold values in the rows of national teams.
- `contract.dat` and `scout_manager.dat` are not one record after the other. The schema describes them in the new
  key `save.sectioned_parts`: a row of sections, each a value, a count and its records, or a group that repeats.
  `save.sectioned_parts_note` says how an app reads them.
- The game still loads a `.pls` file into the Short List (section 6). It has no limit on the number of players.
- The test reads all four parts of three saves through the schema and compares them with the game's memory after
  `load_game_data` 0x82a9c0. It also checks the meaning of the fields against the staff records and the ranges that
  the code gives them.

## 1. Where the parts are loaded and saved

All four loaders run inside `load_game_data` 0x82a9c0, so the slice 1 dump (`schema_dump.c`) sees them:

| Part | Load | Save | Object in memory |
|---|---|---|---|
| Preferences.dat | `load_database` 0x528540 calls 0x54fc10 at 0x52c370 (through 0x524d10, called at 0x82abf2) | `save_database` 0x52dad0 calls 0x54fd00 at 0x530bab | rows `[0xae23c8]`, count `[0xae2370]` |
| finance.dat | `FinanceTable` 0x59a370 (built at 0x82c75d) calls 0x59b2a0 | 0x59b3b0 (from `save_game_data` 0x82e430 at 0x82f1e5) | `[[0xae2a38] + 0]`, count `[0xae235c]` |
| contract.dat | `CONTRACT_MANAGER` 0x4c7040 calls 0x4db5c0 at 0x4c74c4 | 0x4dc3a0 | M = `[0xae1050]` (stored at 0x82c7ea) |
| scout_manager.dat | `SCOUT_MANAGER` 0x7f6760 (built at 0x82bb1a) calls 0x7f7bb0 at 0x7f68ac | 0x7f8020 (from 0x82ea57) | M = `[0xb74448]` (stored at 0x82bb34) |

Container calls: `zopen` 0x9326e0, `zread` 0x932c30 and `zwrite` 0x932e10 (buffer, size, count, file), `zseek`
0x933080, `zclose` 0x932b00.

## 2. Preferences.dat

- One record of 0x34 bytes per row of the table `preferences`, the layout of slice 1: `id` s32 at 0, `clubs` six
  club links at 4, `staff` six staff links at 0x1c. The id equals the row.
- Read: 0x54fc10 checks that the index entry has format 1 (0x54fc21), then `zread(rows, 0x34, count)` at 0x54fcb6.
  Before it, 0x52c307 opens the part named by the index entry and 0x52c343 seeks to the entry's offset.
- Write: `save_database` names the part "Preferences.dat" for table 22 (0x530a93 .. 0x530b13), then 0x54fd00 writes
  `zwrite(rows, 0x34, count)` (0x54fd1a).
- The index.dat of a save lists the part as table id 22, format 1, with the offset of the database's file. In
  `cp-2008.sav` that offset is 15,996,431, past the end of the part. `zseek` does not move for a place past the part
  end (0x933104), so the read starts at byte 0.
- The spec says the size does not divide by 0x34. It does in every save checked: `cp-2008.sav` holds 3,976,180 bytes,
  76,465 rows. I don't know which save gave the other figure.

## 3. finance.dat

One record of 0x167 bytes per club row (club.dat rows, then nat_club.dat rows). No header and no version byte. One
`zread(array, 0x167, [0xae235c])` at 0x59b312, one `zwrite` in 0x59b3b0. The load converts nothing.

| Offset | Type | Name | Evidence |
|---|---|---|---|
| 0x000 | s64 | balance | init 0x5961d0 (0x596587); every income and cost function adds to it (0x5987e1, 0x5998c5); screen row 0x463949 |
| 0x008 | link club | club | 0x59625a writes club +0x00; `get_club_finance` 0x5a0590 indexes by it |
| 0x00c | s32 | weekly_wage_bill | 0x598370 clears and sums it (0x59837e, 0x598431); pay day 0x59bf84 |
| 0x010 | s32 | highest_wage | 0x59837b, 0x598426 |
| 0x014 | s32 | max_wage_floor | init 0x596830; 0x598340 raises it when the board grants wage funds (0x6a91b0); 0x596ba7 |
| 0x018 | s32 | season_tickets_sold | 0x599b65, 0x599bd9; cleared 0x59bfe0 |
| 0x01c | u32 | unknown_1c | init writes 0 as one dword (0x596274, 0x596787); no reader found |
| 0x020 | block | last_month_* | copied from this month at the month change (0x59cc02) |
| 0x070 | block | this_month_* | written by each income and cost function; cleared after the copy (0x59cc11) |
| 0x0c0 | block | last_season_* | copied from this season at season end (0x59cef7) |
| 0x110 | block | this_season_* | written by each income and cost function; cleared at season end (0x59cf12) |
| 0x160 | f32 | season_ticket_ratio | init 0.1 (0x5962b4); 0x599c4b; read 0x59b191 |
| 0x164 | s8 | season_ticket_sale_step | init 3 (0x596780); 0x599b70; cleared 0x59bfe3 |
| 0x165 | u8 | crisis_state | 0x59ed70: 0 none, 1 crisis, 2 recovering |
| 0x166 | s8 | finance_pressure | 0x59ee6c, 0x59f02b; above 50 the club cuts facilities (0x59f16c) |

Each block (0x50 bytes) has these fields, named after the finance screen rows that show them and the functions that
write them: players_bought s64 +0x00 (0x599890), players_sold s64 +0x08 (0x599800), other_costs +0x10 (0x5999e0),
interest_paid +0x14 (0x59c606), league_fines +0x18 (0x599850), ground_maintenance +0x1c (0x59c40b), wages +0x20
(0x599920), dividends +0x24 (0x59dcf2), bonuses +0x28 (0x599960), signing_on_fees +0x2c (0x5998e0), gate_receipts
+0x30 (0x59ada4), other_income +0x34 (0x59c801), prize_money +0x38 (0x5999a0), season_tickets +0x3c (0x599d69),
interest_received +0x40 (0x59c543), investments +0x44 (0x59c893), tv_revenue +0x48 (0x5987c0), merchandising +0x4c
(0x599dc6). All s32 but the first two.

Not stored: the transfer budget (0x598800 works it out from the balance and the season's players bought and sold),
a wage budget, loans (a debt is a negative balance) and sponsorship (I don't know which field the sponsorship news
0x59e050 adds to).

In the rows of national teams, `init_for_club` stops early (0x59625d). It sets balance, club, weekly_wage_bill,
highest_wage and unknown_1c only, and the other bytes are old (they are 0 in `cp-2008.sav`, not in older saves).

The wage bill is not the sum of the club's contract wages in the saves checked (equal for 753 of 7,968 clubs in
`cp-2008.sav`). I don't know which wages 0x598370 adds.

## 4. contract.dat

Sections, in file order (save 0x4dc3a0):

| Section | Count | Record | Memory (M = `[0xae1050]`) | Write |
|---|---|---|---|---|
| squad_status_offers | u32 | 0x15 | `[M+0x28]`, count `[M+0x2c]` | 0x4dc443, 0x4dc4a2 |
| contracts | u32 | 0x50 | `[M+0]`, count `[M+8]` | 0x4dc4f5, 0x4dc54a |
| decision_dates | u32 | 0x0e | `[M+0xc]`, count `[M+0x14]` | 0x4dc59c, 0x4dc5f3 |
| current_decision | u32 value | | `[M+0x18]` | 0x4dc645 |
| offers | u16 | 0x6f | list `[M+0x34]` | 0x4dc6ab, 0x4dc713 |
| held_offers | u16 | 0x6f | list `[M+0x38]` | 0x4dc786, 0x4dc7ed |
| version | u8 value, 1 | | not kept | 0x4dc818 |

A list (0x68d020) holds a u16 count at +0 and the first node at +2. A node holds the record pointer at +0 and the next
node at +6 (0x68d1b0). The save sorts the decision dates first when `[M+0x1c]` is set (qsort 0x945333, 0x4dc910).

The load (0x4db5c0) reads old saves another way: up to save version 0x3e000 the first section is missing, up to
0x3e032 a contract has 0x4c bytes (0x4db8a2). A part without the version byte gets an end date fix in its offers
(0x4dc000). For a current save it changes three things: contract.staff becomes the staff row that links to the
contract (0x4dbb1c), a loan that ends after its contract ends with it (0x4dc1fb), and a loan with no contract is freed
(0x4dc2ae). The saves checked hold no such rows.

A staff's contracts: `[0xae2d0c] + staff * 0x4f` holds the contract index at +0 and the loan index at +4, -1 none
(0x4cf5a0, 0x4cf6d0). That table is in another part.

### Contract, 0x50 bytes (constructor 0x85e410, copy 0x4cc810)

| Offset | Type | Name | Evidence |
|---|---|---|---|
| 0x00 | link staff | staff | 0x4dbbde, 0x4cf5a0; -1 a free slot |
| 0x04 | link club | club | 0x4cf644 |
| 0x08 | s32 | signing_on_fee | 0x4e0c42 |
| 0x0c | s32 | wage | 0x4d0c59, a week; -1 in some contracts of played saves |
| 0x10 | s32 | goal_bonus | 0x85f7d0 type 0; -1 none |
| 0x14 | s32 | assist_bonus | 0x85f7d0 type 1 |
| 0x18 | s32 | clean_sheet_bonus | 0x85f7d0 type 2 |
| 0x1c | u8 | clause_non_promotion | 0x867a11; 0 none, 1 in the contract, 2 triggered (0x867b50) |
| 0x1d | u8 | clause_minimum_fee | 0x867a24, 0x85f7a0 |
| 0x1e | u8 | clause_non_playing | 0x867a37 |
| 0x1f | u8 | clause_relegation | 0x867a4a |
| 0x20 | u8 | clause_manager_job | 0x867a5d |
| 0x21 | s32 | release_clause_fee | 0x85ef11, 0x85f00b; the fee of the clause that is set. It can stay after the clause is cleared (58 contracts in `ofc-2008-old-setup.sav`) |
| 0x25 | date | start_date | 0x85ebf6 |
| 0x2d | date | end_date | 0x85ec8d |
| 0x35 | u8 | type_and_flags | bits 0-5 type: 1 rolling (0x85fa20), 2 normal (0x85ebb0), 3 expired (0x85f9f0), 4 free (0x85e90e), 5 trial (0x85e4ea), 6 loan (0x85e685); bit 6 reserves (0x4cbe6a); bit 7 part-time (0x85f758) |
| 0x36 | s32 | unknown_36 | 0x85e4de |
| 0x3a | s8 | unknown_3a | 0x4c7904 |
| 0x3b | u16 | unknown_3b | 0x85e454 |
| 0x3d | s8 | unknown_3d | 0x4caac5 |
| 0x3e | u8 | unknown_3e | 0x4cab95 |
| 0x3f | u8 | unknown_3f | 0x4caba0 |
| 0x40 | u32 | event_flags | 0x8676f0, 0x8676d0 |
| 0x44 | s8 | happiness | 0x4cb1c5; -100 to 100 |
| 0x45 | u32 | grievance_flags | 0x8674e0, 0x4cb16f |
| 0x49 | u8 | leaving_on_free | 0x4c8a4d |
| 0x4a | s32 | unknown_4a | 0x85e44e |
| 0x4e | u8 | transfer_status | bit 0 transfer listed (0x5444f2), bit 1 loan listed (0x5445e1), bit 3 at his own request (0x544651) |
| 0x4f | u8 | squad_status_and_fluency | high 4 bits squad status (0x867f6f), low 4 bits language fluency 0 to 10 (0x85ea33) |

A loan (type 6) is the second contract of the same staff (0x85e590). Its bytes 0x1c and 0x1d come from arguments of
0x85e590 and are 1 in every loan of `cp-2008.sav`. I don't know what they mean there.

### Squad status offer, 0x15 bytes (`add_talks_record` 0x4c9f60)

player link staff +0 (0x4ca11e), club link club +4 (0x4ca135), manager link staff +8 (0x4ca191), date +0xc
(0x4ca154), promised_squad_status s8 +0x14 (0x4ca179, 0x4dd267).

### Decision date, 0x0e bytes

staff link staff +0 (0x4cda22, -1 when done), date +4 (0x4dc91b), time_slice s8 +0xc (0x4dc954), type u8 +0xd
(0x4cda41, 0x4cd8b6).

### Contract offer, 0x6f bytes (`add_contract_offer` 0x4cc6f0)

Bytes 0 to 0x4f are a contract (load 0x4dbdc8), its club the club that offers. Then state u8 +0x50 (0 pending, 2
agreed; 0x4cc707, 0x4cca55), offer_date +0x51 (0x4cc71e), transfer_slot s32 +0x59 (0x4cc738, 0x8c61e0), unknown_5d
+0x5d (0x4cc73b), job u8 +0x61 (0x4cc73e), unknown_62 u8 (0 for a loan at 0x4cc757, set to 1 at 0x4cc975), unknown_63, unknown_67, unknown_6b s32 (0x4ccac3;
the last two are old stack bytes when unknown_63 is -1).

## 5. scout_manager.dat

Sections, in file order (save 0x7f8020, load 0x7f7bb0; M = `[0xb74448]`):

| Section | Count | Content | Memory |
|---|---|---|---|
| searches | s32 (160) | each search: head (0x1f2), results (0x2d each, count from the head), tail (0xb6), club table (4 + 50 x 0x1a2) when assigned_club is a row | `[M+0]`, 0x2b0 bytes each, count `[M+8]` |
| requests | s32 | 0x11 each | `[M+0x5c]`, count `[M+0x64]` |
| selected_lists | 16 bytes | the list each human manager has open | M+0x4c |

Search m * 10 + k belongs to the human manager in staff row (staff rows - 16 + m) (0x7f69a9). k 0 is the Short List
(type 1), 1 Player Search (2), 2 Staff Search (3), 3 to 9 Scout lists (4) (0x7f6a05..0x7f6a23).

The save writes a search field by field (0x7b2360, read 0x7b17e0). The memory object has two pointers more (the club
table +0x170, the results +0x1ee) and two pairs in another order. File to memory: 0x000-0x16f same, 0x170-0x187 at
+4, 0x188 at 0x190, 0x18c same, 0x190-0x1a0 at +4, 0x1a1 at 0x1ad, 0x1a9 at 0x1a5, 0x1b1-0x1e9 at +4, 0x1ea-0x1f1 at
+8. The tail is memory +0x1fa. The load reads old result records of 0x2c bytes for saves up to 0x3e032 (0x7b1f15, 0x7b1f6b), and leaves out
next_opposition and assignment_start up to 0x3e010 (0x7b1ada, 0x7b1c2f) and unknown_19d and unknown_1a1 up to 0x3e039
(0x7b1b37). The schema describes the current layout only.

The load makes room for results_capacity results (0x7b1e68) and reads results_count of them (0x7b1f24). With a
capacity of 0 or less it reads none, but the save writes results_count of them (0x7b294c). So results_count must not
pass results_capacity. The game grows the capacity by 250 (0x7af939).

### Search head, 0x1f2 bytes

| Offset | Type | Name | Evidence |
|---|---|---|---|
| 0x000 | link staff | manager | 0x7b23b2, 0x7ae570 |
| 0x004 | u8 | slot | 0x7ae640 |
| 0x005 | u32 | magic | 0x24a9e (0x7ae422, checked 0x7b2d7b) |
| 0x009 | u8 | file_version | 1 (0x7ae42e, 0x7b2dc7) |
| 0x00a | u8 | list_type | 0x7ae6e0 |
| 0x00b | text 101 | title | 0x7f6a2f |
| 0x070 | text 201 | owner_name | 0x7ae780 |
| 0x139 | text 51 | lock_password | 0x7ae7d0, 0x80f046 |
| 0x16c | u32 | game_seed | copy of 0xdd7120 (0x7ae442) |
| 0x170 | link first_name | scout_first_name | 0x7ae8c5 |
| 0x174 | link second_name | scout_second_name | 0x7ae8be |
| 0x178 | link common_name | scout_common_name | 0x7ae8b1 |
| 0x17c | link staff | scout | 0x7ae8a7, 0x7af030; -1 none |
| 0x180 | date | scout_born | 0x7ae8b7 |
| 0x188 | link club | assigned_club | 0x7af050, 0x7b3d50; the load makes values below -1 into -1 (0x7b19e0) |
| 0x18c | link nation | assigned_nation | 0x7af09e |
| 0x190 | s8 | assigned_region | 0x7af0ad |
| 0x191 | s32 | assigned_comp | 0x7af0bc, 0x7b5e1f; -1 none. I did not prove which table it points into |
| 0x195 | s32 | youth_search | 0x7af0cb |
| 0x199 | s32 | next_opposition | 0x7af0da |
| 0x19d | s32 | unknown_19d | 0x7ae48b, 0x7b0328 |
| 0x1a1 | date | unknown_1a1 | 0x7b5e11: a match before it is skipped when assigned_comp is -1 |
| 0x1a9 | date | assignment_start | 0x7b5de2: a match before it is skipped |
| 0x1b1 | u8 | unknown_1b1 | 0x7aeb1c, 0x7b5bbb |
| 0x1b2 | date | unknown_1b2 | 0x7aec54 |
| 0x1ba | date | unknown_1ba | 0x7aec87 |
| 0x1c2 | s32[10] | unknown_1c2 | 0x7b01f2; not set in a new game |
| 0x1ea | s32 | results_capacity | 0x7b28bd, 0x7af939 |
| 0x1ee | s32 | results_count | 0x7b2909 |

The scout name rows and birth date are old bytes when scout is -1.

### Search result, 0x2d bytes (also the entry of a .pls file)

first_name, second_name, common_name links +0, +4, +8 (0x7e49d7, 0x53ea21), staff link +0xc (0x7e4a0c), born date
+0x10, date_added date +0x18 (0x7af7ed), flags u8 +0x20 (bit 0 removed 0x7af709, bit 1 own squad 0x7b11d1),
current_rating s32 +0x21 (0x7bce80), potential_rating s32 +0x25 (0x7bceb0), unknown_29, unknown_2a, unknown_2b u8
(0x7af5d5), note_rating u8 +0x2c (255 no note; 0x7af82a, 0x7afa07).

### Search tail, 0xb6 bytes

filters u8[0x99] (0x7b29a9, defaults 0x806450), unknown_99 u8[0x11] (0x7b29f5), results_cache_dirty s32 +0xaa
(0x7b2a40), locked s32 +0xae (0x7b2a8c), unknown_b2 s32 +0xb2 (0x7b2ad5).

### Club table (write 0x7b2b69, read 0x7b22b1)

unknown_0 u32, then 50 slots of 0x1a2 bytes (`find_or_claim_player_slot` 0x7bd71b): staff link +0 (-1 free) and
unknown_4 u8[0x19e].

### Scout request, 0x11 bytes (`add_scout_request` 0x7f94c0)

club link club +0, player link staff +4 (0x7f94ad), last_report date +8 (0x7f94d9, 0x7f9668), report_count u8 +0x10
(0x7f966d). Sorted by player, then club (0x7fc270).

## 6. .pls scout lists (for slice 7)

- The game still loads a `.pls` file into the Short List. The Short List screen's Load (0x80eecf in 0x80eb00) opens
  a file dialog for ".pls" (0xa7fc90) in the manager's search folder (0x5fc5b0, default `<game folder>\search\`,
  0x5fb8e5, 0x90bea0). The dialog lists a file only when its header has magic 0x24a9e, version 1 and type 1 (0x7bd010,
  0x7bcee0). `SearchEditSession::load_search_file` 0x804cd0 then calls `PLAYER_SEARCH::load_from_file` 0x7b2bf0.
- `PLAYER_SEARCH::save_to_file` 0x7b3660 writes one (called by 0x804e10). The file is a plain stdio file.
- Format: a 0x16b-byte header (the search head bytes 0x005 to 0x16f), results_capacity s32, results_count s32, the
  results (0x2d each, the search result record above), filters (0x99), a u32 length and a nation name twice (0 for
  none), 0x11 bytes, assigned_club s32, the club table when assigned_club is a row, and a u32 trailer 0xf2fffff2 that
  the reader ignores.
- The game finds each player by staff row and checks the name rows and birth date against that staff record
  (`purge_invalid_results` 0x7b1520 with 0x53e990). When game_seed differs from the running game's (0xdd7120), it
  looks for another staff record with the same names and birth date. It removes entries that are not players, are
  retired or do not match.
- No maximum: `add_result` 0x7af925 grows the list by 250 entries with no limit, and the load and
  `add_to_shortlist` 0x7f75f0 check no count. Only memory limits a list. User story 21 has no limit to apply.
- Rules for a writer: results_capacity equal to results_count (a smaller capacity overflows the heap, 0x7b2fae), a
  nation name length of 0 (above 26 the reader loses its place, 0x7b3161), assigned_club -1, an empty lock_password.

## 7. Tests

- `tests/schema/save_check.py` reads the sectioned parts through `save.sectioned_parts` and compares each section
  with the game's memory. `schema_dump.c` writes the finance array, the contract arrays and lists, and each search
  in file order through the offset map of section 5.
- It checks the meaning of fields: the name rows and birth date of each search result and each scout against the
  staff record, a search's manager and slot against its index, finance.club against its row, contract types, clause
  bytes, bonuses and fluency against the ranges of the code, start before end, 90% or more of the normal contracts
  with the end date of the staff record, and more than half of them with a wage above 0.
- Saves: `schema-cp-2008.sav` (`schema_save`), `start.sav` (`schema_save_start`) and `ofc-2008-old-setup.sav`
  (`schema_save_parts`, new). The last has every section: 46,617 short list results, 7 scout requests, a club table,
  a squad status offer and 163 held offers.
- Each link field of the new records holds -1 or a row of its target table (free contract slots and the scout name
  rows of a search with no scout excepted).
- Mutations, 9 December: of ten schemas with two fields or two link targets swapped, nine fail the check (contract
  wage and goal bonus, start and end date, staff and club, clause and fluency byte; result first and second name,
  staff and common name; search manager and game seed; request club and player targets; finance club and wage bill).
  The swap of two finance block fields (this_month_wages and this_month_bonuses) passes (section 8).

## 8. Limits

- Fields named unknown_* have no proven meaning. The club table slots and the search filters are byte blocks.
- assigned_comp is an s32 without a target: I did not prove its table.
- A swap of two fields of one size that the meaning checks do not cover still passes the test: the load copies bytes,
  so the compare proves place and size only. The review of 9 December found these: the this_month and last_month
  blocks of finance, goal_bonus and assist_bonus, happiness and unknown_3a, current_rating and potential_rating. Those
  names rest on the code cited above, not on the test.
- The club table of a search is there when assigned_club is above -1 (0x7b2277, 0x7b2b4d), so the schema says "at
  least 0". No save checked holds assigned_club 0, so the test does not cover that limit.
- The version byte at the end of contract.dat is an optional section: a part from an older game ends without it.
