/* The format file of a database folder in a game (season_formats.h, docs/format-file.md).
 *
 * The part bosman_formats.dat, version 1, little endian:
 *   +0   u32 version (1)
 *   +4   u32 length of the part in bytes (16 + text length)
 *   +8   u32 the start year the formats count from
 *   +12  u32 text length
 *   +16  the bytes of the file as the game read them
 * The original never reads the part (season.c: it extracts only the parts whose name ends in .tmp). */
#include "win.h"
#include "season_formats.h"
#include "season.h"
#include "season_rules.h"
#include "season_format_check.h"
#include "season_format_db.h"
#include "season_change.h"
#include "season_comps.h"
#include "save_part.h"
#include "../host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PART_NAME "bosman_formats.dat"
#define PART_HEAD 16u
#define MAX_TEXT (4u << 20)        /* a format file of the whole world is far smaller (the rules table: 6 MB) */

static char *pending;              /* the file of the last data load, NULL for none */
static size_t pending_len;
static char pending_path[1200];
static char pending_dir[1200];     /* the database folder of the last data load (index.dat and the .dat files) */
static char *active;               /* the text that counts in the game, NULL for none */
static size_t active_len;

static void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }
static uint32_t get32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }

static void drop_active(void)
{
    free(active);
    active = NULL;
    active_len = 0;
}

void season_formats_reset(void)
{
    drop_active();
    season_rules_formats_clear();
}

void season_formats_forget(void)
{
    free(pending);
    pending = NULL;
    pending_len = 0;
    pending_path[0] = 0;
    pending_dir[0] = 0;
}

int key_comp_entry_count(void);                     /* src/cm3/key_comp_names.c */
uint32_t key_comp_entry(int i, int *slot, int *slot2);

int season_formats_refuse_names(SeasonFormatDb *db, const char *(*name_at)(uint32_t))
{
    /* G6-D9: the names that set_key_ids 0x601a40 matches for the club comps and then the nation comps (the club comp
     * chain of its loop 0x604241..0x604273, the needed names of the schema): a record of such a name would take a key
     * id. And the record names of the game's own new competitions (season_comps.c), which find their records by name:
     * a created record of such a name would be taken by that competition. */
    int n = key_comp_entry_count();
    for (int i = 0; i < n; i++) {
        int slot, slot2;
        uint32_t address = key_comp_entry(i, &slot, &slot2);
        if (!address) continue;
        /* A name that cannot be read (another build of cm0102.exe in the command) is an error, never a name let
         * through. */
        const char *name = name_at ? name_at(address) : NULL;
        if (!name || !season_format_db_refuse(db, name)) return 0;
    }
    for (int i = 0; i < season_comps_def_count(); i++) {
        const SeasonCompDef *d = season_comps_def(i);
        if (d && d->record && !season_format_db_refuse(db, d->record)) return 0;
    }
    return 1;
}

static const char *exe_name(uint32_t address) { return address ? win_str(address) : NULL; }

/* 1 for a game whose rules come from the rules table: a start year after 2001/02, or changing rules on. The base game
 * (2001/02 with changing rules off) plays the original's formats and reads no row. */
static int season_game(int year, int changing_rules) { return year != SEASON_FIRST_YEAR || changing_rules; }

static char refused_path[1200];   /* the file and year that a new game refused, so its box shows once */
static int refused_year;

typedef struct {
    const char *from;
    int n;
    char first[300];
} Faults;

static void log_fault(void *ctx, int line, const char *id, const char *code, const char *text)
{
    Faults *f = ctx;
    fprintf(stderr, "recomp: format file %s: line %d, row %s: %s: %s\n", f->from, line, id, code, text);
    if (!f->n++) {
        if (line && strcmp(id, "-")) snprintf(f->first, sizeof f->first, "Line %d, row %s: %s.", line, id, text);
        else if (line) snprintf(f->first, sizeof f->first, "Line %d: %s.", line, text);
        else snprintf(f->first, sizeof f->first, "%s.", text);
    }
}

/* A new game refuses the file: one box before the game starts (Bosman Editor G4), and the game plays the rules table. */
static void refuse_box(const Faults *f, int year)
{
    if (refused_year == year && !strcmp(refused_path, f->from)) return;
    snprintf(refused_path, sizeof refused_path, "%s", f->from);
    refused_year = year;
    char text[400];
    if (f->n > 1)
        snprintf(text, sizeof text, "This database's competition formats (formats.tsv) cannot be played, so the game "
                 "uses the formats of the Bosman rules table. %.180s The file has %d faults: the log lists each.",
                 f->first, f->n);
    else
        snprintf(text, sizeof text, "This database's competition formats (formats.tsv) cannot be played, so the game "
                 "uses the formats of the Bosman rules table. %.220s", f->first);
    season_message_box("Competition Formats", text);
}

