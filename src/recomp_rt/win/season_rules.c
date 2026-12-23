/* The rules table of the game (season_rules.h). The file format is that of tools/seasons/make_rules.py:
 * line 1 "#bosman-rules<TAB>1<TAB><row count>", line 2 the column names, then one row per line with tabs.
 * The reader keeps the file in one host block and points the fields of each row into it. It never touches
 * the game's memory, so the table cannot change a game. */
#include "season_rules.h"
#include "../host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FORMAT 1
#define MAX_ROWS 100000
#define MAX_BYTES (64u << 20)

/* The columns of the file, in order. */
static const char *const COLUMNS[] = {
    "id", "season", "nation", "comp_file", "comp", "tier", "name",
    "clubs", "up", "down", "subs_used", "bench", "playoffs", "split", "format",
    "clubs_text", "up_text", "down_text", "subs_used_text", "bench_text", "playoffs_text", "split_text",
    "format_text", "real_season", "foreign", "work_permit", "registration", "windows", "notes", "sources",
    /* Version 2 of the format file (Bosman Editor G5): the foreign player values of a nation row. */
    "squad_non_eu", "squad_foreign", "sign_non_eu", "sign_foreign",
    /* Version 3 (Bosman Editor G6-2): the record and the form of a created competition. */
    "record", "form",
};
#define NCOL_MAX ((int)(sizeof COLUMNS / sizeof COLUMNS[0]))
#define NCOL 30                    /* the rules table and version 1 of the format file */
#define NCOL_V2 34                 /* version 2 */
_Static_assert(sizeof COLUMNS / sizeof COLUMNS[0] == NCOL_V2 + 2, "version 3 adds two columns to the 34 of version 2");

static char *text;                 /* the file, with a NUL at the end of each field */
static SeasonRule *base;           /* the rows of the rules table */
static int nbase;
/* The format file (season_rules.h): its text, its rows and the year it counts from. */
static char *ftext;
static SeasonRule *frows;
static int nfrows, fyear, fversion;
static char *fcounts;              /* 1 for a row of the file that counts */
static int *fnation, nfnation;     /* the nation rows that count, by nation and season */
static int *fuser, nfuser;         /* the rows of created competitions that count, in the order of the file */
/* The rows that the readers see, in this order: the rows of the table that the format file leaves, then the rows
 * of the format file. Without a format file: every row of the table, in the order of the file. */
static SeasonRule **view;
static int nrows;
static int last_row_season;        /* the latest season of a row, 0 until season_rules_last_season reads it */
static int generation;             /* counts every change of the view (season_rules_generation) */
/* The competition files of the format file, sorted, each with the season of the table's row in force at the start year
 * (0 when none): the build-time structure of a league follows that row (season_rules_structure_season). */
static char **fkey;
static int *fkey_season, nfkeys;

#define ROW(i) (*view[i])

static void drop_index(void);

static void drop_formats(void)
{
    for (int i = 0; i < nfkeys; i++) free(fkey[i]);
    free(fkey);
    free(fkey_season);
    fkey = NULL;
    fkey_season = NULL;
    nfkeys = 0;
    free(ftext);
    free(frows);
    free(fcounts);
    free(fnation);
    free(fuser);
    fuser = NULL;
    nfuser = 0;
    ftext = NULL;
    frows = NULL;
    fcounts = NULL;
    fnation = NULL;
    nfrows = nfnation = 0;
    fyear = fversion = 0;
}

/* The view of the table alone. 0 when out of memory (the view is then empty). */
static int view_base(void)
{
    drop_index();
    generation++;
    last_row_season = 0;
    free(view);
    view = NULL;
    nrows = 0;
    if (!nbase) return 1;
    if (!(view = malloc((size_t)nbase * sizeof *view))) return 0;
    for (int i = 0; i < nbase; i++) view[i] = &base[i];
    nrows = nbase;
    return 1;
}

static void drop(void)
{
    drop_index();
    drop_formats();
    free(view);
    free(text);
    free(base);
    view = NULL;
    text = NULL;
    base = NULL;
    nrows = nbase = 0;
    last_row_season = 0;
    generation++;
}

/* A count of the file: digits, or a code. -100 when the field fits neither. */
static int count_of(const char *s)
{
    static const struct { const char *code; int value; } codes[] = {
        {"na", SEASON_RULE_NA}, {"unknown", SEASON_RULE_UNKNOWN}, {"not_held", SEASON_RULE_NOT_HELD},
        {"see_each", SEASON_RULE_SEE_EACH}, {"as_cl", SEASON_RULE_AS_CL}, {"text", SEASON_RULE_TEXT},
    };
    if (*s >= '0' && *s <= '9') {
        long v = 0;
        for (const char *p = s; *p; p++) {
            if (*p < '0' || *p > '9') return -100;
            v = v * 10 + (*p - '0');
            if (v > SEASON_RULE_MAX_COUNT) return -100;
        }
        return (int)v;
    }
    for (size_t i = 0; i < sizeof codes / sizeof codes[0]; i++)
        if (!strcmp(s, codes[i].code)) return codes[i].value;
    return -100;
}

static int tier_of(const char *s)
{
    if (*s >= '0' && *s <= '9') return count_of(s);
    if (!strcmp(s, "cup")) return SEASON_TIER_CUP;
    if (!strcmp(s, "super_cup")) return SEASON_TIER_SUPER_CUP;
    if (!strcmp(s, "na")) return SEASON_TIER_NA;
    static const char *const other[] = {"state_1", "international", "national_teams", "world", "nation"};
    for (size_t i = 0; i < sizeof other / sizeof other[0]; i++)
        if (!strcmp(s, other[i])) return SEASON_TIER_OTHER;
    return -100;
}

