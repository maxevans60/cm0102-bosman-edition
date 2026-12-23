/* Test of the rules table reader (0.6.0 slice 12, src/recomp_rt/win/season_rules.c).
 *
 * Usage: season_rules_test <rules.tsv made by tools/seasons/make_rules.py> <scratch folder>
 * ctest makes the table first (test season_rules_table). The checks: the row count against the count line
 * and the lines of the file, the values of known rows, the lookup by season and file (also for a row with
 * two files), a file with Windows line ends, the limits of a season and a count, and that a damaged or
 * missing file gives an empty table. */
#include "season_rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

static void write_file(const char *path, const char *text)
{
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(2); }
    fputs(text, f);
    fclose(f);
}


/* The line of the table whose id is id, without its end, in a block that the caller frees. */
static char *line_of(const char *path, const char *id)
{
    static char buf[65536];
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    size_t n = strlen(id);
    char *got = NULL;
    while (fgets(buf, sizeof buf, f))
        if (!strncmp(buf, id, n) && buf[n] == '\t') {
            buf[strcspn(buf, "\r\n")] = 0;
            got = strdup(buf);
            break;
        }
    fclose(f);
    return got;
}

/* The line with field col (from 0) set to value, appended to out with its end. */
static void put_row(char *out, size_t room, const char *line, int col, const char *value, int col2, const char *value2,
                    int col3, const char *value3)
{
    size_t len = strlen(out);
    int c = 0;
    for (const char *p = line; ; p++) {
        const char *e = strchr(p, '\t');
        size_t fl = e ? (size_t)(e - p) : strlen(p);
        const char *v = c == col ? value : c == col2 ? value2 : c == col3 ? value3 : NULL;
        len += (size_t)snprintf(out + len, room - len, "%s%.*s", c ? "\t" : "", (int)(v ? strlen(v) : fl), v ? v : p);
        c++;
        if (!e) break;
        p = e;
    }
    snprintf(out + len, room - len, "\n");
}

/* A format file: the header with the row count and the columns line of the table, then the rows. */
static void format_text(char *out, size_t room, const char *columns, int rows, const char *body)
{
    snprintf(out, room, "#bosman-formats\t1\t%d\n%s%s", rows, columns, body);
}

