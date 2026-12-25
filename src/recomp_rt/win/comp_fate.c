/* The news of a group place (CM 01/02 Bosman Edition 0.8.9). */
#include "win.h"

#include <stdio.h>

#define GROUP_NEWS 0x004b4590u      /* cdecl (team, group code, competition record, status, full, text) */

void o_0048c6d0(void);
uint32_t season_round_name_enter(uint32_t comp);   /* season_round_names_game.c */
void season_round_name_leave(uint32_t saved);

/* Comp::build_fate_news_text, thiscall (team, status, stage, group code, fixture, ., ., ., full, text), ret 0x28. */
RT_WRAP(0048c6d0, comp_fate_text)
{
    int status = (int8_t)rt_arg(1);
    if (rt_arg(4) || (status != 6 && status != 7 && status != -2)) {
        o_0048c6d0();
        return;
    }
    static int logged;
    uint32_t record = rd32(g_mem, cpu.ecx + 4u);
    uint32_t a[6] = {rt_arg(0), rt_arg(3) & 0xffffu, record, (uint32_t)status, rt_arg(8), rt_arg(9)};
    if (logged++ < 20) fprintf(stderr, "recomp: news: group text of status %d, code %u\n", status, a[1]);
    Cpu saved = cpu;
    /* The full sentence names the group: in a league phase "League Phase", not "Group A". */
    uint32_t outer = season_round_name_enter(cpu.ecx);
    rt_callback(GROUP_NEWS, 6, a);
    season_round_name_leave(outer);
    if (rt_unwinding) return;
    cpu = saved;
    rt_ret_stdcall(0, 10);
}
