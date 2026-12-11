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
 * removes an unknown_* field. New keys, records, tables, table ids, parts at
 * the end of a table and save parts keep the version, and so do notes. So a
 * table or part whose layout is not known leaves its key out (never null):
 * a later layout is then a new key (VERSION_RULE below, in the file's about
 * text). tests/schema/version_check.py enforces this against the released
 * files in tests/schema/released/.
 */
#include "database.h"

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
    "records, tables, types, sectioned parts, table ids and parts at the end of a table's lists, and the " \
    "database or save key of a table whose layout became known. A table, part or record whose layout is " \
    "not known has no key, never null, so a later layout is an addition. Notes (note, *_note) and this "  \
    "text may be reworded but say the same about the bytes. Any other change (a key in a record, field, "  \
    "section or sectioned part, a field's name, offset, size, type, count or target, a section, a value) " \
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
     "The database holds the 157-byte staff_file form, the save the 110-byte staff form that "
     "the load makes from it (0x52caa1)."},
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
    {"preferences", NULL, {NONE, NONE}, "preferences", {"Preferences.dat"},
     "The load of a database builds it: row n holds preferences_clubs and preferences_staff of "
     "staff_file record n (0x52caa1), and staff row n links to it. A save holds the rows in "
     "Preferences.dat (read 0x54fc10, write 0x54fd00), and index.dat of the save lists that part "
     "as table id 22."},
    /* Slice 3: the save parts with one record per row */
    {"finance", NULL, {NONE, NONE}, "finance", {"finance.dat"},
     "Only a save holds it (read 0x59b2a0, write 0x59b3b0). Row n is the finance of club row n. "
     "Money is in pounds. In the rows of national teams (nat_club.dat) the game sets only balance, "
     "club, weekly_wage_bill, highest_wage and unknown_1c (0x59625d); their other bytes are old.",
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
        if (c->note) put(", \"note\": \"%s\"", c->note);
        if (c->group) {
            put(", \"group\": [\n");
            put_sections(c->group, c->group_count, indent + 2);
            put("%*s]", indent, "");
        }
        put("}%s\n", i + 1 < n ? "," : "");
    }
}

static void put_editor_parts(void);     /* slice 2, below */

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
    for (s32 r = 0; r < COUNT(records); r++) put_record(r, r + 1 == COUNT(records));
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
        if (database_schema_formats(id)) table_ids++;
    }
    for (s32 id = 0, k = 0; id < DB_TABLE_IDS; id++) {
        u32 mask = database_schema_formats(id);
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
    put("    }\n");
    put("  }\n");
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

static s32 check_section_list(const char *part, const section_t *sec, s32 n)
{
    s32 bad = 0;

    for (s32 i = 0; i < n; i++) {
        const section_t *c = &sec[i];
        s32 kinds = !!c->value + !!c->record + !!c->group;
        s32 counts = !!c->count + !!c->rows + !!c->count_field;

        if (kinds != 1 || (c->value && counts) || (!c->value && counts != 1) ||
            (c->record && record_form(c->record) < 0) ||
            (c->count_field && !field_ref_ok(sec, i, c->count_field)) ||
            (c->if_field && !field_ref_ok(sec, i, c->if_field))) {
            printf("FAIL  %s: section %s\n", part, c->name);
            bad++;
        }
        if (c->group) bad += check_section_list(part, c->group, c->group_count);
    }
    return bad;
}

static s32 check_sections(void)
{
    s32 bad = 0;

    for (s32 p = 0; p < COUNT(sectioned_parts); p++)
        bad += check_section_list(sectioned_parts[p].part, sectioned_parts[p].sections,
                                  sectioned_parts[p].count);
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

int main(int argc, char **argv)
{
    if (argc == 4 && strcmp(argv[1], "--dump-database") == 0) return dump_database(argv[2], argv[3]);
    if (argc == 2 && strcmp(argv[1], "--self-test") == 0) {
        s32 bad = check_layouts() + check_staff_file() + check_sections();
        printf("%s: %d layouts, %d failures\n", bad ? "FAIL" : "PASS", COUNT(records), bad);
        return bad ? 1 : 0;
    }
    if (argc != 3 || (strcmp(argv[1], "--out") != 0 && strcmp(argv[1], "--check") != 0)) {
        fprintf(stderr, "usage: make_schema --out <file> | --check <file> | --self-test\n");
        return 2;
    }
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
        while (i < len && i < out_len && shipped[i] == out[i]) {
            if (out[i] == '\n') line++;
            i++;
        }
        if (i == len && i == out_len) {
            printf("PASS  %s matches the record tables\n", argv[2]);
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
