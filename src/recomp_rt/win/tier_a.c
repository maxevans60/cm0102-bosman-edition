/* The Tier A switch. */
#include "market_par.h"
#include "win.h"
#include "native.h"
#include "tier_a.h"
#include "turbo.h"
#include "fullplay.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void o_0083a730(void);
void o_0084a020(void);
void o_00839e60(void);
void o_0083a780(void);
void o_00842c00(void);
void o_0084be20(void);
void o_0069aba0(void);
void o_006b66a0(void);
void o_006beeb0(void);

int tier_a(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_TIER_A");
        on = v && !strcmp(v, "1");
        if (on) fprintf(stderr, "recomp: Tier A switch on: competitions only, instant results from reputation\n");
    }
    return on;
}

#define GAME_MADE 0xdd711cu   /* not 0 when the game is made: create_game 0x828110 sets it at 0x829fe3, load_game_data
                               * 0x82a9c0 at 0x82cd6a, free_game_data 0x82ff40 clears it
                               * at 0x830509. */

int tier_a_in_play(void) { return tier_a() && rd32(g_mem, GAME_MADE) != 0; }

/* A skip pops the arguments as the original's ret does, in play only. */
static int skip(int nargs, uint32_t from)
{
    if (!tier_a_in_play() || (from && rd32(g_mem, cpu.esp) != from)) return 0;
    rt_ret_stdcall(0, nargs);
    return 1;
}

#define TRANSFERS 0xde1f54u          /* TRANSFER_MANAGER, the this of 0x8c16b0 and 0x8c1870 (0x83db1c, 0x83db60) */
#define SLOTS 50                     /* club squad slots +0xd7 (VIRTUAL_STAFF 0x90d8f0 counts 0x32) */
#define RELEASE_TO 37                /* a club that reaches 50 slots and goes down to N spends about 5 / (50 - N) of
                                      * its time at 45 or more. */
#define SIGN_BELOW 15                /* open item 92: a club with fewer players in its squad slots runs its market
                                      * (the top-up of match squads 0x90d2f0
                                      * fills a club below 15 with virtual
                                      * players, 0x90d45f..0x90d469). */
#define LISTS_EVERY 30               /* the original rebuilds the position lists on each day of the year that 30
                                      * divides (0x5cda25..0x5cda36 before the
                                      * call at 0x5cda46). */
#define CONTRACTS 0xae1050u          /* CONTRACT_MANAGER, the this of 0x4cf6d0 and 0x4cf5f0 (0x83d8cd, 0x83d901) */
#define CLUB_TABLE 0xae23b4u         /* the club rows (0x245 bytes each), national sides in the last 2 x nations */
#define CLUB_COUNT 0xae235cu
#define NATION_COUNT 0xae2350u
#define CLUB_SIZE 0x245u

static uint32_t call_this(uint32_t fn, uint32_t self, int n, uint32_t *args)
{
    cpu.ecx = self;
    return rt_callback(fn, n, args);
}

/* Not original code: a Tier A step (0.6.2 open item 92), the other side of release_surplus. */
static int short_clubs;              /* AI clubs below SIGN_BELOW at the last daily update */
static int lists_day = -1;           /* the game day of the last position lists, -1 none in this program */

static int squad_size(uint32_t club)
{
    int n = 0;
    for (uint32_t j = 0; j < SLOTS; j++) n += rd32(g_mem, club + 0xd7 + 4 * j) != 0;
    return n;
}

/* An AI club of a nation, as release_surplus picks it: not a national side (0x53b900), not a human's (0x600a50). */
static int ai_club(uint32_t club)
{
    if (!rd32(g_mem, club + 0x53)) return 0;                          /* as 0x83cbd4: a club with a nation */
    uint32_t a1c[1] = {club}, a5[5] = {club, 0, 1, 0, 0};
    if (rt_callback(0x53b900u, 1, a1c) || rt_unwinding) return 0;
    return !rt_callback(0x600a50u, 5, a5) && !rt_unwinding;
}

/* 1 when the club's division is a league that the game plays. */
static int plays_league(uint32_t club)
{
    uint32_t div = rd32(g_mem, club + 0x57), table = rd32(g_mem, 0xadadfcu);
    if (div < 0x10000u || table < 0x10000u) return 0;
    int32_t id = (int32_t)rd32(g_mem, div);
    return id >= 0 && id < (int32_t)rd32(g_mem, 0xadadf8u) && rd32(g_mem, table + 4u * (uint32_t)id) != 0;
}

