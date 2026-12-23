/* The English names of the records in a game with the names in another language (F-row of 0.8.5, issues 243 and 244).
 *
 * database_load_language_names 0x5339a0 writes the names of .lng row i into record i (nation record +4, +0x38,
 * +0x53, +0x57: the strncpy calls at 0x5339a0's nation loop) and stores the language in [0x9b5984] at its end. In
 * another language every record then holds translated text, so a lookup by an English name from a table of this
 * code found nothing: the draws of the competitions made by this code failed, and the box "Cup..cpp 1139" came at
 * the first match of a half-made cup. The original finds its own records by the English names of
 * CM3_TEMP\eng.lng in that case (set_key_ids 0x601a40, 0x603c52..0x603c89), and so does this module.
 *
 * The rows: season_lng.c (a nation, comp or continent is row = record index; a club is row [0xae23fc][index], or
 * record +0x00 with no map). A record past the file (an added competition) keeps its own field, and so does
 * an added club at row 0 of an unfitted file (trim_rows, season_records.c).
 *
 * The language values (the names ENG_UK, ENG_US, FRA ... SVE, JAP, KOR at 0x9eb244): 0, 1, 11 and 12 load eng.lng
 * (0x5339a0, 0x535930), so the records hold English names, with this code's renames, and such a game takes the
 * record's own field.
 *
 * A nation that this
 * code renamed (season_intl.c) holds the new English name, which eng.lng does not have: that name wins. */
#include "win.h"
#include "season_english.h"
#include "season_intl.h"
#include "season_wimbledon.h"
#include "../host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

enum { EN_CLUBS, EN_CONTINENTS, EN_NATION_COMPS, EN_NATIONS, EN_STADIUMS, EN_CITIES, EN_STAFF_COMPS, EN_CLUB_COMPS,
       EN_SECTIONS };
/* Entry sizes and the index of each count in the header, in file order (season_lng.c). */
static const uint32_t entry_sizes[EN_SECTIONS] = {0x4f, 0xba, 0x53, 0x6d, 0x34, 0x34, 0x4f, 0x53};
static const int header_at[EN_SECTIONS] = {0, 1, 2, 3, 6, 4, 7, 5};

const uint8_t *season_english_entry(const uint8_t *data, size_t size, int section, int row, uint32_t *entry_size)
{
    if (!data || size < 32 || section < 0 || section >= EN_SECTIONS || row < 0) return NULL;
    uint64_t at = 32;
    for (int s = 0; s < EN_SECTIONS; s++) {
        const uint8_t *h = data + 4 * header_at[s];
        uint32_t n = (uint32_t)h[0] | (uint32_t)h[1] << 8 | (uint32_t)h[2] << 16 | (uint32_t)h[3] << 24;
        if (n > 400000u || at + (uint64_t)n * entry_sizes[s] > size) return NULL;
        if (s == section) {
            if ((uint32_t)row >= n) return NULL;
            if (entry_size) *entry_size = entry_sizes[s];
            return data + at + (uint64_t)row * entry_sizes[s];
        }
        at += (uint64_t)n * entry_sizes[s];
    }
    return NULL;
}

#define NAMES_LANGUAGE 0x9b5984u        /* s32: the language of the records' names (above), -1 none */
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATIONS 0xae23a8u
#define NATION_COUNT 0xae2350u
#define COMPS 0xae23d0u                 /* club comps, then nation comps */
#define COMP_TOTAL 0xae2378u
#define NATION_COMP_COUNT 0xae2380u
#define CLUB_ROW_TABLE 0xae23fcu
#define CITIES 0xae23acu
#define CITY_COUNT 0xae2354u
#define STADIUMS 0xae23b0u
#define STADIUM_COUNT 0xae2358u

static uint8_t *lng;
static size_t lng_size;
static int tried, warned;

void season_english_reset(void)
{
    free(lng);
    lng = NULL;
    lng_size = 0;
    tried = 0;
}

/* 1 when the file holds every row that its header counts. */
static int whole(void)
{
    if (!lng || lng_size < 32) return 0;
    uint64_t at = 32;
    for (int s = 0; s < EN_SECTIONS; s++) {
        const uint8_t *h = lng + 4 * header_at[s];
        uint32_t n = (uint32_t)h[0] | (uint32_t)h[1] << 8 | (uint32_t)h[2] << 16 | (uint32_t)h[3] << 24;
        at += (uint64_t)n * entry_sizes[s];
    }
    return at <= lng_size;
}

static void warn(const char *what)
{
    if (warned) return;
    warned = 1;
    fprintf(stderr, "recomp: english names: eng.lng is %s: some lookups by name use the translated names\n", what);
}