/* Ends the line at its '\n' and drops a '\r' before it (a table saved on Windows). Returns the '\n' or NULL. */
static char *end_line(char *line)
{
    char *nl = strchr(line, '\n');
    if (!nl) return NULL;
    *nl = 0;
    if (nl > line && nl[-1] == '\r') nl[-1] = 0;
    return nl;
}

/* Splits one line into ncol fields in place. Returns 1 when it has exactly ncol. */
static int split(char *line, char **f, int ncol)
{
    int n = 0;
    f[n++] = line;
    for (char *p = line; *p; p++) {
        if (*p != '\t') continue;
        if (n == ncol) return 0;
        *p = 0;
        f[n++] = p + 1;
    }
    return n == ncol;
}

/* A foreign player value of version 2: na, keep, none or digits (at most 3). -100 when the field is none of these. */
static int foreign_of(const char *s)
{
    if (!strcmp(s, "na")) return SEASON_RULE_NA;
    if (!strcmp(s, "keep")) return SEASON_RULE_KEEP;
    if (!strcmp(s, "none")) return SEASON_RULE_NONE;
    int v = 0, n = 0;
    for (; *s; s++, n++) {
        if (*s < '0' || *s > '9' || n == 3) return -100;
        v = v * 10 + (*s - '0');
    }
    return n ? v : -100;
}

/* Reads the rows of a text in place (a NUL at its end): line 1 "<magic><TAB><version><TAB><row count>", line 2 the
 * columns, then the rows. The rules table and the format file share the columns and the limits of a row; version 2 of
 * the format file adds four columns. Returns the rows in a block that the caller frees, with their count in *n and the
 * version in *version; NULL with the line and the reason when the text is damaged (and for no memory, line 0). */
static SeasonRule *parse(char *buf, const char *magic, int *n, int *version, int *lineno, const char **why)
{
    char *line = buf, *next;
    int want = -1, formats = !strcmp(magic, SEASON_FORMATS_MAGIC);
    size_t ml = strlen(magic);
    *n = 0;
    *version = 0;
    *lineno = 1;
    *why = "no header";
    if (!(next = end_line(line))) return NULL;
    *why = formats ? "not a format file of version 1, 2 or 3" : "not a table of format 1";
    if (strncmp(line, magic, ml) || line[ml] != '\t' || sscanf(line + ml + 1, "%d\t%d", version, &want) != 2
        || *version < FORMAT || *version > (formats ? SEASON_FORMATS_VERSION : FORMAT) || want < 0 || want > MAX_ROWS)
        return NULL;
    if (formats) {                     /* the format file: exactly "<magic>\t<version digit>\t<digits>" */
        const char *p = line + ml;
        if (p[0] != '\t' || p[1] != (char)('0' + *version) || p[2] != '\t' || !p[3]) return NULL;
        for (p += 3; *p; p++)
            if (*p < '0' || *p > '9') return NULL;
    }
    int ncol = !formats || *version == 1 ? NCOL : *version == 2 ? NCOL_V2 : NCOL_MAX;
    line = next + 1;
    *lineno = 2;
    *why = "no column line";
    if (!(next = end_line(line))) return NULL;
    char *f2[NCOL_MAX];
    *why = formats && *version == 3   ? "the columns are not those of version 3"
           : formats && *version == 2 ? "the columns are not those of version 2"
                                      : "the columns are not those of format 1";
    if (!split(line, f2, ncol)) return NULL;
    for (int i = 0; i < ncol; i++)
        if (strcmp(f2[i], COLUMNS[i])) return NULL;

    SeasonRule *out = calloc((size_t)want + 1, sizeof *out);
    if (!out) { *lineno = 0; *why = "no memory"; return NULL; }
    int got = 0;
    for (line = next + 1; *line; line = next + 1) {
        ++*lineno;
        next = end_line(line);
        *why = "the last line has no end";
        if (!next) goto bad;
        *why = "more rows than line 1 says";
        if (got == want) goto bad;
        char *c[NCOL_MAX];
        *why = "a wrong number of columns";
        if (!split(line, c, ncol)) goto bad;
        SeasonRule *r = &out[got];
        r->id = c[0];
        r->season = count_of(c[1]);
        r->nation = c[2];
        r->comp_file = c[3];
        r->comp = c[4];
        r->tier_code = c[5];
        r->tier = tier_of(c[5]);
        r->name = c[6];
        int *counts[] = {&r->clubs, &r->up, &r->down, &r->subs_used, &r->bench};
        for (int i = 0; i < 5; i++) *counts[i] = count_of(c[7 + i]);
        r->playoffs = c[12];
        r->split = c[13];
        r->format = c[14];
        r->clubs_text = c[15];
        r->up_text = c[16];
        r->down_text = c[17];
        r->subs_used_text = c[18];
        r->bench_text = c[19];
        r->playoffs_text = c[20];
        r->split_text = c[21];
        r->format_text = c[22];
        r->real_season = c[23];
        r->foreign = c[24];
        r->work_permit = c[25];
        r->registration = c[26];
        r->windows = c[27];
        r->notes = c[28];
        r->sources = c[29];
        int *four[] = {&r->squad_non_eu, &r->squad_foreign, &r->sign_non_eu, &r->sign_foreign};
        for (int i = 0; i < 4; i++) *four[i] = ncol > NCOL ? foreign_of(c[NCOL + i]) : SEASON_RULE_NA;
        r->record = ncol == NCOL_MAX ? c[NCOL_V2] : "";
        r->form = ncol == NCOL_MAX ? c[NCOL_V2 + 1] : "";
        *why = "a bad id or season";
        if (!*r->id || r->season < SEASON_RULE_FIRST || r->season > SEASON_RULE_LAST) goto bad;
        *why = "a bad tier";
        if (r->tier == -100) goto bad;
        *why = "a bad count";
        for (int i = 0; i < 5; i++)
            if (*counts[i] == -100) goto bad;
        got++;
    }
    *why = "fewer rows than line 1 says";
    if (got != want) goto bad;
    *n = got;
    return out;
bad:
    free(out);
    return NULL;
}

