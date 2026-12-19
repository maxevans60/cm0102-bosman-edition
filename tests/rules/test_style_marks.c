/* Researched style marks (src/recomp_rt/win/style_marks.c, issue 289 slice 1).
 * Usage: style_marks_test <scratch folder, with an empty folder "set"> [<Data folder of the 3.9.68 database>]
 * With the Data folder, the marks of its non-player table must equal its non-blank style values, with the blank
 * counts of run-logs/087-drift3/FINDINGS.md (27,441 of 30,865 blank Attacking). */
#include "style_marks.h"
#include "save_part.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int bad;
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); bad++; } } while (0)

static char path[1200];
static const char *in(const char *dir, const char *name)
{
    snprintf(path, sizeof path, "%s/%s", dir, name);
    return path;
}

/* An empty container of the game (version 2, 1000 rows). */
static void make_save(const char *file)
{
    uint8_t head[12] = {2};
    FILE *f = fopen(file, "wb");
    static uint8_t zero[0x10c];
    fwrite(head, 1, 12, f);
    for (int i = 0; i < 1000; i++) fwrite(zero, 1, sizeof zero, f);
    fclose(f);
}

static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }

static void write_file(const char *dir, const char *name, const void *data, size_t n)
{
    FILE *f = fopen(in(dir, name), "wb");
    fwrite(data, 1, n, f);
    fclose(f);
}

static void row_style(uint8_t *row, int a, int d, int m, int p)
{
    row[0x0e] = (uint8_t)a;
    row[0x13] = (uint8_t)d;
    row[0x1b] = (uint8_t)m;
    row[0x1f] = (uint8_t)p;
}

