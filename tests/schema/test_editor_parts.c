/* The save parts of Bosman Editor (src/recomp_rt/win/editor_parts.c, spec slice 2): the schema mark that every save
 * gets, and the edited part that the game reads, shows and carries into each later save.
 * Usage: editor_parts_test <work folder>. It writes small save containers there. */
#include "editor_parts.h"
#include "save_part.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(c, ...) do { if (!(c)) { failures++; printf("FAIL  line %d: ", __LINE__); printf(__VA_ARGS__); \
                               printf("\n"); } } while (0)

static uint32_t get32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }

/* An empty save container of this version (1 stores the parts, 2 codes them), with one part "general.dat". */
static void make_save(const char *path, uint32_t version)
{
    static uint8_t head[12 + 1000 * 0x10c];
    memset(head, 0, sizeof head);
    put32(head, version);
    FILE *f = fopen(path, "wb");
    if (!f) { printf("FAIL  cannot write %s\n", path); exit(1); }
    fwrite(head, 1, sizeof head, f);
    fclose(f);
    uint8_t general[40];
    memset(general, 'g', sizeof general);
    if (save_part_add(path, "general.dat", general, sizeof general)) { printf("FAIL  no general.dat\n"); exit(1); }
}

static int read_part(const char *path, const char *name, uint8_t **data, uint32_t *size)
{
    return save_part_read(path, name, 0, 1u << 24, data, size);
}

/* The edited part of version 1 with this app release and count. */
static void edited_v1(uint8_t out[EDITOR_EDITED_SIZE], const char *app, uint32_t count)
{
    memset(out, 0, EDITOR_EDITED_SIZE);
    put32(out, 1);
    put32(out + 4, EDITOR_EDITED_SIZE);
    snprintf((char *)out + EDITOR_EDITED_APP_AT, EDITOR_EDITED_APP_SIZE, "%s", app);
    put32(out + EDITOR_EDITED_COUNT_AT, count);
    put32(out + EDITOR_EDITED_SCHEMA_AT, 1);
}

static void test_mark(const char *dir, uint32_t version)
{
    char path[1024];
    snprintf(path, sizeof path, "%s/mark-%u.sav", dir, version);
    make_save(path, version);
    editor_parts_reset();
    CHECK(editor_parts_write(path) == 0, "the mark is not written (container %u)", version);
    uint8_t *data = NULL;
    uint32_t size = 0;
    CHECK(read_part(path, EDITOR_MARK_PART, &data, &size) == 1, "no mark in the save (container %u)", version);
    if (data) {
        CHECK(size == EDITOR_MARK_SIZE, "mark size %u", size);
        CHECK(get32(data) == EDITOR_MARK_VERSION, "mark part version %u", get32(data));
        CHECK(get32(data + 4) == size, "mark length %u, size %u", get32(data + 4), size);
        CHECK(get32(data + EDITOR_MARK_SCHEMA_AT) == EDITOR_SCHEMA_VERSION, "schema version %u",
              get32(data + EDITOR_MARK_SCHEMA_AT));
        CHECK(!strcmp((const char *)data + EDITOR_MARK_GAME_AT, CM0102_VERSION), "game release \"%s\"",
              (const char *)data + EDITOR_MARK_GAME_AT);
    }
    free(data);
    data = NULL;
    CHECK(read_part(path, EDITOR_EDITED_PART, &data, &size) == 0, "a game that is not edited wrote an edited part");
    free(data);
    data = NULL;
    /* A second save of the same file (the original writes a new file each time, but the add replaces a part that is
     * there): still one mark. */
    CHECK(editor_parts_write(path) == 0, "the second write failed");
    CHECK(read_part(path, "general.dat", &data, &size) == 1 && size == 40, "general.dat is lost");
    free(data);
}

static void test_mark_bytes(void)
{
    uint8_t b[EDITOR_MARK_SIZE];
    editor_mark_bytes(b, "0.8.4-a-very-long-release-name-that-does-not-fit");
    CHECK(b[EDITOR_MARK_GAME_AT + EDITOR_MARK_GAME_SIZE - 1] == 0, "the game release text has no 0 byte");
    CHECK(!memcmp(b + EDITOR_MARK_GAME_AT, "0.8.4-a-very-long", 17), "the cut release text");
}

