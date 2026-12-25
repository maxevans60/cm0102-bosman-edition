/* The League of Ireland First Division at its real count (0.7.2 league sizes, slice 13; spec
 * the research notes). */
#include "win.h"
#include "season_sizes.h"

#include <stdio.h>
#include <string.h>

#define COMP_STAGES 0xcu        /* the stage array (IreFirst::IreFirst 0x634cb4..0x634cbe: malloc 4) */
#define COMP_STAGE_COUNT 0x2cu  /* s32: IreFirst::IreFirst sets 1 (0x634cad) */
#define COMP_STAGE_NOW 0x30u    /* s32: -1 before the play-off (IreFirst::start_new_season 0x635b96) */
#define COMP_YEAR 0x40u         /* s16: the edition */
#define COMP_MEETINGS 0x3cu     /* s16: meetings of each pair */
#define UP 0xbeu                /* s8: IreFirst::set_up_rules 0x635aa0 sets 1 (0x635add) */
#define UP_PLAYOFF 0xbfu        /* s8: IreFirst::set_up_rules 0x635aa0 sets 1 (0x635ae3) */
#define DOWN_PLAYOFF 0xc0u      /* s8: IrePrm::set_up_rules 0x63a900 sets 1 (0x63a957) */
#define MOST_FIRST 12           /* IreFirst::create_table 0x635910: cmp ax, 0xc at 0x635979 */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }   /* as season_sizes.c */
#define MOST_PLACES 30          /* season_sizes.c set_places: the most places of a row */
#define LEAST_CLUBS 2u          /* season_sizes.c MIN_CLUBS: the least count that the engine plans */

uint32_t rt_ire_first_least(uint32_t obj, uint32_t original)
{
    /* Not only a planned template: the club moves (season_clubs.c data_class_count) leave fewer than 9 whenever the
     * sizes are on, and a season whose template had no room must still make its table. */
    (void)obj;
    return season_sizes_on() ? LEAST_CLUBS : original;
}

uint32_t rt_ire_first_meetings(uint32_t obj, uint32_t original)
{
    if (!season_sizes_planned(obj)) return original;
    int m = (int16_t)rd16(g_mem, obj + COMP_MEETINGS);
    return m >= 1 && m <= 4 ? (uint32_t)m : original;
}

int season_sizes_irl_class_meetings(const char *file, int n, int row_meetings)
{
    if (!file || row_meetings) return 0;
    if (!strcmp(file, "ire_first")) return n == 9 || n == 10 ? 4 : 3;
    /* IrePrm::create_table 0x63a740: 4 meetings for 10 clubs (0x63a7be), 3 for 12 (0x63a7c6); grown from gap row 2. */
    if (!strcmp(file, "ire_prm")) return n == 10 ? 4 : 3;
    return 0;
}

/* Gap 43. */
uint32_t rt_ire_prm_down(uint32_t obj, uint32_t original)
{
    if (!season_sizes_on()) return original;
    int down = season_sizes_row_down(obj, "ire_prm");
    return down >= 0 && down <= MOST_PLACES ? (uint32_t)down : original;
}

/* Open item 251: the seasons whose Premier Division row has no play-off ("none": rows wal-nir-irl-66 2003/04, 166
 * 2007/08, 391 2016/17; real life 2004, 2008 and 2017: the direct places only, then 10 to 12 or 12 to 10). */
static int no_playoff(uint32_t obj)
{
    const char *p = season_sizes_row_playoffs(obj, "ire_prm");
    return p && !strcmp(p, "none");
}

uint32_t rt_ire_prm_playoff(uint32_t obj, uint32_t original)
{
    if (!season_sizes_on()) return original;
    return no_playoff(obj) ? 0u : original;
}

void season_sizes_irl_rules(uint32_t obj, const char *file)
{
    if (!file) return;
    /* With the sizes off the original's places stand. */
    if (!season_sizes_on() && strcmp(file, "ire_first")) return;
    if (!strcmp(file, "ire_prm")) {
        if (no_playoff(obj)) g_mem[obj + DOWN_PLAYOFF] = 0;
        return;
    }
    if (strcmp(file, "ire_first")) return;
    int none = season_sizes_on() && no_playoff(obj);
    if (none) g_mem[obj + UP_PLAYOFF] = 0;
    /* Item 251b: the row's "up" is the direct places, and the play-off with the Premier Division is apart ("2 (pos
     * 1,2)" and "pos 3: promotion/relegation play-off" in row 2010, the real 2011). */
    int up = season_sizes_row_up(obj, file);
    if (up >= 0 && up <= MOST_PLACES) g_mem[obj + UP] = (uint8_t)up;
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
        fprintf(stderr, "recomp: league sizes: ire_first %d: no play-off with the Premier Division\n",
                (int16_t)rd16(g_mem, obj + COMP_YEAR));
}

/* The counts that the create_table of an Irish class takes. */
int season_sizes_irl_takes(const char *file, int n)
{
    if (!file) return 0;
    if (!strcmp(file, "ire_prm")) return n == 10 || n == 12;
    if (!strcmp(file, "ire_first")) return n >= (int)LEAST_CLUBS && n <= MOST_FIRST;
    return 0;
}