/* A database folder of format 1: 6 people in staff.dat (0x9d bytes), 5 with a non-player record in the same file. */
enum { PEOPLE = 6, NON_PLAYERS = 5, NAMES = 4 };
static void make_db(const char *dir)
{
    static const char *const firsts[NAMES] = {"John", "Martin", "Ann", "Zed"};
    static const char *const seconds[NAMES] = {"Collins", "Delgado", "Bell", "Nobody"};
    /* person: first, second, day of birth, non-player id (-1 none) */
    static const int people[PEOPLE][4] = {{0, 0, 30, 0}, {1, 1, 346, 1}, {0, 0, 218, 2}, {2, 2, 28, 3},
                                          {2, 2, 28, 4}, {3, 3, 5, -1}};
    uint8_t names[NAMES * 0x3c];
    memset(names, 0, sizeof names);
    for (int i = 0; i < NAMES; i++) strcpy((char *)names + i * 0x3c, firsts[i]);
    write_file(dir, "First_Names.dat", names, sizeof names);         /* the case of the name does not matter */
    memset(names, 0, sizeof names);
    for (int i = 0; i < NAMES; i++) strcpy((char *)names + i * 0x3c, seconds[i]);
    write_file(dir, "second_names.dat", names, sizeof names);
    uint32_t staff_at = 0x20, np_at = staff_at + PEOPLE * 0x9d;
    uint8_t *staff = calloc(1, np_at + NON_PLAYERS * STYLE_ROW);
    for (int i = 0; i < PEOPLE; i++) {
        uint8_t *r = staff + staff_at + i * 0x9d;
        put32(r, (uint32_t)i);
        put32(r + 4, (uint32_t)people[i][0]);
        put32(r + 8, (uint32_t)people[i][1]);
        r[0x10] = (uint8_t)people[i][2];
        r[0x11] = (uint8_t)(people[i][2] >> 8);
        r[0x12] = 1960 & 0xff;
        r[0x13] = 1960 >> 8;
        put32(r + 0x99, (uint32_t)people[i][3]);
        put32(r + 0x39, (uint32_t)-1);                  /* no club */
    }
    /* Clubs (slice 5): John Collins of day 218 (all researched) manages club 2, Martin Delgado (Pressing blank) club
     * 1, Ann Bell of record 3 is player-manager of club 0, and Zed Nobody (no record) manages club 0 too. */
    static const int club_of[PEOPLE][2] = {{-1, 0}, {1, 5}, {2, 5}, {0, 12}, {-1, 8}, {0, 5}};
    for (int i = 0; i < PEOPLE; i++) {
        uint8_t *r = staff + staff_at + i * 0x9d;
        put32(r + 0x39, (uint32_t)club_of[i][0]);
        r[0x3d] = (uint8_t)club_of[i][1];
    }
    uint8_t clubs[3 * 0x245];
    memset(clubs, 0, sizeof clubs);
    static const int reputation[3] = {500, 6500, 9500};
    for (int c = 0; c < 3; c++) {
        put32(clubs + c * 0x245, (uint32_t)c);
        clubs[c * 0x245 + 0x80] = (uint8_t)reputation[c];
        clubs[c * 0x245 + 0x81] = (uint8_t)(reputation[c] >> 8);
    }
    write_file(dir, "club.dat", clubs, sizeof clubs);
    uint8_t *np = staff + np_at;
    for (int i = 0; i < NON_PLAYERS; i++) put32(np + i * STYLE_ROW, (uint32_t)i);
    row_style(np + 0 * STYLE_ROW, 0, 0, 18, 0);         /* John Collins, day 30: Motivating */
    row_style(np + 1 * STYLE_ROW, 11, 3, 15, 0);        /* Martin Delgado: Attacking, Directness, Motivating */
    row_style(np + 2 * STYLE_ROW, 18, 9, 20, 16);       /* John Collins, day 218: all four */
    row_style(np + 3 * STYLE_ROW, 6, 0, 0, 0);          /* Ann Bell, day 28: Attacking */
    row_style(np + 4 * STYLE_ROW, 0, 0, 0, 7);          /* Ann Bell, day 28 too: Pressing */
    write_file(dir, "staff.dat", staff, np_at + NON_PLAYERS * STYLE_ROW);
    free(staff);
    /* index.dat: 8 bytes, then entries of 0x43 bytes: file name, table id +0x33, count, offset, format */
    uint8_t index[8 + 3 * 0x43];
    memset(index, 0, sizeof index);
    uint8_t *e = index + 8;
    strcpy((char *)e, "staff.dat");
    put32(e + 0x33, 6); put32(e + 0x37, PEOPLE); put32(e + 0x3b, staff_at); put32(e + 0x3f, 1);
    e += 0x43;
    strcpy((char *)e, "STAFF.DAT");
    put32(e + 0x33, 9); put32(e + 0x37, NON_PLAYERS); put32(e + 0x3b, np_at); put32(e + 0x3f, 2);
    e += 0x43;
    strcpy((char *)e, "club.dat");                      /* the first-day list of a save without one (slice 5) */
    put32(e + 0x33, 0); put32(e + 0x37, 3); put32(e + 0x3b, 0); put32(e + 0x3f, 2);
    write_file(dir, "index.dat", index, sizeof index);
}

static uint8_t name[STYLE_NAME];
static const uint8_t *nm(const char *s)
{
    memset(name, 0, sizeof name);
    strcpy((char *)name, s);
    return name;
}

static uint8_t marks_of(const StyleDb *db, const char *first, const char *second, int day, int *found)
{
    uint8_t f[STYLE_NAME];
    memcpy(f, nm(first), sizeof f);
    return style_db_marks(db, f, nm(second), (int16_t)day, found);
}

static void test_rows(void)
{
    uint8_t rows[4][STYLE_ROW];
    memset(rows, 0, sizeof rows);
    row_style(rows[0], 1, 20, 0, 21);
    row_style(rows[1], 0xff, 0x81, 10, 20);                 /* -1 and -127 are blank */
    row_style(rows[2], 12, 13, 14, 15);
    CHECK(style_marks_of_row(rows[0]) == 0x3 && style_marks_of_row(rows[1]) == 0xc);
    CHECK(style_marks_of_row(rows[2]) == STYLE_ALL && style_marks_of_row(rows[3]) == 0);
    CHECK(style_marks_from_rows(rows[0], 4, STYLE_ROW));
    CHECK(style_marks_count() == 4 && style_marks_source() == STYLE_FROM_NEW_GAME && style_marks_needed());
    CHECK(style_marks_get(0) == 0x3 && style_marks_get(1) == 0xc && style_marks_get(2) == STYLE_ALL);
    CHECK(style_marks_get(3) == 0 && style_marks_get(4) == 0);       /* out of range: no mark */
    CHECK(style_marks_total(0) == 2 && style_marks_total(1) == 2 && style_marks_total(2) == 2 && style_marks_total(3) == 2);
    /* A reused record has no marks; the others keep theirs. */
    CHECK(style_marks_clear(2) == STYLE_ALL && style_marks_get(2) == 0 && style_marks_get(1) == 0xc);
    CHECK(style_marks_clear(9) == 0);
    style_marks_set(3, 0xff);
    CHECK(style_marks_get(3) == STYLE_ALL);                          /* only the four bits */
    style_marks_reset();
    CHECK(!style_marks_needed() && style_marks_count() == 0 && style_marks_get(0) == 0);
}

