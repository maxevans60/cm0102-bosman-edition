/* The holiday hold: faster days (#20) and repeatable test runs. */
#include "win.h"
#include "options.h"

#define HUMAN_BASE_ID_COUNT 0xae2364u      /* count of staff; humans are the last 16 rows */
#define HOLD_MS 2000u

static uint32_t stamps[16];

/* Evidence for both: the research notes (cur_player and the manager test at
 * 0xb74c26) and 2026-10-14-assistant-and-days-inventory.md (the manager is 0 for no manager). */
#define PLAYER_MANAGER 0xb74c26u           /* per player slot, 0x300 bytes apart: the manager */
#define PLAYER_SLOT 0xb77c7au              /* s16: the player slot that has the turn */

/* The index 0..15 of a human manager, or -1. A null manager is the one of the current player, as in
 * the original (0x5fdc30). */
static int human_slot(uint32_t manager)
{
    if (!manager) manager = rd32(g_mem, PLAYER_MANAGER + (uint32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
    if (!manager) return -1;
    int slot = (int)rd32(g_mem, manager) - (int)rd32(g_mem, HUMAN_BASE_ID_COUNT) + 16;
    return slot >= 0 && slot < 16 ? slot : -1;
}

void o_005fdd30(void);
void o_005fdc30(void);

/* Writes the holiday stamp, thiscall (u32 ms, manager *); 1 when written. */
RT_WRAP(005fdd30, holiday_stamp_set)
{
    int slot = -1;
    if (win_fixed_clock()) {
        slot = human_slot(rt_arg(1));
        if (slot >= 0) stamps[slot] = rt_arg(0);
        wr32(g_mem, cpu.esp + 4, 0);
    }
    o_005fdd30();
}

/* Reads the holiday stamp, thiscall (manager *). */
RT_WRAP(005fdc30, holiday_stamp_get)
{
    uint32_t manager = rt_arg(0);
    o_005fdc30();
    if (win_fixed_clock()) {
        int slot = human_slot(manager);
        if (slot >= 0) cpu.eax = stamps[slot];
    }
    if (options_bool(OPT_FASTER_DAYS)) cpu.eax -= HOLD_MS;
}
