/* Stage slots after a load (0.6.0 load sweep, the research notes, O162). */
#include "win.h"
#include "season_subgroups.h"
#include "season_den_groups.h"
#include "season.h"
#include "season_load.h"
#include "season_divisions.h"
#include "season_split.h"
#include "season_jap_vision.h"
#include "season_nl.h"
#include "../rt_host.h"

#include <stdlib.h>
#include <string.h>

#define STAGES 0xcu                     /* Comp ** */
#define STAGE_COUNT 0x2cu               /* s32 */
#define STAGE_NOW 0x30u                 /* s32 */
#define MAX_SLOTS 64

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int season_game(void)
{
    const char *v = getenv("RECOMP_LOAD_CLEAR");
    if (v && !strcmp(v, "off")) return 0;
    return season_code_on() && (season_start_year() != SEASON_FIRST_YEAR || season_changing_rules());
}

void season_load_clear_stages(uint32_t obj)
{
    if (!season_game() || !readable(obj)) return;
    uint32_t arr = rd32(g_mem, obj + STAGES);
    if (!readable(arr)) return;
    int32_t count = (int32_t)rd32(g_mem, obj + STAGE_COUNT), now = (int32_t)rd32(g_mem, obj + STAGE_NOW);
    int32_t slots = rt_is_block(arr) ? (int32_t)(rt_block_size(arr) / 4u) : count;
    if (slots > MAX_SLOTS) slots = MAX_SLOTS;
    if (now < -1) now = -1;
    for (int32_t i = now + 1; i < slots; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
}

/* League::load, thiscall (by_comp_id) ret 4, eax 1 when the file loads. */
void o_00687b10(void);
RT_WRAP(00687b10, league_load)
{
    uint32_t obj = cpu.ecx;
    o_00687b10();
    if (!rt_unwinding && cpu.eax) season_load_clear_stages(obj);
    if (!rt_unwinding && cpu.eax) season_divisions_loaded(obj);    /* the 3. Liga stage slot */
    if (!rt_unwinding && cpu.eax) season_club_world_loaded(obj);   /* the table of a Form K parent */
    if (!rt_unwinding && cpu.eax) season_split_loaded(obj);        /* the table order after a split (slice 7) */
    if (!rt_unwinding && cpu.eax) season_subgroups_loaded(obj);    /* the table order of a subgroups season (S14) */
    if (!rt_unwinding && cpu.eax) season_jap_vision_loaded(obj);   /* the table order of Japan 2026 (slice 22) */
    if (!rt_unwinding && cpu.eax) season_den2_loaded(obj);         /* the Danish 2nd Divisions (slice 15b) */
    if (!rt_unwinding && cpu.eax) season_gold_cup_loaded(obj);     /* F422: a stale Gold Cup group A count */
}
