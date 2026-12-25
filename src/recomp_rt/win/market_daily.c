/* The daily staff update with the market on several cores: staff_pick_favoured_team_mate 0x548da0, cdecl (staff, club).
 *
 * The daily update 0x5ce2d0 (at 0x5ce4bc) asks it for almost every player: which team mate he looks up to. The original
 * compares the natural positions of both players and looks up a contract for each of the 50 places of the squad before it
 * reads the mate's reputation, which turns most of them away. The function writes nothing and draws no number, so here
 * the plain reads come first. The calls that stay (a future transfer, the two season figures) are made for the same mates
 * in the same order. Only the dead stack below the call differs (a news item saves words of it that it never set), so
 * without RECOMP_MARKET_THREADS the original runs.
 *
 * The steps were read against the Rust port of the game (github.com/CM0102-Rust/CM0102, MIT: database.rs,
 * staff_pick_favoured_team_mate) and the addresses below. RECOMP_MARKET_CHECK=1 compares every call with the original. */
#include "market_par.h"
#include "native.h"

#include <stdlib.h>

void o_00548da0(void);
void f_0054cdb0(void);                 /* Date::days_since, thiscall (Date by value) */

#define TODAY 0xae2c90u
#define STATS 0xb74350u

/* staff_get_natural_position_mask 0x5481a0. */
static uint32_t position_mask(uint32_t player)
{
#define B(o) ((int8_t)NR8(player + (o)))
    if (!player) return 0;
    if (B(0xf) == 20) return 1;
    uint32_t m = 0;
    if (B(0x18) == 20) m = B(0x19) > 10 ? 0x180u : 0x80u;
    if (B(0x17) == 20) m |= B(0x19) > 10 ? 0xc00u : 0x800u;
    if (B(0x19) == 20) m |= 0x700u;
    static const uint8_t bits[5] = {2, 4, 0x18, 0x38, 0x30};
    int full = 0;
    for (uint32_t k = 0; k < 5; k++)
        if (B(0x10 + k) == 20) { m |= bits[k]; full = 1; }
    if (B(0x15) == 20) m |= full ? 0x40u : 0x740u;
    if (m) return m;
    for (uint32_t k = 0; k < 5; k++)
        if (B(0x10 + k) >= 15) return bits[k];
    return B(0x15) >= 15 ? 0x740u : 0x10u;               /* none of the five is 20 here */
#undef B
}

/* The season's average rating (0x548f72..0x548f96). */
static double season_ratio(void)
{
    uint32_t g = NR32(STATS);
    double d = NRF64(g + 0x18u);
    return d != NRF64(0x9689a0u) && d == d ? NRF64(g + 0x10u) / d : NRF64(0x968998u);
}

