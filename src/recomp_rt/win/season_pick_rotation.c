/* The pick's rotation keeps enough players for the match it picks for (season games only). */
#include "win.h"
#include "teamsel.h"
#include "season.h"
#include "season_names.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SQUAD_SLOTS 50
#define KEPT_BACK 14
#define INJURY 0x62c400u                /* thiscall [0xb63d28] (staff), 2 = cannot play */
#define INJURIES 0xb63d28u
#define ELIGIBILITY 0x8cf5e0u           /* thiscall [0xde1f54] (staff, fixture), 0 = can play */
#define TRANSFERS 0xde1f54u
#define NEXT_SEARCH_RET 0x6dbe83u       /* the return address of the next-fixture search in 0x6dbc50 */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t no_rotation_pick;       /* the pick (0x6dbc50 this) whose next-fixture search finds nothing */
static int no_rotation_free;

/* The squad players who can play the pick's fixture, as the second loop of 0x6dbc50 tests them. */
static int can_play(uint32_t pick)
{
    uint32_t squad = rd32(g_mem, pick + 0x27), fixture = rd32(g_mem, pick + 0x37);
    int n = 0;
    for (uint32_t i = 0; i < SQUAD_SLOTS && !rt_unwinding; i++) {
        uint32_t p = rd32(g_mem, squad + 4 * i);
        if (!readable(p) || !rd32(g_mem, p + 0x61)) continue;
        uint32_t a[2] = {p, fixture};
        if ((call_this(INJURY, rd32(g_mem, INJURIES), 1, a) & 0xff) == 2 || rt_unwinding) continue;
        if ((call_this(ELIGIBILITY, rd32(g_mem, TRANSFERS), 2, a) & 0xff) == 0 && !rt_unwinding) n++;
    }
    return n;
}

void o_006dbc50(void);

static void pick_rotation(void)
{
    uint32_t pick = cpu.ecx, fixture = rd32(g_mem, pick + 0x37), club = rd32(g_mem, pick + 0x2f);
    if (!season_game_changes() || g_mem[pick + 0x19] || g_mem[pick + 0x1a] != 3 || !readable(fixture) ||
        rd32(g_mem, fixture) == 0xfffffffeu || !readable(club) || (int16_t)rd16(g_mem, club + 0x80) < 6000 ||
        !readable(rd32(g_mem, pick + 0x27))) {
        o_006dbc50();
        return;
    }
    Cpu saved = cpu;
    int n = can_play(pick);
    if (rt_unwinding) return;
    cpu = saved;
    if (n >= KEPT_BACK + 11) {
        o_006dbc50();
        return;
    }
    no_rotation_pick = pick;
    no_rotation_free = n;
    o_006dbc50();
    no_rotation_pick = 0;
}

static const int kept_back[4] = {14, 7, 2, 0};   /* by mode +0x1a, 0x6dc5e4..0x6dc6a4 */

static int reserve_original(void)
{
    static int v = -1;
    if (v < 0) { const char *e = getenv("RECOMP_TEST_RESERVE_PICK"); v = e && !strcmp(e, "original"); }
    return v;
}

/* A club, not a national side, by the test of 0x53b900. */
static int club_side(uint32_t club)
{
    uint32_t base = rd32(g_mem, 0xae23b4u);
    int32_t clubs = (int32_t)rd32(g_mem, 0xae235cu) - 2 * (int32_t)rd32(g_mem, 0xae2350u);
    return readable(base) && club >= base && (club - base) % 0x245u == 0 &&
           (int32_t)((club - base) / 0x245u) < clubs;
}

static int reserve_again;               /* a later pick of the short-side fix is running */

/* The international duty test of the pick. */
#define DUTY 0x7757d0u
static int duty_free;

static int duty_original(void)
{
    static int v = -1;
    if (v < 0) { const char *e = getenv("RECOMP_TEST_DUTY_PICK"); v = e && !strcmp(e, "original"); }
    return v;
}

void o_007757d0(void);

RT_WRAP(007757d0, duty_of_pick)
{
    uint32_t ret = rd32(g_mem, cpu.esp);
    if (!duty_free || (ret != 0x6dc7b6u && ret != 0x6dc7d5u && ret != 0x6dcbceu)) {
        o_007757d0();
        return;
    }
    cpu.eax = 0;                        /* no duty: thiscall, ret 0x14 */
    cpu.esp += 4 + 0x14;
}

