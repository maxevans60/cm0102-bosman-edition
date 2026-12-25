/* The Veikkausliiga in the seasons with no relegation play-off (0.7.3 slice 4, open item 284). */
#include "win.h"
#include "../rt_host.h"
#include "season.h"
#include "season_change.h"
#include "season_fin_first.h"
#include "season_sizes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_STAGES 0x0cu           /* the stage slots */
#define COMP_STAGE_COUNT 0x2cu      /* s32 */
#define COMP_STAGE_NOW 0x30u        /* s32: -1 before the first stage */
#define COMP_YEAR 0x40u             /* s16: the edition */
#define DOWN_PLAYOFF 0xc0u          /* s8: relegation play-off places (0x595ce7) */
#define STAGES_PLAYOFF 4            /* the class's count (0x592f1a) */
#define STAGES_NONE 3               /* groups, promotion play-off, relegation play-off of the First Division */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* 1 when the edition of the object plays no relegation play-off. */
static int no_playoff(uint32_t obj)
{
    if (!season_sizes_on() || !season_changing_rules()) return 0;
    int year = season_change_is_creating() ? season_start_year() : (int16_t)rd16(g_mem, obj + COMP_YEAR);
    return season_places_fin_no_playoff(year);
}

void season_sizes_fin_rules(uint32_t obj, const char *file)
{
    if (!readable(obj) || !file || strcmp(file, "fin_prm") || !no_playoff(obj)) return;
    g_mem[obj + DOWN_PLAYOFF] = 0;
    if (getenv("RECOMP_SIZE_LOG"))
        fprintf(stderr, "recomp: league sizes: fin_prm %d: no relegation play-off\n",
                (int16_t)rd16(g_mem, obj + COMP_YEAR));
}

/* FinFirst::set_up_rules (thiscall, no arguments; the constructor calls it at 0x592f31, start_new_season at
 * 0x593cb9). */
void o_00593b80(void);
RT_WRAP(00593b80, fin_first_rules)
{
    uint32_t self = cpu.ecx;
    /* 0.7.4 slice 16: an edition of one table has its own clubs, rules and stages (season_fin_first.c). */
    season_fin_first_before_rules(self);
    if (rt_unwinding) return;
    cpu.ecx = self;
    o_00593b80();
    if (rt_unwinding || season_fin_first_after_rules(self)) return;
    if (!readable(self) || (int32_t)rd32(g_mem, self + COMP_STAGE_NOW) != -1) return;
    int32_t count = (int32_t)rd32(g_mem, self + COMP_STAGE_COUNT);
    int off = no_playoff(self);
    if (off && count == STAGES_PLAYOFF) {
        wr32(g_mem, self + COMP_STAGE_COUNT, STAGES_NONE);
    } else if (!off && count == STAGES_NONE) {
        uint32_t slots = season_sizes_game_malloc(4u * STAGES_PLAYOFF);
        if (rt_unwinding || !slots) return;
        uint32_t old = rd32(g_mem, self + COMP_STAGES);
        if (readable(old)) season_sizes_game_free(old);
        if (rt_unwinding) return;
        wr32(g_mem, self + COMP_STAGES, slots);
        wr32(g_mem, self + COMP_STAGE_COUNT, STAGES_PLAYOFF);
    } else {
        return;
    }
    if (getenv("RECOMP_SIZE_LOG"))
        fprintf(stderr, "recomp: league sizes: fin_first %d: %d stages\n", (int16_t)rd16(g_mem, self + COMP_YEAR),
                (int32_t)rd32(g_mem, self + COMP_STAGE_COUNT));
}
