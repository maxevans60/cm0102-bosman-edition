/* The Turkish people of every database (data/turkish/people, struct TurkishPeople in turkish_name.h).
 * Usage: turkish_people_test <data/turkish/people folder>
 * Each row of each database file is found by its stored names and its stored birth date in the table of that
 * database, and gives the Turkish names of the file. A changed birth day, year or common name finds nobody. A
 * database that the table does not know has no table. The year of a later database is stored shifted (Kerem
 * Akturkoglu, born 1998, is 1974 in December 2025), so he is in that table and not in the table of 3.9.68. */
#include "turkish_data.h"
#include "turkish_text.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures, rows_checked;

static void fail(const char *db, const char *what, const char *name)
{
    if (failures++ < 30) printf("FAIL %s: %s: %s\n", db, what, name);
}

static void game(char *out, size_t room, const char *utf8) { tr_from_utf8(out, room, utf8); }

static void check_file(const char *folder, const char *file)
{
    char db[256], path[1024], line[2048];
    snprintf(db, sizeof db, "%.*s", (int)(strlen(file) - 4), file);
    snprintf(path, sizeof path, "%s/%s", folder, file);
    const struct TurkishPeople *table = tr_people_table(turkish_people_tables, turkish_people_table_count, db);
    if (!table) { fail(db, "no table", file); return; }
    FILE *f = fopen(path, "rb");
    if (!f) { fail(db, "cannot open", path); return; }
    size_t rows = 0;
    while (fgets(line, sizeof line, f)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        line[strcspn(line, "\n")] = 0;
        char *p[8];
        int n = 0;
        for (char *s = line; n < 8; ) {
            p[n++] = s;
            s = strchr(s, '\t');
            if (!s) break;
            *s++ = 0;
        }
        if (n != 8) { fail(db, "fields", line); continue; }
        char stored[3][128], shown[3][128];
        for (int i = 0; i < 3; i++) { game(stored[i], sizeof stored[i], p[i]); game(shown[i], sizeof shown[i], p[5 + i]); }
        uint16_t day = (uint16_t)atoi(p[3]), year = (uint16_t)atoi(p[4]);
        struct TurkishPerson who;
        rows++;
        if (!tr_person(table, stored[0], stored[1], stored[2], day, year, &who)) { fail(db, "not found", p[0]); continue; }
        if (strcmp(who.new_first, shown[0]) || strcmp(who.new_second, shown[1]) || strcmp(who.new_common, shown[2]))
            fail(db, "other spelling", p[0]);
        if (strlen(who.new_first) != strlen(stored[0]) || strlen(who.new_second) != strlen(stored[1]) ||
            strlen(who.new_common) != strlen(stored[2]))
            fail(db, "length", p[0]);
        if (tr_person(table, stored[0], stored[1], stored[2], (uint16_t)(day + 1000), year, &who)) fail(db, "another day found", p[0]);
        if (tr_person(table, stored[0], stored[1], stored[2], day, (uint16_t)(year + 1000), &who)) fail(db, "another year found", p[0]);
        if (tr_person(table, stored[0], stored[1], "Xx", day, year, &who)) fail(db, "another common name found", p[0]);
    }
    fclose(f);
    if (rows != table->count) { printf("FAIL %s: %zu rows in the file, %zu in the table\n", db, rows, table->count); failures++; }
    rows_checked += (int)rows;
}

/* The three stored names of record i of a table, joined by a tab. */
static void stored_names(const struct TurkishPeople *t, size_t i, char *out)
{
    const char *a = (const char *)t->records + t->index[i] + 4, *b = a + strlen(a) + 1, *c = b + strlen(b) + 1;
    sprintf(out, "%s\t%s\t%s", a, b, c);
}

/* A row with no birth date (year 0) is found by the names alone. The tables keep it only when the database holds
 * exactly one Turkish person with these stored names (repo_people.py), so no other row has its names. The index is
 * sorted by names, so the neighbours show it. */
static void check_dateless(const struct TurkishPeople *t)
{
    char here[400], other[400];
    for (size_t i = 0; i < t->count; i++) {
        const unsigned char *r = t->records + t->index[i];
        if (r[2] || r[3]) continue;
        stored_names(t, i, here);
        if ((i && (stored_names(t, i - 1, other), !strcmp(here, other))) ||
            (i + 1 < t->count && (stored_names(t, i + 1, other), !strcmp(here, other)))) {
            fail(t->database, "a row with no birth date shares its names with another row", here);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) { printf("usage: turkish_people_test <people folder>\n"); return 2; }
    DIR *d = opendir(argv[1]);
    if (!d) { printf("no folder %s\n", argv[1]); return 2; }
    int files = 0;
    for (struct dirent *e; (e = readdir(d)); ) {
        size_t n = strlen(e->d_name);
        if (n > 4 && !strcmp(e->d_name + n - 4, ".tsv")) { check_file(argv[1], e->d_name); files++; }
    }
    closedir(d);
    if ((size_t)files != turkish_people_table_count) { printf("FAIL %d files, %zu tables\n", files, turkish_people_table_count); failures++; }
    for (size_t i = 0; i < turkish_people_table_count; i++) check_dateless(&turkish_people_tables[i]);
    /* the tables are sorted by name for no search, but each name is there once */
    for (size_t i = 0; i < turkish_people_table_count; i++)
        for (size_t j = i + 1; j < turkish_people_table_count; j++)
            if (!strcmp(turkish_people_tables[i].database, turkish_people_tables[j].database)) { printf("FAIL table twice\n"); failures++; }
    if (tr_people_table(turkish_people_tables, turkish_people_table_count, "Empty database") ||
        tr_people_table(turkish_people_tables, turkish_people_table_count, "")) { printf("FAIL a table of an unknown database\n"); failures++; }
    /* Kerem Akturkoglu: the stored birth year of December 2025 is 1974 (born 1998), day 293 */
    {
        struct TurkishPerson who;
        char shown[64];
        game(shown, sizeof shown, "Aktürkoğlu");
        const struct TurkishPeople *december = tr_people_table(turkish_people_tables, turkish_people_table_count, "December 2025");
        const struct TurkishPeople *base = tr_people_table(turkish_people_tables, turkish_people_table_count, "3.9.68");
        if (!december || !base) { printf("FAIL no table of December 2025 or 3.9.68\n"); failures++; }
        else {
            if (!tr_person(december, "Kerem", "Akt\xfcrkoglu", "", 293, 1974, &who)) fail("December 2025", "Akturkoglu not found", "Kerem");
            else if (strcmp(who.new_second, shown)) fail("December 2025", "Akturkoglu spelling", who.new_second);
            if (tr_person(base, "Kerem", "Akt\xfcrkoglu", "", 293, 1974, &who)) fail("3.9.68", "Akturkoglu found", "Kerem");
        }
    }
    printf("%d rows in %d databases, %d failures\n", rows_checked, files, failures);
    return failures != 0;
}