static void test_list_part(const char *save);

static void test_part(const char *dir)
{
    char save[1200];
    snprintf(save, sizeof save, "%s/style-marks-test.sav", dir);
    make_save(save);
    CHECK(style_marks_read(save) == 0 && !style_marks_needed());
    uint8_t rows[300][STYLE_ROW];
    memset(rows, 0, sizeof rows);
    for (int i = 0; i < 300; i++) row_style(rows[i], i % 21, (i / 3) % 21, (i / 7) % 21, (i / 11) % 21);
    CHECK(style_marks_from_rows(rows[0], 300, STYLE_ROW));
    style_marks_clear(42);
    uint8_t want[300];
    for (int i = 0; i < 300; i++) want[i] = style_marks_get((uint32_t)i);
    CHECK(want[42] == 0 && want[43] == STYLE_ALL && want[0] == 0 && want[21] == 0xe);
    CHECK(style_marks_write(save) == 0);
    style_marks_reset();
    CHECK(style_marks_read(save) == 1 && style_marks_count() == 300 && style_marks_source() == STYLE_FROM_NEW_GAME);
    int same = 1;
    for (int i = 0; i < 300; i++) same &= style_marks_get((uint32_t)i) == want[i];
    CHECK(same);

    /* A damaged part: no mark is taken and the load goes on. */
    uint8_t part[16 + 300];
    memset(part, 0, sizeof part);
    put32(part, 1); put32(part + 4, sizeof part); put32(part + 8, 300); put32(part + 12, 1);
    part[16 + 5] = 0x10;                                            /* a bit that no attribute has */
    CHECK(save_part_add(save, "bosman_style_marks.dat", part, sizeof part) == 0);
    CHECK(style_marks_read(save) == -1 && style_marks_count() == 0 && !style_marks_needed());
    part[16 + 5] = 0;
    put32(part + 8, 301);                                           /* the count does not fit the length */
    CHECK(save_part_add(save, "bosman_style_marks.dat", part, sizeof part) == 0);
    CHECK(style_marks_read(save) == -1 && style_marks_count() == 0);
    put32(part + 8, 300);
    put32(part + 12, 3);                                            /* no such source */
    CHECK(save_part_add(save, "bosman_style_marks.dat", part, sizeof part) == 0);
    CHECK(style_marks_read(save) == -1);
    put32(part + 12, 2);
    put32(part + 4, 12);                                            /* shorter than its head */
    CHECK(save_part_add(save, "bosman_style_marks.dat", part, sizeof part) == 0);
    CHECK(style_marks_read(save) == -1);
    CHECK(save_part_add(save, "bosman_style_marks.dat", part, 9) == 0);  /* the bytes end early */
    CHECK(style_marks_read(save) == -1);
    put32(part + 4, sizeof part);
    put32(part, 0);                                                 /* version 0 */
    CHECK(save_part_add(save, "bosman_style_marks.dat", part, sizeof part) == 0);
    CHECK(style_marks_read(save) == -1);
    put32(part, 3);                                                 /* a later version: not read, not damaged */
    CHECK(save_part_add(save, "bosman_style_marks.dat", part, sizeof part) == 0);
    CHECK(style_marks_read(save) == 0 && style_marks_count() == 0);
    put32(part, 1);
    part[16 + 7] = 0x9;
    CHECK(save_part_add(save, "bosman_style_marks.dat", part, sizeof part) == 0);
    CHECK(style_marks_read(save) == 1 && style_marks_source() == STYLE_FROM_DATABASE && style_marks_get(7) == 0x9);
    uint32_t ln = 9;
    CHECK(style_list_source() == 0 && style_list(&ln) == NULL && ln == 0);   /* form 1: no first-day list */
    test_list_part(save);
    /* An empty game (no record) still writes and reads its part. */
    CHECK(style_marks_start(0, STYLE_FROM_DATABASE) && style_marks_needed() && style_marks_write(save) == 0);
    CHECK(style_marks_read(save) == 1 && style_marks_count() == 0 && style_marks_needed());
    style_marks_reset();
    remove(save);
}

