/* Host copies of the date helpers of the shortlist search (issue 76, docs/research/2026-12-05-native-shortlist.md).
 * The shortlist search calls them some 5 million times a game day with all nations. The copies save 2 to 3 % of the
 * cycles of 60 game days from July 2002 (a profile of a 60 s window had put days_since at 13.8 %; it was wrong).
 * Each copy gives the same registers, stack bytes and static memory as the recompiled code. RECOMP_HOT=original
 * runs the recompiled code; RECOMP_HOT=check runs both on each call and stops at the first difference. The
 * self-test (RECOMP_QSORT_TEST, crt.c) calls hot_dates_self_test.
 *
 * 0x54cdb0 Date::days_since, thiscall (Date arg by value, 8 bytes), ret 8: this - arg in days. A Date holds the
 * day of the year (int16) at +0, the year (uint16) at +2 and a word at +4. The first call (bit 0 of [0xae2418]
 * clear) sets up the static date 0xae2470 and registers its destructor with atexit (0x54cdc6..0x54cdf7): the copy
 * runs the recompiled code then. The code (0x54cdb0..0x54cf57): sub esp, 0xc; push ebx, ebp, esi, edi; stores
 * this at [esp0 - 0xc]. Years equal (0x54ce05..0x54ce29): ecx = (arg.day > this.day, signed), no more writes.
 * Years differ: it calls 0x417c10 with ecx = 0xae2470, (out = esp0 - 8, src = this) (0x54ce2f or 0x54cebd), which
 * copies this to the static date and the static date to out, and leaves ecx = 0 (its push ecx at esp0 - 0x2c is
 * overwritten with 0 at 0x417c15). Arg year above (0x54ce4f..0x54cead): for si from this.year up to arg.year - 1,
 * edi -= the days of year si - 1. Arg year below (0x54ced9..0x54cf34): for si from this.year - 1 down to arg.year,
 * edi += the days of year si. A year y has 366 days when y is even, y % 4 == 0 and (y % 100 != 0 or y % 400 == 0);
 * ecx ends as the last y, or 0x190 when the last y reached the % 400 test. The static year [0xae2472] ends as
 * arg.year (0x54cf3a). The loop is long: a contract with no end date has year 0, so the original counts some 2000
 * years one by one for each of those calls. The copy adds them in one step, from the count of leap years. The end
 * (0x54cf41..0x54cf57): edx = this.day - arg.day (signed words), eax = edi + edx.
 *
 * 0x85fa00 STAFF_CONTRACT::days_to_end_date, thiscall: pushes [0xae2c94] and [0xae2c90] (today) and calls
 * 0x54cdb0 with ecx = this + 0x2d (the contract end), return address 0x85fa15. */
#include "win.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DAYS_SINCE 0x54cdb0u
#define DAYS_TO_END 0x85fa00u
#define STATIC_DATE 0xae2470u
#define STATIC_FLAG 0xae2418u
#define TODAY 0xae2c90u

void o_0054cdb0(void);
void o_0085fa00(void);

static int dates_mode = -1;        /* 0 host, 1 check, 2 original, 3 the self-test */
static unsigned long long dates_checked;
static int dates_test_fails;
uint64_t hot_dates_taken;          /* calls the host copies answered (the self-test checks it) */

static void dates_mode_read(void)
{
    if (dates_mode < 0) {
        const char *v = getenv("RECOMP_HOT");
        dates_mode = !v ? 0 : !strcmp(v, "check") ? 1 : !strcmp(v, "original") ? 2 : 0;
    }
}

static void print_dates_checked(void) { fprintf(stderr, "recomp: hot check: %llu date calls equal\n", dates_checked); }

/* Leap years in [0, n): y % 4 == 0 and (y % 100 != 0 or y % 400 == 0). The code's test of an odd year first
 * (and edx, 0x80000001) gives the same answer. */
static inline uint32_t leaps_below(uint32_t n) { return (n + 3u) / 4u - (n + 99u) / 100u + (n + 399u) / 400u; }

/* The days of the years [a, b), b >= a, as the loop adds them one by one. */
static inline uint32_t days_of_years(uint32_t a, uint32_t b) { return 365u * (b - a) + leaps_below(b) - leaps_below(a); }