static int fail(const char *path, int line, const char *what)
{
    fprintf(stderr, "recomp: rules table %s, line %d: %s. The game plays without the table.\n", path, line, what);
    drop();
    return 0;
}

/* The whole file in a block with a NUL at its end, or NULL (*why says why; "" when it is missing). */
static char *read_all(const char *path, size_t *len, const char **why)
{
    *why = "";
    FILE *f = host_fopen(path, "rb");
    if (!f) return NULL;
    char *buf = NULL;
    size_t size = 0, room = 0;
    for (;;) {
        if (size + 65536 + 1 > room) {
            room = room ? room * 2 : 1u << 20;
            if (room > MAX_BYTES) { fclose(f); free(buf); *why = "the file is too large"; return NULL; }
            char *b = realloc(buf, room);
            if (!b) { fclose(f); free(buf); *why = "no memory"; return NULL; }
            buf = b;
        }
        size_t got = fread(buf + size, 1, 65536, f);
        size += got;
        if (got < 65536) break;
    }
    int bad = ferror(f);
    fclose(f);
    if (bad) { free(buf); *why = "a read failed"; return NULL; }
    buf[size] = 0;
    *len = size;
    return buf;
}

int season_rules_load(const char *path)
{
    drop();
    size_t size;
    const char *why;
    char *buf = read_all(path, &size, &why);
    if (!buf) return *why ? fail(path, 0, why) : 0;
    text = buf;
    int lineno, n, version;
    if (!(base = parse(text, "#bosman-rules", &n, &version, &lineno, &why))) return fail(path, lineno, why);
    nbase = n;
    if (!view_base()) return fail(path, 0, "no memory");
    return nrows;
}

int season_rules_init(const char *game_dir)
{
    char path[1200];
    const char *v = getenv("RECOMP_RULES_TABLE");      /* test runs: the table of the build folder */
    if (v && *v) snprintf(path, sizeof path, "%s", v);
    else snprintf(path, sizeof path, "%s/Seasons/rules.tsv", game_dir);
    int n = season_rules_load(path);
    if (n) fprintf(stderr, "recomp: rules table: %d rows from %s\n", n, path);
    else fprintf(stderr, "recomp: rules table: none (%s)\n", path);
    return n;
}

int season_rules_count(void) { return nrows; }

const SeasonRule *season_rules_row(int i) { return i >= 0 && i < nrows ? view[i] : NULL; }

/* 1 when the ";" list holds the name. */
static int has_file(const char *list, const char *file)
{
    size_t n = strlen(file);
    for (const char *p = list; *p; ) {
        const char *e = strchr(p, ';');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len == n && !memcmp(p, file, n)) return 1;
        if (!e) break;
        p = e + 1;
    }
    return 0;
}

/* The new cups of slices 21c, 25 and 26 (season_new_cups.c, season_cups_more.c) have files of their own; their rows
 * (comp_file "new") are found by nation and comp. Moved here from season_cups_more.c (6 December 2026): the rows'
 * index named them only "new_" and the comp ("new_copa_do_nordeste"), so season_rules_find gave the subs and bench
 * kind (season_kind_subs.c) no row for new_bra_nordeste and the cup played the class's 3 and 7. */
typedef struct {
    const char *file, *nation, *comp;
} NewCupKey;

static const NewCupKey new_cup_keys[] = {
    {"new_tur_super", "Turkey", "super cup"},
    {"new_rus_super", "Russia", "super cup"},
    {"new_nor_super", "Norway", "Norwegian Super Cup"},
    {"new_rus_lge_cup", "Russia", "league cup"},
    {"new_conf_cup", "England", "Conference League Cup"},
    {"new_all_ireland", "Northern Ireland and Republic of Ireland", "All-Ireland cup"},
    /* 0.7.4 slice 25 */
    {"new_ger_super", "Germany", "Supercup"},
    {"new_bra_super", "Brazil", "Supercopa do Brasil"},
    {"new_swe_super", "Sweden", "super cup"},
    {"new_cro_super", "Croatia", "super cup"},
    {"new_den_super", "Denmark", "super cup"},
    {"new_ita_c2_super", "Italy", "Supercoppa di Lega di Seconda Divisione"},
    {"new_arg_super", "Argentina", "Supercopa Argentina"},
    {"new_arg_trofeo", "Argentina", "Trofeo de Campeones"},
    {"new_arg_intl", "Argentina", "Supercopa Internacional"},
    /* 0.7.4 slice 26 */
    {"new_arg_cup", "Argentina", "cup"},
    {"new_arg_lge_cup", "Argentina", "league cup"},
    {"new_aus_cup", "Australia", "Australia Cup"},
    {"new_bra_nordeste", "Brazil", "Copa do Nordeste"},
    {"new_bra_verde", "Brazil", "Copa Verde"},
    {"new_bra_norte", "Brazil", "Copa Norte"},
    {"new_bra_centro", "Brazil", "Copa Centro-Oeste"},
    {"new_bra_sul", "Brazil", "Copa Sul-Sudeste"},
    {"new_bra_liga", "Brazil", "Primeira Liga"},
    {"new_por_lge_cup", "Portugal", "Ta\xc3\xa7""a da Liga"},
    {"new_fin_lge_cup", "Finland", "Finnish League Cup"},
};

const char *season_rules_new_cup_file(const SeasonRule *r)
{
    if (!r || !r->comp_file || strcmp(r->comp_file, "new") || !r->nation || !r->comp) return NULL;
    for (size_t i = 0; i < sizeof new_cup_keys / sizeof new_cup_keys[0]; i++)
        if (!strcmp(r->nation, new_cup_keys[i].nation) && !strcmp(r->comp, new_cup_keys[i].comp))
            return new_cup_keys[i].file;
    return NULL;
}

