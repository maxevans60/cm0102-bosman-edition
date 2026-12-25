/* Team selection speed (issue 76, speed track G, 5 December 2026). Research:
 * docs/research/2026-12-05-team-selection-speed.md. Evidence: run-logs/speed-teamsel (outside the repo).
 *
 * match_man_score_player_for_role 0x6e2f20, cdecl with 15 arguments (the callers pop 0x3c, 0x6e248b), ret 0, gives
 * the score of one player in one place of a formation in eax. arg 1 is the staff record (0x6e2f24, its +0x18 at
 * 0x6e2f8b), arg 2 the player data (0x6e2f70, the position ratings at +0xf..+0x1a), arg 4 the position mask
 * (0x6e308c), arg 5 the flags (0x6e2fad, 0x6e3088), arg 6 the club (0x6e2f96), arg 9 the floor of an early end
 * (0x6e3ad9, 0x6e3bf8, eax 0xffffd8f0) and arg 15 a switch that clears arg 9 (0x6e2ff1). It reads the player's
 * condition (Injury::get_condition 0x62c590 at 0x6e2fce), fatigue (0x62c3d0), injury (0x62ed70), reputation for the
 * viewer (0x5407e0 at 0x6e3064), form (0x7c1e30, 0x7c1950), contract (0x4cf5a0, 0x4cf5f0), work permit (0x8c7260,
 * 0x8c7560) and the judge's view of his ability (match_man_judge_player_ability 0x6e86d0 at 0x6e3aa1 and
 * 0x6e3b82).
 *
 * match_man_assign_players_to_positions 0x6e2000 places the players by rounds (0x6e22ea..0x6e2556, at most 10000):
 * each free player is scored for each place (0x6e2406) and the player in that place is scored again (0x6e2482);
 * the second loop (from 0x6e255b) scores in the same way (0x6e26ec, 0x6e295f and on). So most calls repeat an
 * earlier call with the same arguments: in 60 game days from July 2002 with all nations and RECOMP_TURBO=3,
 * 24,525,135 of the 46,970,009 calls inside a pick repeated an earlier call of that pick, and each gave the same eax.
 *
 * The memo. A call whose 15 arguments and x87 stack top equal an earlier call of the memo's scope gives that call's
 * eax, ecx, edx and x87 status and control words, and runs no code. The calls write no game memory: in check mode
 * the static memory (.data) and the heap were the same after 1,378 repeats as before them, apart from the scratch
 * words of 0x6e3b1c (0xae1080, never read), Date::sub_days 0x54c8e0 (0xae24c0, read at 0x54c96b only after the
 * writes at 0x54c98a/0x54c997 or 0x54c940..0x54c962) and 0x54cc30 (0xae2428, read at 0x54cd70 only after the writes
 * at 0x54ccde, 0x54cd40, 0x54cd56 and 0x54cd69).
 *
 * The memo does not keep the game the same (Q152). A repeat leaves the stack below esp as it was, and the game reads
 * those bytes later: a run that let the recompiled code make each repeat and then put back the stack bytes below esp
 * gave the end save of the memo, and a run that put back the x87 registers instead gave the end save of the
 * recompiled code. The first call and its repeat take different paths (their unused x87 registers differ), so a copy
 * of the first call's stack bytes does not give the repeat's either. So the memo runs only with RECOMP_TURBO=4 or
 * more (test only, never a game option) and in the seed mode of match_par.c, where the end save is not that of the
 * recompiled game in any case, and is the same for any number of workers.
 * Its scope is the outermost call of pick_team 0x6dbc50 or of 0x6e2000 (teamsel.h): the third argument is the pick (its +0x19, +0x1f, +0x35 and +0x19e are read at
 * 0x6e3931..0x6e39ee), and a later pick can have the same address with other contents. The check covers only this
 * scope. A test scope of 7 game days stopped at the duplicate test of pick_team (match_man..cpp 1225, 0x6dd421).
 *
 * The cheap score (test turbo level 4 only). At level 4 a quick match (the quick argument of init_match 0x6b7f20,
 * from match_day_can_quick_simulate 0x6b66a0 at 0x6b4ae3) gets the instant result of tier_a.c from the two clubs'
 * reputations (turbo_instant_result, turbo.c), so the scores of its picks change no result. Inside such an
 * init_match, 0x6e2f20 gives 4 x the original's fit value of the player for the place (the table 0xa15cfc that
 * 0x6e30d5..0x6e321e read by the rating, -150 to 100, of the fit of position_keys.h) plus his current ability
 * (player data +0x05, 1 to 200), and 0xffffd8f0 for no staff or no player data, as 0x6e2f61 and 0x6e2f76. pick_team
 * still tests each player as before (injury, bans, eligibility, duty, rotation; season_pick_rotation.c), so the
 * eleven can all play. The picked players still get the match's appearance, man of the match and reputation
 * update (0x6d0f80, 0x6d1cc0), from a pick by position fit and ability.
 *
 * RECOMP_TEAMSEL=check (any turbo level) runs the memo and also runs the recompiled code on every repeat. It stops at
 * the first difference in eax, ecx, edx, the saved registers or the x87 top and control word (it counts other status
 * words), and on one repeat in CHECK_FULL it also compares .data (but the scratch words) and the heap.
 * RECOMP_TEAMSEL=original turns the memo off. */