/* The format file checks (Bosman Editor G3, season_rules.h). The table of path is loaded. */
static void format_checks(const char *path, int n)
{
    static char columns[8192], body[65536], text[70000], why[256];
    FILE *f = fopen(path, "rb");
    if (!f || !fgets(columns, sizeof columns, f) || !fgets(columns, sizeof columns, f)) { failures++; return; }
    fclose(f);
    char *eng03 = line_of(path, "eng-48"), *eng05 = line_of(path, "eng-68");
    CHECK(eng03 && eng05, "rows eng-48 and eng-68");
    if (!eng03 || !eng05) return;
    const int ID = 0, SEASON = 1, NATION = 2, FILE_ = 3, CLUBS = 7, BENCH = 11;
    int base_eng = 0;
    for (int y = 2003; y <= SEASON_RULE_LAST; y++) base_eng += season_rules_find(y, "eng_prm", 0) != NULL;

    /* A row of 2003 with 22 clubs, from 2003: the table's rows of eng_prm from 2003 make way for it. */
    body[0] = 0;
    put_row(body, sizeof body, eng03, ID, "f-1", CLUBS, "22", -1, NULL);
    format_text(text, sizeof text, columns, 1, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2003, 1, why, sizeof why) == 1 && !why[0], "apply: %s", why);
    const SeasonRule *r = season_rules_find(2003, "eng_prm", 0);
    CHECK(r && !strcmp(r->id, "f-1") && r->clubs == 22 && r->season == 2003, "2003 eng_prm is %s", r ? r->id : "none");
    CHECK(!season_rules_find(2003, "eng_prm", 1) && !season_rules_find(2004, "eng_prm", 0), "no table row of eng_prm");
    CHECK(season_rules_last_season(2010, "eng_prm") == 2003 && season_rules_last_season(2301, "eng_prm") == 2003,
          "after the file row: 2003");
    r = season_rules_row_of("eng_prm", 2012);
    CHECK(r && r->clubs == 22, "row of 2012: %s", r ? r->id : "none");
    r = season_rules_find(2002, "eng_prm", 0);
    CHECK(r && !strcmp(r->id, "eng-38"), "2002 stays the table's");
    r = season_rules_find(2005, "sco_prm", 0);
    CHECK(r && !strcmp(r->id, "sco-34"), "another competition stays");
    CHECK(season_rules_count() == n - base_eng + 1, "count %d, want %d", season_rules_count(), n - base_eng + 1);
    CHECK(season_rules_formats_on() && season_rules_formats_year() == 2003, "on, 2003");
    int wrong = 0;
    for (int y = 2000; y <= 2030; y++)
        for (int k = 0; k < 3; k++) {
            const char *files[] = {"eng_prm", "sco_prm", "new_bra_nordeste", "wc_oceania_league"};
            for (int i = 0; i < 4; i++) wrong += season_rules_find(y, files[i], k) != season_rules_find_scan(y, files[i], k);
        }
    CHECK(!wrong, "index and scan differ %d times", wrong);

    /* A refused file keeps the file that counts. */
    format_text(text, sizeof text, columns, 2, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2003, 1, why, sizeof why) == -1 && strstr(why, "fewer rows"),
          "a wrong count: %s", why);
    r = season_rules_find(2003, "eng_prm", 0);
    CHECK(r && r->clubs == 22 && season_rules_count() == n - base_eng + 1, "the file still counts");

    /* Clear: the table alone. */
    season_rules_formats_clear();
    r = season_rules_find(2004, "eng_prm", 0);
    CHECK(r && !strcmp(r->id, "eng-58") && season_rules_count() == n && !season_rules_formats_on(), "cleared");

    /* Rows before the start year: the latest at or before it counts from it. */
    body[0] = 0;
    put_row(body, sizeof body, eng03, ID, "f-a", SEASON, "2001", CLUBS, "18");
    put_row(body, sizeof body, eng03, ID, "f-b", SEASON, "2002", CLUBS, "22");
    format_text(text, sizeof text, columns, 2, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2004, 1, why, sizeof why) == 1, "two rows before: %s", why);
    r = season_rules_find(2004, "eng_prm", 0);
    CHECK(r && !strcmp(r->id, "f-b") && r->season == 2004, "2004 is %s", r ? r->id : "none");
    r = season_rules_find(2003, "eng_prm", 0);
    CHECK(r && !strcmp(r->id, "eng-48"), "2003 stays the table's");

    /* A row after the start year counts from its own season. */
    body[0] = 0;
    put_row(body, sizeof body, eng03, ID, "f-c", CLUBS, "22", -1, NULL);
    put_row(body, sizeof body, eng03, ID, "f-d", SEASON, "2006", CLUBS, "24");
    format_text(text, sizeof text, columns, 2, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2003, 1, why, sizeof why) == 2, "two rows: %s", why);
    CHECK(season_rules_row_of("eng_prm", 2005) && season_rules_row_of("eng_prm", 2005)->clubs == 22 &&
          season_rules_row_of("eng_prm", 2006)->clubs == 24 && season_rules_row_of("eng_prm", 2040)->clubs == 24,
          "22 to 2005, 24 from 2006");

    /* Windows line ends. */
    body[0] = 0;
    put_row(body, sizeof body, eng05, ID, "f-e", CLUBS, "18", -1, NULL);
    format_text(text, sizeof text, columns, 1, body);
    static char crlf[140000];
    size_t m = 0;
    for (const char *p = text; *p; p++) {
        if (*p == '\n') crlf[m++] = '\r';
        crlf[m++] = *p;
    }
    crlf[m] = 0;
    CHECK(season_rules_formats_apply(crlf, m, 2005, 1, why, sizeof why) == 1, "Windows line ends: %s", why);
    r = season_rules_find(2005, "eng_prm", 0);
    CHECK(r && r->clubs == 18 && !strchr(r->sources, '\r'), "Windows line ends: the row");

    /* A new competition by its nation and comp. */
    r = season_rules_find(2012, "new_bra_nordeste", 0);
    char *nord = r ? line_of(path, r->id) : NULL;
    CHECK(nord != NULL, "a Copa do Nordeste row");
    if (nord) {
        body[0] = 0;
        put_row(body, sizeof body, nord, ID, "f-n", BENCH, "9", FILE_, "new");
        format_text(text, sizeof text, columns, 1, body);
        CHECK(season_rules_formats_apply(text, strlen(text), 2012, 1, why, sizeof why) == -1 && strstr(why, "by its key"),
              "comp_file new: %s", why);
        body[0] = 0;
        put_row(body, sizeof body, nord, ID, "f-n", BENCH, "9", FILE_, "new_bra_nordeste");
        format_text(text, sizeof text, columns, 1, body);
        CHECK(season_rules_formats_apply(text, strlen(text), 2012, 1, why, sizeof why) == 1, "new cup: %s", why);
        r = season_rules_find(2015, "new_bra_nordeste", 0);
        CHECK(!r && season_rules_row_of("new_bra_nordeste", 2015)->bench == 9, "new cup from 2012");
        r = season_rules_row_of("new_bra_nordeste", 2015);
        CHECK(r && !strcmp(r->comp_file, "new") && !strcmp(r->nation, "Brazil") && !strcmp(r->comp, "Copa do Nordeste")
              && season_rules_is_format_row(r), "the new cup row reads as a table row");
        r = season_rules_find(2015, "new_bra_verde", 0);
        CHECK(r != NULL, "the other new cups stay");
        free(nord);
    }

    /* Refusals: the table is unchanged. */
    season_rules_formats_clear();
    struct { const char *what; int col, col2; const char *value, *value2; int rows; const char *magic, *want; } bad[] = {
        {"the magic of the rules table", ID, -1, "f-x", NULL, 1, "#bosman-rules", "version 1, 2 or 3"},
        {"comp_file na", FILE_, -1, "na", NULL, 1, NULL, "comp_file na"},
        {"no such competition", FILE_, -1, "xyz_prm", NULL, 1, NULL, "no competition xyz_prm"},
        {"a bad count", CLUBS, -1, "twenty", NULL, 1, NULL, "a bad count"},
        {"a bad season", SEASON, -1, "2100", NULL, 1, NULL, "season"},
        {"one file of a two-file row", FILE_, NATION, "wc_oceania_league", "Oceania", 1, NULL, "also holds"},
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        body[0] = 0;
        put_row(body, sizeof body, eng03, bad[i].col, bad[i].value, bad[i].col2, bad[i].value2, ID == bad[i].col ? -1 : ID, "f-x");
        if (bad[i].magic) snprintf(text, sizeof text, "%s\t1\t1\n%s%s", bad[i].magic, columns, body);
        else format_text(text, sizeof text, columns, bad[i].rows, body);
        int got = season_rules_formats_apply(text, strlen(text), 2003, 1, why, sizeof why);
        CHECK(got == -1 && strstr(why, bad[i].want) && !season_rules_formats_on() && season_rules_count() == n,
              "%s: %d, %s", bad[i].what, got, why);
    }
    body[0] = 0;
    put_row(body, sizeof body, eng03, ID, "f-x", -1, NULL, -1, NULL);
    put_row(body, sizeof body, eng05, ID, "f-x", -1, NULL, -1, NULL);
    format_text(text, sizeof text, columns, 2, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2003, 1, why, sizeof why) == -1 && strstr(why, "line 4") &&
          strstr(why, "two rows"), "an id twice: %s", why);
    CHECK(season_rules_formats_apply("#bosman-formats\t1\t0\nid\n", 23, 2003, 1, why, sizeof why) == -1, "bad columns");
    CHECK(season_rules_formats_apply("x\0y", 3, 2003, 1, why, sizeof why) == -1 && strstr(why, "NUL"), "a NUL byte");
    /* Both files of the two-file row. */
    r = season_rules_find(2003, "wc_europe_league", 0);
    for (int k = 0; r && !strchr(r->comp_file, ';'); k++) r = season_rules_find(2003, "wc_europe_league", k + 1);
    char *two = r ? line_of(path, r->id) : NULL;
    CHECK(two != NULL, "the two-file row");
    if (two) {
        body[0] = 0;
        put_row(body, sizeof body, two, ID, "f-w", -1, NULL, -1, NULL);
        format_text(text, sizeof text, columns, 1, body);
        CHECK(season_rules_formats_apply(text, strlen(text), 2003, 1, why, sizeof why) == 1, "two-file row: %s", why);
        free(two);
    }
    /* The structure season: a league of the file keeps the build-time structure of its row at the start year. */
    body[0] = 0;
    put_row(body, sizeof body, eng03, ID, "f-s", CLUBS, "22", -1, NULL);
    format_text(text, sizeof text, columns, 1, body);
    int gen = season_rules_generation();
    CHECK(season_rules_formats_apply(text, strlen(text), 2003, 1, why, sizeof why) == 1, "structure: %s", why);
    CHECK(season_rules_generation() != gen, "the generation changes at an apply");
    CHECK(season_rules_structure_season("eng_prm", 2010) == 2003 && season_rules_structure_season("eng_prm", 2003) == 2003
          && season_rules_structure_season("eng_prm", 2002) == 2002 && season_rules_structure_season("sco_prm", 2010) == 2010,
          "structure seasons");
    gen = season_rules_generation();
    season_rules_formats_clear();
    CHECK(season_rules_generation() != gen && season_rules_structure_season("eng_prm", 2010) == 2010, "clear");
    /* A save's file (strict 0): a row of a competition that the table lacks is left out, and a table row of two files
     * does not refuse it. */
    body[0] = 0;
    put_row(body, sizeof body, eng03, ID, "f-k", CLUBS, "22", -1, NULL);
    put_row(body, sizeof body, eng03, ID, "f-u", FILE_, "xyz_prm", -1, NULL);
    put_row(body, sizeof body, eng03, ID, "f-o", FILE_, "wc_oceania_league", NATION, "Oceania");
    format_text(text, sizeof text, columns, 3, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2003, 1, why, sizeof why) == -1, "strict refuses it");
    CHECK(season_rules_formats_apply(text, strlen(text), 2003, 0, why, sizeof why) == 2 &&
          season_rules_row_of("eng_prm", 2005)->clubs == 22, "a save's file: %s", why);
    season_rules_formats_clear();
    /* Line 1 exactly. */
    static const char *const heads[] = {"#bosman-formats\t1\t1 x\n", "#bosman-formats\t1\t1\t\n", "#bosman-formats 1\t1\n",
                                        "#bosman-formats\t1\t+1\n", "\xef\xbb\xbf#bosman-formats\t1\t1\n"};
    for (size_t i = 0; i < sizeof heads / sizeof heads[0]; i++) {
        body[0] = 0;
        put_row(body, sizeof body, eng03, ID, "f-h", -1, NULL, -1, NULL);
        snprintf(text, sizeof text, "%s%s%s", heads[i], columns, body);
        CHECK(season_rules_formats_apply(text, strlen(text), 2003, 1, why, sizeof why) == -1 && strstr(why, "line 1"),
              "header %zu: %s", i, why);
    }

    /* A file of no rows changes nothing. */
    format_text(text, sizeof text, columns, 0, "");
    CHECK(season_rules_formats_apply(text, strlen(text), 2003, 1, why, sizeof why) == 0 && season_rules_count() == n,
          "no rows: %s", why);
    for (int i = 0; i < n && i < 50; i++) CHECK(season_rules_row(i) && season_rules_row(i)->id, "row %d", i);
    season_rules_formats_clear();
    CHECK(season_rules_count() == n && !season_rules_formats_on(), "cleared at the end");
    free(eng03);
    free(eng05);
}