/* Slice 24: a row of a new competition (comp_file "new") has the file of its def in season_comps.c: "new_" and its
 * comp in lower case with "_" for a space ("Conference League" gives new_conference_league), as
 * tests/seasons/rules_report_check.py reads it. */
static int new_file(const SeasonRule *r, const char *file)
{
    if (strcmp(r->comp_file, "new") || strncmp(file, "new_", 4) || !r->comp) return 0;
    const char *own = season_rules_new_cup_file(r);
    if (own) return !strcmp(own, file);
    const char *p = r->comp, *f = file + 4;
    for (; *p && *f; p++, f++) {
        char c = *p == ' ' ? '_' : (*p >= 'A' && *p <= 'Z') ? (char)(*p - 'A' + 'a') : *p;
        if (c != *f) return 0;
    }
    return !*p && !*f;
}

const SeasonRule *season_rules_find_scan(int season, const char *file, int n)
{
    for (int i = 0; i < nrows; i++)
        if (ROW(i).season == season && (has_file(ROW(i).comp_file, file) || new_file(view[i], file)) && n-- == 0)
            return view[i];
    return NULL;
}

/* 0.6.1: an index for season_rules_find, made at its first call after a load. The day code asks for the
 * rows of each competition many times a day, and the scan of every row with its file lists took about a
 * tenth of "Initialising Leagues" with all nations (docs/research/2026-10-29-new-game-speed.md). A key is
 * a season and a file, one of the comp_file list of a row or the new_ file of a new competition; its rows
 * are in table order, as the scan finds them. tests/seasons/test_season_rules.c compares the two. */
typedef struct {
    int season;
    char *file;                    /* NULL: a free slot */
    int *rows, n, room;
} FindKey;

static FindKey *keys;
static uint32_t key_slots;         /* a power of 2, at least twice the keys */
static int index_made;

static void drop_index(void)
{
    for (uint32_t i = 0; i < key_slots; i++) {
        free(keys[i].file);
        free(keys[i].rows);
    }
    free(keys);
    keys = NULL;
    key_slots = 0;
    index_made = 0;
}

static uint32_t key_hash(int season, const char *file, size_t len)
{
    uint32_t h = 2166136261u ^ (uint32_t)season;
    for (size_t i = 0; i < len; i++) h = (h ^ (uint8_t)file[i]) * 16777619u;
    return h;
}

static FindKey *key_slot(int season, const char *file, size_t len)
{
    for (uint32_t i = key_hash(season, file, len) & (key_slots - 1); ; i = (i + 1) & (key_slots - 1)) {
        FindKey *k = &keys[i];
        if (!k->file || (k->season == season && strlen(k->file) == len && !memcmp(k->file, file, len))) return k;
    }
}

static int key_add(int season, const char *file, size_t len, int row)
{
    FindKey *k = key_slot(season, file, len);
    if (!k->file) {
        if (!(k->file = malloc(len + 1))) return 0;
        memcpy(k->file, file, len);
        k->file[len] = 0;
        k->season = season;
    }
    if (k->n && k->rows[k->n - 1] == row) return 1;           /* the same file twice in one list */
    if (k->n == k->room) {
        int room = k->room ? 2 * k->room : 4;
        int *more = realloc(k->rows, (size_t)room * sizeof *more);
        if (!more) return 0;
        k->rows = more;
        k->room = room;
    }
    k->rows[k->n++] = row;
    return 1;
}

static int make_index(void)
{
    index_made = 1;
    uint32_t want = 0;
    for (int i = 0; i < nrows; i++) {
        want += 2;
        for (const char *p = ROW(i).comp_file; (p = strchr(p, ';')); p++) want++;
    }
    for (key_slots = 64; key_slots < 2 * (want + (uint32_t)nrows); key_slots *= 2) {}
    if (!(keys = calloc(key_slots, sizeof *keys))) { key_slots = 0; return 0; }
    for (int i = 0; i < nrows; i++) {
        const SeasonRule *r = view[i];
        for (const char *p = r->comp_file; *p; ) {
            const char *e = strchr(p, ';');
            size_t len = e ? (size_t)(e - p) : strlen(p);
            if (!key_add(r->season, p, len, i)) goto fail;
            if (!e) break;
            p = e + 1;
        }
        const char *own = season_rules_new_cup_file(r);
        if (own) {
            if (!key_add(r->season, own, strlen(own), i)) goto fail;
        } else if (!strcmp(r->comp_file, "new") && r->comp) {
            size_t len = 4;
            char *name = malloc(strlen(r->comp) + 5);
            if (!name) goto fail;
            memcpy(name, "new_", 4);
            for (const char *c = r->comp; *c; c++)
                name[len++] = *c == ' ' ? '_' : (*c >= 'A' && *c <= 'Z') ? (char)(*c - 'A' + 'a') : *c;
            int ok = key_add(r->season, name, len, i);
            free(name);
            if (!ok) goto fail;
        }
    }
    return 1;
fail:
    drop_index();
    index_made = 1;                /* out of memory: the scan */
    return 0;
}

const SeasonRule *season_rules_find(int season, const char *file, int n)
{
    if (!index_made) make_index();
    if (!keys) return season_rules_find_scan(season, file, n);
    FindKey *k = key_slot(season, file, strlen(file));
    return k->file && n >= 0 && n < k->n ? view[k->rows[n]] : NULL;
}

