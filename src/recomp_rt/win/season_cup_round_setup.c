/* A cup round set up before it was drawn (0.6.2 open item 88). */
#include "win.h"
#include "season_ned_playoff.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROUNDS 0x3cu                    /* s16: the round count */
#define TIE_TABLE 0xadu                 /* the tie array of each round */
#define TIE_STATE 0x34u                 /* 0 not drawn, 1 drawn, 2 pending, 3 set up (0x51c633, 0x51cc56, 0x51cc79) */
#define SET_UP 0xabu                    /* s8: the next round to set up (0x51c871) */
#define DRAWN 0x45u                     /* 1 after the competition's draw (Comp::Comp 0x48c5bb, as
                                         * season_kind_cup_breaks.c);
                                         * set_up_round returns at once while
                                         * it is 0 (0x51c828..0x51c838). */
#define F_DRAW_ROUND 0x0051c410u        /* Cup::draw_round, thiscall (round) ret 4 */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int fix_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_ORIGINAL_FAULTS");
        on = !(v && !strcmp(v, "keep"));
    }
    return on;
}

void o_0051c800(void);

RT_WRAP(0051c800, cup_set_up_round)
{
    uint32_t cup = cpu.ecx;
    int arg = (int)rt_arg(0);
    if (season_ned_playoff_round_waits(cup, (int8_t)arg)) {     /* item 307: as its own wait 0x51c9ab, which gives 1 */
        rt_ret_stdcall(1, 1);
        return;
    }
    int rounds = readable(cup) ? (int16_t)rd16(g_mem, cup + ROUNDS) : 0, next = readable(cup) ? (int8_t)g_mem[cup + SET_UP] : -1;
    uint32_t all = readable(cup) ? rd32(g_mem, cup + TIE_TABLE) : 0;
    uint32_t ties = readable(all) && next >= 0 && next < rounds && rounds <= 64 ? rd32(g_mem, all + 4u * (uint32_t)next) : 0;
    if (fix_on() && readable(ties) && next != arg && arg >= 0 && arg < rounds && rd32(g_mem, cup + DRAWN) &&
        g_mem[ties + TIE_STATE] == 0) {
        Cpu saved = cpu;
        uint32_t a[1] = {(uint32_t)next};
        rt_callback(F_DRAW_ROUND, 1, a);
        if (rt_unwinding) return;
        cpu = saved;
        uint32_t record = rd32(g_mem, cup + 4);
        /* draw_round may wait instead (a club of a tie not known yet: the draw date a day on, 0x51c4e9) */
        int drawn = readable(rd32(g_mem, all + 4u * (uint32_t)next)) &&
                    g_mem[rd32(g_mem, all + 4u * (uint32_t)next) + TIE_STATE] != 0;
        fprintf(stderr, "recomp: cup: %.40s round %d %s before its set-up (set_up_round of round %d)\n",
                readable(record) ? win_str(record + 4) : "?", next, drawn ? "is drawn" : "waits for its draw", arg);
    }
    o_0051c800();
}