#include "native.h"
#include "teamsel.h"
#include "turbo.h"
#include "position_keys.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void o_006e2f20(void);

#define NARGS 15
#define TBL_SCOPE (1u << 14)        /* entries; a scope fills at most 3/4 */
#define DATA_LO 0x987000u
#define DATA_HI 0xde4640u
#define CHECK_FULL 2000u

static const uint32_t scratch[] = {0xae1080u, 0xae24c0u, 0xae2428u};   /* see above */
#define NSCRATCH (sizeof scratch / sizeof scratch[0])

typedef struct {
    uint32_t gen, a[NARGS], top;
    uint32_t eax, ecx, edx;
    uint32_t sw_cw;                 /* the x87 status word (low half) and control word (high half) */
} Memo;

static int mode = -1;               /* 0 off, 1 check, 2 memo (turbo 4) */
static Memo *memo;
static uint32_t tbl, gen = 1, used;
static int scope, inside, quick_match;
static unsigned long long n_cheap;

void teamsel_match_enter(uint32_t quick) { quick_match = quick != 0; }
void teamsel_match_leave(void) { quick_match = 0; }

#define FIT_VALUES 0xa15cfcu        /* s32 by rating 0 to 20 (0x6e30d5) */
#define ABILITY 0x05u               /* player data: s16 current ability */

/* The cheap score of a level 4 quick match (see above). cdecl: pops only the return address. */
static void cheap_score(void)
{
    uint32_t staff = rd32(g_mem, cpu.esp + 4), data = rd32(g_mem, cpu.esp + 8), mask = rd32(g_mem, cpu.esp + 16);
    uint32_t score = 0xffffd8f0u;
    if (staff && data) {
        uint8_t r[PK_RATINGS];
        for (int i = 0; i < PK_RATINGS; i++) r[i] = rd8(g_mem, data + 0x0f + (uint32_t)i);
        int fit = pk_fit(r, (uint16_t)mask, NULL);
        if (fit < 0) fit = 0;
        if (fit > 20) fit = 20;
        int32_t value = (int32_t)rd32(g_mem, FIT_VALUES + 4u * (uint32_t)fit);
        score = (uint32_t)(4 * value + (int16_t)rd16(g_mem, data + ABILITY));
    }
    n_cheap++;
    cpu.eax = score;
    cpu.esp += 4;
}
static unsigned long long n_calls, n_hits, n_full, n_sw;

static void report_turbo(void)
{
    fprintf(stderr, "recomp: test turbo: team selection: %llu cheap scores, %llu calls, %llu repeats\n", n_cheap,
            n_calls, n_hits);
}

static void report(void)
{
    fprintf(stderr, "recomp: teamsel check: %llu calls in scopes, %llu repeats checked (%llu with all memory), no "
                    "difference (x87 status word other in %llu)\n", n_calls, n_hits, n_full, n_sw);
}

static void mode_read(void)
{
    const char *v = getenv("RECOMP_TEAMSEL");
    mode = v && !strcmp(v, "original") ? 0 : v && !strcmp(v, "check") ? 1 : turbo_level() >= 4 || match_par_seeds() ? 2 : 0;
    tbl = TBL_SCOPE;
    if (mode) memo = calloc(tbl, sizeof(Memo));
    if (!memo) mode = 0;
    if (mode == 2) native_direct[NI_006e2f20] = 0;       /* native code calls through the memo too */
    if (mode == 1) atexit(report);
    if (mode == 2 && turbo_level() >= 4) {
        atexit(report_turbo);
        fprintf(stderr, "recomp: test turbo: team selection scores repeat within a pick (teamsel.c)\n");
    }
}

static int idle;                      /* this scope runs without the memo */

void teamsel_scope_enter(void)
{
    if (mode < 0) mode_read();
    if (scope++) return;
    gen++;
    used = 0;
    idle = mode == 2 && turbo_level() < 4 && !match_par_seeds();     /* the seed mode rests in a network game */
}

void teamsel_scope_leave(void)
{
    if (!--scope) { gen++; used = 0; }
}

static uint32_t hash(const uint32_t *a, uint32_t top)
{
    uint64_t h = 1469598103934665603ull ^ top;
    for (int i = 0; i < NARGS; i++) h = (h ^ a[i]) * 1099511628211ull;
    return (uint32_t)(h ^ (h >> 29)) & (tbl - 1);
}

static void fail(const char *what, uint32_t a, uint32_t b)
{
    fprintf(stderr, "recomp: teamsel check: a repeat of 0x6e2f20 differs from the recompiled code: %s %08x, "
                    "memo %08x (call %llu)\n", what, a, b, n_calls);
    exit(3);
}

static uint8_t *snap_data, *snap_heap, *snap_zone;
static uint32_t snap_heap_top, snap_zone_top;