static int short_club(uint32_t club)
{
    Cpu saved = cpu;
    int is = squad_size(club) < SIGN_BELOW && plays_league(club) && ai_club(club);
    if (!rt_unwinding) cpu = saved;
    return is;
}

static int game_day(void)
{
    return (int16_t)rd16(g_mem, 0xae2c92u) * 366 + (int16_t)rd16(g_mem, 0xae2c90u);   /* year and day of the year */
}

/* Not original code: a Tier A step (0.6.2 open item 78). */
static void release_surplus(uint32_t club)
{
    uint32_t sp[SLOTS];
    int n = 0;
    for (uint32_t j = 0; j < SLOTS; j++) {
        uint32_t s = rd32(g_mem, club + 0xd7 + 4 * j);
        if (s) sp[n++] = s;
    }
    if (n < SLOTS || !ai_club(club)) return;                          /* as 0x83cbd4, 0x83cbc8 and 0x83cbdf */
    uint32_t tm = rd32(g_mem, TRANSFERS), contracts = rd32(g_mem, CONTRACTS);
    int left = n, queued = 0;
    while (left > RELEASE_TO && n > 0 && !rt_unwinding) {
        int best = -1, best_ca = 0x7fffffff;
        for (int k = 0; k < n; k++) {
            uint32_t pr = rd32(g_mem, sp[k] + 0x61);
            if (!pr || (int8_t)g_mem[sp[k] + 0x18] <= 21) continue;    /* the age byte, as 0x8cf9a8 reads it */
            int ca = (int16_t)rd16(g_mem, pr + 5);
            if (ca < best_ca) best = k, best_ca = ca;
        }
        if (best < 0) break;
        uint32_t s = sp[best], a1[1] = {s};
        sp[best] = sp[--n];
        /* The checks of assess_club_squad before its release. */
        if (call_this(0x4cf6d0u, contracts, 1, a1) || rt_unwinding || rd32(g_mem, s + 0x39) != club) continue;
        uint32_t a2[2] = {s, club}, a3o[3] = {s, 0, 0}, a2o[2] = {s, 0};
        if (!call_this(0x4cf5f0u, contracts, 2, a2) || rt_unwinding) continue;
        if (call_this(0x8c5cf0u, tm, 3, a3o) || rt_unwinding || call_this(0x8c5e40u, tm, 2, a2o) || rt_unwinding)
            continue;
        left--;                                                        /* he leaves, queued now or before */
        if (call_this(0x8c1870u, tm, 1, a1) || rt_unwinding) continue;
        uint32_t a3[3] = {s, 0, 0xffffffffu};
        call_this(0x8c16b0u, tm, 3, a3);
        queued++;
    }
    if (queued && !rt_unwinding)
        fprintf(stderr, "recomp: Tier A: %.50s has %d squad slots filled, lets %d players over 21 go\n",
                (char *)(g_mem + club + 4), SLOTS, queued);
}

/* TRANSFER_MANAGER::daily_update 0x8c5880, thiscall (date, slice), ret 8, called at 0x5cd3ee in the day loop. */
void o_008c5880(void);

RT_WRAP(008c5880, tier_a_transfer_daily_update)
{
    if (tier_a_in_play()) {
        Cpu saved = cpu;
        uint32_t base = rd32(g_mem, CLUB_TABLE);
        int clubs = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT);  /* national sides last */
        short_clubs = 0;
        for (int i = 0; i < clubs && !rt_unwinding; i++) {
            uint32_t club = base + (uint32_t)i * CLUB_SIZE;
            release_surplus(club);
            if (!rt_unwinding && squad_size(club) < SIGN_BELOW && plays_league(club) && ai_club(club)) short_clubs++;
        }
        if (rt_unwinding) return;
        cpu = saved;
    }
    o_008c5880();
}

