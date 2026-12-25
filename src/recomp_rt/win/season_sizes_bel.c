/* The Belgian Second Division at its real sizes: the row that the third tier's promotion play-off reads (0.7.2 league
 * sizes, slice 10, D22; spec docs/specs/2026-11-13-league-sizes-0.7.2-spec.md). */
#include "win.h"
#include "season_sizes.h"

#define LEAGUES 0xadadfcu           /* the competition objects by id */
#define THIRD_ABOVE 0x1cu           /* BelThird: the id of the division above (0x423a6a) */
#define COMP_CLUBS 0x3eu            /* s16 */
#define ROW_SIZE 0x3bu
#define CLASS_ROW 15                /* 0x423a80: + 0x375 */
#define FROM_BOTTOM 3

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

int season_sizes_bel_third_row(uint32_t second)
{
    if (!season_sizes_on() || !readable(second)) return CLASS_ROW;
    int n = (int16_t)rd16(g_mem, second + COMP_CLUBS);
    return n > FROM_BOTTOM && n <= 60 ? n - FROM_BOTTOM : CLASS_ROW;
}

uint32_t rt_bel_third_row(uint32_t third, uint32_t original)
{
    if (!season_sizes_on() || !readable(third)) return original;
    uint32_t leagues = rd32(g_mem, LEAGUES);
    int32_t id = (int32_t)rd32(g_mem, third + THIRD_ABOVE);
    if (!readable(leagues) || id < 0 || id > 0xffff) return original;
    uint32_t second = rd32(g_mem, leagues + 4u * (uint32_t)id);
    if (!readable(second)) return original;
    return (uint32_t)season_sizes_bel_third_row(second) * ROW_SIZE;
}