static void snap_take(void)
{
    snap_heap_top = rt_heap_top();
    snap_zone_top = rt_heap_zone_top();
    snap_data = realloc(snap_data, DATA_HI - DATA_LO);
    snap_heap = realloc(snap_heap, snap_heap_top - RT_HEAP_BASE);
    if (snap_zone_top > RT_ZONE_BASE) snap_zone = realloc(snap_zone, snap_zone_top - RT_ZONE_BASE);
    memcpy(snap_data, g_mem + DATA_LO, DATA_HI - DATA_LO);
    memcpy(snap_heap, g_mem + RT_HEAP_BASE, snap_heap_top - RT_HEAP_BASE);
    if (snap_zone_top > RT_ZONE_BASE) memcpy(snap_zone, g_mem + RT_ZONE_BASE, snap_zone_top - RT_ZONE_BASE);
}

/* After the recompiled code made a repeat: .data but the scratch words, and the heap, as before. */
static void snap_compare(void)
{
    if (rt_heap_top() != snap_heap_top) fail("heap top", rt_heap_top(), snap_heap_top);
    if (rt_heap_zone_top() != snap_zone_top) fail("zone top", rt_heap_zone_top(), snap_zone_top);
    for (uint32_t o = 0; o < DATA_HI - DATA_LO; o += 4) {
        uint32_t ad = DATA_LO + o, k = 0;
        if (!memcmp(g_mem + ad, snap_data + o, 4)) continue;
        while (k < NSCRATCH && scratch[k] != ad) k++;
        if (k == NSCRATCH) fail("static word at", ad, rd32(snap_data, o));
    }
    if (memcmp(g_mem + RT_HEAP_BASE, snap_heap, snap_heap_top - RT_HEAP_BASE)) fail("heap", 0, 0);
    if (snap_zone_top > RT_ZONE_BASE && memcmp(g_mem + RT_ZONE_BASE, snap_zone, snap_zone_top - RT_ZONE_BASE))
        fail("zone", 0, 0);
    n_full++;
}

/* The recompiled function, or the native one (nteamsel_6e2f20.c) when RECOMP_NATIVE is on. Native mode is off
 * with any RECOMP_TURBO level (native_check.c), so the cheap score never meets the native code. */
static void original(void)
{
    inside++;
    NATIVE_OR(006e2f20);
    inside--;
}

RT_WRAP(006e2f20, score_player_for_role)
{
    if (mode < 0) mode_read();
    if (mode == 2 && quick_match && !inside && turbo_instant_result()) {
        cheap_score();
        return;
    }
    if (!mode || inside || !scope || idle) {
        original();
        return;
    }
    uint32_t a[NARGS];
    for (int i = 0; i < NARGS; i++) a[i] = rd32(g_mem, cpu.esp + 4 + 4 * (uint32_t)i);
    uint32_t h = hash(a, fpu.top);
    Memo *e;
    for (;; h = (h + 1) & (tbl - 1)) {
        e = &memo[h];
        if (e->gen != gen || (e->top == fpu.top && !memcmp(e->a, a, sizeof a))) break;
    }
    n_calls++;
    if (e->gen == gen && mode == 2) {           /* a repeat: the earlier call's results */
        n_hits++;
        cpu.eax = e->eax;
        cpu.ecx = e->ecx;
        cpu.edx = e->edx;
        fpu.sw = (uint16_t)e->sw_cw;
        fpu.cw = (uint16_t)(e->sw_cw >> 16);
        cpu.esp += 4;
        return;
    }
    int repeat = e->gen == gen, full = repeat && n_hits % CHECK_FULL == 0;
    uint32_t top = fpu.top, ebx = cpu.ebx, ebp = cpu.ebp, esi = cpu.esi, edi = cpu.edi;
    if (full) snap_take();
    original();
    if (rt_unwinding) return;
    if (repeat) {                               /* check mode: the repeat against the recompiled code */
        n_hits++;
        if (cpu.eax != e->eax) fail("eax", cpu.eax, e->eax);
        if (cpu.ecx != e->ecx) fail("ecx", cpu.ecx, e->ecx);
        if (cpu.edx != e->edx) fail("edx", cpu.edx, e->edx);
        if (cpu.ebx != ebx || cpu.ebp != ebp || cpu.esi != esi || cpu.edi != edi) fail("saved register", cpu.ebx, ebx);
        if (fpu.top != top) fail("x87 top", fpu.top, top);
        if (fpu.cw != e->sw_cw >> 16) fail("x87 control", fpu.cw, e->sw_cw >> 16);
        if (fpu.sw != (uint16_t)e->sw_cw) n_sw++;
        if (full) snap_compare();
        return;
    }
    if (used >= tbl / 4 * 3) return;            /* the scope is full: no more entries */
    used++;
    e->gen = gen;
    memcpy(e->a, a, sizeof a);
    e->top = top;
    e->eax = cpu.eax;
    e->ecx = cpu.ecx;
    e->edx = cpu.edx;
    e->sw_cw = fpu.sw | (uint32_t)fpu.cw << 16;
}