int season_rules_last_season(int season, const char *file)
{
    if (!last_row_season)
        for (int i = 0; i < nrows; i++)
            if (ROW(i).season > last_row_season) last_row_season = ROW(i).season;
    if (season >= SEASON_RULE_ENDED) return 0;
    for (int s = season < last_row_season ? season : last_row_season; s >= SEASON_RULE_FIRST; s--)
        if (season_rules_find(s, file, 0)) return s;
    return 0;
}

static int moved_on;

void season_rules_set_moved(int on) { moved_on = on != 0; }

int season_rules_moved(const char *file) { return moved_on && file && !strncmp(file, "ire_", 4); }

/* 1 when the real season of a row begins with the year ("2004", "2002–03 (short season)"). */
static int real_begins(const SeasonRule *r, int year)
{
    char y[8];
    snprintf(y, sizeof y, "%d", year);
    return r && r->real_season && !strncmp(r->real_season, y, 4) &&
           (r->real_season[4] < '0' || r->real_season[4] > '9');
}

const SeasonRule *season_rules_row_of(const char *file, int year)
{
    if (!file) return NULL;
    if (season_rules_moved(file)) {
        const SeasonRule *r = season_rules_find(year, file, 0);
        if (real_begins(r, year)) return r;
        for (int n = 0; (r = season_rules_find(year - 1, file, n)) != NULL; n++)
            if (real_begins(r, year)) return r;
    }
    int s = season_rules_last_season(year, file);
    return s ? season_rules_find(s, file, 0) : NULL;
}

/* ---- The format file (Bosman Editor G3, season_rules.h) ---- */

typedef struct {
    char **k;
    int n, room;
} KeyList;

static void keys_free(KeyList *l)
{
    for (int i = 0; i < l->n; i++) free(l->k[i]);
    free(l->k);
    l->k = NULL;
    l->n = l->room = 0;
}

static int keys_push(KeyList *l, const char *key, size_t len)
{
    if (l->n == l->room) {
        int room = l->room ? 2 * l->room : 64;
        char **more = realloc(l->k, (size_t)room * sizeof *more);
        if (!more) return 0;
        l->k = more;
        l->room = room;
    }
    char *c = malloc(len + 1);
    if (!c) return 0;
    memcpy(c, key, len);
    c[len] = 0;
    l->k[l->n++] = c;
    return 1;
}

static int cmp_str(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

/* Sorts the list and drops repeats, for keys_has. */
static void keys_sort(KeyList *l)
{
    if (!l->n) return;
    qsort(l->k, (size_t)l->n, sizeof *l->k, cmp_str);
    int w = 1;
    for (int i = 1; i < l->n; i++) {
        if (!strcmp(l->k[i], l->k[w - 1])) free(l->k[i]);
        else l->k[w++] = l->k[i];
    }
    l->n = w;
}

static int keys_has(const KeyList *l, const char *key)
{
    return l->n && bsearch(&key, l->k, (size_t)l->n, sizeof *l->k, cmp_str) != NULL;
}

/* The competition keys of a row: each file of its comp_file list, or for a new competition (comp_file "new") the
 * one file that season_rules_find knows it by (new_conference_league, new_bra_nordeste). "na" (nation rules) has no
 * key. 0 when out of memory. */
static int comp_keys(const SeasonRule *r, KeyList *l)
{
    if (!strcmp(r->comp_file, "na")) return 1;
    if (!strcmp(r->comp_file, "new")) {
        const char *own = season_rules_new_cup_file(r);
        if (own) return keys_push(l, own, strlen(own));
        if (!r->comp || !*r->comp) return 1;
        size_t len = 4;
        char *name = malloc(strlen(r->comp) + 5);
        if (!name) return 0;
        memcpy(name, "new_", 4);
        for (const char *c = r->comp; *c; c++)
            name[len++] = *c == ' ' ? '_' : (*c >= 'A' && *c <= 'Z') ? (char)(*c - 'A' + 'a') : *c;
        int ok = keys_push(l, name, len);
        free(name);
        return ok;
    }
    for (const char *p = r->comp_file; *p; ) {
        const char *e = strchr(p, ';');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len && !keys_push(l, p, len)) return 0;
        if (!e) break;
        p = e + 1;
    }
    return 1;
}

/* The competition of a row of the format file for the season rule: its files, sorted, joined by ';'. NULL for no
 * memory. */
static char *comp_id(const SeasonRule *r)
{
    KeyList l = {0};
    if (!comp_keys(r, &l)) { keys_free(&l); return NULL; }
    keys_sort(&l);
    size_t len = 1;
    for (int i = 0; i < l.n; i++) len += strlen(l.k[i]) + 1;
    char *id = malloc(len);
    if (id) {
        id[0] = 0;
        for (int i = 0; i < l.n; i++) {
            if (i) strcat(id, ";");
            strcat(id, l.k[i]);
        }
    }
    keys_free(&l);
    return id;
}

static const SeasonRule *id_rows;
static int cmp_id(const void *a, const void *b)
{
    return strcmp(id_rows[*(const int *)a].id, id_rows[*(const int *)b].id);
}

/* The nation rows by nation, then season, then line. */
static int cmp_nation(const void *a, const void *b)
{
    int i = *(const int *)a, j = *(const int *)b;
    int c = strcmp(id_rows[i].nation, id_rows[j].nation);
    if (c) return c;
    if (id_rows[i].season != id_rows[j].season) return id_rows[i].season < id_rows[j].season ? -1 : 1;
    return i < j ? -1 : i > j;
}

