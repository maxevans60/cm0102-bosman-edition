/*
 * Writes the schema file, schema.json (spec lead-notes Bosman Editor, slice 1;
 * GLOSSARY.md "Schema file"). Bosman Editor reads saves and databases only
 * through this file, so each release ships it in its game folder.
 *
 * The record layouts come from the record tables of src/cm3/database.c
 * (database_schema_fields), so the file names each field as the struct
 * member of include/database.h does. The table, part and container lists
 * below are the rest of the file. packaging/schema.json is the shipped copy.
 *
 * Usage:
 *   make_schema --out <file>     write the file
 *   make_schema --check <file>   exit 1 when <file> differs from the tables
 *   make_schema --self-test      exit 1 when a layout does not cover its
 *                                record once, in order, or the staff file
 *                                form differs from the loader's conversion
 *   make_schema --dump-database <data folder> <out folder>
 *                                load the database files with the hand
 *                                port's loader (database_read, before the id
 *                                pass) and write each table's rows in the
 *                                original's layout, for tests/schema/
 *                                database_check.py
 *
 * Versions: an app of schema version n reads every file of version n. So a
 * change to anything that a released file of the same version holds (a
 * field's name, offset, size, type, count or target, a table, a part, a rule)
 * needs SCHEMA_VERSION + 1, and naming unknown bytes is such a change: it
 * removes an unknown_* field (so new names go into a named record, see
 * named_records below). New keys, records, tables, table ids, parts at
 * the end of a table and save parts keep the version, and so do notes. So a
 * table or part whose layout is not known leaves its key out (never null):
 * a later layout is then a new key (VERSION_RULE below, in the file's about
 * text). tests/schema/version_check.py enforces this against the released
 * files in tests/schema/released/.
 */
#include "database.h"
#include "exe_image.h"
#include "key_index.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* EDITOR_VERSION is the first Bosman Editor release that reads this schema
   version (user story 18 names it). */
#define SCHEMA_VERSION 1
#define EDITOR_VERSION "0.1.0"
#define VERSION_RULE                                                                       \
    "Version rule: an app of schema_version n reads every file of version n and ignores keys it does "  \
    "not know. Within one version a later game release only adds: keys at the top level and in save, "   \
    "records, tables, types, sectioned parts, walked parts, table ids and parts at the end of a table's "  \
    "lists, named "                                                                                       \
    "records at the end of a list of named_records, entries at the end of database_formats and of a "    \
    "table's list in needed_names, the "                                                                 \
    "database or save key of a table whose layout became known, and in text_files: files, keys of a "      \
    "file, line types, and names at the end of a file's injury lists; a new kind or applied value is no "  \
    "addition. A table, part or record whose layout is "                                                 \
    "not known has no key, never null, so a later layout is an addition. Notes (note, *_note) and this "  \
    "text may be reworded but say the same about the bytes. Any other change (a key in a record, field, "  \
    "section, sectioned part or walked part, a field's name, offset, size, type, count or target, a "     \
    "section, a ruling body, a value) "                                                                   \
    "raises schema_version."
#define MAX_FIELDS 128

static const char *const type_names[] = {
    [DB_TYPE_S8] = "s8",     [DB_TYPE_U8] = "u8",     [DB_TYPE_S16] = "s16",
    [DB_TYPE_U16] = "u16",   [DB_TYPE_S32] = "s32",   [DB_TYPE_U32] = "u32",
    [DB_TYPE_F64] = "f64",   [DB_TYPE_TEXT] = "text", [DB_TYPE_DATE] = "date",
    [DB_TYPE_LINK] = "link", [DB_TYPE_S64] = "s64",  [DB_TYPE_F32] = "f32",
};

/* The records: one layout each. */
static const struct {
    const char *name;
    s32 form;
} records[] = {
    {"club", DB_CLUB},
    {"colour", DB_COLOUR},
    {"continent", DB_CONTINENT},
    {"nation", DB_NATION},
    {"stadium", DB_STADIUM},
    {"staff", DB_STAFF},
    {"staff_file", DB_FORM_STAFF_FILE},
    {"official", DB_OFFICIAL},
    {"non_player", DB_NON_PLAYER},
    {"player", DB_PLAYER},
    {"staff_comp", DB_STAFF_COMP},
    {"club_comp", DB_CLUB_COMP},
    {"name", DB_FIRST_NAME},
    {"staff_history", DB_STAFF_HISTORY},
    {"staff_comp_history", DB_STAFF_COMP_HISTORY},
    {"comp_history", DB_COMP_HISTORY},
    {"city", DB_CITY},
    {"preferences", DB_PREFERENCES},
    /* Slice 3: the save part records */
    {"finance", DB_FORM_FINANCE},
    {"contract", DB_FORM_CONTRACT},
    {"squad_status_offer", DB_FORM_SQUAD_STATUS_OFFER},
    {"decision_date", DB_FORM_DECISION_DATE},
    {"contract_offer", DB_FORM_CONTRACT_OFFER},
    {"player_search", DB_FORM_PLAYER_SEARCH},
    {"search_result", DB_FORM_SEARCH_RESULT},
    {"player_search_tail", DB_FORM_PLAYER_SEARCH_TAIL},
    {"scout_club_table", DB_FORM_SCOUT_CLUB_TABLE},
    {"scout_club_slot", DB_FORM_SCOUT_CLUB_SLOT},
    {"scout_request", DB_FORM_SCOUT_REQUEST},
    {"selected_lists", DB_FORM_SELECTED_LISTS},
    /* Editor slice GE4: the records of the walked parts */
    {"fitness", DB_FORM_FITNESS},
    {"injury", DB_FORM_INJURY},
    {"injury_news", DB_FORM_INJURY_NEWS},
    {"illness_outbreak", DB_FORM_ILLNESS_OUTBREAK},
    {"match_injury", DB_FORM_MATCH_INJURY},
    {"discipline_player", DB_FORM_DISCIPLINE_PLAYER},
    {"ruling_body_entry", DB_FORM_RULING_BODY_ENTRY},
    {"pending_ban", DB_FORM_PENDING_BAN},
    {"ban", DB_FORM_BAN},
    {"nation_ban", DB_FORM_NATION_BAN},
    {"held_ban", DB_FORM_HELD_BAN},
    {"transfer_offer", DB_FORM_TRANSFER_OFFER},
    {"offer_index", DB_FORM_OFFER_INDEX},
    {"exchange_player", DB_FORM_EXCHANGE_PLAYER},
    {"schedule_state", DB_FORM_SCHEDULE_STATE},
    {"shortlist_pair", DB_FORM_SHORTLIST_PAIR},
    {"shortlist_counts", DB_FORM_SHORTLIST_COUNTS},
    {"shortlist_item", DB_FORM_SHORTLIST_ITEM},
    {"shortlist_club", DB_FORM_SHORTLIST_CLUB},
    {"shortlist_table", DB_FORM_SHORTLIST_TABLE},
    {"past_transfer", DB_FORM_PAST_TRANSFER},
    {"future_transfer", DB_FORM_FUTURE_TRANSFER},
    {"transfer_staff_info", DB_FORM_TRANSFER_STAFF_INFO},
    {"instalment", DB_FORM_INSTALMENT},
    {"next_sale_clause", DB_FORM_NEXT_SALE_CLAUSE},
    {"appearance_clause", DB_FORM_APPEARANCE_CLAUSE},
    {"club_transfer_info", DB_FORM_CLUB_TRANSFER_INFO},
    {"free_release", DB_FORM_FREE_RELEASE},
    {"work_permit", DB_FORM_WORK_PERMIT},
};

/* Slice 3: notes on records whose bytes hold more than one value. */
static const struct {
    const char *record, *note;
} record_notes[] = {
    {"contract", "staff -1: a free slot, its other bytes are old. type_and_flags: bits 0 to 5 the type "
     "(1 rolling, 2 normal, 3 expired, 4 free, 5 trial, 6 loan), bit 6 reserves, bit 7 part-time. A "
     "loan is a second contract of the same staff. Each clause byte: 0 none, 1 in the contract, 2 "
     "triggered; release_clause_fee is the fee of the clause that is set. transfer_status: bit 0 "
     "transfer listed, bit 1 loan listed, bit 3 listed at his own request. squad_status_and_fluency: "
     "high 4 bits the squad status (0 none, 1 key, 2 first team, 3 rotation, 4 backup, 5 prospect, 6 "
     "youngster, 7 not needed), low 4 bits the fluency 0 to 10 in the club nation's language. Bonus "
     "-1: none. Money is in pounds a week for wage"},
    {"contract_offer", "bytes 0 to 79 are a contract, its club the club that offers. state: 0 pending, "
     "2 agreed"},
    {"player_search", "scout_first_name to scout_born are old bytes when scout is -1. unknown_1c2 is "
     "old bytes in a new game. results_count must not pass results_capacity: the load makes room for "
     "results_capacity results and reads results_count (0x7b1e68, 0x7b1f24), and a capacity of 0 or less "
     "makes it skip the results that the save wrote. The game grows the capacity by 250 (0x7af939)"},
    {"fitness", "one per staff row. current_injury: the index of his injury in the injuries of injury.dat, -1 "
     "fit. fitness and match_condition 0 to 10000. history_head and history_tail: places in "
     "injury_history.tmp, -1 none"},
    {"injury", "type -1: a free slot, its other bytes are old. Types 0x4d to 0x4f are treatments, 0x51 a "
     "holiday. The record holds no staff: the fitness record of the player names it. The player is "
     "injured while the days since start_date are below days_to_training, and recovers match fitness "
     "until days_to_fitness"},
    {"discipline_player", "one per staff row. A slot per kind of ruling body: the body id (the slot of "
     "ruling_bodies, 0xff none) and his entry in that body's entries (-1 none). The season start "
     "(0x7e7f4b) frees an entry with no ban and keeps the body id of the slot, with entry -1. held_count: "
     "his held_bans"},
    {"ruling_body_entry", "staff -1: a hole, kept until the season starts. ban: the index of a ban in the "
     "bans of discipline.dat, -1 none"},
    {"ban", "matches -1 and days -1: a free slot, which the game reuses. A match ban has days -1, a timed "
     "ban matches -1. bodies: the body id of each kind (league, cup, continental, international), 0xff "
     "none; a ban with an international body has a row in nation_bans. reason: 0 points, 1 yellow "
     "cards, 2 red card, 3 misconduct, 4 successive yellow cards, 5 drugs, 6 false passport. The record "
     "holds no staff: the entries that name it do"},
    {"transfer_offer", "state: 0 waiting for the selling club, 19 an agreed future transfer not yet "
     "made, 20 made; 2, 3, 4, 16 and 15 with stage 3 or more are closed and removed ten days later. "
     "index: its slot, which other records name. negotiation -1: none"},
    {"transfer_staff_info", "flags: 0x01 open offer, 0x02 first team appearance money, 0x04 "
     "international appearance money, 0x08 next sale, 0x10 agreed future transfer, 0x20 work permit, "
     "0x40 agreed contract offer. offers: the offers for him; exchange_offers: the offers that name "
     "him as an exchange player"},
    {"search_result", "a player of a list: the staff row and the name rows and birth date of that "
     "staff record. flags: bit 0 removed, bit 1 own squad. note_rating 255: no note"},
};

/*
 * Slice 3: the save parts that are not one record after the other. A part is
 * a row of sections. A section holds:
 *   value     one value of that type, or
 *   record    records of that layout: count of that type comes first, or
 *             rows is a fixed number, or count_field names a field of an
 *             earlier section of the same group ("section.field").
 *   group     the sections of a group repeat count times.
 *   if_field  the section is there only when that field ("section.field")
 *             is at least if_at_least.
 *   optional  the part may end before this section.
 */
typedef struct section {
    const char *name;
    const char *value;
    const char *record;
    const char *count;
    s32 rows;
    const char *count_field;
    const char *if_field;
    s32 if_at_least;
    const struct section *group;
    s32 group_count;
    s32 optional;             /* the part may end before this section */
    const char *note;
    /* Editor slice GE4, walked parts only: counts that the part does not hold. */
    const char *rows_of;      /* one record per row of this table in the save */
    const char *rows_where;   /* one record per record of "section.field" whose field is not 0 */
    const char *repeat_of;    /* a group: once per body of the part's list of this name */
} section_t;

static const section_t contract_sections[] = {
    {"squad_status_offers", .record = "squad_status_offer", .count = "u32",
     .note = "[M+0x28], count [M+0x2c], M = [0xae1050]"},
    {"contracts", .record = "contract", .count = "u32", .note = "[M+0], count [M+8]; a staff's "
     "contract index is at [0xae2d0c] + staff * 0x4f (+0 the contract, +4 the loan)"},
    {"decision_dates", .record = "decision_date", .count = "u32", .note = "[M+0xc], count [M+0x14]"},
    {"current_decision", .value = "u32", .note = "the first decision date not yet done, [M+0x18]"},
    {"offers", .record = "contract_offer", .count = "u16", .note = "the list at [M+0x34]"},
    {"held_offers", .record = "contract_offer", .count = "u16", .note = "the list at [M+0x38]"},
    {"version", .value = "u8", .optional = 1, .note = "1. A part without it is from an older game (0x4dc000)"},
};

static const section_t search_sections[] = {
    {"search", .record = "player_search", .rows = 1},
    {"results", .record = "search_result", .count_field = "search.results_count"},
    {"tail", .record = "player_search_tail", .rows = 1},
    {"club_table", .record = "scout_club_table", .rows = 1, .if_field = "search.assigned_club",
     .if_at_least = 0},
    {"club_slots", .record = "scout_club_slot", .rows = 50, .if_field = "search.assigned_club",
     .if_at_least = 0},
};

static const section_t scout_sections[] = {
    {"searches", .count = "s32", .group = search_sections,
     .group_count = (s32)(sizeof(search_sections) / sizeof(search_sections[0])),
     .note = "10 lists for each of the 16 human managers: search m * 10 + k belongs to staff row "
     "staff rows - 16 + m. k 0 is the short list, 1 player search, 2 staff search, 3 to 9 scouts "
     "(0x7f69a9, 0x7f6a05)"},
    {"requests", .record = "scout_request", .count = "s32", .note = "sorted by player, then club"},
    {"selected_lists", .record = "selected_lists", .rows = 1,
     .note = "the list (0 to 9) each human manager has open"},
};

static const struct {
    const char *part;
    const section_t *sections;
    s32 count;
    const char *note;
} sectioned_parts[] = {
    {"contract.dat", contract_sections, (s32)(sizeof(contract_sections) / sizeof(contract_sections[0])),
     "CONTRACT_MANAGER (read 0x4db5c0, write 0x4dc3a0). The sections are those of saves from game "
     "version 3.9.68 on; older saves have other layouts (0x4db648, 0x4db8a2). The load sets contract.staff to the staff "
     "row that links to it, cuts a loan that ends after the contract to the contract's end, and "
     "frees a loan with no contract"},
    {"scout_manager.dat", scout_sections, (s32)(sizeof(scout_sections) / sizeof(scout_sections[0])),
     "SCOUT_MANAGER (read 0x7f7bb0, write 0x7f8020). The short list of a human manager is search "
     "m * 10 of the searches. The sections are those of saves from game version 3.9.68 on; the load "
     "reads older saves without some search fields and with 44-byte results (0x7b1ada, 0x7b1b37, "
     "0x7b1c2f, 0x7b1f15)"},
};

#define NELEM(a) ((s32)(sizeof(a) / sizeof((a)[0])))

/*
 * Editor slice GE4: the walked parts. Like a sectioned part, a walked part is
 * a row of sections, but some counts are not in the part: rows_of (one record
 * per row of a table), rows_where (one record per record of an earlier
 * section whose field is not 0) and repeat_of (a group once per ruling body
 * that the save has, from the part's list). docs/research/
 * 2026-12-23-injuries-bans-transfers.md cites each section.
 */