/* The ecx that the loop leaves after its last year y: y, or 0x190 when y reached the % 400 test (y % 100 == 0). */
static inline uint32_t last_year_ecx(uint32_t y) { return y % 100u ? y : 0x190u; }

/* Date::days_since from esp0 (the return address at [esp0]) and this; the caller has checked the static flag.
 * Writes the stack and the static date as the code does; sets eax, ecx, edx and esp. 0 (nothing written) when
 * this lies in the stack bytes the call writes. */
static int days_since_at(uint32_t esp0, uint32_t thisp)
{
    if (thisp + 8u > esp0 - 0x2cu && thisp < esp0 + 12u) return 0;
    uint16_t aday = rd16(g_mem, esp0 + 4), ayear = rd16(g_mem, esp0 + 6);
    uint16_t tday = rd16(g_mem, thisp), tyear = rd16(g_mem, thisp + 2);
    wr32(g_mem, esp0 - 0xc, thisp);
    wr32(g_mem, esp0 - 0x10, cpu.ebx);
    wr32(g_mem, esp0 - 0x14, cpu.ebp);
    wr32(g_mem, esp0 - 0x18, cpu.esi);
    wr32(g_mem, esp0 - 0x1c, cpu.edi);
    uint32_t edi = 0, ecx;
    if (ayear == tyear)
        ecx = (int16_t)aday > (int16_t)tday;
    else {
        wr32(g_mem, esp0 - 0x20, thisp);
        wr32(g_mem, esp0 - 0x24, esp0 - 8);
        wr32(g_mem, esp0 - 0x28, ayear > tyear ? 0x54ce3fu : 0x54cecdu);
        wr32(g_mem, esp0 - 0x2c, 0);
        uint16_t w2 = rd16(g_mem, thisp + 2);         /* 0x417c1d..0x417c2e, in its order */
        wr16(g_mem, STATIC_DATE + 2, w2);
        uint16_t w0 = rd16(g_mem, thisp);
        wr16(g_mem, STATIC_DATE, w0);
        uint32_t d4 = rd32(g_mem, thisp + 4);
        wr32(g_mem, STATIC_DATE + 4, d4);
        uint32_t s0 = rd32(g_mem, STATIC_DATE);       /* 0x417c31..0x417c3c */
        wr32(g_mem, esp0 - 8, s0);
        uint32_t s4 = rd32(g_mem, STATIC_DATE + 4);
        wr32(g_mem, esp0 - 4, s4);
        uint32_t si = rd16(g_mem, STATIC_DATE + 2);
        ecx = 0;
        if (ayear > tyear) {                            /* 0x54ce46: jae past the loop */
            if (si < ayear) {
                /* The years (si - 1) & 0xffff for si = si .. ayear - 1: 0xffff (365 days) first when si is 0. */
                uint32_t from = si ? si - 1u : 0u, sum = days_of_years(from, ayear - 1u) + (si ? 0u : 365u);
                edi -= sum;
                ecx = last_year_ecx((ayear - 2u) & 0xffffu);
                wr16(g_mem, STATIC_DATE + 2, ayear);
            }
        } else if (si > ayear) {                        /* 0x54ced4: jbe past the loop */
            edi += days_of_years(ayear, si);            /* the years si - 1 down to ayear */
            ecx = last_year_ecx(ayear);
            wr16(g_mem, STATIC_DATE + 2, ayear);
        }
    }
    uint32_t edx = (uint32_t)((int32_t)(int16_t)tday - (int32_t)(int16_t)aday);
    cpu.eax = edi + edx;
    cpu.ecx = ecx;
    cpu.edx = edx;
    cpu.esp = esp0 + 12;
    return 1;
}

static int days_since_host(void)
{
    if (!(g_mem[STATIC_FLAG] & 1u)) return 0;
    return days_since_at(cpu.esp, cpu.ecx);
}

static int days_to_end_host(void)
{
    uint32_t esp0 = cpu.esp, thisp = cpu.ecx + 0x2du;
    if (!(g_mem[STATIC_FLAG] & 1u)) return 0;
    if (thisp + 8u > esp0 - 0x38u && thisp < esp0 + 4u) return 0;
    wr32(g_mem, esp0 - 4, rd32(g_mem, TODAY + 4));
    wr32(g_mem, esp0 - 8, rd32(g_mem, TODAY));
    wr32(g_mem, esp0 - 0xc, 0x85fa15u);
    days_since_at(esp0 - 0xc, thisp);
    cpu.esp = esp0 + 4;
    return 1;
}