/* Form 2 (slice 5): the first-day list after the marks. */
static void test_list_part(const char *save)
{
    StyleFirstDay list[5] = {{0, 1, 2, 3}, {9, 20, 20, 20}, {4, 12, 0, 9}, {10, 5, 5, 5}, {6, 14, 7, 11}};
    CHECK(style_marks_start(3, STYLE_FROM_NEW_GAME));
    style_marks_set(1, 0x5);
    CHECK(style_list_set(list, 5, STYLE_FROM_NEW_GAME));
    uint32_t n = 0;
    const StyleFirstDay *l = style_list(&n);
    CHECK(n == 3 && l[0].band == 0 && l[1].band == 9 && l[2].band == 6);   /* a 0 value and band 10 are left out */
    CHECK(style_marks_write(save) == 0);
    style_marks_reset();
    CHECK(style_list_source() == 0 && style_marks_count() == 0);
    CHECK(style_marks_read(save) == 1 && style_marks_count() == 3 && style_marks_get(1) == 0x5);
    l = style_list(&n);
    CHECK(n == 3 && style_list_source() == STYLE_FROM_NEW_GAME);
    CHECK(l && l[0].attacking == 1 && l[0].directness == 2 && l[0].pressing == 3 && l[1].attacking == 20 &&
          l[2].attacking == 14 && l[2].directness == 7 && l[2].pressing == 11);
    /* style_marks_start keeps the list (the marks of a load come from the database apart from it). */
    CHECK(style_marks_start(7, STYLE_FROM_DATABASE) && style_list(&n) && n == 3);
    /* An empty list is no list (source 0), so a load builds it again; it is written and read so. */
    CHECK(style_list_set(NULL, 0, STYLE_FROM_DATABASE) && style_list_source() == 0 && style_marks_write(save) == 0);
    CHECK(style_marks_read(save) == 1 && style_list_source() == 0 && style_list(&n) == NULL && n == 0);
    StyleFirstDay bad1[1] = {{3, 0, 4, 4}};
    CHECK(style_list_set(bad1, 1, STYLE_FROM_NEW_GAME) && style_list_source() == 0);
    /* style_marks_drop clears the marks and keeps the list. */
    CHECK(style_marks_start(2, STYLE_FROM_NEW_GAME) && style_list_set(list, 5, STYLE_FROM_NEW_GAME));
    style_marks_drop();
    CHECK(!style_marks_needed() && style_list(&n) && n == 3 && style_list_source() == STYLE_FROM_NEW_GAME);
    /* Damaged lists: a value out of 1..20, a band over 9, a count that does not fit the length, no such source. */
    uint8_t part[16 + 2 + 8 + 8];
    for (int k = 0; k < 4; k++) {
        memset(part, 0, sizeof part);
        put32(part, 2); put32(part + 4, sizeof part); put32(part + 8, 2); put32(part + 12, 1);
        uint8_t *q = part + 18;
        put32(q, k == 2 ? 3 : 2); put32(q + 4, k == 3 ? 7 : 1);
        uint8_t ok[8] = {3, 10, 11, 12, 9, 13, 14, 15};
        memcpy(q + 8, ok, 8);
        if (k == 0) q[8 + 6] = 21;
        if (k == 1) q[8 + 4] = 10;
        CHECK(save_part_add(save, "bosman_style_marks.dat", part, sizeof part) == 0);
        CHECK(style_marks_read(save) == -1 && !style_marks_needed() && style_list_source() == 0);
    }
    put32(part + 18, 2);
    put32(part + 22, 1);
    part[18 + 8 + 4] = 9;
    part[18 + 8 + 6] = 14;
    CHECK(save_part_add(save, "bosman_style_marks.dat", part, sizeof part) == 0);
    CHECK(style_marks_read(save) == 1 && style_list(&n) && n == 2 && style_list(&n)[1].band == 9);
    style_marks_reset();
    CHECK(style_list_source() == 0 && style_list(&n) == NULL && n == 0);
}