static const section_t injury_sections[] = {
    {"fitness", .record = "fitness", .rows_of = "staff", .note = "[[0xb63d28] + 0]"},
    {"injuries", .record = "injury", .count = "s32", .note = "[g + 4], count [g + 8]; free slots stay"},
    {"news", .record = "injury_news", .count = "s32", .note = "[g + 0x10], count [g + 0x18]"},
    {"outbreaks", .record = "illness_outbreak", .count = "s32", .note = "[g + 0x1c], count [g + 0x24]"},
    {"match_injuries", .record = "match_injury", .count = "s16", .note = "the list at [g + 0x28], emptied "
     "at the start of each day (0x62b7b0)"},
};

static const section_t ruling_body_sections[] = {
    {"entries", .record = "ruling_body_entry", .count = "s32", .note = "RulingBody::load 0x7e78a0"},
    {"pending", .record = "pending_ban", .count = "s16"},
};

static const section_t discipline_sections[] = {
    {"players", .record = "discipline_player", .rows_of = "staff", .note = "[[0xae28f0] + 0x14]"},
    {"bodies", .group = ruling_body_sections, .group_count = NELEM(ruling_body_sections),
     .repeat_of = "ruling_bodies", .note = "one per body that the save has, in slot order "
     "(Discipline::save 0x555dd0); the body id of a slot is its slot"},
    {"bans", .record = "ban", .count = "s16", .note = "[g + 4], count [g + 0xa]; free slots stay, the "
     "count never goes down"},
    {"nation_bans", .record = "nation_ban", .count = "s16", .note = "[g + 0xc], count [g + 0x12], sorted "
     "by nation, then staff"},
    {"held_bans", .record = "held_ban", .count = "s16", .note = "the list at [g + 0x1c]: the slots of a "
     "player on loan that do not cover his loan club (0x5563f0)"},
};

static const section_t offer_sections[] = {
    {"offer", .record = "transfer_offer", .rows = 1},
    {"rivals", .record = "offer_index", .count = "s16", .note = "the offers that compete with it"},
    {"exchange", .record = "exchange_player", .count = "s16"},
};

static const section_t schedule_sections[] = {
    {"offers", .record = "offer_index", .count = "s16"},
};

#define SHORTLIST_LISTS(p)                                                                      \
    {p "0", .record = "shortlist_item", .count_field = "list_counts.count_0"},                  \
    {p "1", .record = "shortlist_item", .count_field = "list_counts.count_1"},                  \
    {p "2", .record = "shortlist_item", .count_field = "list_counts.count_2"},                  \
    {p "3", .record = "shortlist_item", .count_field = "list_counts.count_3"},                  \
    {p "4", .record = "shortlist_item", .count_field = "list_counts.count_4"},                  \
    {p "5", .record = "shortlist_item", .count_field = "list_counts.count_5"},                  \
    {p "6", .record = "shortlist_item", .count_field = "list_counts.count_6"},                  \
    {p "7", .record = "shortlist_item", .count_field = "list_counts.count_7"},                  \
    {p "8", .record = "shortlist_item", .count_field = "list_counts.count_8"},                  \
    {p "9", .record = "shortlist_item", .count_field = "list_counts.count_9"},                  \
    {p "10", .record = "shortlist_item", .count_field = "list_counts.count_10"},                \
    {p "11", .record = "shortlist_item", .count_field = "list_counts.count_11"},                \
    {p "12", .record = "shortlist_item", .count_field = "list_counts.count_12"},                \
    {p "13", .record = "shortlist_item", .count_field = "list_counts.count_13"},                \
    {p "14", .record = "shortlist_item", .count_field = "list_counts.count_14"},                \
    {p "15", .record = "shortlist_item", .count_field = "list_counts.count_15"}

static const section_t transfer_sections[] = {
    {"offers_size", .value = "u32", .note = "the highest used slot + 1 ([TM + 4]); TM = [0xde1f54]"},
    {"offers", .count = "u32", .group = offer_sections, .group_count = NELEM(offer_sections),
     .note = "[TM + 0], count [TM + 8]; each offer goes into the slot of its index"},
    {"negotiations_size", .value = "u32"},
    {"negotiations", .count = "u32", .group = offer_sections, .group_count = NELEM(offer_sections),
     .note = "[TM + 0xc]; no rivals"},
    {"schedule", .rows = 150, .group = schedule_sections, .group_count = NELEM(schedule_sections),
     .note = "the offers to look at on a day and time slot: list ((day + ring_day) mod 50) * 3 + slot "
     "(schedule_offer 0x8c6342). A list may name a removed offer: the game skips it"},
    {"schedule_state", .record = "schedule_state", .rows = 1},
    {"shortlist_pairs", .record = "shortlist_pair", .count = "u32", .note = "Shortlist_Manager 0x83a9d0, "
     "pointer [TM + 0x856]"},
    {"list_counts", .record = "shortlist_counts", .rows = 1},
    SHORTLIST_LISTS("lists_a_"),
    SHORTLIST_LISTS("lists_b_"),
    {"shortlist_clubs", .record = "shortlist_club", .rows_of = "club"},
    {"shortlist_tables", .record = "shortlist_table", .rows_where = "shortlist_clubs.table"},
    {"next_serial", .value = "s32", .note = "the serial of the next offer ([TM + 0x85a])"},
    {"past_transfers", .record = "past_transfer", .count = "u32"},
    {"future_transfers", .record = "future_transfer", .count = "u32", .note = "[TM + 0x920], count "
     "[TM + 0x928], sorted by date"},
    {"staff_info", .record = "transfer_staff_info", .rows_of = "staff", .note = "[TM + 0x86e]"},
    {"instalments", .record = "instalment", .count = "s16"},
    {"next_sale_clauses", .record = "next_sale_clause", .count = "u32"},
    {"first_team_clauses", .record = "appearance_clause", .count = "u32"},
    {"international_clauses", .record = "appearance_clause", .count = "u32"},
    {"club_info", .record = "club_transfer_info", .rows_of = "club"},
    {"free_releases", .record = "free_release", .count = "s16", .note = "the players a human manager "
     "released, made at the next time slot (process_free_transfer_queue 0x8c18c0)"},
    {"work_permits", .record = "work_permit", .count = "u32", .note = "sorted by staff"},
    {"loan_contracts", .record = "contract", .count = "s16", .note = "loans agreed in talks"},
};

/* The ruling bodies of discipline.dat (Discipline::create_rule_sets
   0x55d420): built always, when a nation is selected (nation +0x11c not 0,
   0x55d574), or when a key nation on a continent is selected (0x6699d0). */
static const struct {
    s32 slot;
    const char *body, *built, *place;
} ruling_bodies[] = {
    {0, "International", "always", NULL},        {1, "Europe", "always", NULL},
    {2, "South America", "always", NULL},        {3, "Argentina", "nation", "Argentina"},
    {4, "Belgium league", "nation", "Belgium"},  {5, "Belgium cup", "nation", "Belgium"},
    {6, "Brazil national", "nation", "Brazil"},  {7, "Brazil regional", "nation", "Brazil"},
    {8, "Denmark", "nation", "Denmark"},         {9, "England", "nation", "England"},
    {10, "Finland league", "nation", "Finland"}, {11, "Finland cup", "nation", "Finland"},
    {12, "France", "nation", "France"},          {13, "Germany league", "nation", "Germany"},
    {14, "Germany cup", "nation", "Germany"},    {15, "Holland", "nation", "Holland"},
    {16, "Republic of Ireland", "nation", "Republic of Ireland"},
    {17, "Italy league", "nation", "Italy"},     {18, "Italy cup", "nation", "Italy"},
    {19, "Japan league", "nation", "Japan"},     {20, "Japan cup", "nation", "Japan"},
    {21, "Norway league", "nation", "Norway"},   {22, "Norway cup", "nation", "Norway"},
    {23, "Portugal", "nation", "Portugal"},      {24, "Scotland league", "nation", "Scotland"},
    {25, "Scotland cup", "nation", "Scotland"},  {26, "Spain league", "nation", "Spain"},
    {27, "Spain cup", "nation", "Spain"},        {28, "Sweden league", "nation", "Sweden"},
    {29, "Sweden cup", "nation", "Sweden"},      {30, "United States", "nation", "United States"},
    {31, "Poland", "nation", "Poland"},          {32, "Greece", "nation", "Greece"},
    {33, "Croatia", "nation", "Croatia"},        {34, "Australia", "nation", "Australia"},
    {35, "Oceania", "continent", "Oceania"},     {36, "Northern Ireland", "nation", "Northern Ireland"},
    {37, "Turkey league", "nation", "Turkey"},   {38, "Turkey cup", "nation", "Turkey"},
    {39, "Russia", "nation", "Russia"},          {40, "Wales", "nation", "Wales"},
    {41, "Asia", "always", NULL},                {42, "South Korea", "nation", "South Korea"},
};

static const struct {
    const char *part;
    const section_t *sections;
    s32 count;
    s32 min_data_version;
    const char *note;
} walked_parts[] = {
    {"injury.dat", injury_sections, NELEM(injury_sections), 0x3e024,
     "Injury (read 0x62ab00, write 0x62b2d0, object [0xb63d28]). Older saves hold 44-byte injuries"},
    {"discipline.dat", discipline_sections, NELEM(discipline_sections), 0x3e047,
     "Discipline (read 0x555860, write 0x555dd0, object [0xae28f0]). Older saves hold no block for Asia "
     "(below 0x3e044) or South Korea"},
    {"transfer.dat", transfer_sections, NELEM(transfer_sections), 0x3e017,
     "TRANSFER_MANAGER (read 0x8bc020, write 0x8bd4b0, object [0xde1f54]). Older saves hold other short "
     "list and free release layouts"},
};

/*
 * The tables: what a link points into. A table is one array of the game.
 * Its rows are the rows of its database tables (index.dat table ids) or of
 * its save parts, in this order, one after the other. tests/schema/
 * save_check.py checks the save parts against the game's memory.
 */
#define NONE -1
static const struct {
    const char *name;
    const char *file_record;  /* NULL: no database file holds the table */
    s32 ids[2];
    const char *save_record;  /* NULL: no known save part (slice 3) */
    const char *parts[2];
    const char *note;
    const char *save_extra;   /* more keys of the save object, as JSON text */
} tables[] = {
    {"club", "club", {DB_CLUB, DB_NAT_CLUB}, "club", {"club.dat", "nat_club.dat"}},
    {"colour", "colour", {DB_COLOUR, NONE}, "colour", {"colour.dat"}},
    {"continent", "continent", {DB_CONTINENT, NONE}, "continent", {"continent.dat"}},
    {"nation", "nation", {DB_NATION, NONE}, "nation", {"nation.dat"}},
    {"stadium", "stadium", {DB_STADIUM, NONE}, "stadium", {"stadium.dat"}},
    {"staff", "staff_file", {DB_STAFF, NONE}, "staff", {"staff.dat"},
     "The database holds the 157-byte staff_file form (format 1), the save the 110-byte staff form that "
     "the load makes from it (0x52caa1). Update Team databases hold the staff form itself (format 2, "
     "database_formats)."},
    {"official", "official", {DB_OFFICIAL, NONE}, "official", {"officials.dat"}},
    {"non_player", "non_player", {DB_NON_PLAYER, NONE}, "non_player", {"nonplayer.dat"}},
    {"player", "player", {DB_PLAYER, NONE}, "player", {"player.dat"}},
    {"staff_comp", "staff_comp", {DB_STAFF_COMP, NONE}, "staff_comp", {"staff_comp.dat"}},
    {"club_comp", "club_comp", {DB_CLUB_COMP, DB_NATION_COMP}, "club_comp",
     {"club_comp.dat", "nation_comp.dat"},
     "In a save, nation_comp.dat holds the nation comps and then the 127 reserve rows."},
    {"first_name", "name", {DB_FIRST_NAME, NONE}, "name", {"first_names.dat"}},
    {"second_name", "name", {DB_SECOND_NAME, NONE}, "name", {"second_names.dat"}},
    {"common_name", "name", {DB_COMMON_NAME, NONE}, "name", {"common_names.dat"}},
    {"staff_history", "staff_history", {DB_STAFF_HISTORY, NONE}, NULL, {NULL}},
    {"staff_comp_history", "staff_comp_history", {DB_STAFF_COMP_HISTORY, NONE}, NULL, {NULL}},
    {"comp_history", "comp_history", {DB_COMP_HISTORY, DB_NATION_COMP_HISTORY}, "comp_history",
     {"club_comp_history.dat", "nation_comp_history.dat"}},
    {"city", "city", {DB_CITY, NONE}, "city", {"city.dat"}},
    {"preferences", "preferences", {DB_PREFERENCES, NONE}, "preferences", {"Preferences.dat"},
     "With staff in format 1 the load of a database builds it: row n holds preferences_clubs and "
     "preferences_staff of staff_file record n (0x52caa1), and staff row n links to it. With staff in "
     "format 2 (Update Team databases) the database holds it as table id 22 (read 0x54fc10, called at "
     "0x52c370) and a staff row links to it by its prefs field. A load that finds both a format 1 staff "
     "entry and a table id 22 entry stops at an error box (0x52cb21). A save holds the rows in "
     "Preferences.dat (read 0x54fc10, write 0x54fd00), and index.dat of the save lists that part as "
     "table id 22."},
    /* Slice 3: the save parts with one record per row */
    {"finance", NULL, {NONE, NONE}, "finance", {"finance.dat"},
     "Only a save holds it (read 0x59b2a0, write 0x59b3b0). Row n is the finance of club row n. "
     "Money is in pounds. In the rows of national teams (nat_club.dat) the game sets only balance, "
     "club, weekly_wage_bill, highest_wage and unknown_1c (0x59625d); their other bytes are old. "
     "Besides balance and club, these fields feed decisions: max_wage_floor, "
     "season_tickets_sold, unknown_1c, season_ticket_ratio, season_ticket_sale_step, crisis_state, "
     "finance_pressure, this_season_players_bought and this_season_players_sold. The game works "
     "weekly_wage_bill and highest_wage out again each week before it pays wages (0x59bf7f), so an edit of "
     "them does not last for a club in a played nation. The other fields of the "
     "month and season blocks only add up and show on the Finances screen (0x4671b0 to 0x4671e0, called "
     "only by 0x460590); see docs/research/2026-12-23-club-finances.md.",
     "\"old_bytes\": {\"note\": \"in a row whose club is a row of the part nat_club.dat of the table "
     "club, only fields_set hold values; the other fields hold old bytes (0x59625d)\", \"link\": \"club\", "
     "\"target_part\": \"nat_club.dat\", \"fields_set\": [\"balance\", \"club\", \"weekly_wage_bill\", "
     "\"highest_wage\", \"unknown_1c\"]}"},
};

#define COUNT(a) ((s32)(sizeof(a) / sizeof((a)[0])))

static const char *table_name(s32 id)
{
    for (s32 i = 0; i < COUNT(tables); i++) {
        if (tables[i].ids[0] == id || tables[i].ids[1] == id) return tables[i].name;
    }
    return id == DB_PREFERENCES ? "preferences" : NULL;
}

/* Output */

static char *out;
static size_t out_len, out_room;

static void put(const char *fmt, ...)
{
    va_list ap;
    int n;

    va_start(ap, fmt);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (out_len + (size_t)n + 1 > out_room) {
        out_room = (out_len + (size_t)n + 1) * 2;
        out = realloc(out, out_room);
        if (!out) {
            fprintf(stderr, "make_schema: out of memory\n");
            exit(2);
        }
    }
    va_start(ap, fmt);
    vsnprintf(out + out_len, (size_t)n + 1, fmt, ap);
    va_end(ap);
    out_len += (size_t)n;
}

