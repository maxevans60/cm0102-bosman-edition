/* The English names of the records (season_english.c): with the names in another language a record holds the
 * translated text, and a lookup by name reads eng.lng instead (issues 243 and 244, box Cup..cpp 1139).
 * ctest season_english. */
#include "win.h"
#include "season_english.h"
#include "season_intl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

uint8_t *g_mem;
char win_user_dir[1024];

const SeasonIntlRename season_intl_renames[] = {{.old = "Swaziland", .name = "Eswatini"}};
const int season_intl_rename_count = 1;
int season_intl_later_held(int i, int (*held)(const char *name, void *ctx), void *ctx)
{
    return held(season_intl_renames[i].name, ctx);
}

#define NATIONS_AT 0x100000u
#define CLUBS_AT 0x200000u

static int failures;

static void check(int ok, const char *text)
{
    printf("%s  %s\n", ok ? "ok  " : "FAIL", text);
    if (!ok) failures++;
}

static void entry(FILE *f, size_t size, const char *name, const char *brief)
{
    uint8_t e[0xba] = {0};
    snprintf((char *)e, 51, "%s", name);
    e[51] = 1;                                  /* the gender byte after the name */
    if (size >= 0x4f) snprintf((char *)e + 52, 26, "%s", brief), e[78] = 1;
    fwrite(e, 1, size, f);
}

int main(void)
{
    snprintf(win_user_dir, sizeof win_user_dir, "/tmp/season_english_XXXXXX");
    if (!mkdtemp(win_user_dir)) return 1;
    char path[1100];
    snprintf(path, sizeof path, "%s/eng.lng", win_user_dir);
    FILE *f = fopen(path, "wb");
    int32_t counts[8] = {1, 0, 0, 3, 0, 0, 0, 0};
    fwrite(counts, 4, 8, f);
    entry(f, 0x4f, "Sporting Club", "Sporting");
    entry(f, 0x6d, "England", "England");
    entry(f, 0x6d, "New Caledonia", "N. Caledonia");
    entry(f, 0x6d, "Swaziland", "Swaziland");
    fclose(f);

    g_mem = calloc(0xb00000u, 1);
    wr32(g_mem, 0xae23a8u, NATIONS_AT);
    wr32(g_mem, 0xae2350u, 3);
    wr32(g_mem, 0xae23b4u, CLUBS_AT);
    wr32(g_mem, 0xae235cu, 1);
    uint32_t england = NATIONS_AT, caledonia = NATIONS_AT + 0x122u, swazi = NATIONS_AT + 0x244u;
    strcpy(win_str(england + 4), "Inglaterra");
    strcpy(win_str(caledonia + 4), "Nova Caled\xf3nia");
    strcpy(win_str(swazi + 4), "Suazil\xe2ndia");
    strcpy(win_str(CLUBS_AT + 4), "Clube Desportivo");

    wr32(g_mem, 0x9b5984u, 0);
    check(season_english_name(england) == win_str(england + 4), "English names: the record's own field");
    wr32(g_mem, 0x9b5984u, 0xffffffffu);
    check(season_english_name(england) == win_str(england + 4), "no language yet: the record's own field");

    static const int english[] = {1, 11, 12};   /* ENG_US, JAP, KOR: eng.lng */
    for (int i = 0; i < 3; i++) {
        wr32(g_mem, 0x9b5984u, (uint32_t)english[i]);
        check(season_english_name(england) == win_str(england + 4), "a value that loads eng.lng: the own field");
    }

    wr32(g_mem, 0x9b5984u, 9);                  /* Portuguese */
    check(!strcmp(season_english_name(england), "England"), "a nation: the name of eng.lng");
    check(!strcmp(season_english_name(caledonia), "New Caledonia"), "a second nation row");
    check(!strcmp(season_english_short(caledonia), "N. Caledonia"), "the short name");
    check(!strcmp(season_english_name(CLUBS_AT), "Sporting Club"), "a club: the name of eng.lng");
    check(season_english_name(0x300000u) == win_str(0x300004u), "not a record: its own field");
    strcpy(win_str(swazi + 4), "Eswatini");     /* a rename of season_intl.c */
    check(!strcmp(season_english_name(swazi), "Eswatini"), "a renamed nation keeps the new name");
    /* An unfitted .lng: the row table of the club trim gives an added club row 0. */
    wr32(g_mem, 0xae235cu, 2);
    wr32(g_mem, 0xae23fcu, 0x400000u);          /* both rows 0 */
    uint32_t added = CLUBS_AT + 0x245u;
    strcpy(win_str(added + 4), "Clube Novo");
    check(!strcmp(season_english_name(CLUBS_AT), "Sporting Club"), "the club of row 0: its name");
    check(season_english_name(added) == win_str(added + 4), "an added club at row 0: its own field");

    /* A cut file: a whole section still answers, a cut one does not, and one log line says so. */
    if (truncate(path, 32 + 0x4f + 0x6d)) return 1;
    season_english_reset();
    check(!strcmp(season_english_name(CLUBS_AT), "Sporting Club"), "a short eng.lng: a whole section");
    check(season_english_name(england) == win_str(england + 4), "a short eng.lng: a cut section is the own field");

    season_english_reset();
    unlink(path);
    check(season_english_name(england) == win_str(england + 4), "no eng.lng: the record's own field");
    rmdir(win_user_dir);
    free(g_mem);
    return failures != 0;
}