/* The id of the table's nation row (comp_file na, comp "nation rules") of the nation and season, or NULL. */
static const char *nation_row_id(const char *nation, int season)
{
    for (int i = 0; i < season_rules_count(); i++) {
        const SeasonRule *r = season_rules_row(i);
        if (r->season == season && !strcmp(r->comp_file, "na") && !strcmp(r->comp, "nation rules") &&
            !strcmp(r->nation, nation))
            return r->id;
    }
    return NULL;
}

/* A row of version 2: the line with up to two fields set, and the four foreign player columns. */
static void put_row2(char *out, size_t room, const char *line, int col, const char *value, int col2, const char *value2,
                     const char *foreign4)
{
    size_t len = strlen(out);
    put_row(out, room, line, col, value, col2, value2, -1, NULL);
    size_t end = strlen(out);
    if (end > len && out[end - 1] == '\n') out[end - 1] = 0;
    snprintf(out + strlen(out), room - strlen(out), "\t%s\n", foreign4);
}

/* The format file of version 2 (Bosman Editor G5): the four foreign player columns, and the nation rows. */
static void format_v2_checks(const char *path, int n)
{
    static char columns[8192], columns2[8300], body[65536], text[70000], why[256];
    FILE *f = fopen(path, "rb");
    if (!f || !fgets(columns, sizeof columns, f) || !fgets(columns, sizeof columns, f)) { failures++; return; }
    fclose(f);
    snprintf(columns2, sizeof columns2, "%.*s\tsquad_non_eu\tsquad_foreign\tsign_non_eu\tsign_foreign\n",
             (int)strcspn(columns, "\r\n"), columns);
    const int ID = 0, SEASON = 1, NATION = 2, CLUBS = 7;
    const char *eng_id = nation_row_id("England", 2005), *ger_id = nation_row_id("Germany", 2005);
    char *eng03 = line_of(path, "eng-48"), *nat = eng_id ? line_of(path, eng_id) : NULL;
    char *ger = ger_id ? line_of(path, ger_id) : NULL;
    CHECK(eng03 && nat && ger, "rows eng-48 and the nation rows of England and Germany 2005");
    if (!eng03 || !nat || !ger) return;
    CHECK(season_rules_find(2003, "eng_prm", 0)->squad_non_eu == SEASON_RULE_NA, "a table row has no foreign rule");

    /* A competition row (na in the four columns) and a nation row of England. */
    body[0] = 0;
    put_row2(body, sizeof body, eng03, ID, "f-1", CLUBS, "18", "na\tna\tna\tna");
    put_row2(body, sizeof body, nat, ID, "f-n", -1, NULL, "1\tkeep\tnone\t7");
    snprintf(text, sizeof text, "#bosman-formats\t2\t2\n%s%s", columns2, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2005, 1, why, sizeof why) == 2 && !why[0], "v2: %s", why);
    const SeasonRule *r = season_rules_row_of("eng_prm", 2006);
    CHECK(r && r->clubs == 18 && r->squad_non_eu == SEASON_RULE_NA, "the competition row counts");
    int view_nation = 0;
    for (int i = 0; i < season_rules_count(); i++) view_nation += season_rules_is_format_row(season_rules_row(i)) &&
                                                                   !strcmp(season_rules_row(i)->comp_file, "na");
    CHECK(!view_nation, "no nation row of the file in the view");
    CHECK(season_rules_formats_version() == 2, "version %d", season_rules_formats_version());
    r = season_rules_formats_nation_row("England", 0);
    CHECK(r && !strcmp(r->id, "f-n") && r->season == 2005 && r->squad_non_eu == 1 && r->squad_foreign == SEASON_RULE_KEEP &&
          r->sign_non_eu == SEASON_RULE_NONE && r->sign_foreign == 7, "the nation row of England");
    CHECK(!season_rules_formats_nation_row("England", 1) && !season_rules_formats_nation_row("Germany", 0),
          "one nation row");
    int line = 0, counts = 0;
    CHECK(season_rules_formats_file_row(1, &line, &counts) && line == 4 && counts == 1, "the nation row counts");
    CHECK(season_rules_find(2010, "na", 0) != NULL, "the table's nation rows stay in the view");

    /* Nation rows before the year: the latest at or before it counts from it; rows of two nations. */
    body[0] = 0;
    put_row2(body, sizeof body, nat, ID, "f-a", SEASON, "2001", "2\tkeep\tkeep\tkeep");
    put_row2(body, sizeof body, nat, ID, "f-b", SEASON, "2003", "3\tkeep\tkeep\tkeep");
    put_row2(body, sizeof body, nat, ID, "f-c", SEASON, "2008", "4\tkeep\tkeep\tkeep");
    put_row2(body, sizeof body, ger, ID, "f-g", -1, NULL, "keep\tkeep\tkeep\tkeep");
    snprintf(text, sizeof text, "#bosman-formats\t2\t4\n%s%s", columns2, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2005, 1, why, sizeof why) == 3, "nation rows: %s", why);
    r = season_rules_formats_nation_row("England", 0);
    const SeasonRule *r2 = season_rules_formats_nation_row("England", 1);
    CHECK(r && r2 && !strcmp(r->id, "f-b") && r->season == 2005 && !strcmp(r2->id, "f-c") && r2->season == 2008 &&
          !season_rules_formats_nation_row("England", 2), "England: f-b from 2005, f-c from 2008");
    CHECK(season_rules_formats_file_row(0, NULL, &counts) && !counts, "f-a does not count");
    r = season_rules_formats_nation_row("Germany", 0);
    CHECK(r && !strcmp(r->id, "f-g"), "Germany");
    /* A save's file reads the same rows. */
    CHECK(season_rules_formats_apply(text, strlen(text), 2005, 0, why, sizeof why) == 3, "nation rows, save: %s", why);

    /* Version 1 stays: 30 columns, and a nation row refused. */
    body[0] = 0;
    put_row(body, sizeof body, eng03, ID, "f-1", CLUBS, "18", -1, NULL);
    snprintf(text, sizeof text, "#bosman-formats\t1\t1\n%s%s", columns, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2005, 1, why, sizeof why) == 1 &&
          season_rules_formats_version() == 1, "v1: %s", why);
    body[0] = 0;
    put_row(body, sizeof body, nat, ID, "f-n", -1, NULL, -1, NULL);
    snprintf(text, sizeof text, "#bosman-formats\t1\t1\n%s%s", columns, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2005, 1, why, sizeof why) == -1 && strstr(why, "comp_file na") &&
          strstr(why, "version 2"), "v1 nation row: %s", why);
    season_rules_formats_clear();

    /* Refusals of version 2. */
    struct { const char *what, *version, *cols, *foreign4; const char *row; int col; const char *value, *want; } bad[] = {
        {"v1 columns in v2", "2", columns, NULL, eng03, -1, NULL, "columns"},
        {"v2 columns in v1", "1", columns2, "na\tna\tna\tna", eng03, -1, NULL, "columns"},
        {"version 4", "4", columns2, "na\tna\tna\tna", eng03, -1, NULL, "line 1"},
        {"v2 columns in v3", "3", columns2, "na\tna\tna\tna", eng03, -1, NULL, "columns"},
        {"a rule in a competition row", "2", columns2, "3\tna\tna\tna", eng03, -1, NULL, "competition row"},
        {"keep in a competition row", "2", columns2, "keep\tna\tna\tna", eng03, -1, NULL, "competition row"},
        {"na in a nation row", "2", columns2, "na\tkeep\tkeep\tkeep", nat, -1, NULL, "keep, none or a number"},
        {"squad above 20", "2", columns2, "21\tkeep\tkeep\tkeep", nat, -1, NULL, "0 to 20"},
        {"sign above 50", "2", columns2, "keep\tkeep\t51\tkeep", nat, -1, NULL, "0 to 50"},
        {"a word", "2", columns2, "keep\tthree\tkeep\tkeep", nat, -1, NULL, "keep, none or a number"},
        {"a sign", "2", columns2, "keep\t+3\tkeep\tkeep", nat, -1, NULL, "keep, none or a number"},
        {"no nation", "2", columns2, "keep\tkeep\tkeep\tkeep", nat, NATION, "", "names no nation"},
        {"another comp in a nation row", "2", columns2, "keep\tkeep\tkeep\tkeep", nat, 4, "Regionalliga Nord",
         "nation rules"},
        {"five columns", "2", columns2, "keep\tkeep\tkeep\tkeep\tkeep", nat, -1, NULL, "columns"},
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        body[0] = 0;
        if (bad[i].foreign4) put_row2(body, sizeof body, bad[i].row, ID, "f-x", bad[i].col, bad[i].value, bad[i].foreign4);
        else put_row(body, sizeof body, bad[i].row, ID, "f-x", bad[i].col, bad[i].value, -1, NULL);
        snprintf(text, sizeof text, "#bosman-formats\t%s\t1\n%s%s", bad[i].version, bad[i].cols, body);
        for (int strict = 1; strict >= 0; strict--) {
            int got = season_rules_formats_apply(text, strlen(text), 2005, strict, why, sizeof why);
            CHECK(got == -1 && strstr(why, bad[i].want) && !season_rules_formats_on() && season_rules_count() == n,
                  "%s (strict %d): %d, %s", bad[i].what, strict, got, why);
        }
    }
    /* Two nation rows of one nation and season. */
    body[0] = 0;
    put_row2(body, sizeof body, nat, ID, "f-x", -1, NULL, "1\tkeep\tkeep\tkeep");
    put_row2(body, sizeof body, nat, ID, "f-y", -1, NULL, "2\tkeep\tkeep\tkeep");
    snprintf(text, sizeof text, "#bosman-formats\t2\t2\n%s%s", columns2, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2005, 1, why, sizeof why) == -1 && strstr(why, "line 4") &&
          strstr(why, "two nation rows"), "two nation rows: %s", why);
    /* The limits themselves pass. */
    body[0] = 0;
    put_row2(body, sizeof body, nat, ID, "f-x", -1, NULL, "0\t20\t0\t50");
    snprintf(text, sizeof text, "#bosman-formats\t2\t1\n%s%s", columns2, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2005, 1, why, sizeof why) == 1, "the limits: %s", why);
    r = season_rules_formats_nation_row("England", 0);
    CHECK(r && r->squad_non_eu == 0 && r->squad_foreign == 20 && r->sign_non_eu == 0 && r->sign_foreign == 50, "limits");
    season_rules_formats_clear();
    CHECK(!season_rules_formats_nation_row("England", 0) && season_rules_count() == n, "cleared");
    free(eng03);
    free(nat);
    free(ger);
}