static void put_record(s32 r, bool last)
{
    db_schema_field_t f[MAX_FIELDS];
    s32 size, n = database_schema_fields(records[r].form, f, MAX_FIELDS, &size);

    put("    \"%s\": {\n      \"size\": %d,\n", records[r].name, size);
    for (s32 i = 0; i < COUNT(record_notes); i++) {
        if (strcmp(record_notes[i].record, records[r].name) == 0)
            put("      \"note\": \"%s\",\n", record_notes[i].note);
    }
    put("      \"fields\": [\n");
    for (s32 i = 0; i < n; i++) {
        put("        {\"name\": \"%s\", \"offset\": %d, \"size\": %d, \"type\": \"%s\", \"count\": %d",
            f[i].name, f[i].offset, f[i].size, type_names[f[i].type], f[i].count);
        if (f[i].type == DB_TYPE_LINK) put(", \"target\": \"%s\"", table_name(f[i].target));
        put("}%s\n", i + 1 < n ? "," : "");
    }
    put("      ]\n    }%s\n", last ? "" : ",");
}

/*
 * Named records (Bosman Editor full spec, slice G1, 15 December 2026). A
 * name for bytes that a record calls unknown_* is a change of that record,
 * so it would need SCHEMA_VERSION + 1. Instead the names go into a new
 * record, <record>_names_<n>, of the same size: the fields of the record,
 * with each unknown_* field split into the named fields inside it and the
 * bytes still not known (unknown_<offset>). Every other field stays as it
 * is. The top-level key named_records lists, for each record, its named
 * records, the last the most complete; a later release adds a record at
 * the end of the list. An app that knows named_records reads a table's
 * rows with the last record of the list, the same bytes. The names come
 * from the readers of the original (cm0102.exe 3.9.68), and the research
 * of slice G1 cites them (docs/research/2026-12-15-named-bytes.md).
 */
typedef struct {
    const char *name;
    s32 offset, size;
    s32 type;                 /* enum db_type */
    s32 count;
    const char *target;       /* a link's table */
    const char *note;
} named_field_t;

#define NF(n, o, s, t, c) {n, o, s, DB_TYPE_##t, c, NULL, NULL}
#define NFN(n, o, s, t, c, note) {n, o, s, DB_TYPE_##t, c, NULL, note}
#define NL(n, o, target) {n, o, 4, DB_TYPE_LINK, 1, target, NULL}

static const named_field_t staff_history_names[] = {
    NFN("year", 0x08, 2, S16, 1, "the year the season starts: 2000 is 2000/01 on the player's History screen "
        "(0x7bfd50 reads it as s16 and keeps the rows before the game's start year)"),
    NFN("on_loan", 0x0e, 1, U8, 1, "not 0: the History screen shows Loan on the row (0x7bfd50); the data holds 0 "
        "or 255"),
    NFN("apps", 0x0f, 1, U8, 1, "league appearances (Apps on the History screen; 0x7bfd50 sums them per club)"),
    NFN("goals", 0x10, 1, U8, 1, "league goals (Gls on the History screen; 0x7bfd50 clears it when apps is 0)"),
};

static const named_field_t staff_comp_history_names[] = {
    {"award", 0x04, 4, DB_TYPE_LINK, 1, "staff_comp", "the award (staff comp) of the row"},
    NF("year", 0x08, 2, S16, 1),
    NL("winner_first_name", 0x0a, "first_name"),
    NL("winner_second_name", 0x0e, "second_name"),
    NL("winner", 0x12, "staff"),
    NFN("winner_points", 0x16, 4, S32, 1, "votes or goals, 0 when the award has none"),
    NL("runner_up_first_name", 0x1a, "first_name"),
    NL("runner_up_second_name", 0x1e, "second_name"),
    NL("runner_up", 0x22, "staff"),
    NF("runner_up_points", 0x26, 4, S32, 1),
    NL("third_first_name", 0x2a, "first_name"),
    NL("third_second_name", 0x2e, "second_name"),
    NL("third", 0x32, "staff"),
    NF("third_points", 0x36, 4, S32, 1),
};

static const named_field_t comp_history_names[] = {
    NFN("year", 0x08, 2, S16, 1, "the year on the competition's History screen: for a club competition "
        "the year the season ends (2002 is 2001/02), for a nation competition the year of the tournament"),
};

static const named_field_t nation_names[] = {
    NFN("sub_region", 0x075, 1, S8, 1, "an area number, 1 to 24 in the data (0 for old nations): 6 Caribbean, 7 "
        "Central America (the CONCACAF entrants of 0x916250), 24 Spain; friendlies, tours and scouts compare it "
        "(0x5c4cb0, 0x83f3a0)"),
    NFN("region", 0x076, 1, S8, 1, "0 to 14, the region names of 0x616f20 (14 UK & Ireland)"),
    NFN("language_1", 0x077, 1, S8, 1, "a language number (0x7c6830)"),
    NF("language_2", 0x078, 1, S8, 1),
    NF("language_3", 0x079, 1, S8, 1),
    NFN("state_of_development", 0x07e, 1, S8, 1, "1 developed, 2 developing, 3 poor, 0 not set (player value "
        "0x4d0c60)"),
    NFN("eu_membership", 0x07f, 1, S8, 1, "2: EU or EEA for the game, its people are EU nationals for the non-EU "
        "rules and work permits (0x53d740); 1: not; 0: not set. Andorra, San Marino and the Faroe Islands hold 2 "
        "in the data. 0x53d740 also counts Switzerland as EU by its id, whatever this byte holds"),
    NFN("game_importance", 0x084, 1, S8, 1, "1 for the top nations to 4 for minor ones in the data, 0 not set; "
        "the code only sends tours to nations below 3 (0x5c4680)"),
    NFN("league_standard", 0x085, 1, S8, 1, "1 to 20, 0 not set (player value 0x4d0c60)"),
    NFN("number_of_clubs", 0x086, 2, S16, 1, "the clubs of the nation in the database"),
    NFN("number_of_staff", 0x088, 4, S32, 1, "the staff of the nation in the database"),
    NFN("reputation", 0x08e, 2, S16, 1, "0 to 10000"),
    NFN("fifa_ranking_points", 0x0a8, 8, F64, 1, "the points at the start (0x5d5f20 copies them into "
        "fifa_points_past at the first update)"),
    NFN("fifa_points_past", 0x0b0, 40, F64, 5, "the five past years, oldest first (0x5d5f20); 0 in the data"),
    NFN("fifa_points_this_year", 0x0d8, 8, F64, 1, "0 in the data"),
    NFN("uefa_coefficients", 0x0e0, 48, F64, 6, "six seasons, oldest first, the last the season just played: "
        "the ranking and the UEFA Coefficients screen use the sum of the first five (0x903b50, 0x49c740), and at "
        "the end of a season 0x903b50 moves them down one and writes the new season last"),
    NFN("fifa_matches_this_year", 0x121, 1, S8, 1, "0 in the data (0x5d5f20)"),
};

static const named_field_t stadium_names[] = {
    NFN("name_gender", 0x37, 1, S8, 1, "the grammar of the name in other languages (0x49db00); -1 in the data"),
    NFN("capacity", 0x3c, 4, S32, 1, "the capacity on the club's Finances & Info screen (0x4612e6)"),
    NFN("seating_capacity", 0x40, 4, S32, 1, "all seater on that screen when it equals capacity"),
    NFN("expansion_capacity", 0x44, 4, S32, 1, "the capacity the club may grow the stadium to (0x59cfa0)"),
    NFN("retractable_roof", 0x4c, 1, U8, 1, "not 0: with retractable roof on that screen"),
    NFN("under_soil_heating", 0x4d, 1, U8, 1, "not 0: with under-soil heating on that screen"),
};

static const named_field_t city_names[] = {
    NFN("name_gender", 0x1e, 1, S8, 1, "the grammar of the name in other languages; -1 in the data"),
    NFN("latitude", 0x23, 8, F64, 1, "degrees (0x53fd40)"),
    NFN("longitude", 0x2b, 8, F64, 1, "degrees (0x53fd40)"),
    NFN("attraction", 0x33, 1, U8, 1, "0 to 20, how much staff want a job there (0x844780)"),
    NFN("weather_region", 0x34, 4, S32, 1, "a row of the table of weather.cfg, not a link (0x923010)"),
};

static const named_field_t official_names[] = {
    NFN("date_of_birth", 0x0c, 8, DATE, 1, "the game retires officials from 41, all at 46 (0x79cee0)"),
    NFN("current_ability", 0x1e, 2, S16, 1, "1 to 200 (0x6e9470, 0x79caa0)"),
    NFN("potential_ability", 0x20, 2, S16, 1, "1 to 200 (0x79caa0)"),
    NFN("reputation", 0x22, 2, S16, 1, "1 to 200; leagues pick officials by it (0x79d480)"),
    NFN("allowing_flow", 0x24, 1, S8, 1, "1 to 20 (0x6e9820)"),
    NFN("discipline", 0x25, 1, S8, 1, "1 to 20: Harshness on the Official Stats screen is Harsh from 19, "
        "Strict from 13, Fair from 6, else Lenient (0x79b6f3)"),
    NFN("refereeing", 0x28, 1, S8, 1, "1 to 20 (0x6e9540)"),
    NFN("running_line", 0x29, 1, S8, 1, "1 to 20 (0x6ea7e4)"),
};

/*
 * Club (Bosman Editor slice GE3, docs/research/2026-12-23-club-finances.md).
 * The data's values feed a new game; the save keeps them, and the game
 * changes some of them as it plays.
 */
static const named_field_t club_names[] = {
    NFN("professional_status", 0x064, 1, U8, 1, "1 Professional, 2 Semi-Professional, 3 Amateur on the club's "
        "Finances & Info screen (0x460ec6); the new game makes 3 into 2 for a club in a league that is played "
        "(0x5962b0). The starting balance from the reputation table is times 1/3 for 2 and times 0.2 for 3 "
        "(0x5964bc). Below reputation 3500 the transfer budget is at most reputation times 500 for 1 and "
        "times 250 for the others (0x598800)"),
    NFN("cash", 0x065, 4, S32, 1, "pounds, below 0 a debt: the new game's starting balance is cash plus or "
        "minus a random tenth (Finance::init_for_club 0x5962be) when cash is not 0 and below 1.5 times "
        "reputation squared (or the name starts with Rushde); else the reputation table decides (0x5963ba). "
        "Read only while the new game is made (also 0x4c074d)"),
    NFN("owns_stadium", 0x06d, 1, U8, 1, "not 0: the club owns its stadium; 0: Rented Stadium, or Ground owned "
        "by the club that shares it and owns it (0x4610d1). The new game sets 1 for every club but those "
        "whose names start with Bright or Wimble (create_game 0x82992e), so the data's value has no effect. "
        "In a save it changes the attendance growth at the season end (0x5d652a), the stadium cost in the "
        "transfer budget (capacity times weeks times 2 without it, times 1 to 1.25 by reputation with it, "
        "0x598ba1 to 0x598c4d) and the starting finance_pressure (0x596593)"),
    NFN("average_attendance", 0x073, 4, S32, 1, "the home crowd of a match starts from it (0x85d2ef); the "
        "season end moves it by the league place and keeps it from 500 and within minimum_attendance and "
        "maximum_attendance (0x5d6280). The new game sets a value below 1 from the reputation squared, with "
        "other factors for a national team (0x829984)"),
    NFN("minimum_attendance", 0x077, 4, S32, 1, "the lowest home crowd (0x85d537); the new game sets a "
        "value below 1 from the reputation squared (0x8299e1); the season end can change it (0x5d6873)"),
    NFN("maximum_attendance", 0x07b, 4, S32, 1, "the highest home crowd (0x85d52c); the new game sets a "
        "value below 1 from the reputation squared with a random part (0x829a40); the season end can change it "
        "(0x5d6590)"),
    NFN("training_facilities", 0x07f, 1, S8, 1, "1 to 20: Training Ground on the Finances & Info screen "
        "(0x4614cb); the new game sets a value outside 1 to 20 from the reputation (create_game 0x829ab5), so "
        "0 in the data (7,686 clubs) means that the new game decides"),
    NFN("plc", 0x082, 1, U8, 1, "not 0: the club is a PLC (255 in the data): it pays dividends at the season "
        "end (0x59dba0), its starting max_wage_floor is lower (0x5961d0), and the wage limits of 0x5968d0 read "
        "it. A finance boost "
        "makes a club a PLC (0x59e3de) and a crisis ends it (0x59eee3)"),
};

/* Bosman Editor slice GE1 (docs/research/2026-12-23-non-player-attributes.md). The staff profile 0x87a510 shows
 * these; database_non_player_to_attribute_vector 0x53a8b0 lists the 13 plain bytes first and the 8 relative bytes
 * after them. +0x15 is in the plain list; its one known reader, the job candidate score 0x69d1b0 (0x69d867), has no
 * proof run, so it stays unknown_15. */
#define NP_REL "relative: in a database a rating 1 to 20 (0 for none), in a save relative to current_ability " \
    "(see the record note)"
static const named_field_t non_player_names[] = {
    NFN("attacking", 0x0e, 1, S8, 1, "manager style: computer tactics and instructions (0x6ddab0), "
        "match ratings (0x6ed363), Preferred Style on the staff profile from 15 or up to 5 (0x87ba8b), job "
        "candidate score (0x69d768)"),
    NFN("business", 0x0f, 1, S8, 1, "Business Acumen of a chairman (profile 0x87b1eb): weekly "
        "merchandising income (0x59b7fe) and cash injections (0x59e670)"),
    NFN("coaching_outfield", 0x10, 1, S8, 1, "Coaching Outfield Players (attribute 3 of 0x543fd0): the daily "
        "development of outfield players under him (0x5d449b). " NP_REL),
    NFN("coaching_goalkeepers", 0x11, 1, S8, 1, "Coaching Goalkeepers (attribute 2 of 0x543fd0): the daily "
        "development of goalkeepers under him (0x5d4495). " NP_REL),
    NFN("coaching_style", 0x12, 1, S8, 1, "Coaching Style on the staff profile: fitness-based up to 5, "
        "technique-based from 15, else general (0x87af1a); job candidates score lower the further it is from the "
        "hirer's (0x69d7da, score_staff_for_job 0x69d1b0)"),
    NFN("directness", 0x13, 1, S8, 1, "manager style: computer passing (0x6ddab0), Preferred Style on "
        "the staff profile from 15 or up to 5 (0x87ba93), job candidate score (0x69d80d)"),
    NFN("discipline", 0x14, 1, S8, 1, "Level of Discipline (attribute 7 of 0x543fd0, shown as it is): "
        "player development (0x5d44d3), a chairman's Discipline view (0x87b2cd), job candidate score (0x69d838)"),
    NFN("interference", 0x16, 1, S8, 1, "a chairman's Interference: very hands on from 16 (profile "
        "0x87b3e5), board takeovers (0x59ea41), the weight of a hirer's job candidate score (0x69d76c)"),
    NFN("judging_ability", 0x17, 1, S8, 1, "Judging Player Ability (attribute 5 of 0x543fd0): what a scout "
        "learns of a player (0x5b0a28). " NP_REL),
    NFN("judging_potential", 0x18, 1, S8, 1, "Judging Player Potential (attribute 6 of 0x543fd0). " NP_REL),
    NFN("man_management", 0x19, 1, S8, 1, "Man Management (attribute 8 of 0x543fd0), and a chairman's Man "
        "Handling (0x87b46f): player development (0x5d4502). " NP_REL),
    NFN("marking", 0x1a, 1, S8, 1, "from 15 the staff profile shows that he likes a man-marking "
        "system (0x87bc48), job candidate score (0x69d894)"),
    NFN("motivating", 0x1b, 1, S8, 1, "Motivating (attribute 9 of 0x543fd0), manager style: player "
        "development (0x5d44ad). " NP_REL),
    NFN("offside", 0x1c, 1, S8, 1, "from 15 the staff profile shows that he likes the offside trap "
        "(0x87bbd9), job candidate score (0x69d8c1)"),
    NFN("patience", 0x1d, 1, S8, 1, "a chairman's Patience (profile 0x87b5ac): the lower, the more "
        "often the board may sack a new manager (0x69ac8d), the weight of a hirer's job candidate score "
        "(0x69d71b)"),
    NFN("physiotherapy", 0x1e, 1, S8, 1, "Physiotherapy (attribute 10 of 0x543fd0): the club's best physio sets "
        "how long injuries last (0x62d5d7). " NP_REL),
    NFN("pressing", 0x1f, 1, S8, 1, "manager style: computer closing down (0x6ddab0), from 15 the "
        "staff profile shows that he likes his players to close down (0x87bb8f), job candidate score (0x69d8ee)"),
    NFN("resources", 0x20, 1, S8, 1, "a chairman's Resources (profile 0x87b682): cash injections "
        "(0x59e687)"),
    NFN("tactical_knowledge", 0x21, 1, S8, 1, "Tactical Knowledge (attribute 11 of 0x543fd0): match ratings "
        "(0x6ed36b). " NP_REL),
    NFN("working_with_youngsters", 0x22, 1, S8, 1, "Working With Youngsters (attribute 12 of 0x543fd0, "
        "shown as it is): the development of young players (0x5d454e)"),
    NFN("preferred_formation", 0x43, 1, S8, 1, "Preferred Formation on the staff profile (0x87b90d): 1 5-3-2 "
        "sweeper, 2 5-3-2, 3 4-4-2, 4 4-3-3, 5 4-2-4, 6 3-5-2, 7 4-1-2-1-2, 8 4-5-1, 9 3-4-3, other values -"),
};