/* update_club_shortlist and make_club_bids, thiscall (club), ret 4: only for a short club (short_club). */
RT_WRAP(0083a730, tier_a_update_club_shortlist)
{
    int run = tier_a_in_play() && short_club(rt_arg(0));
    if (rt_unwinding) return;
    if (!run && turbo_skip_update(rt_arg(0))) { rt_ret_stdcall(0, 1); return; }   /* the test turbo, turbo.c */
    if (run || !skip(1, 0)) NATIVE_OR(0083a730);
}

RT_WRAP(0084a020, tier_a_make_club_bids)
{
    int run = tier_a_in_play() && short_club(rt_arg(0));
    if (rt_unwinding) return;
    if (!run && turbo_skip_bids(rt_arg(0))) { rt_ret_stdcall(0, 1); return; }     /* the test turbo, turbo.c */
    if (run || !skip(1, 0)) NATIVE_OR(0084a020);
}

/* The position lists of the day loop, only while a club is short. */
RT_WRAP(00839e60, tier_a_build_position_lists)
{
    turbo_note_build();                                                          /* the test turbo, turbo.c */
    if (tier_a_in_play() && short_clubs && rd32(g_mem, cpu.esp) == 0x5cda4bu) lists_day = game_day();
    else if (skip(1, 0x5cda4b)) return;
    o_00839e60();
}

RT_WRAP(0083a780, tier_a_sort_position_lists)
{
    if (turbo_skip_sort()) { rt_ret_stdcall(0, 0); return; }                     /* the test turbo, turbo.c */
    if (tier_a_in_play() && short_clubs && rd32(g_mem, cpu.esp) == 0x5cda5bu) {
        int age = game_day() - lists_day;              /* below 0 after a load of an earlier save in this program */
        if (lists_day < 0 || age < 0 || age >= LISTS_EVERY) {
            Cpu saved = cpu;
            uint32_t a[1] = {0};
            cpu.ecx = rd32(g_mem, rd32(g_mem, TRANSFERS) + 0x856);   /* the this of 0x5cda38..0x5cda40 */
            rt_callback(0x839e60u, 1, a);
            if (rt_unwinding) return;
            cpu = saved;
            lists_day = game_day();
        }
        if (lists_day == game_day()) {
            o_0083a780();
            return;
        }
    }
    if (!skip(0, 0x5cda5b)) o_0083a780();
}

RT_WRAP(00842c00, tier_a_add_to_shortlists)
{
    if (skip(2, 0)) return;
    if (market_clubs(cpu.ecx, rt_arg(0), rt_arg(1))) {                            /* on several cores, market_clubs.c */
        rt_ret_stdcall(0, 2);
        return;
    }
    int swapped = turbo_offers_swap();                                           /* the test turbo, turbo.c */
    NATIVE_OR(00842c00);
    if (swapped) turbo_offers_restore();
}

RT_WRAP(0084be20, tier_a_background_matches)
{
    if (turbo_skip_background()) { rt_ret_stdcall(0, 0); return; }               /* the test turbo, turbo.c */
    if (!skip(0, 0)) o_0084be20();
}

RT_WRAP(0069aba0, tier_a_consider_sacking)
{
    if (!skip(2, 0)) o_0069aba0();
}

RT_WRAP(006b66a0, tier_a_can_quick_simulate)
{
    uint32_t fixture = rd32(g_mem, cpu.esp + 4);
    o_006b66a0();
    if (tier_a_in_play()) cpu.eax = 1;
    else cpu.eax = fullplay_quick(fixture, cpu.eax);                            /* RECOMP_FULL_PLAY, fullplay.c */
}

/* The random numbers of the instant result: splitmix64, the same sequence in each program. */
static uint64_t rng_state = 0x7469657241ull;

/* A worker of match_par.c gives each match its own state, so a match does not depend on the matches before it in
 * the worker. */
void tier_a_rng_set(uint64_t state) { rng_state = state; }

static double rng_unit(void)
{
    uint64_t z = (rng_state += 0x9e3779b97f4a7c15ull);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    z ^= z >> 31;
    return (double)(z >> 11) / 9007199254740992.0;
}

static int poisson(double mean)
{
    double l = exp(-mean), p = 1.0;
    int k = 0;
    do { k++; p *= rng_unit(); } while (p > l && k < 15);
    return k - 1;
}

static int binomial(int n, double p)
{
    int k = 0;
    for (int i = 0; i < n; i++) k += rng_unit() < p;
    return k;
}