/* The fault of a nation row's foreign player values, or NULL. */
static const char *nation_values(const SeasonRule *r, char *buf, size_t room)
{
    static const char *const names[] = {"squad_non_eu", "squad_foreign", "sign_non_eu", "sign_foreign"};
    const int v[] = {r->squad_non_eu, r->squad_foreign, r->sign_non_eu, r->sign_foreign};
    for (int i = 0; i < 4; i++) {
        int max = i < 2 ? SEASON_RULE_SQUAD_MAX : SEASON_RULE_SIGN_MAX;
        if (v[i] == SEASON_RULE_KEEP || v[i] == SEASON_RULE_NONE || (v[i] >= 0 && v[i] <= max)) continue;
        snprintf(buf, room, "%s of a nation row must be keep, none or a number from 0 to %d", names[i], max);
        return buf;
    }
    return NULL;
}

int season_rules_formats_apply(const char *data, size_t len, int year, int strict, char *why, size_t room)
{
    char line_why[200];
    const char *what = NULL;
    int lineno = 0, nf = 0, kept = 0, nn = 0, version = 0, nnat = 0, nusr = 0;
    char *buf = NULL, *keep = NULL, **cid = NULL, *isnat = NULL, *isusr = NULL;
    SeasonRule *fr = NULL;
    SeasonRule **nv = NULL;
    int *order = NULL, *fseason = NULL, *nat = NULL, *usr = NULL;
    KeyList fkeys = {0}, bkeys = {0}, one = {0};
#define REFUSE(line, ...) do { lineno = (line); snprintf(line_why, sizeof line_why, __VA_ARGS__); \
        what = line_why; goto out; } while (0)
    if (year < SEASON_RULE_FIRST || year > SEASON_RULE_LAST) REFUSE(0, "the game's year %d is outside the table", year);
    if (!nbase) REFUSE(0, "the game has no rules table");
    if (!data || len > MAX_BYTES) REFUSE(0, "the file is too large");
    if (memchr(data, 0, len)) REFUSE(0, "the file holds a NUL byte");
    if (!(buf = malloc(len + 1))) REFUSE(0, "no memory");
    memcpy(buf, data, len);
    buf[len] = 0;
    {
        const char *pw;
        if (!(fr = parse(buf, SEASON_FORMATS_MAGIC, &nf, &version, &lineno, &pw))) REFUSE(lineno, "%s", pw);
    }
    /* Each id once. */
    if (nf > 1) {
        if (!(order = malloc((size_t)nf * sizeof *order))) REFUSE(0, "no memory");
        for (int i = 0; i < nf; i++) order[i] = i;
        id_rows = fr;
        qsort(order, (size_t)nf, sizeof *order, cmp_id);
        id_rows = NULL;
        /* As the tool's reader (make_format_table.py file_rows): the first line whose id an earlier line holds, the
         * second line of each id's run in line order. */
        int dup = -1;
        for (int i = 0, k; i < nf; i = k) {
            int first = order[i], second = -1;
            for (k = i + 1; k < nf && !strcmp(fr[order[k]].id, fr[first].id); k++) {
                int x = order[k];
                if (x < first) second = first, first = x;
                else if (second < 0 || x < second) second = x;
            }
            if (second >= 0 && (dup < 0 || second < dup)) dup = second;
        }
        if (dup >= 0) REFUSE(3 + dup, "the id %s is in two rows", fr[dup].id);
    }
    /* The keys of the table, then each row's competition: a key of the table. A new competition is named by its key
     * (new_tur_super) and takes the nation and comp of the table's rows, so every reader finds it as a table row. */
    for (int i = 0; i < nbase; i++)
        if (!comp_keys(&base[i], &bkeys)) REFUSE(0, "no memory");
    keys_sort(&bkeys);
    if (!(keep = calloc((size_t)nf + 1, 1)) || !(cid = calloc((size_t)nf + 1, sizeof *cid)) ||
        !(isnat = calloc((size_t)nf + 1, 1)) || !(isusr = calloc((size_t)nf + 1, 1)))
        REFUSE(0, "no memory");
    /* Version 2 (G5) first, in the order of the tool's reader (make_format_table.py file_rows): each row's foreign
     * player values in line order, then one nation row of a nation in a season. A nation row gives the nation's
     * foreign player rules. Its competition key is "na:" and the nation, for the seasons below; it is no row of the
     * view. */
    for (int i = 0; i < nf; i++) {
        SeasonRule *r = &fr[i];
        /* Version 3 (G6-2): a row of a created competition names a key user_...; record and form belong to it alone. A
         * file of an earlier version has no such row: its user_ key is a competition that the table lacks (below). */
        isusr[i] = version >= 3 && season_rules_user_file(r->comp_file);
        if (version >= 3 && !isusr[i] && (*r->record || *r->form))
            REFUSE(3 + i, "record and form are empty in a row of a built-in competition and in a nation row");
        if (!strcmp(r->comp_file, "na")) {
            char vb[120];
            const char *bad;
            if (version < 2)
                REFUSE(3 + i, "comp_file na (the rules of a nation) needs a format file of version 2");
            if (strcmp(r->comp, SEASON_NATION_RULES_COMP))
                REFUSE(3 + i, "a row of comp_file na must be a nation rules row (comp \"%s\")", SEASON_NATION_RULES_COMP);
            if (!*r->nation) REFUSE(3 + i, "the nation row names no nation");
            if ((bad = nation_values(r, vb, sizeof vb))) REFUSE(3 + i, "%s", bad);
            isnat[i] = 1;
        } else if (r->squad_non_eu != SEASON_RULE_NA || r->squad_foreign != SEASON_RULE_NA ||
                   r->sign_non_eu != SEASON_RULE_NA || r->sign_foreign != SEASON_RULE_NA) {
            REFUSE(3 + i, "a competition row holds na in squad_non_eu, squad_foreign, sign_non_eu and sign_foreign: "
                          "a foreign player rule goes in the nation's row (comp_file na)");
        }
    }
    for (int i = 0; i < nf; i++)
        for (int j = 0; isnat[i] && j < i; j++)
            if (isnat[j] && fr[j].season == fr[i].season && !strcmp(fr[j].nation, fr[i].nation))
                REFUSE(3 + i, "two nation rows of %s in %d", fr[i].nation, fr[i].season);
    for (int i = 0; i < nf; i++) {
        SeasonRule *r = &fr[i];
        keep[i] = 1;
        if (isnat[i]) {
            size_t nl = strlen(r->nation);
            if (!(cid[i] = malloc(nl + 4))) REFUSE(0, "no memory");
            memcpy(cid[i], "na:", 3);
            memcpy(cid[i] + 3, r->nation, nl + 1);
            continue;
        }
        if (isusr[i]) {
            /* A created competition (G6-2): no row of the table. The format check checks its key and its rows. */
            if (!(cid[i] = comp_id(r))) REFUSE(0, "no memory");
            continue;
        }
        if (!strcmp(r->comp_file, "new"))
            REFUSE(3 + i, "comp_file new: name a new competition by its key, such as new_conference_league");
        keys_free(&one);
        if (!comp_keys(r, &one)) REFUSE(0, "no memory");
        if (!one.n) REFUSE(3 + i, "the row names no competition");
        int unknown = -1, news = 0;
        for (int k = 0; k < one.n; k++) {
            if (!keys_has(&bkeys, one.k[k])) unknown = k;
            news += !strncmp(one.k[k], "new_", 4);
        }
        if (unknown >= 0) {
            if (strict) REFUSE(3 + i, "the rules table has no competition %s", one.k[unknown]);
            keep[i] = 0;           /* a save: the row of a competition that this table lacks is left out */
            continue;
        }
        if (news && one.n > 1) REFUSE(3 + i, "a new competition must be the only file of its row");
        if (news) {
            const SeasonRule *b = NULL;
            KeyList bk = {0};
            for (int j = 0; j < nbase && !b; j++) {
                if (strcmp(base[j].comp_file, "new")) continue;
                keys_free(&bk);
                if (!comp_keys(&base[j], &bk)) REFUSE(0, "no memory");
                if (bk.n == 1 && !strcmp(bk.k[0], one.k[0])) b = &base[j];
            }
            keys_free(&bk);
            if (!b) REFUSE(3 + i, "the rules table has no competition %s", one.k[0]);
            r->comp_file = "new";
            r->nation = b->nation;
            r->comp = b->comp;
        }
        for (int k = 0; k < one.n; k++)
            if (!keys_push(&fkeys, one.k[k], strlen(one.k[k]))) REFUSE(0, "no memory");
        if (!(cid[i] = comp_id(r))) REFUSE(0, "no memory");
    }
    keys_sort(&fkeys);
    /* A row of the table from the year on that the file replaces holds only competitions of the file: else a
     * competition that the file does not name would lose its row. A save's file is not checked so (a later table may
     * join two files in one row); the other file then plays its last row before the year. */
    for (int i = 0; strict && i < nbase; i++) {
        if (base[i].season < year) continue;
        keys_free(&one);
        if (!comp_keys(&base[i], &one)) REFUSE(0, "no memory");
        int hit = 0, miss = -1;
        for (int k = 0; k < one.n; k++) {
            if (keys_has(&fkeys, one.k[k])) hit = 1;
            else miss = k;
        }
        if (hit && miss >= 0)
            REFUSE(0, "the rules table row %s also holds %s, which the file does not name", base[i].id, one.k[miss]);
    }
    /* The seasons: a row before the year counts from the year when it is the latest of its competition at or
     * before the year; an earlier one is left out. */
    for (int i = 0; i < nf; i++) {
        if (!keep[i] || fr[i].season >= year) continue;
        for (int j = 0; j < nf && keep[i]; j++)
            if (j != i && cid[j] && !strcmp(cid[i], cid[j]) && fr[j].season > fr[i].season && fr[j].season <= year)
                keep[i] = 0;
    }
    /* The season of the table's row in force at the year for each file: the build-time structure follows it. */
    if (fkeys.n && !(fseason = calloc((size_t)fkeys.n, sizeof *fseason))) REFUSE(0, "no memory");
    for (int i = 0; i < nbase; i++) {
        if (base[i].season > year) continue;
        keys_free(&one);
        if (!comp_keys(&base[i], &one)) REFUSE(0, "no memory");
        for (int k = 0; k < one.n; k++) {
            char **hit = fkeys.n ? bsearch(&one.k[k], fkeys.k, (size_t)fkeys.n, sizeof *fkeys.k, cmp_str) : NULL;
            if (hit && base[i].season > fseason[hit - fkeys.k]) fseason[hit - fkeys.k] = base[i].season;
        }
    }
    for (int i = 0; i < nf; i++) kept += keep[i];
    if (!(nv = malloc(((size_t)nbase + (size_t)nf + 1) * sizeof *nv))) REFUSE(0, "no memory");
    if (!(nat = malloc(((size_t)nf + 1) * sizeof *nat)) || !(usr = malloc(((size_t)nf + 1) * sizeof *usr)))
        REFUSE(0, "no memory");
    for (int i = 0; i < nbase; i++) {
        int replaced = 0;
        if (base[i].season >= year) {
            keys_free(&one);
            if (!comp_keys(&base[i], &one)) REFUSE(0, "no memory");
            for (int k = 0; k < one.n && !replaced; k++) replaced = keys_has(&fkeys, one.k[k]);
        }
        if (!replaced) nv[nn++] = &base[i];
    }
    for (int i = 0; i < nf; i++) {
        if (!keep[i]) continue;
        if (fr[i].season < year) fr[i].season = year;
        if (isnat[i]) nat[nnat++] = i;
        else if (isusr[i]) usr[nusr++] = i;
        else nv[nn++] = &fr[i];
    }
    id_rows = fr;
    if (nnat > 1) qsort(nat, (size_t)nnat, sizeof *nat, cmp_nation);
    id_rows = NULL;
    /* The new view. */
    drop_index();
    drop_formats();
    free(view);
    view = nv;
    nrows = nn;
    nv = NULL;
    ftext = buf;
    frows = fr;
    buf = NULL;
    fr = NULL;
    nfrows = nf;
    fyear = year;
    fversion = version;
    fcounts = keep;
    keep = NULL;
    fnation = nat;
    nfnation = nnat;
    nat = NULL;
    fuser = usr;
    nfuser = nusr;
    usr = NULL;
    fkey = fkeys.k;
    nfkeys = fkeys.n;
    fkey_season = fseason;
    fkeys.k = NULL;
    fkeys.n = fkeys.room = 0;
    fseason = NULL;
    last_row_season = 0;
    generation++;