/* Editor slice GE4: a player's morale. The game keeps no club morale: each day it moves every player's morale by
   the leadership weighted happiness of his squad (0x5ce0b0), and stores nothing for the club. */
static const named_field_t player_names[] = {
    NFN("morale", 0x45, 1, S8, 1, "1 to 20; the player's Morale is Very Low below 4, Low below 8, Ok below 12, "
        "Good below 15, Very Good below 18, else Superb (contract_manager_write_morale_text 0x4cc2e0). staff_adjust_morale 0x544710 keeps it in 1 to "
        "20, and matches change it (0x6b6cc0)"),
};

#define NAMED(r, f, note) {r, r "_names_1", f, COUNT(f), note}
static const struct {
    const char *record;       /* the record that the names fill in */
    const char *named;        /* the named record */
    const named_field_t *fields;
    s32 count;
    const char *note;
} named_records[] = {
    NAMED("nation", nation_names, NULL),
    NAMED("stadium", stadium_names, "stadium_48 is the nearby stadium: League::draw_team_order (0x687151) keeps "
          "two clubs whose stadiums point at each other from both playing at home on one day"),
    NAMED("official", official_names, NULL),
    NAMED("staff_history", staff_history_names, "a row of a career: the staff, the season, the club and the "
          "league numbers, as the player's History screen shows them (0x7bfd50)"),
    NAMED("staff_comp_history", staff_comp_history_names, "the first three places of an award in a year. "
          "The game only loads and saves the table and moves the staff ids when it removes staff (0x524d70): "
          "no screen shows it. 281 rows of the 3.9.68 data hold large negative values in award, not ids"),
    NAMED("comp_history", comp_history_names, NULL),
    NAMED("city", city_names, NULL),
    NAMED("club", club_names, "a club record of club.dat and nat_club.dat, in a database and in a save. No field "
          "holds a transfer or wage budget: Finance::get_transfer_budget 0x598800 works the budget out from the "
          "finance record each time"),
    NAMED("non_player", non_player_names, "the coaching, judging, style and chairman attributes of a staff "
          "member with non-player data. A plain byte holds 0 to 20 in a database (0 where a row gives no value) and "
          "in a save. A relative byte holds a rating 0 to 20 in a database. The new game sets some "
          "values of its own (0x538010..0x5381fd), then gives each value outside 1 to 20 one that it picks "
          "(0x5383d1..0x538539). It then writes v = (10 rating - current_ability) / 2, held to -100..100, into each "
          "relative byte (0x538ac6), and 0x539490 adjusts the eight values (it also runs after a change of the "
          "current ability, 0x5d3525). The game shows a relative byte v as trunc(clamp((x + 0.1 x x) / 3 + 0.5, "
          "1, 20)) with x = 10 + 0.05 (2 v + current_ability) (0x543fd0, 0x544410)"),
    NAMED("player", player_names, NULL),
};

#define MAX_NAMED_FIELDS (MAX_FIELDS * 2)

/*
 * The fields of a named record: the fields of the record, with each
 * unknown_* field that holds named fields split into them and the bytes
 * left (unknown_<offset in hex>, u8). Returns the count, or -1 when a named
 * field is not inside one unknown_* field or two named fields overlap.
 * The names of the bytes left are kept in `names` (16 bytes each).
 */
static s32 named_fields(s32 k, db_schema_field_t *out, char (*names)[16], s32 *record_size)
{
    db_schema_field_t f[MAX_FIELDS];
    s32 r, n, m = 0, used = 0;
    s32 form = -1;

    for (r = 0; r < COUNT(records); r++) {
        if (strcmp(records[r].name, named_records[k].record) == 0) form = records[r].form;
    }
    n = database_schema_fields(form, f, MAX_FIELDS, record_size);
    if (n <= 0) return -1;
    for (s32 i = 0; i < n; i++) {
        s32 at = f[i].offset, end = f[i].offset + f[i].size;
        bool split = false;

        if (strncmp(f[i].name, "unknown_", 8) == 0) {
            for (s32 j = 0; j < named_records[k].count; j++) {
                const named_field_t *x = &named_records[k].fields[j];
                if (x->offset >= at && x->offset < end) split = true;
            }
        }
        if (!split) {
            if (m >= MAX_NAMED_FIELDS) return -1;
            out[m++] = f[i];
            continue;
        }
        while (at < end) {
            const named_field_t *x = NULL;
            s32 next = end;

            for (s32 j = 0; j < named_records[k].count; j++) {
                const named_field_t *y = &named_records[k].fields[j];
                if (y->offset == at) x = y;
                else if (y->offset > at && y->offset < next) next = y->offset;
            }
            if (m >= MAX_NAMED_FIELDS) return -1;
            if (x) {
                if (x->offset + x->size > end) return -1;
                out[m].name = x->name;
                out[m].offset = x->offset;
                out[m].size = x->size;
                out[m].type = x->type;
                out[m].count = x->count;
                out[m].target = -1;
                out[m].native = 0;
                if (x->type == DB_TYPE_LINK) {
                    out[m].target = -2;           /* by name: named_target */
                }
                at += x->size;
                used++;
            } else {
                /* The bytes left keep the unknown_<offset> name only when no field of the record has that name
                   with another size: unknown_11d of 4 bytes, where the record has unknown_11d of 5, is
                   unknown_11d_4. */
                snprintf(names[m], 16, *record_size > 0xff ? "unknown_%03x" : "unknown_%02x", at);
                if (at == f[i].offset && next - at != f[i].size) {
                    snprintf(names[m], 16, *record_size > 0xff ? "unknown_%03x_%d" : "unknown_%02x_%d", at,
                             next - at);
                }
                out[m].name = names[m];
                out[m].offset = at;
                out[m].size = next - at;
                out[m].type = DB_TYPE_U8;
                out[m].count = next - at;
                out[m].target = -1;
                out[m].native = 0;
                at = next;
            }
            m++;
        }
    }
    return used == named_records[k].count ? m : -1;
}

/* The named field of a field of a named record, or NULL for a field of the record. */
static const named_field_t *named_field(s32 k, const char *name)
{
    for (s32 j = 0; j < named_records[k].count; j++) {
        if (named_records[k].fields[j].name == name) return &named_records[k].fields[j];
    }
    return NULL;
}

static void put_named_record(s32 k, bool last)
{
    db_schema_field_t f[MAX_NAMED_FIELDS];
    char names[MAX_NAMED_FIELDS][16];
    s32 size, n = named_fields(k, f, names, &size);

    put("    \"%s\": {\n      \"size\": %d,\n", named_records[k].named, size);
    put("      \"note\": \"the record %s with names for some of its unknown bytes (named_records)%s%s\",\n",
        named_records[k].record, named_records[k].note ? ". " : "",
        named_records[k].note ? named_records[k].note : "");
    put("      \"fields\": [\n");
    for (s32 i = 0; i < n; i++) {
        const named_field_t *x = named_field(k, f[i].name);

        put("        {\"name\": \"%s\", \"offset\": %d, \"size\": %d, \"type\": \"%s\", \"count\": %d",
            f[i].name, f[i].offset, f[i].size, type_names[f[i].type], f[i].count);
        if (x && x->type == DB_TYPE_LINK) put(", \"target\": \"%s\"", x->target);
        else if (f[i].type == DB_TYPE_LINK) put(", \"target\": \"%s\"", table_name(f[i].target));
        if (x && x->note) put(", \"note\": \"%s\"", x->note);
        put("}%s\n", i + 1 < n ? "," : "");
    }
    put("      ]\n    }%s\n", last ? "" : ",");
}

static void put_formats(u32 mask)
{
    const char *sep = "";

    put("[");
    for (s32 k = 1; k <= 2; k++) {
        if (mask >> k & 1) {
            put("%s%d", sep, k);
            sep = ", ";
        }
    }
    put("]");
}

/*
 * Editor slice G7 (2026-12-15-bosman-editor-full-spec.md, Q684): the Update
 * Team databases. Their index.dat lists staff (table id 6) in format 2 and a
 * table id 22 entry in format 1. The original reads both with a plain fread
 * and no conversion: 0x54e630 (called at 0x52c2b0) reads 110-byte staff
 * records and stops at a box for any format but 2 (0x54e641); 0x54fc10
 * (called at 0x52c370) reads 52-byte preferences records and stops at a box
 * for any format but 1 (0x54fc21). The sizing loop gives table id 22 its
 * rows (0x529b9a, count plus the manager rows). The staff_file conversion
 * runs only when the format 1 block 0xae2404 exists (0x52caa1), so a format 2
 * staff row keeps its bytes, and the id pass makes its links rows
 * (0x532718: prefs is a row of the preferences table). The hand port of
 * src/cm3/database.c does not read these two forms, so the formats are
 * listed here; tests/schema/database_formats_check.py proves them against the
 * original's load in the emulator. The staff form is the 110-byte record
 * "staff". database.table_ids keeps one entry per table id (version 1), so a
 * second form of a table id goes in the top-level list database_formats.
 */
static u32 g7_formats(s32 id)
{
    return id == DB_PREFERENCES ? 1u << 1 : 0;                /* 0x54fc10 */
}

static const struct {
    s32 table_id;
    s32 format;
    const char *record;
} g7_database_formats[] = {
    {DB_STAFF, 2, "staff"},                                    /* 0x54e630 */
};

static void put_database_formats(void)
{
    put("  \"database_formats_note\": \"The records of a table id in a format that database.table_ids does not "
        "list for it. An app reads the records of an index.dat entry with this table id and format with this "
        "record, in place of the record of database.table_ids; they are rows of the table as any other. Staff "
        "in format 2 (the Update Team databases): the 110-byte staff record, read as it is (0x54e630, called "
        "at 0x52c2b0); the load makes no staff_file conversion for it (0x52caa1), and its prefs field links "
        "to a row of the table id 22 entry (table preferences). Added within schema version 1. A later "
        "release adds entries at the end of the list.\",\n");
    put("  \"database_formats\": [\n");
    for (s32 i = 0; i < COUNT(g7_database_formats); i++) {
        put("    {\"table_id\": %d, \"table\": \"%s\", \"format\": %d, \"record\": \"%s\"}%s\n",
            g7_database_formats[i].table_id, table_name(g7_database_formats[i].table_id),
            g7_database_formats[i].format, g7_database_formats[i].record,
            i + 1 < COUNT(g7_database_formats) ? "," : "");
    }
    put("  ],\n");
}

/*
 * The player attributes that a save holds relative to the current ability.
 * When a game starts, 0x538bc0 turns cells 14 to 31 of the attribute vector
 * (0x53a610) into this form, and the save keeps it. The profile getter
 * 0x543540 shows such a byte as a rating 1 to 20. Each read is movsx (s8).
 * The ability is the current ability (+0x05), or a tenth of it
 * (0x967880) for some attributes of a goalkeeper: rating 20 at +0x0f
 * (cmp 0x14 at 0x5436db and the cases after it, 0x5442f0 for finishing),
 * or for handling and reflexes a goalkeeper rating below 15 (0x5437ca,
 * 0x543923). The formula is the one of 0x544380 and of each case:
 * x = 10 + 0.05 (2 raw + ability), rating = trunc(clamp((x + 0.1 x^2) / 3
 * + 0.5, 1, 20)), constants 0x9688b0, 0x967888, 0x967880, 0x968a80,
 * 0x968968, 0x967890 and 0x968ea8; 0x945640 truncates. 0x543540 shows 15
 * of the 18. One on ones, penalties and throw ins are cells of the same
 * shift that the original never shows. The Bosman Edition's hidden page
 * shows one on ones through 0x544380 (groups.c). For penalties and throw
 * ins the rule is an inference: no code of the original converts them.
 */
static const struct {
    const char *name;
    const char *scaled_when; /* NULL, or the condition on the goalkeeper rating */
} rating_fields[] = {
    {"anticipation", NULL}, {"crossing", "\"equals\": 20"}, {"decisions", NULL},
    {"dribbling", "\"equals\": 20"}, {"finishing", "\"equals\": 20"}, {"handling", "\"below\": 15"},
    {"heading", NULL}, {"long_shots", NULL}, {"marking", "\"equals\": 20"},
    {"movement", "\"equals\": 20"}, {"one_on_ones", NULL}, {"passing", NULL}, {"penalties", NULL},
    {"positioning", NULL}, {"reflexes", "\"below\": 15"}, {"tackling", NULL}, {"throw_ins", NULL},
    {"vision", "\"equals\": 20"},
};

static void put_ratings(void)
{
    put(", \"ratings\": {\n");
    put("        \"note\": \"In a save, these attribute bytes are s8 and relative to the current "
        "ability (0x538bc0, 0x543540). The game shows each as a rating: x = base + scale (raw_factor "
        "raw + a), rating = trunc(clamp((x + square x x) times + add, min, max)). a is the field "
        "ability, or ability times scaled_ability when the field's scaled_when holds for the field "
        "named in when_field. The game's profile shows 15 of these fields this way (0x543540). One on ones, "
        "penalties and throw ins are relative bytes of the same kind that the original never shows: the rule for "
        "them is an inference. A database holds the ratings 0 to 20 themselves, 0 for random.\",\n");
    put("        \"type\": \"s8\", \"ability\": \"current_ability\", \"when_field\": \"goalkeeper\",\n");
    put("        \"base\": 10, \"scale\": 0.05, \"raw_factor\": 2, \"square\": 0.1, "
        "\"times\": 0.3333333333333333, \"add\": 0.5, \"min\": 1, \"max\": 20, "
        "\"scaled_ability\": 0.1,\n");
    put("        \"fields\": [\n");
    for (s32 i = 0; i < COUNT(rating_fields); i++) {
        put("          {\"name\": \"%s\"", rating_fields[i].name);
        if (rating_fields[i].scaled_when) put(", \"scaled_when\": {%s}", rating_fields[i].scaled_when);
        put("}%s\n", i + 1 < COUNT(rating_fields) ? "," : "");
    }
    put("        ]\n      }");
}

static void put_sections(const section_t *sec, s32 n, s32 indent)
{
    for (s32 i = 0; i < n; i++) {
        const section_t *c = &sec[i];

        put("%*s{\"name\": \"%s\"", indent, "", c->name);
        if (c->value) put(", \"value\": \"%s\"", c->value);
        if (c->count) put(", \"count\": \"%s\"", c->count);
        if (c->rows) put(", \"rows\": %d", c->rows);
        if (c->count_field) put(", \"count_field\": \"%s\"", c->count_field);
        if (c->record) put(", \"record\": \"%s\"", c->record);
        if (c->if_field) put(", \"if_field\": \"%s\", \"if_at_least\": %d", c->if_field, c->if_at_least);
        if (c->optional) put(", \"optional\": true");
        if (c->rows_of) put(", \"rows_of\": \"%s\"", c->rows_of);
        if (c->rows_where) put(", \"rows_where\": \"%s\"", c->rows_where);
        if (c->repeat_of) put(", \"repeat_of\": \"%s\"", c->repeat_of);
        if (c->note) put(", \"note\": \"%s\"", c->note);
        if (c->group) {
            put(", \"group\": [\n");
            put_sections(c->group, c->group_count, indent + 2);
            put("%*s]", indent, "");
        }
        put("}%s\n", i + 1 < n ? "," : "");
    }
}

