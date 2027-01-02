/* Team selection speed (issue 76, speed track G, 5 December 2026). The memo runs only with RECOMP_TURBO=4 or more (test
 * only) and in the seed mode of match_par.c, where the save is the same for any number of workers. */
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

/* The recompiled function, or the native one (nteamsel_6e2f20.c) when RECOMP_NATIVE is on. */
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