/* Both from the same state; the original's result stays. 0 when all is equal. */
#define CHECK_BELOW 0x40u
static int dates_check(int (*host)(void), void (*orig)(void), uint32_t addr)
{
    uint32_t low = cpu.esp - CHECK_BELOW;
    uint8_t before[CHECK_BELOW + 16], hstack[CHECK_BELOW + 16], sbefore[8], hstatic[8];
    memcpy(before, g_mem + low, sizeof before);
    memcpy(sbefore, g_mem + STATIC_DATE, 8);
    uint8_t flag = g_mem[STATIC_FLAG];
    Cpu in = cpu;
    int took = host();
    Cpu want = cpu;
    memcpy(hstack, g_mem + low, sizeof hstack);
    memcpy(hstatic, g_mem + STATIC_DATE, 8);
    memcpy(g_mem + low, before, sizeof before);
    memcpy(g_mem + STATIC_DATE, sbefore, 8);
    cpu = in;
    orig();
    if (!took) return 0;
    hot_dates_taken++;
    int bad = want.eax != cpu.eax || want.ecx != cpu.ecx || want.edx != cpu.edx || want.ebx != cpu.ebx
              || want.ebp != cpu.ebp || want.esi != cpu.esi || want.edi != cpu.edi || want.esp != cpu.esp
              || memcmp(hstack, g_mem + low, sizeof hstack) || memcmp(hstatic, g_mem + STATIC_DATE, 8)
              || flag != g_mem[STATIC_FLAG];
    if (bad)
        fprintf(stderr, "recomp: hot check: 0x%x differs (eax 0x%x host 0x%x, ecx 0x%x host 0x%x, edx 0x%x host 0x%x)\n",
                addr, cpu.eax, want.eax, cpu.ecx, want.ecx, cpu.edx, want.edx);
    return bad;
}

RT_WRAP(0054cdb0, date_days_since)
{
    if (__builtin_expect(dates_mode != 0, 0)) {
        dates_mode_read();
        if (dates_mode == 2) { o_0054cdb0(); return; }
        if (dates_mode == 1) {
            if (dates_check(days_since_host, o_0054cdb0, DAYS_SINCE)) abort();
            if (!dates_checked++) atexit(print_dates_checked);
            return;
        }
        if (dates_mode == 3) { dates_test_fails += dates_check(days_since_host, o_0054cdb0, DAYS_SINCE); return; }
    }
    if (!days_since_host()) o_0054cdb0();
}

RT_WRAP(0085fa00, contract_days_to_end)
{
    if (__builtin_expect(dates_mode != 0, 0)) {
        dates_mode_read();
        if (dates_mode == 2) { o_0085fa00(); return; }
        if (dates_mode == 1) {
            if (dates_check(days_to_end_host, o_0085fa00, DAYS_TO_END)) abort();
            if (!dates_checked++) atexit(print_dates_checked);
            return;
        }
        if (dates_mode == 3) { dates_test_fails += dates_check(days_to_end_host, o_0085fa00, DAYS_TO_END); return; }
    }
    if (!days_to_end_host()) o_0085fa00();
}

/* The self-test: dates of years 0 to 65535 and the usual ones, both orders, equal years, negative days; the
 * static date set up (flag 1) and not (flag 0, the copy must give way to the recompiled code). */
