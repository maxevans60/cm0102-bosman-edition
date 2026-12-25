/* The injury records at a new game (0.6.0 slice 15). */
#include "win.h"
#include "season_names.h"
#include "tier_a.h"

#include <stdio.h>

#define STAFF_TABLE 0xae23bcu       /* the staff table, 0x6e bytes a staff */
#define STAFF_SIZE 0x6eu

static int in_init;                 /* init_records runs */
static int loop_row = -1;           /* the staff row of the loop: the row of the outer add_injury call */
static int depth;                   /* add_injury calls in progress */

void o_0062cf70(void);
void o_0062d250(void);

/* Injury::init_records 0x62cf70, thiscall, no arguments. */
RT_WRAP(0062cf70, injury_init_records)
{
    in_init = season_game_changes();
    loop_row = -1;
    depth = 0;
    o_0062cf70();
    in_init = 0;
    depth = 0;
}

/* Injury::add_injury 0x62d250, thiscall, 8 arguments (ret 0x20 at 0x62dc8f). */
RT_WRAP(0062d250, injury_add_injury)
{
    if (tier_a_in_play()) {
        rt_ret_stdcall(0xffffffffu, 8);
        return;
    }
    if (!in_init) {
        o_0062d250();
        return;
    }
    uint32_t staff = rt_arg(2), table = rd32(g_mem, STAFF_TABLE);
    if (staff && table && staff >= table) {
        int row = (int)((staff - table) / STAFF_SIZE);
        if (depth == 0) loop_row = row;
        else if (row > loop_row) {
            fprintf(stderr, "recomp: injury records: staff row %d reached from row %d before its turn: no injury\n",
                    row, loop_row);
            rt_ret_stdcall(0xffffffffu, 8);
            return;
        }
    }
    depth++;
    o_0062d250();
    depth--;
}