static void put_walked_parts(void)
{
    put("    \"walked_parts_note\": \"a part of walked_parts is read as a part of sectioned_parts, with three "
        "more ways to count a section. rows_of: one record per row of that table in the save (staff: the "
        "rows of staff.dat; club: the rows of club.dat, then of nat_club.dat). rows_where (section.field): "
        "one record for each record of that earlier section whose field is not 0, in order. repeat_of: a "
        "group repeats once for each body of that list of the part that the save has, in slot order; built "
        "always, nation (the nation whose name, nation.name, equals name with case ignored has byte 0x11c "
        "not 0; match_nation_key_id 0x60d810), or continent (one of the nations named by the bodies built "
        "nation, the key nations of 0x667150, has byte 0x11c not 0 and its continent, nation +0x71, is the "
        "continent whose name equals name with case ignored; 0x6699d0). A save with no nation of a name, "
        "or two, is not read. A count is signed: below 0 it is 0, as the game reads it. A group with rows "
        "repeats that many times. "
        "min_data_version: an app reads the part only when the absolute value of the first s32 of "
        "general.dat is at least this; the game writes 0x3e047 (save_game_data 0x82e430)\",\n");
    put("    \"walked_parts\": {\n");
    for (s32 p = 0; p < COUNT(walked_parts); p++) {
        put("      \"%s\": {\n        \"note\": \"%s\",\n        \"min_data_version\": %d,\n",
            walked_parts[p].part, walked_parts[p].note, walked_parts[p].min_data_version);
        if (strcmp(walked_parts[p].part, "discipline.dat") == 0) {
            put("        \"ruling_bodies\": [\n");
            for (s32 b = 0; b < COUNT(ruling_bodies); b++) {
                put("          {\"slot\": %d, \"body\": \"%s\", \"built\": \"%s\"", ruling_bodies[b].slot,
                    ruling_bodies[b].body, ruling_bodies[b].built);
                if (ruling_bodies[b].place) put(", \"name\": \"%s\"", ruling_bodies[b].place);
                put("}%s\n", b + 1 < COUNT(ruling_bodies) ? "," : "");
            }
            put("        ],\n");
        }
        put("        \"sections\": [\n");
        put_sections(walked_parts[p].sections, walked_parts[p].count, 10);
        put("        ]\n      }%s\n", p + 1 < COUNT(walked_parts) ? "," : "");
    }
    put("    }\n");
}

static void put_editor_parts(void);     /* slice 2, below */
static void put_save_names(void);       /* editor research GE2, below */
static void put_player_setup(void);     /* editor slice G2, below */
static void put_needed_names(void);     /* editor slice G8, below */
static bool g_needed_names;             /* write needed_names: make_schema has the exe */

static void write_schema(void)
{
    s32 table_ids = 0;

    out_len = 0;
    put("{\n");
    put("  \"schema_version\": %d,\n", SCHEMA_VERSION);
    put("  \"editor_version\": \"%s\",\n", EDITOR_VERSION);
    put("  \"about\": \"The records of CM 01/02 Bosman Edition saves and databases. Generated from "
        "src/cm3/database.c by tools/schema/make_schema.c. %s\",\n", VERSION_RULE);
    put("  \"byte_order\": \"little\",\n");
    put("  \"text_encoding\": \"windows-1252\",\n");

    put("  \"types\": {\n");
    put("    \"s8\": {\"size\": 1},\n    \"u8\": {\"size\": 1},\n");
    put("    \"s16\": {\"size\": 2},\n    \"u16\": {\"size\": 2},\n");
    put("    \"s32\": {\"size\": 4},\n    \"u32\": {\"size\": 4},\n");
    put("    \"f64\": {\"size\": 8, \"note\": \"IEEE 754 double\"},\n");
    put("    \"s64\": {\"size\": 8},\n");
    put("    \"f32\": {\"size\": 4, \"note\": \"IEEE 754 single\"},\n");
    put("    \"text\": {\"size\": 1, \"note\": \"the text ends at the first 0 byte, and the bytes "
        "after it are not text. A text with no 0 byte fills the field (saves hold such competition "
        "names). An app writes a 0 byte after a text shorter than the field\"},\n");
    put("    \"date\": {\"size\": 8, \"parts\": [\n");
    put("      {\"name\": \"day\", \"offset\": 0, \"type\": \"s16\", \"note\": \"day of the year, "
        "0 for 1 January\"},\n");
    put("      {\"name\": \"year\", \"offset\": 2, \"type\": \"u16\"},\n");
    put("      {\"name\": \"leap\", \"offset\": 4, \"type\": \"u32\", \"note\": \"not 0 in a leap "
        "year\"}\n    ]},\n");
    put("    \"link\": {\"size\": 4, \"note\": \"s32: the row of a record in the target table. The "
        "rows of a table are the records of its parts, in the order listed, counted from 0. -1 "
        "means no record. An app writes only -1 or a row. Other values are in some files: the "
        "game drops some, and keeps others as a pointer past its table, so an app reads them as no "
        "record and leaves them as they are. Two such values clear another field in the game: "
        "club.last_division past the end clears club.comp_060, stadium.stadium_48 past the end "
        "clears stadium.city (0x531657, 0x53228c). A field of count n holds n links\"}\n");
    put("  },\n");

    put("  \"records\": {\n");
    for (s32 r = 0; r < COUNT(records); r++) put_record(r, false);
    for (s32 k = 0; k < COUNT(named_records); k++) put_named_record(k, k + 1 == COUNT(named_records));
    put("  },\n");

    put("  \"named_records_note\": \"names for unknown bytes, added within schema version 1: for a record, the "
        "named records of the same size, the last one the most complete. Each holds the fields of the record, with "
        "unknown fields split into named fields and the bytes still unknown. An app that knows named_records reads the "
        "rows of a table with the last named record of its record. A later release adds a named record at the end of "
        "a list, which keeps every named field of the one before\",\n");
    put("  \"named_records\": {\n");
    for (s32 k = 0; k < COUNT(named_records); k++) {
        put("    \"%s\": [\"%s\"]%s\n", named_records[k].record, named_records[k].named,
            k + 1 < COUNT(named_records) ? "," : "");
    }
    put("  },\n");

    put("  \"tables\": {\n");
    for (s32 t = 0; t < COUNT(tables); t++) {
        /* A table with no database file or no known save part leaves that key out (VERSION_RULE). */
        const char *sep = "\n";

        put("    \"%s\": {", tables[t].name);
        if (tables[t].note) {
            put("%s      \"note\": \"%s\"", sep, tables[t].note);
            sep = ",\n";
        }
        if (tables[t].file_record) {
            put("%s      \"database\": {\"record\": \"%s\", \"table_ids\": [%d", sep, tables[t].file_record,
                tables[t].ids[0]);
            if (tables[t].ids[1] != NONE) put(", %d", tables[t].ids[1]);
            put("]}");
            sep = ",\n";
        }
        if (tables[t].save_record) {
            put("%s      \"save\": {\"record\": \"%s\", \"parts\": [\"%s\"", sep, tables[t].save_record,
                tables[t].parts[0]);
            if (tables[t].parts[1]) put(", \"%s\"", tables[t].parts[1]);
            put("]");
            if (strcmp(tables[t].name, "player") == 0) put_ratings();
            if (tables[t].save_extra) put(", %s", tables[t].save_extra);
            put("}");
        }
        put("\n    }%s\n", t + 1 < COUNT(tables) ? "," : "");
    }
    put("  },\n");

    put("  \"database\": {\n");
    put("    \"note\": \"index.dat lists the tables: for each, its file, the byte offset of its first "
        "record, the count, the table id and the format. Each table id is in at most one entry. "
        "The records of a table id have the record layout below when its format is one of those "
        "listed. A table's rows are the records of its table ids in the order of the tables "
        "above.\",\n");
    put("    \"index_file\": \"index.dat\",\n");
    put("    \"index_header\": {\"size\": 8, \"fields\": [\n");
    put("      {\"name\": \"reserve_nation_comps\", \"offset\": 0, \"size\": 4, \"type\": \"s32\", "
        "\"count\": 1, \"note\": \"above 0: the entry of table id 16 is followed by this many more "
        "club_comp records, which go to the reserve rows at the end of the club_comp table "
        "(0x52bbd4)\"},\n");
    put("      {\"name\": \"manager_rows\", \"offset\": 4, \"size\": 4, \"type\": \"s32\", "
        "\"count\": 1, \"note\": \"the manager rows that the staff table already holds; the load adds "
        "16 less this many (0x52898d)\"}\n    ]},\n");
    put("    \"index_entries\": %d,\n", DB_INDEX_ENTRIES);
    put("    \"index_entry\": {\"size\": %d, \"fields\": [\n", (s32)0x43);
    put("      {\"name\": \"file\", \"offset\": 0, \"size\": 51, \"type\": \"text\", \"count\": 1},\n");
    put("      {\"name\": \"table_id\", \"offset\": 51, \"size\": 4, \"type\": \"s32\", \"count\": 1},\n");
    put("      {\"name\": \"count\", \"offset\": 55, \"size\": 4, \"type\": \"s32\", \"count\": 1},\n");
    put("      {\"name\": \"offset\", \"offset\": 59, \"size\": 4, \"type\": \"s32\", \"count\": 1},\n");
    put("      {\"name\": \"format\", \"offset\": 63, \"size\": 4, \"type\": \"s32\", \"count\": 1}\n");
    put("    ]},\n");
    put("    \"table_ids\": [\n");
    for (s32 id = 0; id < DB_TABLE_IDS; id++) {
        if (database_schema_formats(id) | g7_formats(id)) table_ids++;
    }
    for (s32 id = 0, k = 0; id < DB_TABLE_IDS; id++) {
        u32 mask = database_schema_formats(id) | g7_formats(id);
        const char *t = table_name(id);
        const char *record = NULL;

        if (!mask) continue;
        for (s32 i = 0; i < COUNT(tables); i++) {
            if (strcmp(tables[i].name, t) == 0) record = tables[i].file_record;
        }
        put("      {\"table_id\": %d, \"table\": \"%s\", \"record\": \"%s\", \"formats\": ", id, t,
            record);
        put_formats(mask);
        put("}%s\n", ++k < table_ids ? "," : "");
    }
    put("    ]\n  },\n");
    put_database_formats();               /* editor slice G7: Update Team staff */

    put("  \"save\": {\n");
    put("    \"note\": \"A save is a container of parts (cm0102.exe 3.9.68: read 0x9326e0, write "
        "0x932b00). Each part listed in the tables above holds the rows of its table, one record "
        "after the other, with no header.\",\n");
    put("    \"header_size\": %d,\n", 0x416ec);
    put("    \"header\": [\n");
    put("      {\"name\": \"version\", \"offset\": 0, \"size\": 4, \"type\": \"s32\", \"count\": 1},\n");
    put("      {\"name\": \"unknown_4\", \"offset\": 4, \"size\": 4, \"type\": \"s32\", \"count\": 1},\n");
    put("      {\"name\": \"part_count\", \"offset\": 8, \"size\": 4, \"type\": \"s32\", \"count\": 1}\n");
    put("    ],\n");
    put("    \"entries_offset\": 12,\n    \"max_entries\": 1000,\n");
    put("    \"entry\": {\"size\": %d, \"fields\": [\n", 0x10c);
    put("      {\"name\": \"offset\", \"offset\": 0, \"size\": 4, \"type\": \"u32\", \"count\": 1},\n");
    put("      {\"name\": \"size\", \"offset\": 4, \"size\": 4, \"type\": \"u32\", \"count\": 1, "
        "\"note\": \"the size after decompression\"},\n");
    put("      {\"name\": \"name\", \"offset\": 8, \"size\": 260, \"type\": \"text\", \"count\": 1}\n");
    put("    ]},\n");
    put("    \"stored_versions\": [1, 3],\n");
    put("    \"compressed_versions\": [2, 4],\n");
    put("    \"compression\": \"run length, part by part: a byte below 0x81 is itself; a byte b of "
        "0x81 or more is followed by one byte that comes b - 0x80 times\",\n");
    put_save_names();                     /* editor research GE2: the row counts and the name rows of a save */
    put_editor_parts();                   /* slice 2: the parts of Bosman Editor */
    put("    \"merged_parts\": \"a part whose name ends in .parts holds other parts: the 8 bytes "
        "BEPARTS1, a u32 count, then for each file a u32 name length, the name, a u32 size and "
        "the bytes. Only temporary files (.tmp) are merged, never the parts in the tables above.\",\n");
    put("    \"sectioned_parts_note\": \"a part of sectioned_parts is a row of sections, read in order. A section "
        "with value is one value of that type. A section with record holds records of that layout: count "
        "names the type of a count that comes just before the section's records, rows is a fixed number, count_field "
        "(section.field) is a field of the one record of an earlier section of the same group. A section "
        "with group repeats its sections count times; count_field and if_field refer to the same repeat. "
        "if_field and if_at_least: the section is in the part only when that field is at least that number. "
        "optional: the part may end before the section. The bytes of a part end with its last section\",\n");
    put("    \"sectioned_parts\": {\n");
    for (s32 p = 0; p < COUNT(sectioned_parts); p++) {
        put("      \"%s\": {\n        \"note\": \"%s\",\n        \"sections\": [\n",
            sectioned_parts[p].part, sectioned_parts[p].note);
        put_sections(sectioned_parts[p].sections, sectioned_parts[p].count, 10);
        put("        ]\n      }%s\n", p + 1 < COUNT(sectioned_parts) ? "," : "");
    }
    put("    },\n");
    put_walked_parts();                   /* editor slice GE4: the last key of "save" */
    put("  },\n");
    if (g_needed_names) put_needed_names(); /* editor slice G8: names the game finds records by */
    put_player_setup();                   /* editor slice G2: player_setup.cfg */
    put("}\n");
}

/* The save parts of Bosman Editor (slice 2 of the spec, 0.8.4): the schema mark and the edited part. Their
   layouts come from src/recomp_rt/win/editor_parts.h, the header that the game writes them with. Each key ends with
   a comma: the call stands before the last key of "save". */
#include "../../src/recomp_rt/win/editor_parts.h"

_Static_assert(EDITOR_SCHEMA_VERSION == SCHEMA_VERSION,
               "the game writes EDITOR_SCHEMA_VERSION (editor_parts.h) into each save: raise it with SCHEMA_VERSION");