/* A row of version 3 (Bosman Editor G6-2): a v2 line with the foreign player columns na, then record and form. */
static void put_row3(char *out, size_t room, const char *line, int col, const char *value, int col2, const char *value2,
                     const char *record, const char *form)
{
    put_row2(out, room, line, col, value, col2, value2, "na\tna\tna\tna");
    size_t end = strlen(out);
    if (end && out[end - 1] == '\n') out[end - 1] = 0;
    snprintf(out + strlen(out), room - strlen(out), "\t%s\t%s\n", record, form);
}

/* A row of a created competition of version 3: 36 fields. */
static void put_user(char *out, size_t room, const char *id, int season, const char *nation, const char *key,
                     const char *tier, const char *clubs, const char *record, const char *form)
{
    size_t len = strlen(out);
    snprintf(out + len, room - len,
             "%s\t%d\t%s\t%s\tMy Comp\t%s\tMy Comp\t%s\t0\t0\tna\tna\tnone\tnone\tna\t\t\t\t\t\t\t\t\t%d\t\t\t\t\t\t\t"
             "na\tna\tna\tna\t%s\t%s\n",
             id, season, nation, key, tier, clubs, season, record, form);
}

/* The format file of version 3 (Bosman Editor G6-2): the columns record and form, and the rows of created
 * competitions (comp_file user_...), which are no rows of the view. */