/* The score of database files against the people of a game (0.8.11): a person who is one person of the files compares
 * each researched Attacking, Directness and Pressing of the files with his record. */
static void score_add(const StyleDb *db, const char *first, const char *second, int day, int a, int d, int m, int p,
                      StyleDbScore *sc)
{
    uint8_t f[STYLE_NAME], row[STYLE_ROW];
    memcpy(f, nm(first), sizeof f);
    memset(row, 0, sizeof row);
    row_style(row, a, d, m, p);
    style_db_score(db, f, nm(second), (int16_t)day, row, sc);
}

static void test_score(const StyleDb *db)
{
    StyleDbScore sc = {0, 0};
    score_add(db, "Martin", "Delgado", 1, 11, 3, 1, 9, &sc);      /* one person: Attacking and Directness agree */
    CHECK(sc.compared == 2 && sc.agree == 2);
    score_add(db, "John", "Collins", 218, 18, 9, 1, 5, &sc);      /* the one of the day: Pressing 16 differs */
    CHECK(sc.compared == 5 && sc.agree == 4);
    score_add(db, "John", "Collins", 31, 18, 9, 20, 16, &sc);     /* two of the names, none of the day: not compared */
    score_add(db, "Ann", "Bell", 28, 6, 0, 0, 7, &sc);            /* two of the day: not compared */
    score_add(db, "Zed", "Nobody", 5, 1, 1, 1, 1, &sc);           /* no record in the files */
    score_add(db, "John", "Collin", 30, 1, 1, 18, 1, &sc);
    CHECK(sc.compared == 5 && sc.agree == 4);
    score_add(db, "John", "Collins", 30, 1, 1, 1, 1, &sc);        /* only Motivating researched: it is not compared */
    CHECK(sc.compared == 5 && sc.agree == 4);
    StyleDbScore none = {0, 0};
    style_db_score(NULL, nm("John"), nm("Collins"), 30, NULL, &none);
    CHECK(none.compared == 0 && none.agree == 0);
}

/* Which database a save without a first-day list takes (0.8.11): the scores that the game logs, first the database of
 * settings.txt. Before 0.8.11 the game took the first always. */
static void test_choose(void)
{
    /* start.sav with settings.txt on October 2026: the game's Data, November 2007, December 2025. */
    StyleDbScore start[4] = {{434, 59}, {957, 932}, {938, 779}, {492, 84}};
    CHECK(!style_db_fits(&start[0]) && style_db_fits(&start[1]));
    CHECK(style_db_fits(&start[2]) && !style_db_fits(&start[3]));
    CHECK(style_db_choose(start, 4) == 1);
    /* issue207-2030.sav (a December 2025 game) with settings.txt on 3.9.68: Data, November 2007, December 2025,
     * October 2026. */
    StyleDbScore dec25[4] = {{329, 60}, {411, 73}, {8814, 8578}, {8276, 6481}};
    CHECK(style_db_choose(dec25, 4) == 2);
    /* The database of settings.txt keeps a tie; the right one need not score high (a 3.9.68 game in 2030: 39 of 60). */
    StyleDbScore tie[3] = {{100, 90}, {200, 180}, {60, 39}};
    CHECK(style_db_choose(tie, 3) == 0 && style_db_choose(tie + 2, 1) == 0);
    /* A game from 2001 in 2035: 32 values of Data, the people of the files are gone. None fits. */
    StyleDbScore late[3] = {{32, 9}, {181, 8}, {183, 9}};
    CHECK(style_db_choose(late, 3) == -1);
    /* The limits: 30 values, half of them. */
    StyleDbScore edge[4] = {{29, 29}, {30, 14}, {30, 15}, {0, 0}};
    CHECK(!style_db_fits(&edge[0]) && !style_db_fits(&edge[1]) && style_db_fits(&edge[2]) && !style_db_fits(&edge[3]));
    CHECK(style_db_choose(edge, 4) == 2 && style_db_choose(edge, 0) == -1);
    StyleDbScore sure[2] = {{100, 95}, {100, 94}};
    CHECK(style_db_better(&sure[0], &sure[1]) && !style_db_better(&sure[1], &sure[0]) &&
          !style_db_better(&sure[0], &sure[0]));
    CHECK(style_db_better(&edge[2], &edge[0]) && !style_db_better(&edge[0], &edge[2]));
}