static void put_editor_parts(void)
{
    put("    \"schema_mark\": {\"part\": \"%s\", \"field\": \"schema_version\", \"note\": \"from 0.8.4 the "
        "game writes this part into every save. Its schema_version is the schema version of the game that wrote the "
        "save: an app refuses a save whose version it does not know. A save with no such part comes from 0.8.3 or "
        "earlier (or, rarely, from a later game that could not add it), and an app reads it with the schema file that "
        "the player names.\"},\n", EDITOR_MARK_PART);
    put("    \"edited_part\": {\"part\": \"%s\", \"note\": \"Bosman Editor adds or replaces this part in each "
        "save it changes, with the part version %u and its own release, count and schema version. Any part of this "
        "name marks the save as edited: the game then says so in its error box and display report, and writes the "
        "same bytes into each later save of that game; a save that 0.8.3 or earlier writes again has no such part. "
        "The game never makes the part itself, except for a part it could not read: it writes a part of version 1 "
        "with the app 'unknown', the count 1 and the schema version 0 in its place.\"},\n",
        EDITOR_EDITED_PART, EDITOR_EDITED_VERSION);
    put("    \"own_parts\": {\n");
    put("      \"note\": \"The parts of the Bosman Edition that Bosman Editor reads or writes. The game adds other "
        "parts of its own (bosman_season.dat and others), which this file does not describe. The original game never "
        "reads a part "
        "whose name does not end in .tmp unless it asks for it by name, so 0.8.3 loads a save with these parts. "
        "Each starts with its part version and its length; a later version only adds fields after these and makes "
        "the length larger, so a reader takes the fields it knows that lie inside the length.\",\n");
    put("      \"%s\": {\"size\": %u, \"fields\": [\n", EDITOR_MARK_PART, EDITOR_MARK_SIZE);
    put("        {\"name\": \"part_version\", \"offset\": 0, \"size\": 4, \"type\": \"u32\", \"count\": 1, "
        "\"note\": \"%u\"},\n", EDITOR_MARK_VERSION);
    put("        {\"name\": \"length\", \"offset\": 4, \"size\": 4, \"type\": \"u32\", \"count\": 1},\n");
    put("        {\"name\": \"schema_version\", \"offset\": %u, \"size\": 4, \"type\": \"u32\", "
        "\"count\": 1},\n", EDITOR_MARK_SCHEMA_AT);
    put("        {\"name\": \"game_release\", \"offset\": %u, \"size\": %u, \"type\": \"text\", "
        "\"count\": 1, \"note\": \"the game release that wrote the save, for example 0.8.4\"}\n",
        EDITOR_MARK_GAME_AT, EDITOR_MARK_GAME_SIZE);
    put("      ]},\n");
    put("      \"%s\": {\"size\": %u, \"fields\": [\n", EDITOR_EDITED_PART, EDITOR_EDITED_SIZE);
    put("        {\"name\": \"part_version\", \"offset\": 0, \"size\": 4, \"type\": \"u32\", \"count\": 1, "
        "\"note\": \"%u\"},\n", EDITOR_EDITED_VERSION);
    put("        {\"name\": \"length\", \"offset\": 4, \"size\": 4, \"type\": \"u32\", \"count\": 1},\n");
    put("        {\"name\": \"app_release\", \"offset\": %u, \"size\": %u, \"type\": \"text\", "
        "\"count\": 1, \"note\": \"the Bosman Editor release that made the last change\"},\n",
        EDITOR_EDITED_APP_AT, EDITOR_EDITED_APP_SIZE);
    put("        {\"name\": \"edit_count\", \"offset\": %u, \"size\": 4, \"type\": \"u32\", \"count\": 1, "
        "\"note\": \"the times Bosman Editor wrote the save, 1 or more\"},\n", EDITOR_EDITED_COUNT_AT);
    put("        {\"name\": \"schema_version\", \"offset\": %u, \"size\": 4, \"type\": \"u32\", "
        "\"count\": 1, \"note\": \"the schema version that Bosman Editor used for the last change, 0 when not "
        "known\"}\n",
        EDITOR_EDITED_SCHEMA_AT);
    put("      ]}\n");
    put("    },\n");
}

/* The row counts of a save and its name rows (editor research GE2, docs/research/2026-12-23-names-in-a-save.md).
   Two keys of "save", each with a comma: the call stands before put_editor_parts. The reserve values come from the
   header of the game's own reserve code. */
#include "../../src/recomp_rt/win/name_rows_rule.h"

static void put_save_names(void)
{
    put("    \"index_part\": {\"part\": \"index.dat\", \"entries\": %d, \"note\": \"A save holds index.dat, in the "
        "layout of database.index_header and database.index_entry. The count of the entry of a table id is the "
        "count of rows of that table id in the save: the load (load_database 0x528540, called by 0x524d10) makes "
        "each table that size and reads that many records from the start of the part that the entry names, and "
        "the size of the part is not read. The part of table id 16 holds reserve_nation_comps more records after "
        "these (0x52bbd4). A part shorter than its count breaks the load: a name table read (0x550860, zread "
        "0x932c30) that reads another count returns 0, load_database stops reading tables and returns 0, "
        "load_game_data does not test it (0x82abf7) and fails later in another reader with an error box; bytes "
        "after the count are not read. A name table "
        "entry must have the format 1, else the load stops with an error box (0x550872). The game writes the count "
        "of each whole table, the offset 0 and the format 1 (save_database 0x52dad0, first names at 0x52ec1f). The "
        "offset of a few entries is that of the database file, past the end of the part, which the read passes over "
        "(zseek 0x933104). manager_rows is 16 in a save: the load adds no manager rows to a saved game "
        "(0x52898d), and the game's name tables of a loaded save have the counts of index.dat. An app "
        "that adds a row to a part raises the count of its entry by one and writes the part 1 record longer.\"},\n",
        DB_INDEX_ENTRIES);
    put("    \"name_rows\": {\"tables\": [\"first_name\", \"second_name\", \"common_name\"], \"id_is_row\": true, "
        "\"manager_rows\": %d, \"reserved_nation\": %d, \"note\": \"A person's name is three links of staff.dat, "
        "each the row of one of these tables (officials.dat has the first two). The load makes them pointers with "
        "no upper bound check (0x532718 to 0x532777: the three tables are one block, so a row at or past the count "
        "points into the next table or past the end), and the save writes "
        "back the id field of the row that each points to (staff 0x52e434, 0x52e44e, 0x52e468; officials 0x52e128, "
        "0x52e142), so the id of every row equals its row. Search results and the scout of a search in "
        "scout_manager.dat hold their own copies of name links. The rows of a new game: the rows of the database, "
        "with real_new_players on the reserved rows, whose nation is reserved_nation, blank or written in order, "
        "and the manager_rows rows of the human managers, made at the load of the database (0x52a9d3). A loaded "
        "save keeps the rows of index.dat and the game adds none. The name index of each nation (0x539750) is made "
        "again at each load (0x82b801) from the rows with a nation from 0 to the last nation, so a row with a "
        "nation below 0 is in no nation's run. The picks over a whole table (0x539b90, 0x539c60, 0x53a0e0, "
        "0x53a1b0, 0x90e0a0) can still take it. The weight of a row is a signed byte (0x539907). The first blank "
        "row of a table is the empty name (0x53a5b0, a common name), and a staff link below 0 takes it at the load (0x52d52e). A new name in a save: the next "
        "free reserved row when the table has reserved rows (a table with no free reserved row takes no new name, "
        "because the game takes the last manager_rows rows as the managers' rows there), else a new row after the "
        "last row, with the id of its row, the nation -1, the count 1 and the index.dat count one higher. No code "
        "of the original reads a name row by its place from the end of the table in a loaded save.\"},\n",
        NAME_ROWS_MANAGERS, NAME_ROWS_NATION);
}

/* Checks */

/* Each layout covers its record once, in offset order, and has a name and
   a known type for each field. */
static s32 check_layouts(void)
{
    s32 bad = 0;

    for (s32 r = 0; r < COUNT(records); r++) {
        db_schema_field_t f[MAX_FIELDS];
        s32 size, end = 0, n = database_schema_fields(records[r].form, f, MAX_FIELDS, &size);

        if (n <= 0 || n > MAX_FIELDS) {
            printf("FAIL  %s: %d fields\n", records[r].name, n);
            bad++;
            continue;
        }
        for (s32 i = 0; i < n; i++) {
            if (f[i].offset != end || !f[i].name || !f[i].name[0] || f[i].type < 0 ||
                f[i].type >= DB_TYPE_COUNT || (f[i].type == DB_TYPE_LINK && !table_name(f[i].target))) {
                printf("FAIL  %s: field %d (%s) at %d, expected %d\n", records[r].name, i,
                       f[i].name ? f[i].name : "?", f[i].offset, end);
                bad++;
                break;
            }
            for (s32 k = 0; k < i; k++) {
                if (strcmp(f[k].name, f[i].name) == 0) {
                    printf("FAIL  %s: two fields named %s\n", records[r].name, f[i].name);
                    bad++;
                }
            }
            end += f[i].size;
        }
        if (end != size) {
            printf("FAIL  %s: the fields cover %d of %d bytes\n", records[r].name, end, size);
            bad++;
        }
        /* The ratings of the player table name 1-byte fields of the player record, and the
           ability and goalkeeper fields that their formula reads. */
        if (strcmp(records[r].name, "player") != 0) continue;
        for (s32 j = -2; j < COUNT(rating_fields); j++) {
            const char *want = j == -2 ? "current_ability" : j == -1 ? "goalkeeper" : rating_fields[j].name;
            s32 found = 0;
            for (s32 i = 0; i < n; i++) {
                if (strcmp(f[i].name, want) == 0 && f[i].size == (j == -2 ? 2 : 1)) found = 1;
            }
            if (!found) {
                printf("FAIL  player ratings: no field %s of its size\n", want);
                bad++;
            }
        }
    }
    for (s32 k = 0; k < COUNT(named_records); k++) {
        db_schema_field_t g[MAX_NAMED_FIELDS];
        char names[MAX_NAMED_FIELDS][16];
        s32 size, end = 0, n = named_fields(k, g, names, &size);

        if (n <= 0) {
            printf("FAIL  %s: a named field is not inside one unknown field of %s\n", named_records[k].named,
                   named_records[k].record);
            bad++;
            continue;
        }
        for (s32 i = 0; i < n; i++) {
            const named_field_t *x = named_field(k, g[i].name);
            s32 tsize = g[i].type == DB_TYPE_F64 || g[i].type == DB_TYPE_DATE || g[i].type == DB_TYPE_S64 ? 8
                        : g[i].type == DB_TYPE_S16 || g[i].type == DB_TYPE_U16 ? 2
                        : g[i].type == DB_TYPE_S8 || g[i].type == DB_TYPE_U8 || g[i].type == DB_TYPE_TEXT ? 1 : 4;
            bool target_ok = !x || x->type != DB_TYPE_LINK;

            for (s32 t = 0; x && x->type == DB_TYPE_LINK && x->target && t < COUNT(tables); t++) {
                if (strcmp(tables[t].name, x->target) == 0) target_ok = true;
            }
            if (g[i].offset != end || (g[i].type != DB_TYPE_TEXT && g[i].size != tsize * g[i].count) || !target_ok) {
                printf("FAIL  %s: field %d (%s)\n", named_records[k].named, i, g[i].name);
                bad++;
                end = size;               /* one failure line */
                break;
            }
            for (s32 j = 0; j < i; j++) {
                if (strcmp(g[j].name, g[i].name) == 0) {
                    printf("FAIL  %s: two fields named %s\n", named_records[k].named, g[i].name);
                    bad++;
                }
            }
            end += g[i].size;
        }
        if (end != size) {
            printf("FAIL  %s: the fields cover %d of %d bytes\n", named_records[k].named, end, size);
            bad++;
        }
    }
    if (database_check_layouts() != 0) {
        printf("FAIL  database_check_layouts: %d tables\n", database_check_layouts());
        bad++;
    }
    return bad;
}

/* Slice 3: each section of a sectioned part names a record of the list, or
   a value type, and its count_field and if_field name an s32 field of an
   earlier section of the same group. */
static s32 record_form(const char *name)
{
    for (s32 r = 0; r < COUNT(records); r++) {
        if (strcmp(records[r].name, name) == 0) return records[r].form;
    }
    return -1;
}

static s32 field_ref_ok(const section_t *sec, s32 upto, const char *ref)
{
    const char *dot = strchr(ref, '.');

    if (!dot) return 0;
    for (s32 i = 0; i < upto; i++) {
        db_schema_field_t f[MAX_FIELDS];
        s32 size, n;

        if (!sec[i].record || strncmp(sec[i].name, ref, (size_t)(dot - ref)) != 0 ||
            sec[i].name[dot - ref] || sec[i].rows != 1)
            continue;
        n = database_schema_fields(record_form(sec[i].record), f, MAX_FIELDS, &size);
        for (s32 k = 0; k < n && k < MAX_FIELDS; k++) {
            if (strcmp(f[k].name, dot + 1) == 0 && f[k].size == 4 && f[k].count == 1 &&
                (f[k].type == DB_TYPE_S32 || f[k].type == DB_TYPE_LINK))
                return 1;
        }
    }
    return 0;
}

/* GE4: rows_where names a field of any size of an earlier section. */
static s32 field_ref_any(const section_t *sec, s32 upto, const char *ref)
{
    const char *dot = strchr(ref, '.');

    if (!dot) return 0;
    for (s32 i = 0; i < upto; i++) {
        db_schema_field_t f[MAX_FIELDS];
        s32 size, n;

        if (!sec[i].record || strncmp(sec[i].name, ref, (size_t)(dot - ref)) != 0 || sec[i].name[dot - ref])
            continue;
        n = database_schema_fields(record_form(sec[i].record), f, MAX_FIELDS, &size);
        for (s32 k = 0; k < n && k < MAX_FIELDS; k++) {
            if (strcmp(f[k].name, dot + 1) == 0) return 1;
        }
    }
    return 0;
}

static s32 check_section_list(const char *part, const section_t *sec, s32 n, s32 walked)
{
    s32 bad = 0;

    for (s32 i = 0; i < n; i++) {
        const section_t *c = &sec[i];
        s32 kinds = !!c->value + !!c->record + !!c->group;
        s32 counts = !!c->count + !!c->rows + !!c->count_field + !!c->rows_of + !!c->rows_where +
                     !!c->repeat_of;

        if (kinds != 1 || (c->value && counts) || (!c->value && counts != 1) ||
            (c->record && record_form(c->record) < 0) ||
            (c->count_field && !field_ref_ok(sec, i, c->count_field)) ||
            (c->if_field && !field_ref_ok(sec, i, c->if_field)) ||
            (c->rows_of && strcmp(c->rows_of, "staff") != 0 && strcmp(c->rows_of, "club") != 0) ||
            (c->rows_where && !field_ref_any(sec, i, c->rows_where)) ||
            (c->repeat_of && (!c->group || strcmp(c->repeat_of, "ruling_bodies") != 0)) ||
            (!walked && (c->rows_of || c->rows_where || c->repeat_of))) {
            printf("FAIL  %s: section %s\n", part, c->name);
            bad++;
        }
        if (c->group) bad += check_section_list(part, c->group, c->group_count, walked);
    }
    return bad;
}

static s32 check_sections(void)
{
    s32 bad = 0;

    for (s32 p = 0; p < COUNT(sectioned_parts); p++)
        bad += check_section_list(sectioned_parts[p].part, sectioned_parts[p].sections,
                                  sectioned_parts[p].count, 0);
    for (s32 p = 0; p < COUNT(walked_parts); p++)
        bad += check_section_list(walked_parts[p].part, walked_parts[p].sections, walked_parts[p].count, 1);
    return bad;
}

/* The staff file form against the loader's conversion: a record with a
   different value in each byte goes through database_staff_from_file, and
   each field must land in the member of its name. */