/* Applies text from year; on success it becomes the active text (a copy). 1 applied, 0 refused (logged). strict 0 for
 * the text of a save (season_rules_formats_apply). */
static int apply(const char *text, size_t len, int year, int strict, const char *from)
{
    SeasonFormatDb db;
    int have_db = 0;
    char why[256];
    Faults faults = {from, 0, ""};
    int n = season_rules_formats_apply(text, len, year, strict, why, sizeof why);
    if (n < 0) {
        fprintf(stderr, "recomp: format file %s refused, %s. The game plays the rules table.\n", from, why);
        season_formats_reset();
        if (strict) {
            /* the reader's fault: "line 5: a bad count" */
            int line = !strncmp(why, "line ", 5) ? atoi(why + 5) : 0;
            const char *reason = line && strstr(why, ": ") ? strstr(why, ": ") + 2 : why;
            faults.n = 1;
            if (line) snprintf(faults.first, sizeof faults.first, "Line %d: %s.", line, reason);
            else snprintf(faults.first, sizeof faults.first, "%s.", reason);
            if (faults.first[0] >= 'a' && faults.first[0] <= 'z') faults.first[0] = (char)(faults.first[0] - 32);
            refuse_box(&faults, year);
        }
        return 0;
    }
    /* A new game: the shape checks of G4 and the checks of created competitions (season_format_check.h), with the
     * database of the data load when the file creates a competition (G6-2: name and record). A save's file is never
     * checked so. */
    if (strict && season_rules_formats_user_rows() > 0) {
        char dbwhy[300];
        if (season_format_db_read(pending_dir, &db, dbwhy, sizeof dbwhy)) {
            log_fault(&faults, 0, "-", "record", dbwhy);
        } else if (!season_formats_refuse_names(&db, exe_name)) {
            season_format_db_free(&db);
            log_fault(&faults, 0, "-", "record", "no memory, or a competition name of the game cannot be read");
        } else {
            have_db = 1;
        }
    }
    if (strict && (season_format_check_applied(have_db ? &db : NULL, log_fault, &faults) > 0 || faults.n)) {
        fprintf(stderr, "recomp: format file %s refused, %d fault%s of the format check. The game plays the rules "
                "table.\n", from, faults.n, faults.n == 1 ? "" : "s");
        if (have_db) season_format_db_free(&db);
        season_formats_reset();
        refuse_box(&faults, year);
        return 0;
    }
    if (have_db) season_format_db_free(&db);
    char *copy = malloc(len + 1);
    if (!copy) {
        fprintf(stderr, "recomp: format file %s: no memory. The game plays the rules table.\n", from);
        season_formats_reset();
        return 0;
    }
    memcpy(copy, text, len);
    copy[len] = 0;
    drop_active();
    active = copy;
    active_len = len;
    int users = season_rules_formats_user_rows();
    if (users > 0)
        fprintf(stderr, "recomp: format file: %d rows from %s, from %d/%02d, %d rows of created competitions\n", n,
                from, year, (year + 1) % 100, users);
    else
        fprintf(stderr, "recomp: format file: %d rows from %s, from %d/%02d\n", n, from, year, (year + 1) % 100);
    return 1;
}

void season_formats_data_load(const char *dir, int year, int changing_rules)
{
    season_formats_forget();
    season_formats_reset();
    refused_path[0] = 0;               /* a new data load: a refused file shows its box again */
    refused_year = 0;
    if (dir && *dir) snprintf(pending_dir, sizeof pending_dir, "%s", dir);
    else snprintf(pending_dir, sizeof pending_dir, "%s/Data", win_game_dir);
    snprintf(pending_path, sizeof pending_path, "%s/%s", pending_dir, SEASON_FORMATS_FILE);
    FILE *f = host_fopen(pending_path, "rb");
    if (!f) {
        pending_path[0] = 0;
        pending_dir[0] = 0;
        return;
    }
    char *buf = malloc(MAX_TEXT + 1);
    size_t got = buf ? fread(buf, 1, MAX_TEXT + 1, f) : 0;
    int bad = !buf || ferror(f);
    fclose(f);
    if (bad || got > MAX_TEXT) {
        const char *why = !buf ? "no memory" : bad ? "a read failed" : "the file is larger than 4 MB";
        fprintf(stderr, "recomp: format file %s refused, %s. The game plays the rules table.\n", pending_path, why);
        free(buf);
        if (season_game(year, changing_rules)) {
            Faults faults = {pending_path, 1, ""};
            snprintf(faults.first, sizeof faults.first, "The file cannot be read: %s.", why);
            refuse_box(&faults, year);
        }
        pending_path[0] = 0;
        return;
    }
    pending = buf;
    pending_len = got;
    if (season_game(year, changing_rules)) apply(pending, pending_len, year, 1, pending_path);
}