int hot_dates_self_test(void)
{
    uint32_t a = rt_alloc(16), contract = rt_alloc(0x40), seed = 4242;
    int saved = dates_mode, calls = 0;
    uint8_t flag = g_mem[STATIC_FLAG];
    uint8_t sdate[8];
    memcpy(sdate, g_mem + STATIC_DATE, 8);
    uint8_t today[8];
    memcpy(today, g_mem + TODAY, 8);
    dates_mode = 3;
    dates_test_fails = 0;
    uint64_t taken0 = hot_dates_taken;
    static const uint16_t years[] = {0, 1, 2, 3, 4, 99, 100, 101, 399, 400, 401, 1900, 1999, 2000, 2001, 2002, 2003,
                                     2004, 2096, 2099, 2100, 2101, 2299, 2300, 2400, 65534, 65535};
    int ny = (int)(sizeof years / sizeof years[0]);
    /* With the static date not set up, the copies must give way (the original then calls atexit). */
    g_mem[STATIC_FLAG] = 0xfe;
    cpu.ecx = a;
    if (days_since_host() || days_to_end_host()) dates_test_fails++;
    for (int pass = 0; pass < 2; pass++) {
        g_mem[STATIC_FLAG] = (uint8_t)(pass ? 1 : 0xff);
        for (int i = 0; i < ny; i++)
            for (int j = 0; j < ny; j++) {
                if ((years[i] > 3000) != (years[j] > 3000) && (i + j) % 5) continue;   /* keep long loops few */
                for (int k = 0; k < 4; k++) {
                    seed = seed * 1103515245u + 12345u;
                    int16_t td = (int16_t)(k == 0 ? 0 : k == 1 ? 365 : (int)(seed >> 16) % 800 - 400);
                    int16_t ad = (int16_t)(k == 0 ? 0 : k == 1 ? -3 : (int)(seed >> 8) % 800 - 400);
                    wr16(g_mem, a, (uint16_t)td);
                    wr16(g_mem, a + 2, years[i]);
                    wr32(g_mem, a + 4, seed);
                    cpu.ebx = seed ^ 0x11111111u, cpu.esi = seed ^ 0x22222222u, cpu.edi = seed ^ 0x33333333u;
                    cpu.ebp = seed ^ 0x44444444u, cpu.ecx = a, cpu.edx = 0x5555u, cpu.eax = 0x6666u;
                    uint32_t args[2] = {(uint32_t)(uint16_t)ad | (uint32_t)years[j] << 16, seed >> 3};
                    rt_callback(DAYS_SINCE, 2, args);
                    calls++;
                    /* days_to_end_date: the contract end at +0x2d, today at 0xae2c90 */
                    wr16(g_mem, contract + 0x2d, (uint16_t)td);
                    wr16(g_mem, contract + 0x2f, years[i]);
                    wr32(g_mem, contract + 0x31, seed * 3u);
                    wr16(g_mem, TODAY, (uint16_t)ad);
                    wr16(g_mem, TODAY + 2, years[j]);
                    wr32(g_mem, TODAY + 4, seed * 5u);
                    cpu.ecx = contract;
                    rt_callback(DAYS_TO_END, 0, NULL);
                    calls++;
                }
            }
    }
    /* Random years from 0 to 3000 (a contract with no end date has year 0). */
    g_mem[STATIC_FLAG] = 1;
    for (int k = 0; k < 6000; k++) {
        seed = seed * 1103515245u + 12345u;
        uint32_t ty = (seed >> 4) % 3001u, ay = k % 3 ? 1990u + (seed >> 20) % 60u : (seed >> 12) % 3001u;
        wr16(g_mem, a, (seed >> 7) % 366u);
        wr16(g_mem, a + 2, ty);
        wr32(g_mem, a + 4, seed);
        cpu.ecx = a;
        uint32_t args[2] = {(seed >> 9) % 366u | ay << 16, seed};
        rt_callback(DAYS_SINCE, 2, args);
        calls++;
    }
    /* The prefetch writes nothing: a list of 40 rows, the staff and link tables of the game addresses set to test
     * blocks, every row; the memory of the blocks and the tables' words stay as they were. */
    {
        uint32_t rows = rt_alloc(40 * 12), staffb = rt_alloc(64 * 0x6e), linkb = rt_alloc(64 * 0x4f), frame = rt_alloc(0x100);
        uint32_t keep[4] = {rd32(g_mem, 0xae23bcu), rd32(g_mem, 0xae2d0cu), rd32(g_mem, 0xae2364u), rd32(g_mem, 0xae1050u)};
        wr32(g_mem, 0xae23bcu, staffb);
        wr32(g_mem, 0xae2d0cu, linkb);
        wr32(g_mem, 0xae2364u, 64);
        wr32(g_mem, 0xae1050u, frame);
        for (uint32_t i = 0; i < 40; i++) wr32(g_mem, rows + i * 12, (i * 7u) % 70u);
        for (uint32_t i = 0; i < 64; i++) wr32(g_mem, linkb + i * 0x4f, i % 3 ? i : 0xffffffffu);
        wr32(g_mem, frame + 0x8c, 40);
        static uint8_t snap[64 * 0x6e + 64 * 0x4f + 40 * 12];
        memcpy(snap, g_mem + staffb, 64 * 0x6e);
        for (uint32_t i = 0; i < 40; i++) rt_shortlist_prefetch(rows, i, frame);
        if (memcmp(snap, g_mem + staffb, 64 * 0x6e) || rd32(g_mem, frame + 0x8c) != 40) dates_test_fails++;
        /* The club loop: 40 club ids, club records of 0x245 bytes with a manager pointer at +0xcf. */
        uint32_t ids = rt_alloc(40 * 4), clubb = rt_alloc(64 * 0x245), kc[2] = {rd32(g_mem, 0xae235cu), rd32(g_mem, 0xae23b4u)};
        for (uint32_t i = 0; i < 40; i++) wr32(g_mem, ids + i * 4, (i * 5u) % 64u);
        for (uint32_t i = 0; i < 64; i++) wr32(g_mem, clubb + i * 0x245 + 0xcf, i % 2 ? staffb + i * 0x6e : 0);
        wr32(g_mem, 0xae235cu, 40);
        wr32(g_mem, 0xae23b4u, clubb);
        static uint8_t csnap[64 * 0x245];
        memcpy(csnap, g_mem + clubb, sizeof csnap);
        for (uint32_t i = 0; i < 40; i++) {
            wr32(g_mem, frame + 0x10, i);
            rt_club_loop_prefetch(ids + i * 4, frame);
        }
        if (memcmp(csnap, g_mem + clubb, sizeof csnap) || memcmp(snap, g_mem + staffb, 64 * 0x6e)) dates_test_fails++;
        wr32(g_mem, 0xae235cu, kc[0]);
        wr32(g_mem, 0xae23b4u, kc[1]);
        wr32(g_mem, 0xae23bcu, keep[0]);
        wr32(g_mem, 0xae2d0cu, keep[1]);
        wr32(g_mem, 0xae2364u, keep[2]);
        wr32(g_mem, 0xae1050u, keep[3]);
    }
    if (hot_dates_taken == taken0) dates_test_fails++;   /* the copies must have taken their cases */
    g_mem[STATIC_FLAG] = flag;
    memcpy(g_mem + STATIC_DATE, sdate, 8);
    memcpy(g_mem + TODAY, today, 8);
    dates_mode = saved;
    fprintf(stderr, "hot dates test: %d calls, %llu by the host copies, %d differ\n", calls,
            (unsigned long long)(hot_dates_taken - taken0), dates_test_fails);
    return dates_test_fails;
}