static s32 check_staff_file(void)
{
    db_schema_field_t f[MAX_FIELDS], mem[MAX_FIELDS], pref[MAX_FIELDS];
    s32 size, msize, psize, bad = 0;
    s32 n = database_schema_fields(DB_FORM_STAFF_FILE, f, MAX_FIELDS, &size);
    s32 mn = database_schema_fields(DB_STAFF, mem, MAX_FIELDS, &msize);
    s32 pn = database_schema_fields(DB_PREFERENCES, pref, MAX_FIELDS, &psize);
    u8 src[DB_STAFF_FILE_SIZE];
    staff_t s;
    preferences_t p;

    for (s32 i = 0; i < DB_STAFF_FILE_SIZE; i++) src[i] = (u8)(i * 7 + 1);
    memset(&s, 0, sizeof(s));
    memset(&p, 0, sizeof(p));
    database_staff_from_file(src, &s, &p, 0);
    for (s32 i = 0; i < n; i++) {
        const u8 *dst = NULL;
        s32 links = f[i].type == DB_TYPE_LINK;

        if (strcmp(f[i].name, "preferences_clubs") == 0) dst = (const u8 *)&p + pref[1].native;
        else if (strcmp(f[i].name, "preferences_staff") == 0) dst = (const u8 *)&p + pref[2].native;
        else if (strcmp(f[i].name, "unknown_95") == 0) continue;     /* not read */
        for (s32 k = 0; !dst && k < mn; k++) {
            if (strcmp(mem[k].name, f[i].name) == 0) {
                dst = (const u8 *)&s + mem[k].native;
                if (mem[k].size != f[i].size || mem[k].type != f[i].type ||
                    mem[k].target != f[i].target) {
                    printf("FAIL  staff_file.%s: not the same field as staff.%s\n", f[i].name,
                           f[i].name);
                    bad++;
                }
            }
        }
        if (!dst) {
            printf("FAIL  staff_file.%s: no such member\n", f[i].name);
            bad++;
            continue;
        }
        for (s32 k = 0; k < (links ? f[i].count : 1); k++) {
            s32 got, want;
            if (links) {
                void *ptr;
                memcpy(&ptr, dst + k * sizeof(void *), sizeof(ptr));
                got = DB_ID(ptr);
                want = (s32)((u32)src[f[i].offset + 4 * k] | (u32)src[f[i].offset + 4 * k + 1] << 8 |
                             (u32)src[f[i].offset + 4 * k + 2] << 16 |
                             (u32)src[f[i].offset + 4 * k + 3] << 24);
            } else {
                got = memcmp(dst, src + f[i].offset, (size_t)f[i].size);
                want = 0;
            }
            if (got != want) {
                printf("FAIL  staff_file.%s: the loader puts other bytes there\n", f[i].name);
                bad++;
                break;
            }
        }
    }
    if (pn != 3 || strcmp(pref[1].name, "clubs") != 0 || strcmp(pref[2].name, "staff") != 0) {
        printf("FAIL  preferences: the layout changed, update check_staff_file\n");
        bad++;
    }
    return bad;
}

static char *read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    char *buf;
    long n;

    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = malloc((size_t)n + 1);
    if (buf && fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        buf = NULL;
    }
    fclose(f);
    *len = (size_t)n;
    return buf;
}

/* The tables as the hand port's loader reads them, before the id pass: each
   link holds the value of the file. tables.tsv: table id, rows, record size;
   <table id>.bin: the rows in the original's layout. */
static int dump_database(const char *data, const char *dir)
{
    char path[1200];
    FILE *list;

    if (!database_read(data)) {
        printf("FAIL  the hand port's loader cannot read %s\n", data);
        return 1;
    }
    snprintf(path, sizeof(path), "%s/tables.tsv", dir);
    list = fopen(path, "w");
    if (!list) {
        printf("FAIL  cannot write %s\n", path);
        return 1;
    }
    for (s32 table = 0; table < DB_TABLE_IDS; table++) {
        s32 rows = 0, size = 0;
        u8 *bytes;
        FILE *f;

        if (database_table_info(table, &rows, &size, NULL, 0) < 0) continue;
        fprintf(list, "%d\t%d\t%d\n", table, rows, size);
        bytes = malloc((size_t)(rows > 0 ? rows : 1) * (size_t)size);
        if (!bytes) return 1;
        for (s32 r = 0; r < rows; r++) database_record_bytes(table, r, bytes + (size_t)r * size);
        snprintf(path, sizeof(path), "%s/%d.bin", dir, table);
        f = fopen(path, "wb");
        if (!f || fwrite(bytes, (size_t)size, (size_t)rows, f) != (size_t)rows || fclose(f) != 0) {
            printf("FAIL  cannot write %s\n", path);
            return 1;
        }
        free(bytes);
    }
    fclose(list);
    return 0;
}

/* Editor slice G8 (2026-12-15-bosman-editor-full-spec.md, Q687): the names that the game finds records by.
   set_key_ids 0x601a40 (index.cpp, ported in src/cm3/key_index.c) runs at each load of a database or a save. It
   sets its key ids to -1, then matches the name at +4 of each colour, nation, club comp (the club comps and nation
   comps, without the 127 reserve rows: the loop at 0x604241), continent, staff comp and club row against fixed
   chains of names (_stricmp 0x951c50, ASCII case only). In each chain the first equal name stores the row in its
   key id. Then it checks 1,263 of the key ids (0x6043ac..0x60ba80, "cmp [id], edi" with edi -1) and for each one
   still at -1 calls 0x60d780, which shows the box index.cpp 5809 (push 0x16b1 at 0x60d7c3). Southampton is the key
   id 0x9d0260, checked at 0x60aa1b. 17 more key ids have names but no check: the game's own code reads them, for
   example the Argentine second division at 0x4093f0 stores the row of Godoy Cruz. They are listed too, with the
   reason "code" (docs/research/2026-12-16-needed-names.md).
   The chains are src/cm3/key_ids_table.c, the table that the game's port uses, and the names are read from the
   player's own cm0102.exe (exe_image.h), as the game does: the repo holds no data of the exe. So the schema lists
   each name as a hash, not as text: the editor folds a record's name the same way and compares hashes.
   The lists come from the code of one exe, in the order of the key ids' addresses. A later release that finds more
   records by name adds its entries at the end of a list.
   The season code of the Bosman Edition also finds clubs, nations and competitions by name, but every one of those
   lookups skips a name that it does not find, so none is listed. */
#include <CommonCrypto/CommonDigest.h>

#define NEEDED_HASH_HEX 16
#define NEEDED_NAME_MAX 256

/* name with A..Z as a..z (the fold of _stricmp). Stops when the name is too long for out. */
static size_t needed_fold(const char *name, u8 *out)
{
    size_t n = 0;

    for (; name[n]; n++) {
        u8 c = (u8)name[n];
        if (n == NEEDED_NAME_MAX) {
            fprintf(stderr, "make_schema: a name of cm0102.exe has more than %d bytes\n", NEEDED_NAME_MAX);
            exit(1);
        }
        out[n] = c >= 'A' && c <= 'Z' ? (u8)(c + 0x20) : c;
    }
    return n;
}

/* The first NEEDED_HASH_HEX hex digits of SHA-256 of the folded name. */
static void needed_hash(const char *name, char *hex)
{
    u8 folded[NEEDED_NAME_MAX], digest[CC_SHA256_DIGEST_LENGTH];
    size_t n = needed_fold(name, folded);

    CC_SHA256(folded, (CC_LONG)n, digest);
    for (s32 i = 0; i < NEEDED_HASH_HEX / 2; i++) sprintf(hex + 2 * i, "%02x", digest[i]);
}

static const struct {
    const char *table;                  /* the table of schema.json whose rows the chain matches */
    const key_id_entry_t *chain;
    const s32 *length;
    bool season_save;                   /* season_load_check.c checks the checked names in a season save */
} needed_chains[] = {
    {"club", g_key_club_chain, &g_key_club_chain_length, false},
    {"nation", g_key_nation_chain, &g_key_nation_chain_length, false},
    {"club_comp", g_key_club_comp_chain, &g_key_club_comp_chain_length, true},
    {"staff_comp", g_key_staff_comp_chain, &g_key_staff_comp_chain_length, false},
    {"continent", g_key_continent_chain, &g_key_continent_chain_length, false},
    {"colour", g_key_colour_chain, &g_key_colour_chain_length, false},
};

/* The table of a key id's names, or -1 when no name sets it. Stops when two tables set one key id, or when a name
   comes after an equal name of its chain: the first one wins, so the later one never sets its key id. */
static s32 needed_chain_of(s32 slot)
{
    s32 found = -1;

    for (s32 c = 0; c < COUNT(needed_chains); c++) {
        const key_id_entry_t *chain = needed_chains[c].chain;

        for (s32 i = 0; i < *needed_chains[c].length; i++) {
            if (chain[i].slot != slot && chain[i].slot2 != slot) continue;
            if (found >= 0 && found != c) {
                fprintf(stderr, "make_schema: key id %#x is set by two tables\n", g_key_id_globals[slot].address);
                exit(1);
            }
            found = c;
            for (s32 j = 0; j < i; j++) {
                u8 a[NEEDED_NAME_MAX], b[NEEDED_NAME_MAX];
                size_t na, nb;

                if (chain[j].chain != chain[i].chain) continue;
                na = needed_fold(exe_image_string(chain[i].name), a);
                nb = needed_fold(exe_image_string(chain[j].name), b);
                if (na == nb && memcmp(a, b, na) == 0) {
                    fprintf(stderr, "make_schema: the name at %#x never sets key id %#x\n", chain[i].name,
                            g_key_id_globals[slot].address);
                    exit(1);
                }
            }
        }
    }
    return found;
}

static void put_needed_names(void)
{
    s32 listed = 0, reported = 0, checked = 0;

    for (s32 c = 0; c < COUNT(needed_chains); c++) {
        for (s32 i = 0; i < *needed_chains[c].length; i++) {
            if (!exe_image_string(needed_chains[c].chain[i].name)) {
                fprintf(stderr, "make_schema: no name at %#x of cm0102.exe\n", needed_chains[c].chain[i].name);
                exit(1);
            }
        }
    }
    put("  \"needed_names_note\": \"Names that the game finds a record by, added within schema version 1 (editor "
        "slice G8). An entry is a key id of the game: its names are alternatives, and the game finds the record "
        "when at least one row of the table has one of them. The game matches the whole name with A to Z equal to "
        "a to z and every other byte exact (_stricmp of the C locale). The 127 reserve rows of a save's "
        "competitions do not count. The names are not here as text, as they come from the player's cm0102.exe: "
        "each one is a hash, the first %d hex digits of SHA-256 of the name's bytes in windows-1252, without the "
        "zero byte, after A to Z become a to z. An app hashes a record's name the same way. A delete or a rename "
        "that leaves an entry with no row of its names breaks the game, so an app refuses it and says why "
        "(reasons). In a game whose names are in another language the game takes the English names of the "
        "language file eng.lng, row for row; a new game writes each language file again in the rows of the "
        "database when its counts differ from the database. A later release may add entries at the end of a "
        "table's list.\",\n",
        NEEDED_HASH_HEX);
    put("  \"needed_names\": {\n");
    put("    \"hash\": \"sha256, first %d hex digits, of the name with A to Z as a to z\",\n", NEEDED_HASH_HEX);
    put("    \"reasons\": {\n");
    put("      \"load\": \"The game needs this name to load the database. A load of a database or a saved game "
        "with no row of these names shows the error box index.cpp 5809 (set_key_ids 0x601a40).\",\n");
    put("      \"code\": \"The game finds this record by name and its code uses the record. The load shows no "
        "box without it, but the code that uses it can fail.\",\n");
    put("      \"season_save\": \"A saved season game with no season part and no competition of these names is "
        "refused at load (season_load_check.c).\"\n");
    put("    },\n");
    put("    \"tables\": {\n");
    for (s32 i = 0; i < KEY_ID_COUNT; i++) reported += g_key_id_globals[i].report;
    for (s32 c = 0; c < COUNT(needed_chains); c++) {
        bool first = true;

        put("      \"%s\": [\n", needed_chains[c].table);
        for (s32 slot = 0; slot < KEY_ID_COUNT; slot++) {
            char seen[64][NEEDED_HASH_HEX + 1];
            bool load = g_key_id_globals[slot].report;
            s32 n = 0;

            if (needed_chain_of(slot) != c) continue;
            put("%s        {\"key\": \"%#x\", \"names\": [", first ? "" : ",\n", g_key_id_globals[slot].address);
            for (s32 i = 0; i < *needed_chains[c].length; i++) {
                const key_id_entry_t *e = &needed_chains[c].chain[i];
                char hex[NEEDED_HASH_HEX + 1];
                bool dup = false;

                if (e->slot != slot && e->slot2 != slot) continue;
                needed_hash(exe_image_string(e->name), hex);
                for (s32 k = 0; k < n; k++) dup |= strcmp(seen[k], hex) == 0;
                if (dup) continue;
                if (n == COUNT(seen)) {
                    fprintf(stderr, "make_schema: key id %#x has too many names\n", g_key_id_globals[slot].address);
                    exit(1);
                }
                strcpy(seen[n], hex);
                put("%s\"%s\"", n++ ? ", " : "", hex);
            }
            put("], \"why\": [%s]}", !load                      ? "\"code\""
                                    : needed_chains[c].season_save ? "\"load\", \"season_save\""
                                                                   : "\"load\"");
            first = false;
            listed++;
            checked += load;
        }
        put("\n      ]%s\n", c + 1 < COUNT(needed_chains) ? "," : "");
    }
    put("    }\n");
    put("  },\n");
    if (checked != reported) {
        fprintf(stderr, "make_schema: %d key ids are checked at load, %d have names\n", reported, checked);
        exit(1);
    }
    (void)listed;
}

/* Editor slice G2 (2026-12-15-bosman-editor-full-spec.md): player_setup.cfg, where a database keeps injuries at the
   start, international retirement, loans and agreed future transfers. No .dat table holds them. The game reads the
   file at a new game: player_setup_cfg_load 0x7a30c0 calls player_setup_apply_line 0x7a3a10 for each line. The
   keywords come from player_setup_type_from_name 0x7a3140, the injury names from 0x7a32e0 (listed by
   tools/research/player_setup_injuries.py). Research and proof: docs/research/2026-12-15-player-setup-cfg.md.
   tests/schema/version_check.py lets text_files, each file, its line_types and its injuries grow within a version. */
typedef struct {
    const char *name;
    s32 compared;            /* the length of the strncmp of 0x7a32e0 */
    s32 id;
} setup_injury_t;

static const setup_injury_t setup_injuries[] = {
    {"COLD", 4, 0},
    {"FLU", 3, 1},
    {"VIRUS", 5, 2},
    {"FOOD_POISONING", 10, 3},
    {"SERIOUS_VIRAL_INFECTION", 10, 4},
    {"TWISTED_ANKLE", 10, 5},
    {"SPRAINED_ANKLE", 10, 6},
    {"DAMAGED_FOOT", 10, 7},
    {"STUBBED_TOE", 10, 8},
    {"DAMAGED_HEEL", 10, 9},
    {"BROKEN_TOE", 10, 10},
    {"STRAINED_ANKLE_LIG", 15, 11},
    {"DAMAGED_ACHILLES_TEN", 15, 12},
    {"CHEMOTHERAPY", 10, 80},
    {"TORN_ANKLE_LIG", 10, 13},
    {"BROKEN_ANKLE", 10, 14},
    {"BROKEN_FOOT", 10, 15},
    {"BRUISED_SHIN", 10, 16},
    {"CALF_STRAIN", 10, 17},
    {"TORN_CALF_MUSCLE", 10, 18},
    {"GASHED_LEG_1", 10, 19},
    {"SHIN_SPLINTS", 10, 20},
    {"BROKEN_LEG_1", 10, 21},
    {"TWISTED_KNEE", 10, 22},
    {"STRAINED_KNEE_LIG", 10, 23},
    {"DAMAGED_KNEE_CAP", 10, 24},
    {"TORN_KNEE_LIG", 10, 26},
    {"DAMAGED_CRUCIATE_LIG", 10, 27},
    {"PULLED_HAMSTRING", 10, 28},
    {"BRUISED_THIGH", 10, 29},
    {"THIGH_STRAIN", 10, 30},
    {"TORN_HAMSTRING", 10, 31},
    {"DEAD_LEG", 10, 32},
    {"GROIN_STRAIN", 10, 35},
    {"TORN_GROIN_MUSCLE", 10, 36},
    {"HIP_INJURY", 5, 37},
    {"BROKEN_PELVIS", 10, 38},
    {"BRUISED_RIB", 10, 39},
    {"CHEST_INJURY", 10, 40},
    {"BACK_STRAIN", 10, 41},
    {"FRACTURED_RIBS", 14, 42},
    {"BROKEN_RIBS", 10, 43},
    {"SLIPPED_DISC", 10, 44},
    {"DAMAGED_SPINE", 10, 45},
    {"STUBBED_FINGER", 10, 46},
    {"CUT_HAND", 5, 47},
    {"BROKEN_FINGER", 10, 48},
    {"BROKEN_HAND", 10, 49},
    {"SPRAINED_WRIST", 10, 50},
    {"DAMAGED_ELBOW", 10, 52},
    {"FRACTURED_WRIST", 15, 53},
    {"GASHED_ARM", 5, 54},
    {"FRACTURED_ARM", 13, 55},
    {"BROKEN_WRIST", 10, 56},
    {"BROKEN_ARM", 10, 57},
    {"DAMAGED_SHOULDER", 10, 58},
    {"DISLOCATED_SHOULDER", 10, 59},
    {"BROKEN_SHOULDER", 10, 60},
    {"STRAINED_NECK", 10, 61},
    {"DAMAGED_NECK", 10, 62},
    {"BROKEN_COLLARBONE", 10, 63},
    {"BRUISED_HEAD", 10, 64},
    {"FACIAL_INJURY", 10, 65},
    {"BRUISED_JAW", 10, 67},
    {"CONCUSSION", 5, 68},
    {"BROKEN_NOSE", 5, 69},
    {"FRACTURED_JAW", 13, 70},
    {"FRACTURED_CHEEKBONE", 19, 72},
    {"ARTHRITIS", 8, 76},
};