out:
#undef REFUSE
    if (cid)
        for (int i = 0; i < nf; i++) free(cid[i]);
    free(cid);
    free(keep);
    free(isnat);
    free(isusr);
    free(nat);
    free(usr);
    free(fseason);
    keys_free(&fkeys);
    keys_free(&bkeys);
    keys_free(&one);
    free(order);
    free(nv);
    free(fr);
    free(buf);
    if (what) {
        if (why && room) {
            if (lineno) snprintf(why, room, "line %d: %s", lineno, what);
            else snprintf(why, room, "%s", what);
        }
        return -1;
    }
    if (why && room) *why = 0;
    return kept;
}

void season_rules_formats_clear(void)
{
    if (!ftext) return;
    drop_formats();
    if (!view_base()) fprintf(stderr, "recomp: rules table: no memory, the game plays without the table.\n");
}

int season_rules_formats_on(void) { return ftext != NULL; }
int season_rules_formats_year(void) { return fyear; }
int season_rules_formats_version(void) { return fversion; }

const SeasonRule *season_rules_formats_nation_row(const char *nation, int n)
{
    if (!nation || n < 0) return NULL;
    /* fnation is sorted by nation (cmp_nation): find the nation's first row, then step n rows. */
    int lo = 0, hi = nfnation;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (strcmp(frows[fnation[mid]].nation, nation) < 0) lo = mid + 1;
        else hi = mid;
    }
    if (lo + n < nfnation && !strcmp(frows[fnation[lo + n]].nation, nation)) return &frows[fnation[lo + n]];
    return NULL;
}
int season_rules_generation(void) { return generation; }