/* The candidate loop of fill_shortlist_slot 0x83f3a0 (tools/recomp/shortlist_prefetch.py at 0x83fa25). Each pass
 * reads the row [rows + row * 12] (0x83fa30), the staff record [0xae23bc] + id * 0x6e (0x83fa37..0x83fa47, 110 bytes,
 * fields up to +0x69), the contract link [[0xae2d0c] + id * 0x4f] (0x83fb44..0x83fb53, and get_contract 0x4cf5a0 at
 * 0x4cf5bc..0x4cf5c9) and the contract [[0xae1050]] + link * 0x50 (0x4cf5d5..0x4cf5dd). The rows end at
 * [esp + 0x8c] (0x83f9fc..0x83fa07). These reads miss the cache: a probe of 60 days found 181 s of the loop's own
 * code for 749 million passes. The prefetch loads the link and the staff record of the row 8 on, and for the row
 * 4 on the contract and the records that the staff record points to (+0x61, +0x39, +0x1a). 60 game days took 29 %
 * fewer cycles with the first version (link 8 on, staff record and contract 4 on), with the same end save.
 * RECOMP_PREFETCH=off turns it off (for a measure in the same program); RECOMP_PREFETCH=<near>,<far> sets the two
 * distances in rows (a test aid). */
static int prefetch_mode = -1;
static uint32_t pf_near = 4, pf_far = 8;