/* The mean goals of each side from the two reputations (s16 at club +0x80): about 1.4 and 1.1 between equal sides,
 * and the stronger side scores more as the gap grows. */
static void means(uint32_t f, double *home, double *away)
{
    uint32_t hc = rd32(g_mem, f + 0x1c), ac = rd32(g_mem, f + 0x20);
    int hr = hc ? (int16_t)rd16(g_mem, hc + 0x80) : 0, ar = ac ? (int16_t)rd16(g_mem, ac + 0x80) : 0;
    double d = (hr - ar) / 2500.0;
    if (d > 2.0) d = 2.0;
    if (d < -2.0) d = -2.0;
    *home = 1.4 * exp(0.55 * d);
    *away = 1.1 * exp(-0.55 * d);
}

static int s8(uint32_t a) { return (int8_t)rd8(g_mem, a); }

/* Penalties F+0x49/+0x4a as 0x6c0116..0x6c018f: two numbers from 0 to 4, and a coin when they are equal. */
static void penalties(uint32_t f)
{
    int h = (int)(rng_unit() * 5), a = (int)(rng_unit() * 5);
    if (h == a) { if (rng_unit() < 0.5) h++; else a++; }
    wr8(g_mem, f + 0x49, (uint32_t)h);
    wr8(g_mem, f + 0x4a, (uint32_t)a);
}

RT_WRAP(006beeb0, tier_a_quick_simulate_match)
{
    if (!tier_a_in_play() && !turbo_instant_result()) { o_006beeb0(); return; }   /* the test turbo, turbo.c */
    uint32_t eng = cpu.ecx, f = rd32(g_mem, eng + 0x4792);
    double mh, ma;
    means(f, &mh, &ma);
    int h = poisson(mh), a = poisson(ma);
    wr8(g_mem, f + 0x45, (uint32_t)binomial(h, 0.45));
    wr8(g_mem, f + 0x46, (uint32_t)binomial(a, 0.45));
    wr8(g_mem, f + 0x43, (uint32_t)h);
    wr8(g_mem, f + 0x44, (uint32_t)a);
    int minute = 90;
    uint32_t flags = rd16(g_mem, f + 0x38);
    int legs2 = s8(f + 0x4b) != -1;
    int level = legs2 ? h + s8(f + 0x4b) == a + s8(f + 0x4c) : h == a;
    if (level) {
        if (flags & 0x82) {                         /* extra time */
            minute = 120;
            int eh = poisson(mh / 3), ea = poisson(ma / 3);
            if ((flags & 0x80) && eh + ea > 1) {    /* golden goal (0x6bfeb9 sets the flag of it): the first goal
                                                       ends the game */
                int home_first = rng_unit() * (eh + ea) < eh;
                eh = home_first;
                ea = !home_first;
            }
            h += eh;
            a += ea;
            wr8(g_mem, f + 0x47, (uint32_t)h);
            wr8(g_mem, f + 0x48, (uint32_t)a);
            if (legs2) {
                level = h + s8(f + 0x4b) == a + s8(f + 0x4c);
                if (level && (flags & 0x4000)) level = a == s8(f + 0x4b);
            } else
                level = h == a;
            if (level && (flags & 0x21)) penalties(f);
        } else if (legs2 && !(flags & 4) && a != s8(f + 0x4b) && !(flags & 0x4000)) {
            /* away goals decide */
        } else if (flags & 0x21)
            penalties(f);
    }
    if (legs2) {                                    /* the aggregate, 0x6c0192..0x6c01c9 */
        int last_h = s8(f + 0x47) != -1 ? s8(f + 0x47) : s8(f + 0x43);
        int last_a = s8(f + 0x47) != -1 ? s8(f + 0x48) : s8(f + 0x44);
        wr8(g_mem, f + 0x4b, (uint32_t)(s8(f + 0x4b) + last_h));
        wr8(g_mem, f + 0x4c, (uint32_t)(s8(f + 0x4c) + last_a));
    }
    wr8(g_mem, eng + 0xf5bd, (uint32_t)h);
    wr8(g_mem, eng + 0xf5f3, (uint32_t)a);
    wr16(g_mem, eng + 0x8ed0, (uint32_t)minute);
    rt_ret_stdcall(0, 0);
}
