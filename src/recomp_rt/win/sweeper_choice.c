/* A computer club takes a sweeper tactic only with a natural sweeper (0.8.9, season games). */
#include "win.h"
#include "season.h"
#include "sweeper_choice.h"

#include <stdlib.h>
#include <string.h>

#define BLOCK_MASKS 0x12du          /* tactic block: 11 u16 position masks */
#define M_MANAGER 0x1bu             /* MATCH_MAN: the side's manager, the club */
#define M_CLUB 0x2fu
#define CLUB_MANAGER 0xcfu
#define STAFF_COUNT 0xae2364u
#define STORE 0xde1d08u             /* the tactic store (tactics.c): 17 presets, then the computer's own */
#define BLOCK 0x18e3u

extern const uint32_t rt_site_tactic_rate_block;
void o_00896570(void);
void o_008967d0(void);

static int human(uint32_t manager)
{
    if (!manager) return 0;
    int32_t id = (int32_t)rd32(g_mem, manager), staff = (int32_t)rd32(g_mem, STAFF_COUNT);
    return id >= staff - 0x10 && id < staff && g_mem[manager + 0x5f];
}

static int active(void)
{
    static int off = -1;
    if (off < 0) { const char *v = getenv("RECOMP_SWEEPER_CHOICE"); off = v && !strcmp(v, "original"); }
    return !off && season_code_on() && (season_start_year() != SEASON_FIRST_YEAR || season_changing_rules());
}

/* 1 when the computer side man must not take the tactic block. list and n are the players of 0x6e0230. */
static int rejected(uint32_t block, uint32_t man, uint32_t list, int n)
{
    if (human(rd32(g_mem, man + M_MANAGER))) return 0;
    uint32_t club = rd32(g_mem, man + M_CLUB);
    if (club && human(rd32(g_mem, club + CLUB_MANAGER))) return 0;

    uint16_t masks[11];
    for (uint32_t i = 0; i < 11; i++) masks[i] = rd16(g_mem, block + BLOCK_MASKS + 2 * i);
    int8_t ratings[128];
    int count = 0;
    for (int i = 0; i < n; i++) {
        uint32_t player = rd32(g_mem, list + 4 * (uint32_t)i);
        uint32_t data = player ? rd32(g_mem, player + 0x61u) : 0;
        if (data) ratings[count++] = (int8_t)g_mem[data + 0x10u];
    }
    return sweeper_choice_rejects(masks, ratings, count);
}

/* Tactics::get_tactic_block, thiscall (s16 index, int presets), ret 8. */
RT_WRAP(00896570, get_tactic_block)
{
    if (rd32(g_mem, cpu.esp) != rt_site_tactic_rate_block || !active()) {
        o_00896570();
        return;
    }
    int index = (int16_t)rt_arg(0);
    uint32_t frame = cpu.esp + 12;                  /* esp of 0x6e0230 after the return */
    uint32_t list = rd32(g_mem, cpu.ebp + 8);
    int n = (int8_t)g_mem[cpu.ebp + 12];
    uint32_t man = rd32(g_mem, frame + 0x2c);
    o_00896570();
    if (rt_unwinding || !cpu.eax || index == 0 || !rejected(cpu.eax, man, list, n)) return;
    static const uint8_t nan64[8] = {0, 0, 0, 0, 0, 0, 0xf8, 0x7f};
    memcpy(g_mem + frame + 0x30, nan64, sizeof nan64);
}

/* The block of a tactic index, as 0x896570 finds it with presets 0; 0 when out of range. */
static uint32_t block_of(uint32_t store, int index, int presets, int others)
{
    if (index < 0 || index >= presets + others) return 0;
    if (index < presets) return rd32(g_mem, store + 0x5f9) + (uint32_t)index * BLOCK;
    return rd32(g_mem, store + 0x5f1) + (uint32_t)(index - presets) * BLOCK;
}

/* Tactics::set_club_tactic_index, thiscall (club, index, second), ret 0xc. */
RT_WRAP(008967d0, set_club_tactic_index)
{
    uint32_t store = rd32(g_mem, STORE);
    if (active() && store) {
        uint32_t list = rd32(g_mem, cpu.ebp + 8);
        int n = (int8_t)g_mem[cpu.ebp + 12];
        int presets = (int32_t)rd32(g_mem, store + 0x5fd), others = (int32_t)rd32(g_mem, store + 0x5f5);
        int index = (int16_t)rt_arg(1), total = presets + others;
        uint32_t block = block_of(store, index, presets, others);
        for (int step = 1; block && rejected(block, cpu.esi, list, n) && step < total; step++) {
            int next = (index + step) % total;
            block = block_of(store, next, presets, others);
            if (block && !rejected(block, cpu.esi, list, n)) wr32(g_mem, cpu.esp + 8, (uint32_t)next);
        }
    }
    o_008967d0();
}