/* The players of the club's squad slots that 0x7757d0 holds today, for the log. */
static int on_duty(uint32_t pick)
{
    uint32_t club = rd32(g_mem, pick + 0x2f), squad = rd32(g_mem, pick + 0x27);
    int n = 0;
    for (uint32_t i = 0; readable(squad) && i < SQUAD_SLOTS && !rt_unwinding; i++) {
        uint32_t p = rd32(g_mem, squad + 4 * i), a[5] = {p, 0xae2c90u, club, 0, 0};
        if (readable(p) && call_this(DUTY, rd32(g_mem, 0xb74318u), 5, a)) n++;
    }
    return n;
}

static void pick_team_body(void);

/* teamsel.c keeps its memo of the scoring 0x6e2f20 for one pick: the scope opens and closes here. */
RT_WRAP(006dbc50, pick_team_season)
{
    teamsel_scope_enter();
    pick_team_body();
    teamsel_scope_leave();
}

static void pick_team_body(void)
{
    uint32_t pick = cpu.ecx, opponent = rt_arg(0), mode = rt_arg(1), club = rd32(g_mem, pick + 0x2f);
    uint8_t keep = g_mem[pick + 0x1a], reserve = g_mem[pick + 0x19];
    int keep_back = reserve && keep < 3 && !reserve_original(), duty = !duty_original();
    if (reserve_again || !season_game_changes() || !(keep_back || duty) || !club_side(club)) {
        pick_rotation();
        return;
    }
    pick_rotation();
    int first = (int8_t)cpu.eax, n = first, kept_n = first, duty_n = 0, freed = 0;
    if (rt_unwinding || n >= 11) return;
    Cpu after = cpu;
    uint8_t m = keep;
    while (n < 11 && !rt_unwinding) {
        if (keep_back && m < 3) m++;
        else if (duty && !freed) {
            duty_n = on_duty(pick);
            if (rt_unwinding || !duty_n) break;
            kept_n = n;
            freed = 1;
        } else break;
        uint32_t a[2] = {opponent, mode};
        g_mem[pick + 0x1a] = m;
        reserve_again = 1;
        duty_free = freed;
        cpu.ecx = pick;
        n = (int8_t)rt_callback(0x6dbc50u, 2, a);
        duty_free = 0;
        reserve_again = 0;
    }
    if (rt_unwinding) return;
    g_mem[pick + 0x1a] = keep;
    cpu = after;
    cpu.eax = (after.eax & 0xffffff00u) | (uint8_t)n;
    if (n == first) return;             /* no player more: no change to log */
    uint32_t fixture = rd32(g_mem, pick + 0x37), rec = readable(fixture) ? rd32(g_mem, fixture + 0x14) : 0;
    int day = (int16_t)rd16(g_mem, 0xae2c90u), year = (int16_t)rd16(g_mem, 0xae2c92u);   /* today: a friendly's
                                                                                           * fixture has no date */
    const char *match = readable(rec) ? win_str(rec + 4) : "friendly";
    if (m != keep)
        fprintf(stderr, "recomp: reserve pick: %.30s keeps %d players back for its first team, not %d, and fields %d, "
                        "not %d, in the %.30s match on day %d of %d\n", win_str(club + 4), kept_back[m],
                kept_back[keep], freed ? kept_n : n, first, match, day, year);
    if (freed)
        fprintf(stderr, "recomp: duty pick: %.30s fields %d, not %d, in the %.30s match on day %d of %d: %d of its "
                        "players are on international duty that day and play\n", win_str(club + 4), n, kept_n, match,
                day, year, duty_n);
}

void o_005acbe0(void);

RT_WRAP(005acbe0, pick_rotation_next)
{
    uint32_t ret = rd32(g_mem, cpu.esp), self = no_rotation_pick;
    o_005acbe0();
    if (rt_unwinding || !self || ret != NEXT_SEARCH_RET || !(cpu.eax & 0xffff)) return;
    uint32_t fixture = rd32(g_mem, self + 0x37), club = rd32(g_mem, self + 0x2f), rec = rd32(g_mem, fixture + 0x14);
    fprintf(stderr, "recomp: pick rotation: %.30s keeps its players for the %.30s match on day %d of %d: %d players can "
                    "play it, fewer than %d\n", win_str(club + 4), readable(rec) ? win_str(rec + 4) : "?",
            (int16_t)rd16(g_mem, fixture + 0x2a), (int16_t)rd16(g_mem, fixture + 0x28), no_rotation_free, KEPT_BACK + 11);
    cpu.eax &= 0xffff0000u;             /* no fixture in the next 7 days: no rotation */
}