int season_rules_user_file(const char *comp_file)
{
    size_t n = strlen(SEASON_USER_PREFIX);
    for (const char *p = comp_file; p && *p; ) {
        if (!strncmp(p, SEASON_USER_PREFIX, n)) return 1;
        const char *e = strchr(p, ';');
        if (!e) break;
        p = e + 1;
    }
    return 0;
}

int season_rules_formats_user_rows(void) { return frows ? nfuser : 0; }

const SeasonRule *season_rules_formats_user_row(int i)
{
    return frows && i >= 0 && i < nfuser ? &frows[fuser[i]] : NULL;
}

int season_rules_nation_top_tier(const char *nation, int from, int to)
{
    int top = -1, rules = 0;
    for (int i = 0; nation && i < nbase; i++) {
        const SeasonRule *b = &base[i];
        /* a nation rules row, whatever its comp_file (spain_rules, usa_rules and five more have their own) */
        if (!strcmp(b->comp, "nation rules") && !strcmp(b->nation, nation)) rules = 1;
        if (b->tier < 0 || strcmp(b->nation, nation) || !strcmp(b->comp_file, "na") || !strcmp(b->comp_file, "new"))
            continue;
        if (top < 0) top = 0;
        if (b->season > to) continue;
        int in_force = b->season >= from;
        if (!in_force) {               /* in force at `from` when no later row of its comp_file is at or before it */
            in_force = 1;
            for (int j = 0; j < nbase && in_force; j++)
                if (base[j].season > b->season && base[j].season <= from && !strcmp(base[j].comp_file, b->comp_file))
                    in_force = 0;
        }
        if (in_force && b->tier > top) top = b->tier;
    }
    return rules ? top : -1;    /* a confederation (UEFA, CONCACAF) has numbered competitions but no nation rules */
}

int season_rules_is_format_row(const SeasonRule *r) { return r && frows && r >= frows && r < frows + nfrows; }

int season_rules_formats_has(const char *file)
{
    return nfkeys && file && bsearch(&file, fkey, (size_t)nfkeys, sizeof *fkey, cmp_str) != NULL;
}

int season_rules_structure_season(const char *file, int season)
{
    if (!nfkeys || !file || season < fyear) return season;
    char **hit = bsearch(&file, fkey, (size_t)nfkeys, sizeof *fkey, cmp_str);
    return hit && fkey_season[hit - fkey] ? fkey_season[hit - fkey] : season;
}

int season_rules_formats_file_rows(void) { return frows ? nfrows : 0; }

const SeasonRule *season_rules_formats_file_row(int i, int *line, int *counts)
{
    if (!frows || i < 0 || i >= nfrows) return NULL;
    if (line) *line = 3 + i;
    if (counts) *counts = fcounts && fcounts[i];
    return &frows[i];
}

const SeasonRule *season_rules_table_row(const char *file, int season, int n)
{
    int best = 0;
    for (int i = 0; file && i < nbase; i++)
        if (base[i].season <= season && base[i].season > best && strcmp(base[i].comp_file, "new") &&
            has_file(base[i].comp_file, file))
            best = base[i].season;
    const SeasonRule *got = NULL;
    for (int i = 0; best && i < nbase; i++)
        if (base[i].season == best && strcmp(base[i].comp_file, "new") && has_file(base[i].comp_file, file)) {
            got = &base[i];
            if (n-- <= 0) break;
        }
    return got;
}
