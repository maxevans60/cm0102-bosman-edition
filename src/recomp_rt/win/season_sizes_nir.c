/* The Irish League (Northern Ireland) at the places of its rows (0.7.2 league sizes, slice 13, items 271 and 272;
 * spec the research notes). */
#include "win.h"
#include "season_sizes.h"
#include "season_den_groups.h"
#include "season_uk_po_plan.h"

#include <stdio.h>
#include <string.h>

#define COMP_STAGES 0xcu        /* the stage array (NirFirst::NirFirst 0x78b010 stores it at 0x78b08e) */
#define COMP_STAGE_COUNT 0x2cu  /* s32: NirFirst::NirFirst sets 1 (0x78b07d) */
#define COMP_STAGE_NOW 0x30u    /* s32: -1 before the play-off (NirFirst::start_new_season 0x78be76) */
#define COMP_YEAR 0x40u         /* s16: the edition */
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define MOST_PLACES 30          /* season_sizes.c set_places: the most places of a row */

/* The record of a key id: [0xae23d0] + id x 0x6b (as season_arg_third_record, 0x40689d..0x4068b6). */
#define RECORDS 0xae23d0u
#define RECORD_SIZE 0x6bu
#define KEY_DEN_LOWER 0x9cf764u /* A Lower Division, of the Danish clubs below (DenPrm 0x553d8f) */
#define KEY_NIR_LOWER 0x9cf8b8u /* "northern ireland lower division" (NirCup::collect_entrants 0x78ad61) */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }   /* as season_sizes.c */

/* The lower division of the nation of a lowest division of the game, by file. */
static const struct {
    const char *file;
    uint32_t key;
} lowers[] = {
    {"nir_first", KEY_NIR_LOWER},
    {"den_second", KEY_DEN_LOWER},      /* 0.7.4 slice 15b: season_den_groups.c */
};

static uint32_t record_of(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key);
    uint32_t table = rd32(g_mem, RECORDS);
    return id >= 0 && readable(table) ? table + (uint32_t)id * RECORD_SIZE : 0;
}

uint32_t season_sizes_nation_lower(const char *file)
{
    if (!file || !season_sizes_on()) return 0;
    for (size_t i = 0; i < sizeof lowers / sizeof lowers[0]; i++)
        if (!strcmp(file, lowers[i].file))
            return lowers[i].key == KEY_DEN_LOWER && !season_den2_sized() ? 0 : record_of(lowers[i].key);
    return 0;
}

int season_sizes_in_nation_lower(uint32_t record)
{
    if (!season_sizes_on() || !readable(record)) return 0;
    for (size_t i = 0; i < sizeof lowers / sizeof lowers[0]; i++) {
        int32_t id = (int32_t)rd32(g_mem, lowers[i].key);
        if (lowers[i].key == KEY_DEN_LOWER && !season_den2_sized()) continue;
        if (id >= 0 && rd32(g_mem, record) == (uint32_t)id) return 1;
    }
    return 0;
}

/* 1 when the Premier Division's row of the edition of obj has no play-off with the First Division (2020/21: only the
 * European play-off). */
static int no_playoff(uint32_t obj)
{
    const char *p = season_sizes_row_playoffs_text(obj, "nir_prm");
    return p && uk_prm_no_tie(p);
}

static void put(uint32_t obj, uint32_t at, int n)
{
    if (n >= 0 && n <= MOST_PLACES) g_mem[obj + at] = (uint8_t)n;
}

void season_sizes_nir_rules(uint32_t obj, const char *file)
{
    if (!file) return;
    int prm = !strcmp(file, "nir_prm");
    if (!prm && strcmp(file, "nir_first")) return;
    /* With the sizes off the original's places stand. */
    if (!season_sizes_on() && prm) return;
    int none = no_playoff(obj);
    if (prm) {
        /* The row's "down" is the direct places ("1 (pos 16)"), the play-off apart ("pos 15: promotion/relegation
         * play-off"). */
        put(obj, DOWN, season_sizes_row_down(obj, file));
        if (none) g_mem[obj + DOWN_PLAYOFF] = 0;
        return;
    }
    put(obj, UP, season_sizes_row_up(obj, file));
    /* The relegation places only with changing rules on, and only as many as the step can replace from the lower
     * division (review: with changing rules off no club goes down, so the class's 0 stays). */
    put(obj, DOWN, season_sizes_nation_lower(file) ? season_sizes_lower_shown(obj, file) : -1);
    if (none) g_mem[obj + UP_PLAYOFF] = 0;
    /* Only before the play-off stage: the constructor and start_new_season call set_up_rules with +0x30 -1. */
    if ((int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) != -1) return;
    if (!none && !readable(rd32(g_mem, obj + COMP_STAGES))) {
        uint32_t arr = season_sizes_game_malloc(4);
        if (!arr) return;
        wr32(g_mem, arr, 0);
        wr32(g_mem, obj + COMP_STAGES, arr);
    }
    wr32(g_mem, obj + COMP_STAGE_COUNT, none ? 0u : 1u);
    if (none)
        fprintf(stderr, "recomp: league sizes: nir_first %d: no play-off with the Premier Division\n",
                (int16_t)rd16(g_mem, obj + COMP_YEAR));
}