static void test_db(const char *dir)
{
    char why[200] = "";
    make_db(dir);
    StyleDb *db = style_db_read(dir, NULL, why, sizeof why);
    CHECK(db != NULL);
    if (!db) { printf("no database: %s\n", why); return; }
    CHECK(style_db_people(db) == NON_PLAYERS);                      /* Zed Nobody has no non-player record */
    int found = 0;
    CHECK(marks_of(db, "Martin", "Delgado", 1, &found) == 0x7 && found == 1);   /* one person: any day */
    CHECK(marks_of(db, "John", "Collins", 218, &found) == STYLE_ALL && found == 2);
    CHECK(marks_of(db, "John", "Collins", 30, &found) == 0x4 && found == 2);
    CHECK(marks_of(db, "John", "Collins", 31, &found) == STYLE_ALL && found == 2);  /* no day fits: any of them */
    CHECK(marks_of(db, "Ann", "Bell", 28, &found) == 0x9 && found == 2);         /* two fit the day */
    CHECK(marks_of(db, "Zed", "Nobody", 5, &found) == 0 && found == 0);
    CHECK(marks_of(db, "John", "Collin", 30, &found) == 0 && found == 0);
    CHECK(marks_of(db, "Jo", "Collins", 30, &found) == 0 && found == 0);
    test_score(db);
    uint32_t ln = 0;
    const StyleFirstDay *l = style_db_list(db, &ln);
    CHECK(ln == 1 && l && l[0].band == 9 && l[0].attacking == 18 && l[0].directness == 9 && l[0].pressing == 16);
    style_db_free(db);
    /* A folder that lacks a file takes it from the base folder, as the game takes a data set's files. */
    char sub[1200];
    snprintf(sub, sizeof sub, "%s/set", dir);                /* made by CMakeLists.txt */
    FILE *f = fopen(in(dir, "second_names.dat"), "rb");
    static uint8_t names[NAMES * 0x3c];
    size_t got = fread(names, 1, sizeof names, f);
    fclose(f);
    memset(names, 0, sizeof names);
    strcpy((char *)names, "Kollins");                   /* the set's own file wins */
    write_file(sub, "second_names.dat", names, got);
    CHECK(style_db_read(sub, NULL, why, sizeof why) == NULL && strstr(why, "index.dat"));
    db = style_db_read(sub, dir, why, sizeof why);
    CHECK(db && style_db_people(db) == NON_PLAYERS);
    CHECK(marks_of(db, "John", "Kollins", 218, &found) == STYLE_ALL && found == 2);
    CHECK(marks_of(db, "John", "Collins", 218, &found) == 0 && found == 0);
    style_db_free(db);
    remove(in(sub, "second_names.dat"));
    /* A table that runs past its file: the staff table, the non-player table, a name table. No database. */
    uint8_t index[8 + 3 * 0x43];
    for (int t = 0; t < 3; t++) {
        memset(index, 0, sizeof index);
        strcpy((char *)index + 8, "staff.dat");
        put32(index + 8 + 0x33, 6); put32(index + 8 + 0x37, t == 0 ? 1000 : PEOPLE); put32(index + 8 + 0x3b, 0x20);
        put32(index + 8 + 0x3f, 1);
        strcpy((char *)index + 8 + 0x43, "staff.dat");
        put32(index + 8 + 0x43 + 0x33, 9); put32(index + 8 + 0x43 + 0x37, t == 1 ? 1000 : NON_PLAYERS);
        put32(index + 8 + 0x43 + 0x3b, 0x20 + PEOPLE * 0x9d); put32(index + 8 + 0x43 + 0x3f, 2);
        strcpy((char *)index + 8 + 2 * 0x43, "first_names.dat");
        put32(index + 8 + 2 * 0x43 + 0x33, 13); put32(index + 8 + 2 * 0x43 + 0x37, t == 2 ? 1000 : NAMES);
        put32(index + 8 + 2 * 0x43 + 0x3f, 1);
        write_file(dir, "index.dat", index, sizeof index);
        why[0] = 0;
        CHECK(style_db_read(dir, NULL, why, sizeof why) == NULL && strstr(why, "runs past"));
    }
    put32(index + 8 + 2 * 0x43 + 0x37, NAMES);              /* the same index with fitting tables reads */
    write_file(dir, "index.dat", index, sizeof index);
    db = style_db_read(dir, NULL, why, sizeof why);
    CHECK(db && style_db_people(db) == NON_PLAYERS);
    uint32_t none = 9;
    style_db_list(db, &none);
    CHECK(none == 0);                                       /* no club table in the index: no list, marks still */
    style_db_free(db);
    remove(in(dir, "index.dat"));
    remove(in(dir, "club.dat"));
    CHECK(style_db_read(dir, NULL, why, sizeof why) == NULL);
    remove(in(dir, "First_Names.dat"));
    remove(in(dir, "second_names.dat"));
    remove(in(dir, "staff.dat"));
}

