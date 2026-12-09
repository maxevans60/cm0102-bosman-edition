/* The shape notes across a save and its load (season_shape_save, season_shape_load; season_shape.h). A loaded game
 * makes new competition objects, so before the notes file the report of a loaded leg lost every piece that a set-up
 * noted before the save: the 2017 to 2020 sweep of 6 December 2026 failed 38 format rows that way (form, europe,
 * rounds, title). The notes go to <save>.shapes by slot and come back onto the objects of the same slots. */
#include "season_shape.h"
#include "season_rules.h"
#include "season_split.h"
#include "season_sizes_arg.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

uint8_t *g_mem;

/* The objects of the report: before the save at 0x1000 and 0x2000, after the load at 0x5000 and 0x6000. */
static const uint32_t *objects;
static int count;
void season_report_each_object(void (*fn)(uint32_t obj, const char *slot, void *ctx), void *ctx)
{
    char slot[16];
    for (int i = 0; i < count; i++) {
        snprintf(slot, sizeof slot, "t%d", i);
        fn(objects[i], slot, ctx);
    }
}
int season_split_of(uint32_t obj, const char *file, int n, int meetings, SeasonSplit *sp)
{
    (void)obj, (void)file, (void)n, (void)meetings, (void)sp;
    return 0;
}
int season_split_meetings(uint32_t obj) { (void)obj; return 0; }
void season_arg_report_places(uint32_t obj, int *up, int *po_up, int *po_down, int *down)
{
    (void)obj, (void)up, (void)po_up, (void)po_down, (void)down;
}

static int failures;
static void expect(const char *what, const char *got, const char *want)
{
    if (strcmp(got, want)) {
        printf("FAIL  %s: got '%s', want '%s'\n", what, got, want);
        failures++;
    }
}

int main(void)
{
    char dir[] = "/tmp/shape_save_XXXXXX", save[256], key[1024];
    if (!mkdtemp(dir)) return 1;
    snprintf(save, sizeof save, "%s/soak.sav", dir);
    static const uint32_t before[] = {0x1000, 0x2000}, after[] = {0x5000, 0x6000}, fewer[] = {0x7000};
    season_shape_set_on(1);
    objects = before, count = 2;
    season_shape_form(0x1000, 2018, "3v6.1a,4v5.1a,W3vW4.1h");
    season_shape_title(0x1000, 2018, 6);
    season_shape_structure(0x1000, 2018, "zones");
    season_shape_cup(0x2000, 2018, 9, 0);
    season_shape_europe(0x3000, 2018, 4);          /* an object that the report no longer holds: not written */
    season_shape_save(save);

    /* The load: new objects at the same slots. */
    objects = after;
    season_shape_load(save);
    expect("form after the load", season_shape_form_of(0x5000, 2018), "3v6.1a,4v5.1a,W3vW4.1h");
    season_shape_key(0x5000, "aus_nsl", SEASON_KIND_COMP, 2018, key, sizeof key);
    expect("key of the first object", key, "zones form:3v6.1a,4v5.1a,W3vW4.1h title:6");
    season_shape_key(0x6000, "nir_cup", SEASON_KIND_CUP, 2018, key, sizeof key);
    expect("key of the cup", key, "cup rounds:9");
    season_shape_key(0x1000, "aus_nsl", SEASON_KIND_COMP, 2018, key, sizeof key);
    expect("the old address has no note", key, "comp");
    if (season_shape_lost()) printf("FAIL  notes lost in a whole load: %d\n", season_shape_lost()), failures++;

    /* F479: a later note of the same edition with no group step drops the groups of the first (the engine's row with a
     * group stage, then a cup form of knockout steps). Another season keeps its groups. */
    season_shape_cup(0x6000, 2002, 2, 1);
    season_shape_cup(0x6000, 2003, 3, 2);
    season_shape_cup(0x6000, 2002, 4, 0);
    season_shape_key(0x6000, "bra_nordeste", SEASON_KIND_CUP, 2002, key, sizeof key);
    expect("groups dropped by a later note", key, "cup rounds:4");
    season_shape_key(0x6000, "bra_nordeste", SEASON_KIND_CUP, 2003, key, sizeof key);
    expect("groups of another season kept", key, "cup cupgroups:2 rounds:3");

    /* A save without its notes file: the notes of the game before the load are dropped, nothing is lost. */
    char bare[256];
    snprintf(bare, sizeof bare, "%s/none.sav", dir);
    season_shape_load(bare);
    expect("no notes file", season_shape_form_of(0x5000, 2018), "");

    /* A file that names a slot with no object counts as lost (the check fails on it). */
    objects = fewer, count = 1;
    season_shape_load(save);
    if (!season_shape_lost()) printf("FAIL  a slot with no object is not lost\n"), failures++;

    char shapes[300];
    snprintf(shapes, sizeof shapes, "%s.shapes", save);
    unlink(shapes);
    rmdir(dir);
    printf(failures ? "FAILED: %d\n" : "PASS\n", failures);
    return failures != 0;
}