static void test_parse(void)
{
    uint8_t p[EDITOR_EDITED_SIZE + 16];
    EditorEdited e;

    edited_v1(p, "0.2.0", 3);
    editor_edited_parse(p, EDITOR_EDITED_SIZE, &e);
    CHECK(e.edited && !e.damaged && !strcmp(e.app, "0.2.0") && e.count == 3 && e.schema == 1,
          "version 1: edited %d damaged %d app %s count %u schema %u", e.edited, e.damaged, e.app, e.count, e.schema);

    /* A later version with more fields: the fields of version 1 are read. */
    edited_v1(p, "1.4.0", 7);
    put32(p, 2);
    put32(p + 4, sizeof p);
    editor_edited_parse(p, sizeof p, &e);
    CHECK(e.edited && !e.damaged && !strcmp(e.app, "1.4.0") && e.count == 7, "version 2: %s %u", e.app, e.count);

    /* Damaged parts still mark the game as edited. */
    edited_v1(p, "0.2.0", 3);
    put32(p + 4, 12);
    editor_edited_parse(p, EDITOR_EDITED_SIZE, &e);
    CHECK(e.edited && e.damaged && !strcmp(e.app, "unknown"), "short length: edited %d damaged %d app %s", e.edited,
          e.damaged, e.app);
    editor_edited_parse(p, 6, &e);
    CHECK(e.edited && e.damaged, "a part of 6 bytes");
    editor_edited_parse(NULL, 0, &e);
    CHECK(e.edited && e.damaged && !strcmp(e.app, "unknown"), "a part that could not be read");
    edited_v1(p, "", 1);
    put32(p, 0);
    editor_edited_parse(p, EDITOR_EDITED_SIZE, &e);
    CHECK(e.edited && e.damaged, "part version 0");

    /* Control bytes in the app text are not shown; a text with no 0 byte is cut. */
    edited_v1(p, "0.2\n0", 1);
    editor_edited_parse(p, EDITOR_EDITED_SIZE, &e);
    CHECK(!strcmp(e.app, "0.2?0"), "control byte: \"%s\"", e.app);
    edited_v1(p, "", 1);
    memset(p + EDITOR_EDITED_APP_AT, 'x', EDITOR_EDITED_APP_SIZE);
    editor_edited_parse(p, EDITOR_EDITED_SIZE, &e);
    CHECK(strlen(e.app) == EDITOR_EDITED_APP_SIZE - 1, "a full app text: %zu bytes", strlen(e.app));
    edited_v1(p, "", 1);
    editor_edited_parse(p, EDITOR_EDITED_SIZE, &e);
    CHECK(!strcmp(e.app, "unknown"), "an empty app text: \"%s\"", e.app);
}

static void test_texts(void)
{
    EditorEdited e = {1, 0, "0.2.0", 3, 1};
    char out[600];
    editor_box_text("v3.9.68 match_pl.cpp 21030", &e, out, sizeof out);
    CHECK(!strcmp(out, "v3.9.68 match_pl.cpp 21030 - edited save (Bosman Editor 0.2.0)"), "box: \"%s\"", out);
    char long_text[1000];
    memset(long_text, 'a', sizeof long_text - 1);
    long_text[sizeof long_text - 1] = 0;
    editor_box_text(long_text, &e, out, sizeof out);
    CHECK(strlen(out) < sizeof out && strstr(out, "edited save (Bosman Editor 0.2.0)"),
          "a long box text loses the mark");
    editor_report_line(&e, out, sizeof out);
    CHECK(!strcmp(out, "Edited save: changed by Bosman Editor 0.2.0, 3 times\n"), "report: \"%s\"", out);
    EditorEdited d = {1, 1, "unknown", 0, 0};
    editor_report_line(&d, out, sizeof out);
    CHECK(!strcmp(out, "Edited save: changed by Bosman Editor (its edited part is damaged)\n"), "damaged: \"%s\"", out);
}

/* A load of an edited save, then a save: the new save holds the same bytes of the edited part, and the mark. A new
 * game (reset) writes no edited part. */
