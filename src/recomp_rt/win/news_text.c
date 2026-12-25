/* News items of a match that write no text (issues 161 and 162 of 0.7.3). */
#include "win.h"
#include "news_text.h"
#include "season_intl.h"
#include "../rt.h"

#include <stdio.h>

#define TYPE_GROUP 12u                  /* League::announce_team_status 0x686720: no fixture */
#define TYPE_MATCH 16u
#define COMPS 0x00adadfcu               /* the competition objects, by id */
#define READ_FIXTURE 0x004b0010u        /* cdecl (item, fixture, signed char *slot) */
#define COMP_FATE_TEXT 0x0048c6d0u      /* thiscall, 10 arguments, ret 0x28 */
#define GROUP_NEWS 0x004b4590u          /* cdecl (team, group code, competition record, fate, full, text) */
#define FIRST_SLOT 5u                   /* 0x77e314 */
#define FIXTURE_SIZE 0x100u             /* the reader writes fields up to +0x4c */
#define LOG_LIMIT 20
#define EMPTY_LOG_LIMIT 500             /* a fault: the test reads these lines */
#define OCEANIA_VTABLE 0x00970d78u      /* WcOceaniaLeague */
#define OCEANIA_FINALS 3                /* the finals of the tournament of season_wcq26.c */
#define NAME_SEMI_FINAL 0x82u           /* round name codes of comp_util 0x4b4850 */
#define NAME_FINAL 0x96u
#define NAME_PLAYOFF 0xa0u

#define SLOT(item, k) ((item) + 5u + 4u * (uint32_t)(k))   /* NewsItem::get_slot 0x785845 */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* The arguments of the call at 0x77e370, in the order of the callee. */
static void write_match_text(uint32_t item, uint32_t comp, uint32_t text, uint32_t full)
{
    Cpu saved = cpu;
    cpu.esp -= FIXTURE_SIZE + 0x10u;
    uint32_t fixture = cpu.esp + 0x10u, slot_at = fixture + FIXTURE_SIZE - 4u;
    wr32(g_mem, slot_at, FIRST_SLOT);
    uint32_t read[3] = {item, fixture, slot_at};
    rt_callback(READ_FIXTURE, 3, read);
    if (rt_unwinding) return;
    int next = (int8_t)rd8(g_mem, slot_at);
    /* Both rounds of the tournament take the name code of round 0 (season_nl_path_round), so the finals take their
     * own name here. */
    if (rd32(g_mem, comp) == OCEANIA_VTABLE && (int8_t)rd8(g_mem, fixture + 0x42u) == OCEANIA_FINALS &&
        rd16(g_mem, fixture + 0x30u) == NAME_SEMI_FINAL)
        wr16(g_mem, fixture + 0x30u, NAME_FINAL);
    /* The full text of a final with stage code 0 says that the team won the competition (0x4b2808, 0x4b2815). */
    if (full && (int16_t)rd16(g_mem, fixture + 0x30u) / 10 == NAME_FINAL / 10 && !rd16(g_mem, fixture + 0x32u))
        wr16(g_mem, fixture + 0x32u, NAME_PLAYOFF);
    uint32_t args[10] = {rd32(g_mem, SLOT(item, 0)), (uint32_t)(int8_t)rd8(g_mem, SLOT(item, 2)),
                         (uint32_t)(int8_t)rd8(g_mem, fixture + 0x42u), rd16(g_mem, fixture + 0x32u), fixture,
                         rd16(g_mem, SLOT(item, next)), rd32(g_mem, SLOT(item, 4)),
                         (uint32_t)(int8_t)rd8(g_mem, SLOT(item, 3)), full, text};
    cpu.ecx = comp;
    rt_callback(COMP_FATE_TEXT, 10, args);
    if (!rt_unwinding) cpu = saved;
}

/* The item of a group (type 12, the arguments of the call at 0x77defe). */
static void write_group_text(uint32_t item, uint32_t comp, uint32_t text, uint32_t full)
{
    Cpu saved = cpu;
    int fate = (int8_t)rd8(g_mem, SLOT(item, 3));
    uint32_t team = rd32(g_mem, SLOT(item, 0)), code = rd16(g_mem, SLOT(item, 4));
    if (fate == 6 || fate == 7 || fate == -2) {
        uint32_t args[6] = {team, code, rd32(g_mem, comp + 4u), (uint32_t)fate, full, text};
        rt_callback(GROUP_NEWS, 6, args);
    } else if (fate == 0 || fate == 1 || fate == 2 || fate == 3 || fate == 5) {
        uint32_t args[10] = {team, (uint32_t)fate, (uint32_t)(int8_t)rd8(g_mem, SLOT(item, 2)), code, 0, 0,
                             rd32(g_mem, SLOT(item, 5)), 0, full, text};
        cpu.ecx = comp;
        rt_callback(COMP_FATE_TEXT, 10, args);
    }
    if (!rt_unwinding) cpu = saved;
}

void news_text_written(uint32_t item, uint32_t text, uint32_t full)
{
    static int shared_logged, empty_logged;
    if (!season_intl_on() || !readable(text) || rd32(g_mem, text)) return;
    uint32_t type = rd32(g_mem, item), comps = rd32(g_mem, COMPS), id = rd32(g_mem, SLOT(item, 1));
    uint32_t comp = (type == TYPE_MATCH || type == TYPE_GROUP) && readable(comps) ? rd32(g_mem, comps + 4u * id) : 0;
    if (readable(comp)) {
        if (type == TYPE_MATCH) write_match_text(item, comp, text, full);
        else write_group_text(item, comp, text, full);
        if (rt_unwinding) return;
    }
    uint32_t written = rd32(g_mem, text);
    if (written ? shared_logged++ < LOG_LIMIT : empty_logged++ < EMPTY_LOG_LIMIT)
        fprintf(stderr, "recomp: news: item of type %u, competition %u wrote no text: %s%.120s\n", type, id,
                written ? "shared text: " : "still empty", written ? (const char *)g_mem + written : "");
}