#define COMP_RECORDS 0xae23d0u          /* the club comp records, then the nation comp records (season_comps.c) */
#define COMP_RECORD_COUNT 0xae2378u
#define COMP_RECORD_SIZE 0x6bu
#define COMP_NATION 0x5du               /* the nation pointer of a record after the id pass 0x5315a0 */

uint32_t season_formats_user_record(const SeasonRule *r)
{
    char rec[SEASON_FORMAT_DB_NAME], nat[SEASON_FORMAT_DB_NAME];
    if (!r || !season_format_cp1252(r->record, rec, sizeof rec) || !season_format_cp1252(r->nation, nat, sizeof nat))
        return 0;
    uint32_t base = rd32(g_mem, COMP_RECORDS);
    int32_t count = (int32_t)rd32(g_mem, COMP_RECORD_COUNT);
    if (!base || count <= 0 || count > 100000) return 0;
    uint32_t got = 0;
    for (int32_t i = 0; i < count; i++) {
        uint32_t a = base + (uint32_t)i * COMP_RECORD_SIZE, nation = rd32(g_mem, a + COMP_NATION);
        const char *name = season_change_data_name(a);
        if (!name || strcmp(name, rec) || nation < 0x10000u || nation >= 0xfff00000u) continue;
        if (strncmp(win_str(nation + 4), nat, SEASON_FORMAT_DB_NAME)) continue;
        if (got) return 0;                       /* two records: the check refuses this at a new game */
        got = a;
    }
    return got;
}

/* G6-2: a created competition has its record (found by its nation and long name) and no object yet. One log line for
 * each key, at its first row that counts. */
static void log_created(void)
{
    int n = season_rules_formats_user_rows();
    for (int i = 0; i < n; i++) {
        const SeasonRule *r = season_rules_formats_user_row(i);
        int first = 1;
        for (int j = 0; j < i && first; j++) first = strcmp(season_rules_formats_user_row(j)->comp_file, r->comp_file);
        if (!first) continue;
        uint32_t rec = season_formats_user_record(r);
        uint32_t base = rd32(g_mem, COMP_RECORDS);
        if (rec)
            fprintf(stderr, "recomp: format file: created competition %s (record %u, %s of %s, from %d): this game "
                    "makes no object for a created competition\n", r->comp_file, (rec - base) / COMP_RECORD_SIZE,
                    r->record, r->nation, r->season);
        else
            fprintf(stderr, "recomp: format file: created competition %s: the data holds no record %s of %s\n",
                    r->comp_file, r->record, r->nation);
    }
}

void season_formats_create(int year, int changing_rules)
{
    if (!pending) {
        season_formats_reset();
        return;
    }
    if (!season_game(year, changing_rules)) {
        season_formats_reset();
        fprintf(stderr, "recomp: format file %s not used: a 2001/02 game with changing rules off plays the original's "
                "formats.\n", pending_path);
        return;
    }
    if (!(active && season_rules_formats_year() == year)) apply(pending, pending_len, year, 1, pending_path);
    if (active) log_created();
}

int season_formats_part_needed(void) { return active != NULL; }

int season_formats_write(const char *host)
{
    if (!active) return 0;
    uint32_t size = PART_HEAD + (uint32_t)active_len;
    uint8_t *data = malloc(size);
    if (!data) return 1;
    put32(data, 1);
    put32(data + 4, size);
    put32(data + 8, (uint32_t)season_rules_formats_year());
    put32(data + 12, (uint32_t)active_len);
    memcpy(data + PART_HEAD, active, active_len);
    int bad = save_part_add(host, PART_NAME, data, size);
    free(data);
    return bad;
}

int season_formats_read(const char *host)
{
    season_formats_reset();
    if (!host) return 0;
    uint8_t *data = NULL;
    uint32_t size = 0;
    int got = save_part_read(host, PART_NAME, PART_HEAD, PART_HEAD + MAX_TEXT, &data, &size);
    if (got <= 0) return got;
    uint32_t version = get32(data), length = get32(data + 4), year = get32(data + 8), len = get32(data + 12);
    /* A part of a later version is refused, as the other parts of a newer version are (season.c). */
    int ok = version == 1 && length == size && len == size - PART_HEAD;
    ok = ok && apply((const char *)data + PART_HEAD, len, (int)year, 0, "of the save");
    free(data);
    return ok ? 1 : -1;
}
