/* The finances of any club (0.8.0 slice 30, issue 218; docs/research/2026-12-02-screen-extras-0.8.0.md).
 *
 * The info tab of the club screen 0x460590 asks 0x600c90 (club, 0, 1), "is this a club of the manager who has the
 * turn", at two places: 0x46066f keeps or drops a finance view, 0x4608ea adds Finances, Income and Expenditure to
 * the View list. Both calls get yes for any club side. The view input stores the view number only. The finance
 * record comes from 0x5a0590, the one a B team shares with its senior side, and every club has one. The views
 * read it: the transfer budget 0x598800 runs with no player and no pending deals, which writes nothing and
 * draws no random number. So no money and no news change.
 *
 * Every other call of 0x600c90 keeps the original's answer. A national team has no finances. The club of another
 * human manager stays private. Option any_club_finances, on by default. */
#include "win.h"
#include "options.h"

extern const uint32_t rt_site_finances_keep, rt_site_finances_items;

#define NATIONAL 0x53b900u          /* cdecl (club) */
#define CLUB_MANAGER 0x53ca90u      /* cdecl (club): the manager, through the linked club for a B team */
#define LINKED_B 0x540a50u           /* cdecl (club, out flag, 1): the linked club */
#define SCRATCH (0xde1f64u + 1960u) /* the end of the text buffer: the out flag */
#define PLAYER_MANAGER 0xb74c26u    /* per player slot, 0x300 bytes apart: the manager */
#define PLAYER_SLOT 0xb77c7au
#define STAFF_COUNT 0xae2364u       /* the last 16 staff records are the human managers */

void o_00600c90(void);

static uint32_t call_cdecl(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

/* 1 when another human manager has this club. */
static int other_human_at(uint32_t club)
{
    uint32_t a[1] = {club};
    uint32_t m = call_cdecl(CLUB_MANAGER, 1, a);
    if (!m || m == rd32(g_mem, PLAYER_MANAGER + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u)) return 0;
    return (int32_t)rd32(g_mem, m) >= (int32_t)rd32(g_mem, STAFF_COUNT) - 16;
}

/* 1 when another human manager has the club, or the senior side of a B team, whose finance record the B team
 * shares (0x5a0590: 0x540a50 with the flag 0). */
static int other_human(uint32_t club)
{
    if (other_human_at(club)) return 1;
    uint32_t old = rd32(g_mem, SCRATCH), a[3] = {club, SCRATCH, 1};
    uint32_t linked = call_cdecl(LINKED_B, 3, a), flag = rd32(g_mem, SCRATCH);
    wr32(g_mem, SCRATCH, old);
    return linked && !flag && other_human_at(linked);
}

/* cdecl (club, flag, flag). */
RT_WRAP(00600c90, own_club)
{
    uint32_t from = rd32(g_mem, cpu.esp), club = rt_arg(0);
    o_00600c90();
    if (rt_unwinding || cpu.eax || !club || (from != rt_site_finances_keep && from != rt_site_finances_items)) return;
    if (!options_bool(OPT_ANY_CLUB_FINANCES)) return;
    uint32_t a[1] = {club};
    if (call_cdecl(NATIONAL, 1, a) || other_human(club)) return;
    cpu.eax = 1;
}