static void load(void)
{
    if (tried) return;
    tried = 1;
    HostDir *d = host_opendir(win_user_dir);                    /* CM3_TEMP: the user folder */
    if (!d) {
        warn("missing");
        return;
    }
    char path[1400] = "";
    const char *e;
    while ((e = host_readdir(d)))
        if (!strcasecmp(e, "eng.lng")) { snprintf(path, sizeof path, "%s/%s", win_user_dir, e); break; }
    host_closedir(d);
    FILE *f = path[0] ? host_fopen(path, "rb") : NULL;
    if (!f) {
        warn("missing");
        return;
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n >= 32 && n < (64L << 20) && (lng = malloc((size_t)n)) && fread(lng, 1, (size_t)n, f) == (size_t)n)
        lng_size = (size_t)n;
    else {
        free(lng);
        lng = NULL;
    }
    fclose(f);
    if (!whole()) warn("short");
    /* The byte after each name is the name's gender (record +0x37, +0x52): end the strings there. */
    for (int s = 0; s < EN_SECTIONS && lng; s++) {
        uint32_t size;
        for (int row = 0; ; row++) {
            uint8_t *rec = (uint8_t *)season_english_entry(lng, lng_size, s, row, &size);
            if (!rec) break;
            rec[size >= 0x4f ? 51 : size - 1] = 0;
            if (size >= 0x4f) rec[78] = 0;
            if (s == EN_NATIONS) rec[82] = rec[size - 1] = 0;   /* the code (+0x53) and the adjective (+0x57) */
        }
    }
}

/* The section and the row of a record, or 0. */
static int row_of(uint32_t record, int *section, int *row)
{
    uint32_t base = rd32(g_mem, NATIONS), n = rd32(g_mem, NATION_COUNT);
    if (base && record >= base && record < base + n * 0x122u && (record - base) % 0x122u == 0) {
        *section = EN_NATIONS;
        *row = (int)((record - base) / 0x122u);
        return 1;
    }
    base = rd32(g_mem, CLUBS), n = rd32(g_mem, CLUB_COUNT);
    if (base && record >= base && record < base + n * 0x245u && (record - base) % 0x245u == 0) {
        uint32_t i = (record - base) / 0x245u, map = rd32(g_mem, CLUB_ROW_TABLE);
        *section = EN_CLUBS;
        *row = (int)(map ? rd32(g_mem, map + 4u * i) : rd32(g_mem, record));
        return !map || *row || !i;      /* row 0 for a later club: an added club of an unfitted file */
    }
    base = rd32(g_mem, STADIUMS), n = rd32(g_mem, STADIUM_COUNT);
    if (base && record >= base && record < base + n * 0x4eu && (record - base) % 0x4eu == 0) {
        *section = EN_STADIUMS;
        *row = (int)((record - base) / 0x4eu);
        return 1;
    }
    base = rd32(g_mem, CITIES), n = rd32(g_mem, CITY_COUNT);
    if (base && record >= base && record < base + n * 0x38u && (record - base) % 0x38u == 0) {
        *section = EN_CITIES;
        *row = (int)((record - base) / 0x38u);
        return 1;
    }
    base = rd32(g_mem, COMPS);
    int32_t total = (int32_t)rd32(g_mem, COMP_TOTAL) - 0x7f, nation = (int32_t)rd32(g_mem, NATION_COMP_COUNT);
    if (base && total > 0 && nation >= 0 && nation <= total && record >= base &&
        record < base + (uint32_t)total * 0x6bu && (record - base) % 0x6bu == 0) {
        /* eng.lng holds the counts of the data without the added competitions, so the club comps end at its own
         * count; an added record after them has no row. */
        int i = (int)((record - base) / 0x6bu);
        const uint8_t *h = lng;
        if (!h || lng_size < 32) return 0;
        int club = (int)(h[20] | h[21] << 8 | h[22] << 16 | (uint32_t)h[23] << 24);
        int nat = (int)(h[8] | h[9] << 8 | h[10] << 16 | (uint32_t)h[11] << 24);
        *section = i < club ? EN_CLUB_COMPS : EN_NATION_COMPS;
        *row = i < club ? i : i - club;
        return i < club + nat;
    }
    return 0;
}

static int is_name(const char *name, void *now) { return !strcasecmp(name, (const char *)now); }

const char *season_english_field(uint32_t record, uint32_t field)
{
    const char *own = win_str(record + field);
    int32_t language = (int32_t)rd32(g_mem, NAMES_LANGUAGE);       /* -1 after an unload (0x52851c) */
    if (language <= 1 || language == 11 || language == 12) return own;
    load();
    int section, row;
    if (!lng || !row_of(record, &section, &row)) return own;
    uint32_t size, at;
    const uint8_t *e = season_english_entry(lng, lng_size, section, row, &size);
    if (!e) return own;
    if (field == 4u) at = 0;
    else if (field == 0x38u && size >= 0x4f) at = 52;
    else if (section == EN_NATIONS && field == 0x53u) at = 79;
    else if (section == EN_NATIONS && field == 0x57u) at = 83;
    else return own;
    if (section == EN_NATIONS) {
        /* A rename of this code: the record holds a later name of the chain from the English name. This test reads
         * the rename table only: season_intl_renamed_from looks at the records, which come through here. */
        const char *now = win_str(record + 4u);
        for (int i = 0; i < season_intl_rename_count; i++)
            if (!strcasecmp(season_intl_renames[i].old, (const char *)e) &&
                season_intl_later_held(i, is_name, (void *)now))
                return own;
    }
    /* The one club that this code renames (season_wimbledon.h): the new name wins over the name of eng.lng. */
    if (section == EN_CLUBS && !strcmp((const char *)e, WIMBLEDON_OLD) && !strcmp(win_str(record + 4u), WIMBLEDON_NEW))
        return own;
    return (const char *)e + at;
}