static void format_v3_checks(const char *path, int n)
{
    static char columns[8192], columns3[8400], body[65536], text[70000], why[256];
    FILE *f = fopen(path, "rb");
    if (!f || !fgets(columns, sizeof columns, f) || !fgets(columns, sizeof columns, f)) { failures++; return; }
    fclose(f);
    snprintf(columns3, sizeof columns3,
             "%.*s\tsquad_non_eu\tsquad_foreign\tsign_non_eu\tsign_foreign\trecord\tform\n",
             (int)strcspn(columns, "\r\n"), columns);
    const int ID = 0, CLUBS = 7;
    const char *eng_id = nation_row_id("England", 2005);
    char *eng03 = line_of(path, "eng-48"), *nat = eng_id ? line_of(path, eng_id) : NULL;
    CHECK(eng03 && nat, "rows eng-48 and the nation row of England 2005");
    if (!eng03 || !nat) return;
    CHECK(!*season_rules_find(2003, "eng_prm", 0)->record && !*season_rules_find(2003, "eng_prm", 0)->form,
          "a table row has no record and no form");

    /* A built-in row, a created cup and a created league: the created rows are not rows of the view. */
    body[0] = 0;
    put_row3(body, sizeof body, eng03, ID, "f-1", CLUBS, "18", "", "");
    put_user(body, sizeof body, "u-1", 2005, "England", "user_my_cup", "cup", "na", "My Cup", "K 16");
    put_user(body, sizeof body, "u-2", 2005, "England", "user_reserve", "6", "12", "Reserve League", "m=2");
    snprintf(text, sizeof text, "#bosman-formats\t3\t3\n%s%s", columns3, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2005, 1, why, sizeof why) == 3 && !why[0], "v3: %s", why);
    CHECK(season_rules_formats_version() == 3, "version %d", season_rules_formats_version());
    const SeasonRule *r = season_rules_row_of("eng_prm", 2006);
    CHECK(r && r->clubs == 18 && !*r->record && !*r->form, "the built-in row counts");
    int view_user = 0;
    for (int i = 0; i < season_rules_count(); i++) view_user += !strncmp(season_rules_row(i)->comp_file, "user_", 5);
    CHECK(!view_user && !season_rules_find(2005, "user_my_cup", 0) && !season_rules_formats_has("user_my_cup"),
          "no created row in the view");
    CHECK(season_rules_formats_user_rows() == 2, "user rows %d", season_rules_formats_user_rows());
    r = season_rules_formats_user_row(0);
    const SeasonRule *r2 = season_rules_formats_user_row(1);
    CHECK(r && r2 && !strcmp(r->id, "u-1") && !strcmp(r->record, "My Cup") && !strcmp(r->form, "K 16") &&
          r->tier == SEASON_TIER_CUP && !strcmp(r2->id, "u-2") && r2->tier == 6 && r2->clubs == 12 &&
          !strcmp(r2->form, "m=2") && !season_rules_formats_user_row(2), "the user rows");
    int line = 0, counts = 0;
    CHECK(season_rules_formats_file_row(2, &line, &counts) && line == 5 && counts == 1, "u-2 is a file row");

    /* Rows of one key before the year: the latest at or before it counts from it. A save keeps every user row. */
    body[0] = 0;
    put_user(body, sizeof body, "u-a", 2001, "England", "user_my_cup", "cup", "na", "My Cup", "K 8");
    put_user(body, sizeof body, "u-b", 2003, "England", "user_my_cup", "cup", "na", "My Cup", "K 16");
    put_user(body, sizeof body, "u-c", 2008, "England", "user_my_cup", "cup", "na", "My Cup", "K 32");
    snprintf(text, sizeof text, "#bosman-formats\t3\t3\n%s%s", columns3, body);
    for (int strict = 1; strict >= 0; strict--) {
        CHECK(season_rules_formats_apply(text, strlen(text), 2005, strict, why, sizeof why) == 2, "before: %s", why);
        r = season_rules_formats_user_row(0);
        r2 = season_rules_formats_user_row(1);
        CHECK(r && r2 && !strcmp(r->id, "u-b") && r->season == 2005 && !strcmp(r2->id, "u-c") && r2->season == 2008 &&
              !season_rules_formats_user_row(2), "u-b from 2005, then u-c (strict %d)", strict);
    }

    /* A version 2 file cannot name a created competition: as before, no competition of the table. */
    body[0] = 0;
    put_row2(body, sizeof body, eng03, ID, "f-1", 3, "user_my_cup", "na\tna\tna\tna");
    snprintf(text, sizeof text, "#bosman-formats\t2\t1\n%.*s\tsquad_non_eu\tsquad_foreign\tsign_non_eu\tsign_foreign\n%s",
             (int)strcspn(columns, "\r\n"), columns, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2005, 1, why, sizeof why) == -1 &&
          strstr(why, "no competition user_my_cup"), "v2 user key: %s", why);
    CHECK(season_rules_formats_apply(text, strlen(text), 2005, 0, why, sizeof why) == 0 &&
          !season_rules_formats_user_rows(), "v2 user key in a save: left out (%s)", why);
    season_rules_formats_clear();

    /* Refusals of version 3 (the reader's, code file). */
    struct { const char *what; int nation_row; const char *record, *form, *want; } bad[] = {
        {"a record in a built-in row", 0, "Premier League", "", "record and form"},
        {"a form in a built-in row", 0, "", "m=2", "record and form"},
        {"a record in a nation row", 1, "x", "", "record and form"},
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        body[0] = 0;
        if (bad[i].nation_row) {
            put_row2(body, sizeof body, nat, ID, "f-x", -1, NULL, "keep\tkeep\tkeep\tkeep");
            size_t end = strlen(body);
            body[end - 1] = 0;
            snprintf(body + strlen(body), sizeof body - strlen(body), "\t%s\t%s\n", bad[i].record, bad[i].form);
        } else {
            put_row3(body, sizeof body, eng03, ID, "f-x", -1, NULL, bad[i].record, bad[i].form);
        }
        snprintf(text, sizeof text, "#bosman-formats\t3\t1\n%s%s", columns3, body);
        for (int strict = 1; strict >= 0; strict--) {
            int got = season_rules_formats_apply(text, strlen(text), 2005, strict, why, sizeof why);
            CHECK(got == -1 && strstr(why, bad[i].want) && strstr(why, "line 3") && !season_rules_formats_on() &&
                  season_rules_count() == n, "%s (strict %d): %d, %s", bad[i].what, strict, got, why);
        }
    }
    /* 35 columns in version 3. */
    body[0] = 0;
    put_row2(body, sizeof body, eng03, ID, "f-x", -1, NULL, "na\tna\tna\tna\tx");
    snprintf(text, sizeof text, "#bosman-formats\t3\t1\n%s%s", columns3, body);
    CHECK(season_rules_formats_apply(text, strlen(text), 2005, 1, why, sizeof why) == -1 && strstr(why, "columns"),
          "35 columns: %s", why);
    /* The nation's league tiers in force (the created league's tier must be above them). */
    CHECK(season_rules_nation_top_tier("England", 2005, 2005) >= 4, "England tiers %d",
          season_rules_nation_top_tier("England", 2005, 2005));
    CHECK(season_rules_nation_top_tier("Atlantis", 2005, 2099) == -1, "no nation");
    CHECK(season_rules_nation_top_tier("UEFA", 2005, 2099) == -1, "a confederation is no nation");
    CHECK(season_rules_nation_top_tier("Spain", 2005, 2005) >= 2, "Spain (nation rules row spain_rules) tiers %d",
          season_rules_nation_top_tier("Spain", 2005, 2005));
    CHECK(!season_rules_formats_on() && season_rules_count() == n, "cleared");
    free(eng03);
    free(nat);
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: season_rules_test <rules.tsv> <scratch folder>\n");
        return 2;
    }
    /* The row count of the file: line 1 says it, and the file has 2 lines more. */
    int want = -1, lines = 0, c;
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror(argv[1]); return 2; }
    if (fscanf(f, "#bosman-rules\t1\t%d", &want) != 1) want = -1;
    rewind(f);
    while ((c = fgetc(f)) != EOF) lines += c == '\n';
    fclose(f);
    int n = season_rules_load(argv[1]);
    CHECK(n > 0 && n == want && n == lines - 2, "row count %d, line 1 says %d, %d lines", n, want, lines);
    CHECK(season_rules_count() == n, "count");

    const SeasonRule *r = season_rules_find(2001, "eng_prm", 0);
    CHECK(r && !strcmp(r->id, "eng-28"), "2001 eng_prm is %s", r ? r->id : "none");
    if (r) {
        CHECK(r->season == 2001 && r->tier == 1 && !strcmp(r->tier_code, "1"), "eng-28 season and tier");
        CHECK(r->clubs == 20 && r->up == SEASON_RULE_NA && r->down == 3, "eng-28 clubs %d up %d down %d",
              r->clubs, r->up, r->down);
        CHECK(r->subs_used == 3 && r->bench == 5, "eng-28 subs %d bench %d", r->subs_used, r->bench);
        CHECK(!strcmp(r->name, "FA Premier League") && !strcmp(r->nation, "England"), "eng-28 name");
        CHECK(!strcmp(r->clubs_text, "20") && *r->sources, "eng-28 texts");
    }
    CHECK(!season_rules_find(2001, "eng_prm", 1), "one eng_prm row in 2001");
    r = season_rules_find(2027, "eng_prm", 0);
    CHECK(r && r->season == 2027, "a row of 2027/28");

    /* Slice 24: a row of a new competition (comp_file "new") is found by the file of its def. */
    r = season_rules_find(2021, "new_conference_league", 0);
    CHECK(r && !strcmp(r->comp_file, "new") && !strcmp(r->comp, "Conference League") && r->subs_used == 5,
          "2021 new_conference_league is %s", r ? r->id : "none");
    CHECK(!season_rules_find(2021, "new_conference", 0), "no part match");
    /* A new cup of slice 26 by the file of its def (new_cup_keys): the subs and bench kind reads the rows so. */
    r = season_rules_find(2012, "new_bra_nordeste", 0);
    CHECK(r && !strcmp(r->comp, "Copa do Nordeste") && r->bench == 12, "2012 new_bra_nordeste is %s", r ? r->id : "none");
    CHECK(!season_rules_find(2012, "new_copa_do_nordeste", 0), "the generic name of a keyed new cup finds a row");
    r = season_rules_find(2008, "new_ger_super", 0);
    CHECK(r && !strcmp(r->nation, "Germany"), "2008 new_ger_super is %s", r ? r->id : "none");

    /* A row with two files is found by each of them. */
    int both = 0;
    for (int k = 0; (r = season_rules_find(2001, "wc_oceania_league", k)); k++)
        if (strchr(r->comp_file, ';')) both++;
    CHECK(both == 1, "rows of 2001 with wc_oceania_league and another file: %d", both);

    /* 0.6.1: the lookup by an index gives the rows of the plain scan, for each file of each row (and the
     * file of a new competition), each season and each count, and none for other files. */
    int keys = 0, wrong = 0;
    for (int i = 0; i < season_rules_count(); i++) {
        const SeasonRule *row = season_rules_row(i);
        char files[512], newname[160];
        snprintf(files, sizeof files, "%s", row->comp_file);
        snprintf(newname, sizeof newname, "new_");
        for (const char *c = row->comp ? row->comp : ""; *c && strlen(newname) < sizeof newname - 1; c++) {
            char ch = *c == ' ' ? '_' : (*c >= 'A' && *c <= 'Z') ? (char)(*c - 'A' + 'a') : *c;
            strncat(newname, &ch, 1);
        }
        char *names[64];
        int nn = 0;
        for (char *f = strtok(files, ";"); f && nn < 62; f = strtok(NULL, ";")) names[nn++] = f;
        names[nn++] = newname;
        if (season_rules_new_cup_file(row)) names[nn++] = (char *)season_rules_new_cup_file(row);
        names[nn++] = "no_such_file";
        for (int k = 0; k < nn; k++)
            for (int season = 1999; season <= 2032; season++)
                for (int n = 0; n < 6; n++) {
                    keys++;
                    if (season_rules_find(season, names[k], n) != season_rules_find_scan(season, names[k], n)) wrong++;
                }
    }
    CHECK(keys > 1000 && !wrong, "index lookups: %d of %d differ from the scan", wrong, keys);

    /* 0.6.2 slice 10 (faults 8 and 9): the last row of a file stays to 2301 and later, with no lookback limit. For
     * every file of every row and every season from 2001 to 2301, season_rules_last_season gives the latest season
     * at or before it that has a row of the file, by a scan of every row. The leagues lost their rows in 2037 (a
     * 10-season lookback) and the Brazilian state leagues in 2057 (30 seasons). The year of an ended competition
     * gives none. */
    int last_all = 0, lw = 0, lk = 0;
    for (int i = 0; i < season_rules_count(); i++)
        if (season_rules_row(i)->season > last_all) last_all = season_rules_row(i)->season;
    static char done[2048][64];                                  /* each file once */
    int ndone = 0;
    for (int i = 0; i < season_rules_count(); i++) {
        char files[256];
        snprintf(files, sizeof files, "%s", season_rules_row(i)->comp_file);
        for (char *f = strtok(files, ";"); f; f = strtok(NULL, ";")) {
            int had = 0;
            for (int d = 0; d < ndone && !had; d++) had = !strcmp(done[d], f);
            if (had || ndone == 2048) continue;
            snprintf(done[ndone++], sizeof done[0], "%s", f);
            int seen[SEASON_RULE_LAST + 1] = {0};
            size_t fl = strlen(f);
            for (int j = 0; j < season_rules_count(); j++) {      /* the rows whose file list holds f */
                const char *l = season_rules_row(j)->comp_file, *p = strstr(l, f);
                for (; p; p = strstr(p + 1, f))
                    if ((p == l || p[-1] == ';') && (!p[fl] || p[fl] == ';')) seen[season_rules_row(j)->season] = 1;
            }
            int want = 0;
            for (int season = 2001; season <= 2301; season++) {
                if (season <= SEASON_RULE_LAST && seen[season]) want = season;
                lk++;
                if (season_rules_last_season(season, f) != want) {
                    if (lw++ < 5) fprintf(stderr, "  %s %d: %d, want %d\n", f, season,
                                          season_rules_last_season(season, f), want);
                }
            }
            if (season_rules_last_season(SEASON_RULE_ENDED, f) || season_rules_last_season(2999, f)) lw++;
        }
    }
    CHECK(lk > 50000 && !lw, "last season to 2301: %d of %d wrong", lw, lk);
    CHECK(season_rules_last_season(2301, "eng_prm") == last_all, "eng_prm keeps the last row in 2301");
    /* The state league count of season_bra_states.c row_count: the nearest earlier row with a known count. The rows
     * of 2026 and 2027 say unknown, so the count of 2025 holds, also after 2057. */
    int sp_clubs[2] = {0, 0}, sp_at[2] = {2027, 2301};
    for (int t = 0; t < 2; t++)
        for (int k = season_rules_last_season(sp_at[t], "bra_reg_sp"); k && !sp_clubs[t];
             k = season_rules_last_season(k - 1, "bra_reg_sp"))
            if (season_rules_find(k, "bra_reg_sp", 0)->clubs > 0) sp_clubs[t] = season_rules_find(k, "bra_reg_sp", 0)->clubs;
    CHECK(sp_clubs[0] > 0 && sp_clubs[1] == sp_clubs[0], "Paulista clubs %d in 2027, %d in 2301", sp_clubs[0],
          sp_clubs[1]);
    CHECK(!season_rules_last_season(2301, "no_such_file") && !season_rules_last_season(2000, "eng_prm") &&
          season_rules_last_season(2013, "ita_ser_c2b") == 2013 && season_rules_last_season(2300, "ita_ser_c2b") == 2013,
          "no file, before the table, a file that ends inside the table");

    /* Codes. */
    r = season_rules_find(2001, "uefa_cup", 0);
    CHECK(r && r->clubs == 145 && r->tier == 2, "uefa_cup 2001");
    int not_held = 0, text = 0;
    for (int i = 0; i < season_rules_count(); i++) {
        const SeasonRule *x = season_rules_row(i);
        not_held += x->clubs == SEASON_RULE_NOT_HELD;
        text += x->clubs == SEASON_RULE_TEXT;
    }
    CHECK(not_held > 0 && text > 0, "codes not_held %d text %d", not_held, text);
    CHECK(!season_rules_row(-1) && !season_rules_row(n), "rows out of range");

    format_checks(argv[1], n);
    format_v2_checks(argv[1], n);
    format_v3_checks(argv[1], n);

    /* The same file with Windows line ends reads the same rows, with no '\r' in the last field. */
    char path[1024];
    snprintf(path, sizeof path, "%s/crlf.tsv", argv[2]);
    FILE *in = fopen(argv[1], "rb"), *out = fopen(path, "wb");
    if (!in || !out) { perror(path); return 2; }
    while ((c = fgetc(in)) != EOF) {
        if (c == '\n') fputc('\r', out);
        fputc(c, out);
    }
    fclose(in);
    fclose(out);
    CHECK(season_rules_load(path) == n, "a file with Windows line ends");
    r = season_rules_find(2001, "eng_prm", 0);
    CHECK(r && !strchr(r->sources, '\r'), "no CR in the last field");

    /* A season and a count outside the limits stop the reader. The rows are made from the first row. */
    snprintf(path, sizeof path, "%s/limits.tsv", argv[2]);
    static char cols[8192], row[65536], bad[70000];
    FILE *src = fopen(argv[1], "rb");
    if (!src || !fgets(cols, sizeof cols, src) || !fgets(cols, sizeof cols, src) || !fgets(row, sizeof row, src))
        return 2;
    fclose(src);
    char *tab = strchr(row, '\t');                    /* after the id: the season */
    snprintf(bad, sizeof bad, "#bosman-rules\t1\t1\n%sx-1\t2100%s", cols, strchr(tab + 1, '\t'));
    write_file(path, bad);
    CHECK(season_rules_load(path) == 0, "a season of 2100");
    char *clubs = tab;                                 /* the 8th field: clubs */
    for (int k = 0; k < 6 && clubs; k++) clubs = strchr(clubs + 1, '\t');
    char *after = clubs ? strchr(clubs + 1, '\t') : NULL;
    CHECK(after != NULL, "the first row has a clubs field");
    if (after) {
        snprintf(bad, sizeof bad, "#bosman-rules\t1\t1\n%s%.*s100001%s", cols, (int)(clubs + 1 - row), row, after);
        write_file(path, bad);
        CHECK(season_rules_load(path) == 0, "a count of 100001");
        snprintf(bad, sizeof bad, "#bosman-rules\t1\t1\n%s%.*s100000%s", cols, (int)(clubs + 1 - row), row, after);
        write_file(path, bad);
        CHECK(season_rules_load(path) == 1 && season_rules_row(0)->clubs == 100000, "a count of 100000");
    }

    /* A damaged file and a missing file give an empty table. */
    snprintf(path, sizeof path, "%s/damaged.tsv", argv[2]);
    write_file(path, "#bosman-rules\t1\t1\nid\tseason\n");
    CHECK(season_rules_load(path) == 0 && season_rules_count() == 0, "a damaged header");
    write_file(path, "#bosman-rules\t2\t0\n");
    CHECK(season_rules_load(path) == 0, "a later format");
    snprintf(path, sizeof path, "%s/missing.tsv", argv[2]);
    remove(path);
    CHECK(season_rules_load(path) == 0 && !season_rules_row(0), "a missing file");

    if (failures) fprintf(stderr, "%d failures\n", failures);
    else printf("season_rules_test: all checks passed\n");
    return failures ? 1 : 0;
}