/* The 3.9.68 database: the marks of each record are its non-blank values. */
static void test_real(const char *data)
{
    char why[200] = "";
    StyleDb *db = style_db_read(data, NULL, why, sizeof why);
    if (!db) {
        printf("skip: no database in %s (%s)\n", data, why);
        return;
    }
    CHECK(style_db_people(db) == 30865);
    /* The researched managers of clubs by band, counted apart by run-logs/088-style-rule2/dblist.py. */
    static const uint32_t want[STYLE_BANDS] = {43, 60, 85, 85, 67, 69, 50, 34, 18, 16};
    uint32_t ln = 0, per[STYLE_BANDS] = {0};
    const StyleFirstDay *l = style_db_list(db, &ln);
    for (uint32_t i = 0; i < ln; i++) per[l[i].band]++;
    CHECK(ln == 527 && !memcmp(per, want, sizeof per));
    printf("3.9.68: first-day list of the database, %u researched managers\n", ln);
    style_db_free(db);
    FILE *f = fopen(in(data, "staff.dat"), "rb");
    if (!f) { CHECK(f != NULL); return; }
    fseek(f, 26586694, SEEK_SET);                   /* the non-player table of the 3.9.68 index.dat */
    uint8_t *rows = malloc(30865u * STYLE_ROW);
    CHECK(fread(rows, STYLE_ROW, 30865, f) == 30865);
    fclose(f);
    CHECK(style_marks_from_rows(rows, 30865, STYLE_ROW));
    uint32_t blank[STYLE_ATTRS] = {0}, wrong = 0;
    for (uint32_t i = 0; i < 30865; i++)
        for (int b = 0; b < STYLE_ATTRS; b++) {
            int8_t v = (int8_t)rows[i * STYLE_ROW + style_offsets[b]];
            int researched = v >= 1 && v <= 20;
            blank[b] += !researched;
            wrong += researched != ((style_marks_get(i) >> b) & 1);
        }
    CHECK(wrong == 0);
    /* The blank counts of the 3.9.68 files, counted apart by run-logs/088-style-marks/dbcheck.py. */
    CHECK(blank[0] == 27441 && blank[1] == 28393 && blank[2] == 26974 && blank[3] == 28566);
    for (int b = 0; b < STYLE_ATTRS; b++) CHECK(style_marks_total(b) == 30865 - blank[b]);
    printf("3.9.68: blank Attacking %u, Directness %u, Motivating %u, Pressing %u of 30865\n", blank[0], blank[1],
           blank[2], blank[3]);
    style_marks_reset();
    free(rows);
}

int main(int argc, char **argv)
{
    if (argc < 2) return 2;
    CHECK(style_offsets[0] == 0x0e && style_offsets[1] == 0x13 && style_offsets[2] == 0x1b && style_offsets[3] == 0x1f);
    test_rows();
    test_choose();
    test_part(argv[1]);
    test_db(argv[1]);
    if (argc > 2) test_real(argv[2]);
    if (bad) printf("%d checks failed\n", bad);
    else printf("style marks: all checks passed\n");
    return bad != 0;
}