static void test_carry(const char *dir, uint32_t version)
{
    char a[1024], b[1024], c[1024];
    snprintf(a, sizeof a, "%s/edited-%u.sav", dir, version);
    snprintf(b, sizeof b, "%s/resaved-%u.sav", dir, version);
    snprintf(c, sizeof c, "%s/new-%u.sav", dir, version);
    make_save(a, version);
    make_save(b, version);
    make_save(c, version);
    uint8_t p[EDITOR_EDITED_SIZE + 5];
    edited_v1(p, "0.2.0", 2);
    put32(p, 2);                        /* a later version: its bytes go through unchanged */
    put32(p + 4, sizeof p);
    memcpy(p + EDITOR_EDITED_SIZE, "\x81\x81\x81zz", 5);
    CHECK(save_part_add(a, EDITOR_EDITED_PART, p, sizeof p) == 0, "cannot add the edited part");
    editor_parts_load(a);
    const EditorEdited *e = editor_parts_edited();
    CHECK(e->edited && !strcmp(e->app, "0.2.0") && e->count == 2, "the load: edited %d app %s", e->edited, e->app);
    CHECK(editor_parts_write(b) == 0, "the save of the edited game failed");
    uint8_t *data = NULL;
    uint32_t size = 0;
    CHECK(read_part(b, EDITOR_EDITED_PART, &data, &size) == 1 && size == sizeof p && !memcmp(data, p, size),
          "the new save does not hold the same edited part (container %u)", version);
    free(data);
    data = NULL;
    CHECK(read_part(b, EDITOR_MARK_PART, &data, &size) == 1, "the new save of the edited game has no mark");
    free(data);
    data = NULL;

    editor_parts_load(c);               /* a save with no edited part */
    CHECK(!editor_parts_edited()->edited, "a save with no edited part loads as edited");
    editor_parts_load(a);
    editor_parts_reset();
    CHECK(!editor_parts_edited()->edited, "reset keeps the edited part");
    CHECK(editor_parts_write(c) == 0 && read_part(c, EDITOR_EDITED_PART, &data, &size) == 0,
          "a new game wrote an edited part");
    free(data);
    editor_parts_load(NULL);
    CHECK(!editor_parts_edited()->edited, "a load with no file is edited");
}

/* A damaged edited part (its size above the largest the game reads): the game stays edited and writes a part of
 * version 1 with app "unknown" into the next save. */
static void test_damaged_carry(const char *dir)
{
    char a[1024], b[1024];
    snprintf(a, sizeof a, "%s/damaged.sav", dir);
    snprintf(b, sizeof b, "%s/damaged-resaved.sav", dir);
    make_save(a, 1);
    make_save(b, 1);
    uint32_t n = EDITOR_EDITED_MAX + 1;
    uint8_t *big = calloc(1, n);
    put32(big, 1);
    put32(big + 4, n);
    CHECK(save_part_add(a, EDITOR_EDITED_PART, big, n) == 0, "cannot add the big part");
    free(big);
    editor_parts_load(a);
    const EditorEdited *e = editor_parts_edited();
    CHECK(e->edited && e->damaged, "a part above the limit: edited %d damaged %d", e->edited, e->damaged);
    CHECK(editor_parts_write(b) == 0, "the save failed");
    uint8_t *data = NULL;
    uint32_t size = 0;
    CHECK(read_part(b, EDITOR_EDITED_PART, &data, &size) == 1 && size == EDITOR_EDITED_SIZE, "no fresh part");
    if (data) {
        EditorEdited back;
        editor_edited_parse(data, size, &back);
        CHECK(back.edited && !back.damaged && !strcmp(back.app, "unknown") && back.count == 1 && back.schema == 0,
              "fresh part: app %s count %u schema %u", back.app, back.count, back.schema);
    }
    free(data);
    editor_parts_reset();
}

int main(int argc, char **argv)
{
    if (argc != 2) { fprintf(stderr, "usage: editor_parts_test <work folder>\n"); return 2; }
    test_mark(argv[1], 1);
    test_mark(argv[1], 2);
    test_mark_bytes();
    test_parse();
    test_texts();
    test_carry(argv[1], 1);
    test_carry(argv[1], 2);
    test_damaged_carry(argv[1]);
    printf(failures ? "FAIL  %d checks\n" : "PASS\n", failures);
    return failures != 0;
}