static void prefetch_mode_read(void)
{
    if (prefetch_mode < 0) {
        const char *v = getenv("RECOMP_PREFETCH");
        prefetch_mode = v && !strcmp(v, "off") ? 0 : 1;
        unsigned a, b;
        if (v && sscanf(v, "%u,%u", &a, &b) == 2 && a && b && a < 1000 && b < 1000) pf_near = a, pf_far = b;
    }
}

void rt_shortlist_prefetch(uint32_t rows, uint32_t row, uint32_t esp)
{
    if (__builtin_expect(prefetch_mode != 1, 0)) {
        prefetch_mode_read();
        if (!prefetch_mode) return;
    }
    uint32_t n = rd32(g_mem, esp + 0x8cu), staff = rd32(g_mem, 0xae23bcu), links = rd32(g_mem, 0xae2d0cu);
    if (row + pf_far < n) {
        uint32_t id = rd32(g_mem, rows + (row + pf_far) * 12u), rec = staff + id * 0x6eu;
        __builtin_prefetch(g_mem + (uint32_t)(links + id * 0x4fu));
        __builtin_prefetch(g_mem + rec);
        __builtin_prefetch(g_mem + (uint32_t)(rec + 0x40u));
        __builtin_prefetch(g_mem + (uint32_t)(rec + 0x6du));
    }
    if (row + pf_near < n) {
        /* The record is in the cache by now: prefetch what its pointers point to. */
        uint32_t id = rd32(g_mem, rows + (row + pf_near) * 12u), rec = staff + id * 0x6eu, p;
        if ((p = rd32(g_mem, rec + 0x61u)) != 0) __builtin_prefetch(g_mem + p);                /* 0x83fb39, 0x83ff42 */
        if ((p = rd32(g_mem, rec + 0x39u)) != 0) {                                            /* 0x83fbb8, 0x83fc56 */
            __builtin_prefetch(g_mem + p);
            __builtin_prefetch(g_mem + (uint32_t)(p + 0x80u));
        }
        if ((p = rd32(g_mem, rec + 0x1au)) != 0) __builtin_prefetch(g_mem + (uint32_t)(p + 0x75u));  /* 0x83fb63, 0x83ff66 */
        if (id < rd32(g_mem, 0xae2364u)) {
            int32_t link = (int32_t)rd32(g_mem, (uint32_t)(links + id * 0x4fu));
            uint32_t contracts = rd32(g_mem, rd32(g_mem, 0xae1050u));
            if (link >= 0) {
                uint32_t c = contracts + (uint32_t)link * 0x50u;
                __builtin_prefetch(g_mem + c);
                __builtin_prefetch(g_mem + (uint32_t)(c + 0x4fu));
            }
        }
    }
}

/* add_player_to_club_shortlists 0x842c00: the loop over all clubs (0x842d97..0x842df5). ebp walks the club ids at
 * [0xae2d1c], [esp + 0x10] counts to [0xae235c]. Each pass takes the club record [0xae23b4] + id * 0x245
 * (0x842d9a..0x842db0) and try_add_player_to_club_shortlist 0x842e10 reads its manager at +0xcf (through
 * human_manager_is_human_club 0x600a50). The prefetch loads the club record of the club 8 on (the four lines up to
 * +0xcf) and the manager record of the club 4 on. */
void rt_club_loop_prefetch(uint32_t next, uint32_t esp)
{
    if (__builtin_expect(prefetch_mode != 1, 0)) {
        prefetch_mode_read();
        if (!prefetch_mode) return;
    }
    uint32_t i = rd32(g_mem, esp + 0x10u), n = rd32(g_mem, 0xae235cu), clubs = rd32(g_mem, 0xae23b4u);
    if (i + pf_far < n) {
        uint32_t c = clubs + rd32(g_mem, next + pf_far * 4u) * 0x245u;
        for (uint32_t o = 0; o <= 0xc0u; o += 0x40u) __builtin_prefetch(g_mem + (uint32_t)(c + o));
        __builtin_prefetch(g_mem + (uint32_t)(c + 0xd2u));
    }
    if (i + pf_near < n) {
        uint32_t c = clubs + rd32(g_mem, next + pf_near * 4u) * 0x245u, m = rd32(g_mem, c + 0xcfu);
        if (m) __builtin_prefetch(g_mem + m);
    }
}