static uint32_t favoured_team_mate(uint32_t sp, uint32_t staff, uint32_t club)
{
    const uint32_t S = sp - 0x40u;                       /* below every word of the original's frame that a caller reads */
    if (!staff || !club || !NR32(STATS)) return 0;                                           /* 0x548daa..0x548dd5 */
    const int32_t id = (int32_t)NR32(staff), r = id % 6;
    if ((int8_t)NR8(staff + 0x59u) < r + 6 || (int8_t)NR8(staff + 0x57u) > 15 - r) return 0; /* 0x548ddb..0x548e01 */
    const uint32_t joined[2] = {NR32(staff + 0x3eu), NR32(staff + 0x42u)};
    const int32_t days = (int32_t)nx_call(f_0054cdb0, S, 0x548e19u, TODAY, 2, joined);
    if (days < id % 28 + 14) return 0;                                                       /* 0x548e19..0x548e2a */
    const int32_t count = (int32_t)NR32(0xae2364u), floor = (int16_t)NR16(club + 0x80u) - 0x2ee;
    const uint32_t pref = NR32(staff + 0x65u), nation = NR32(staff + 0x1au);
    uint32_t best = 0, mask = 0;
    int32_t top = -10000, have_mask = 0;
    for (uint32_t k = 0; k < 50; k++) {
        const uint32_t o = NR32(club + 0xd7u + 4u * k);
        if (!o) continue;
        const uint32_t p = NR32(o + 0x61u);
        if (!p) continue;
        const int32_t rep = (int16_t)NR16(p + 0xbu), oid = (int32_t)NR32(o), sum = (int32_t)((uint32_t)oid + (uint32_t)id);
        if (rep <= 0x109a || rep <= floor) continue;                                         /* 0x548ee0..0x548f03 */
        if (oid >= count || o == staff || sum % 3 == 0) continue;                            /* 0x548e5c..0x548e82 */
        if (pref && (NR32(pref + 0x28u) == o || NR32(pref + 0x2cu) == o || NR32(pref + 0x30u) == o)) continue;
        if ((int8_t)NR8(o + 0x5au) < 0xb) {                                                  /* 0x548eaa..0x548ec3 */
            if (!have_mask) { mask = position_mask(NR32(staff + 0x61u)); have_mask = 1; }
            if (position_mask(p) == mask) continue;
        }
        const uint32_t c = c_004cf5f0(S, 0x548ed6u, NR32(0xae1050u), o, club);
        if (!c) continue;
        if (c_008cca10(S, 0x548f17u, NR32(0xde1f54u), o, 0)) continue;                       /* 0x548f09..0x548f19 */
        if ((int16_t)NR16(p + 5u) <= 0x64) continue;
        const double rating = (float)c_007c1e30(S, 0x548f42u, NR32(STATS), p, 6, 0x11, 0x40d00000u);
        const double games = c_007c1e30(S, 0x548f5eu, NR32(STATS), p, 6, 1, 0x40d00000u);
        int32_t v = rep;
        if (games > (double)NRF32(0x968990u)) {                                              /* 0x548f5e..0x548fe6 */
            if (!(season_ratio() + NRF64(0x968918u) >= rating)) v += 0x1f4;
            else if (!(season_ratio() + NRF64(0x967880u) >= rating)) v += 0xfa;
        }
        if (pref && (NR32(pref + 0x1cu) == o || NR32(pref + 0x20u) == o || NR32(pref + 0x24u) == o)) v += 0x4e2;
        const int8_t steady = (int8_t)NR8(p + 0x21u), pro = (int8_t)NR8(o + 0x5bu);          /* 0x549008..0x549030 */
        v += steady == 20 ? 0x4b : steady > 15 ? 0x32 : 0;
        v += pro > 15 ? 0xfa : pro < 6 ? -0x64 : 0;
        v += sum % 500;
        switch (NR8(c + 0x4fu) >> 4) {                                                       /* 0x549043..0x549065 */
        case 1: v += 0x2ee; break;
        case 2: v += 0x12c; break;
        case 3: v += 0x96; break;
        }
        if (nation != NR32(club + 0x53u) && NR32(o + 0x1au) == nation)                       /* 0x54906b..0x5490b4 */
            v += NR32(c + 0x45u) & 0x20020u ? 0x6d6 : days < 0x15e && (int8_t)NR8(staff + 0x18u) < 0x18 ? 0xfa : 0x7d;
        if (v > top) { best = o; top = v; }
    }
    return best;
}

RT_WRAP(00548da0, favoured_team_mate_pick)
{
    if (!market_par_on()) { o_00548da0(); return; }
    static int check = -1;
    if (check < 0) check = getenv("RECOMP_MARKET_CHECK") != NULL;
    const Cpu in = cpu;
    const uint32_t r = favoured_team_mate(in.esp, NR32(in.esp + 4u), NR32(in.esp + 8u));
    cpu = in;
    if (check) {
        o_00548da0();
        if (cpu.eax != r) native_fatal(0x548da0u, "the native favoured team mate differs");
        return;
    }
    cpu.eax = r;
    cpu.esp = in.esp + 4u;
}
