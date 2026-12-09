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
 * removes an unknown_* field. Only new keys, records, tables and parts keep
 * the version. tests/schema/version_check.py enforces this against the
 * released files in tests/schema/released/.
 */
#include "database.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCHEMA_VERSION 1
#define MAX_FIELDS 64

static const char *const type_names[] = {
    [DB_TYPE_S8] = "s8",     [DB_TYPE_U8] = "u8",     [DB_TYPE_S16] = "s16",
    [DB_TYPE_U16] = "u16",   [DB_TYPE_S32] = "s32",   [DB_TYPE_U32] = "u32",
    [DB_TYPE_F64] = "f64",   [DB_TYPE_TEXT] = "text", [DB_TYPE_DATE] = "date",
    [DB_TYPE_LINK] = "link",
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
    {"preferences", NULL, {NONE, NONE}, NULL, {NULL},
     "The load builds it: row n holds preferences_clubs and preferences_staff of staff_file "
     "record n of the database (0x52caa1), and staff row n links to it. The save part "
     "Preferences.dat is not described yet."},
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

    put("    \"%s\": {\n      \"size\": %d,\n      \"fields\": [\n", records[r].name, size);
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

static void write_schema(void)
{
    s32 table_ids = 0;

    out_len = 0;
    put("{\n");
    put("  \"schema_version\": %d,\n", SCHEMA_VERSION);
    put("  \"about\": \"The records of CM 01/02 Bosman Edition saves and databases. Generated from "
        "src/cm3/database.c by tools/schema/make_schema.c.\",\n");
    put("  \"byte_order\": \"little\",\n");
    put("  \"text_encoding\": \"windows-1252\",\n");

    put("  \"types\": {\n");
    put("    \"s8\": {\"size\": 1},\n    \"u8\": {\"size\": 1},\n");
    put("    \"s16\": {\"size\": 2},\n    \"u16\": {\"size\": 2},\n");
    put("    \"s32\": {\"size\": 4},\n    \"u32\": {\"size\": 4},\n");
    put("    \"f64\": {\"size\": 8, \"note\": \"IEEE 754 double\"},\n");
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
        put("    \"%s\": {\n", tables[t].name);
        if (tables[t].note) put("      \"note\": \"%s\",\n", tables[t].note);
        put("      \"database\": ");
        if (tables[t].file_record) {
            put("{\"record\": \"%s\", \"table_ids\": [%d", tables[t].file_record, tables[t].ids[0]);
            if (tables[t].ids[1] != NONE) put(", %d", tables[t].ids[1]);
            put("]},\n");
        } else {
            put("null,\n");
        }
        put("      \"save\": ");
        if (tables[t].save_record) {
            put("{\"record\": \"%s\", \"parts\": [\"%s\"", tables[t].save_record, tables[t].parts[0]);
            if (tables[t].parts[1]) put(", \"%s\"", tables[t].parts[1]);
            put("]}\n");
        } else {
            put("null\n");
        }
        put("    }%s\n", t + 1 < COUNT(tables) ? "," : "");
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
    put("    \"merged_parts\": \"a part whose name ends in .parts holds other parts: the 8 bytes "
        "BEPARTS1, a u32 count, then for each file a u32 name length, the name, a u32 size and "
        "the bytes. Only temporary files (.tmp) are merged, never the parts in the tables above.\"\n");
    put("  }\n");
    put("}\n");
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
                f[i].type > DB_TYPE_LINK || (f[i].type == DB_TYPE_LINK && !table_name(f[i].target))) {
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
    }
    if (database_check_layouts() != 0) {
        printf("FAIL  database_check_layouts: %d tables\n", database_check_layouts());
        bad++;
    }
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
        s32 bad = check_layouts() + check_staff_file();
        printf("%s: %d layouts, %d failures\n", bad ? "FAIL" : "PASS", COUNT(records), bad);
        return bad ? 1 : 0;
    }
    if (argc != 3 || (strcmp(argv[1], "--out") != 0 && strcmp(argv[1], "--check") != 0)) {
        fprintf(stderr, "usage: make_schema --out <file> | --check <file> | --self-test\n");
        return 2;
    }
    if (check_layouts() != 0) return 1;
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