/* Names in the game's list that give another injury: the compare of 0x7a32e0 is shorter than the name. */
static const setup_injury_t setup_injury_aliases[] = {
    {"DAMAGED_KNEE_CART", 10, 24},
    {"GASHED_LEG_2", 10, 19},
    {"BROKEN_LEG_2", 10, 21},
    {"GASHED_HEAD", 5, 54},
    {"DISLOCATED_JAW", 10, 59},
    {"BROKEN_CHEEKBONE", 10, 69},
    {"BROKEN_JAW", 10, 69},
};

typedef struct {
    const char *name;
    s32 mask;                /* the bit of 0x7a3140 */
    const char *applied;
    const char *fields;      /* JSON objects of the extra fields, "" for none */
    const char *note;
} setup_type_t;

#define SETUP_CLUB(n) "{\"name\": \"" n "\", \"kind\": \"club\", \"bytes_compared\": 51}"
#define SETUP_DATE(n) "{\"name\": \"" n "\", \"kind\": \"day_month_year\"}"
#define SETUP_NUMBER(n) "{\"name\": \"" n "\", \"kind\": \"number\"}"

static const setup_type_t setup_types[] = {
    {"INJURY", 1, "start",
     "{\"name\": \"injury\", \"kind\": \"text\", \"note\": \"a name of injuries, or PERMANENT_ or FUTURE_PERMANENT_ "
     "before a name\"}, {\"name\": \"level\", \"kind\": \"number\", \"note\": \"one signed byte, -128 to 127 "
     "(0x62d250 takes the low byte). The game reads it only after a name that starts with PERMANENT_ or "
     "FUTURE_PERMANENT_ (0x7a4430..0x7a44c4), and then it must be there: without it the injury is 75 and not "
     "permanent, or the level is undefined (0x7a444d). An app writes 0 after a plain name. FUTURE_PERMANENT_: 0 "
     "stores nothing, a positive level is stored as it is, a negative one is a chance (random(-level / 10) must "
     "be 0, then level 1 is stored; the 3.9.68 file uses -20 and -30), and only some injuries can be stored "
     "(0x62d317..0x62d3d2). PERMANENT_: the level is used at 0x62d8ea..0x62da3c, a negative one again as a "
     "chance; what a positive one does is not known\"}",
     "the player is injured from the start (Injury::add_injury 0x62d250). The game sets the length from the injury's "
     "base days with a random part for physio, age and injury proneness. FUTURE_PERMANENT_ only stores a recurring "
     "injury and its level. The person needs player data"},
    {"INT_RETIREMENT", 4, "national_teams", "",
     "the player has retired from international football. The game only makes his nation's national side a "
     "disliked club of his preferences row (0x7a4a30 calls 0x547e70): it fills a free slot of preferences.clubs 3 "
     "to 5, or a random one when all three are full. Nothing happens when he has no preferences row or is one of "
     "the side's favourite staff; when the side is one of his favourite clubs (preferences.clubs 0 to 2) the game "
     "only clears that one. A person with no nation gives an error box (0x53b3d0). A database can hold the same "
     "state in staff.dat: staff_file.preferences_clubs 3 to 5"},
    {"LOAN", 0x10, "start", SETUP_CLUB("to_club") ", " SETUP_DATE("start") ", " SETUP_DATE("end"),
     "the player is on loan at to_club from start to end (TRANSFER_MANAGER::add_config_loan 0x8bf400). The game "
     "signs it only when start is on or before the game date and end on or after it, to_club has fewer than 50 "
     "players, and the player has a contract and no loan. A contract that ends before the loan is moved to the "
     "loan's end"},
    {"FUTURE_TRANSFER", 8, "start",
     SETUP_CLUB("to_club") ", " SETUP_DATE("date") ", " SETUP_NUMBER("fee") ", " SETUP_NUMBER("wage") ", "
     SETUP_NUMBER("contract_years"),
     "the player joins to_club on date (0x8bf060, then the dated future transfers 0x8cb9a0). fee -1 is the "
     "player's value, wage -1 the game's own wage (0x8bf21b); contract_years at most 10, below 1 a random 2 to 5. "
     "A player who already has an offer gets an Error box and the line is skipped. The person needs player data"},
    {"RETIREMENT", 0x200, "before_start", SETUP_DATE("date"),
     "the person retires on date (PLAYER_REGEN::add_retirement 0x7a8510)"},
    {"DRUGS", 0x100, "before_start", SETUP_DATE("end"), "a ban for drugs to end (ban type 5)"},
    {"NANDROLONE", 0x100, "before_start", SETUP_DATE("end"), "the same as DRUGS"},
    {"MISCONDUCT", 0x1000, "before_start", SETUP_DATE("end"), "a ban for misconduct to end (ban type 3)"},
    {"FALSE_PASSPORT", 0x800, "before_start", SETUP_DATE("end"), "a ban for a false passport to end (ban type 6)"},
    {"MANAGER_CONF", 2, "start", SETUP_NUMBER("confidence"),
     "the board's confidence in the club's manager (0x7a46a6); the person is the manager of club"},
    {"AWOL", 0x40, "never", "", "no effect in a game"},
    {"ARSE", 0x20, "start", "", "a flag of the game's own data"},
    {"PRESET_TACTICS", 0x2000, "start", "", "a flag of the game's own data"},
    {"COLOURBLIND", 0x400, "front_end", "", "a flag of the game's own data"},
    {"GERMAN", 0x80, "front_end", "", "a flag of the game's own data"},
};

#undef SETUP_CLUB
#undef SETUP_DATE
#undef SETUP_NUMBER

static void put_setup_injuries(const char *key, const setup_injury_t *list, s32 n)
{
    put("      \"%s\": [\n", key);
    for (s32 i = 0; i < n; i++) {
        put("        {\"name\": \"%s\", \"bytes_compared\": %d, \"id\": %d}%s\n", list[i].name, list[i].compared,
            list[i].id, i + 1 < n ? "," : "");
    }
    put("      ]");
}

static void put_player_setup(void)
{
    put("  \"text_files\": {\n");
    put("    \"note\": \"text files of a database. A database folder may hold its own copy of each; without one the "
        "game reads the file of its own Data folder (files.c data_dir_swap)\",\n");
    put("    \"player_setup.cfg\": {\n");
    put("      \"note\": \"the injuries at the start, international retirements, loans, agreed future transfers, "
        "bans and retirements of a database. No .dat table holds injuries, loans or future transfers. The game "
        "reads the file at a new game (0x7a30c0, each line 0x7a3a10), and the flags COLOURBLIND and GERMAN at each "
        "program start: a save keeps the result, not the file\",\n");
    put("      \"text_encoding\": \"windows-1252\",\n");
    put("      \"line_end\": \"\\r\\n\",\n");
    put("      \"line_note\": \"one entry a line: person_fields, then the fields of its line type, in that order. A "
        "text or club field is text between two double quotes, with no double quote and no # in it (there is no "
        "escape), and leading spaces in it are dropped (0x7a50b1). A number or day_month_year field stands "
        "without quotes. Fields are parted by one space. Leading spaces and tabs and blank lines are skipped "
        "(0x90cba0). A # starts a comment to the end of the line but does not end the line, so an app writes # "
        "only at the start of a line. The byte 0xff (y with diaeresis in windows-1252) ends the file, so no field "
        "may hold it. A quoted field is at most 99 bytes. The line count of the file's own header is not read. "
        "A line is at most 999 bytes. An app "
        "keeps every line it does not change as it is, comments and unknown types too, and writes at most one "
        "line of a type for one person. The game skips a line it cannot apply with no message (report mode "
        "-verifyplcfg shows boxes), except the boxes of FUTURE_TRANSFER and INT_RETIREMENT\",\n");
    put("      \"person_fields\": [\n");
    put("        {\"name\": \"type\", \"kind\": \"text\", \"note\": \"a key of line_types, upper case as "
        "written\"},\n");
    put("        {\"name\": \"first_name\", \"kind\": \"text\", \"bytes_compared\": 26},\n");
    put("        {\"name\": \"common_name\", \"kind\": \"text\", \"bytes_compared\": 26},\n");
    put("        {\"name\": \"second_name\", \"kind\": \"text\", \"bytes_compared\": 26},\n");
    put("        {\"name\": \"club\", \"kind\": \"club\", \"bytes_compared\": 51}\n");
    put("      ],\n");
    put("      \"person_note\": \"the person is the first staff whose first, common and second names equal the "
        "three name fields (0x7a50f0): case counts, only the first 26 bytes are compared, and an empty field "
        "matches any name. With a club, the game looks in that club's squad, then at its manager; with an empty "
        "club it looks through every staff row in order (0x7a52e1), free agents included, so an empty club is "
        "the only way to name a free agent. No match: the line is skipped. Two matches: the first wins. The squad "
        "search compares the names of each squad player with no check for a missing name (0x7a518e; the search "
        "of every row has one, 0x7a530a), so a common_name that is not empty may stop the game at a squad player "
        "with no common name\",\n");
    put("      \"kinds_note\": \"text: quoted text. club: quoted, club.name of the club or national side exactly as "
        "the database holds it, first 51 bytes compared, case counts. number: a whole number, - before a negative "
        "one. day_month_year: three numbers parted by spaces, day (1 to 31), month (1 to 12) and year, written "
        "with four digits; the day is not checked against the month (31 2 is 3 March, 0x549f70). A year of 0 to 9 "
        "means 2000 to 2009 and 10 to 99 means 1910 to 1999. The year must be 1980 to 2010 (a ban's end: at most "
        "2010 and not before the year of the game); the rule option far_future_transfers lifts the last year of "
        "FUTURE_TRANSFER. In a game that starts after 2001 the Bosman Edition moves the years of a database's own "
        "file by the rule of its contract ends (src/recomp_rt/win/player_setup.c), so a database of a later "
        "season keeps the years of a 2001 start: an app writes the real year less the database's contract shift "
        "(season_dates_contract_shift, src/recomp_rt/win/season_dates.c: 0 for a database of 2001, D - 2001 for an "
        "Update Team database of season D). fee and wage: the money of staff.value and staff.wage\",\n");
    put("      \"applied_note\": \"start: on the start date of the game, after the random starting injuries; "
        "before_start: before the game plays the days that lead up to the start date; national_teams: when the "
        "national teams are made; front_end: at each start of the program; never: only in report mode\",\n");
    put("      \"line_types\": {\n");
    for (s32 i = 0; i < COUNT(setup_types); i++) {
        put("        \"%s\": {\"mask\": %d, \"applied\": \"%s\", \"fields\": [%s], \"note\": \"%s\"}%s\n",
            setup_types[i].name, setup_types[i].mask, setup_types[i].applied, setup_types[i].fields,
            setup_types[i].note, i + 1 < COUNT(setup_types) ? "," : "");
    }
    put("      },\n");
    put("      \"injuries_note\": \"injuries: the names that give their own injury. The game compares the first "
        "bytes_compared bytes of a name with each name of its list in the code's order and takes the first that is "
        "equal (0x7a32e0). So the names of injury_aliases, and other names that share those bytes (CUT_HEAD gives "
        "47), give another injury, and a name that matches none gives default_injury (0x7a39fd). An app writes "
        "only names of injuries\",\n");
    put_setup_injuries("injuries", setup_injuries, COUNT(setup_injuries));
    put(",\n");
    put_setup_injuries("injury_aliases", setup_injury_aliases, COUNT(setup_injury_aliases));
    put(",\n");
    put("      \"default_injury\": 75\n");
    put("    }\n  }\n");
}

int main(int argc, char **argv)
{
    if (argc == 4 && strcmp(argv[1], "--dump-database") == 0) return dump_database(argv[2], argv[3]);
    if (argc == 2 && strcmp(argv[1], "--self-test") == 0) {
        s32 bad = check_layouts() + check_staff_file() + check_sections();
        printf("%s: %d layouts, %d failures\n", bad ? "FAIL" : "PASS", COUNT(records), bad);
        return bad ? 1 : 0;
    }
    /* needed_names (slice G8) reads its names from the player's cm0102.exe, as the game does. Without --exe the
       file has no needed_names: --check then compares the rest and says so, and --out refuses. */
    const char *exe = NULL;
    if (argc == 5 && strcmp(argv[1], "--exe") == 0) {
        char error[512];
        exe = argv[2];
        if (!exe_image_load(exe, error, sizeof(error))) {
            fprintf(stderr, "make_schema: cannot read cm0102.exe: %s\n", error);
            return 2;
        }
        argv += 2;
        argc -= 2;
    }
    if (argc != 3 || (strcmp(argv[1], "--out") != 0 && strcmp(argv[1], "--check") != 0) ||
        (!exe && strcmp(argv[1], "--out") == 0)) {
        fprintf(stderr, "usage: make_schema --exe <cm0102.exe> --out <file> | [--exe <cm0102.exe>] --check <file> "
                        "| --self-test\n");
        return 2;
    }
    g_needed_names = exe != NULL;
    if (check_layouts() != 0 || check_sections() != 0) return 1;
    write_schema();
    if (strcmp(argv[1], "--check") == 0) {
        size_t len;
        char *shipped = read_file(argv[2], &len);
        size_t line = 1, i = 0;

        if (!shipped) {
            printf("FAIL  cannot read %s\n", argv[2]);
            return 1;
        }
        if (!g_needed_names) {
            /* No exe: leave the shipped needed_names out of the compare (from its note to the close of its object,
               as put_needed_names writes them). */
            char *from = strstr(shipped, "\n  \"needed_names_note\": ");
            char *key = from ? strstr(from, "\n  \"needed_names\": {\n") : NULL;
            char *end = key ? strstr(key, "\n  },\n") : NULL;

            if (end) {
                from++;
                end += strlen("\n  },\n");
                memmove(from, end, len - (size_t)(end - shipped));
                len -= (size_t)(end - from);
            }
        }
        while (i < len && i < out_len && shipped[i] == out[i]) {
            if (out[i] == '\n') line++;
            i++;
        }
        if (i == len && i == out_len) {
            printf("PASS  %s matches the record tables%s\n", argv[2],
                   g_needed_names ? "" : " (needed_names not checked: no cm0102.exe, give --exe)");
            return 0;
        }
        printf("FAIL  %s differs from the record tables at line %zu. Run the target schema_update "
               "and review the change (one-way door: see make_schema.c).\n", argv[2], line);
        return 1;
    } else {
        FILE *f = fopen(argv[2], "wb");
        if (!f || fwrite(out, 1, out_len, f) != out_len || fclose(f) != 0) {
            fprintf(stderr, "make_schema: cannot write %s\n", argv[2]);
            return 2;
        }
    }
    return 0;
}
