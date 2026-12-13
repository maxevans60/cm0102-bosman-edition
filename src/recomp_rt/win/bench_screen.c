/* Bench of 15: the extension of an expanded Tactics_Screen (bench_layout.h, bench_storage.py).
 *
 * The expanded screen keeps all of its 0xc4e2 original bytes in place and has an extension at +0xc4e4: the
 * 26-entry roster and rows 20..25 of the three MATCH_PLAYER banks (screen +0x2735, +0x6354, +0x9f73). The
 * original builds and destroys rows 0..19 of each bank with the vector iterators 0x9463af / 0x9462bb (count 20:
 * 0x8a74ad, 0x8a74eb, 0x8a7529 in the constructor 0x8a7440; 0x8a7e6b, 0x8a7ea9, 0x8a7ee7 in the copy constructor
 * 0x8a7e00; 0x8a2cd6, 0x8a2cfc, 0x8a2d22 in the destructor 0x8a2ca0), calling MATCH_PLAYER's constructor 0x6eada0
 * and destructor 0x6ebd60 on each row. Here the same two functions run on rows 20..25.
 *
 * A snapshot copy (rep movsd of 0xf07 dwords, then a movsw and a movsb: one Tactics_Team_Data) knows only the
 * two Tactics_Team_Data addresses in esi and edi. There are 42 of them in screen code (0x89f710 11, 0x8a4840 5,
 * 0x8a6f80 5, 0x8a7440, 0x8a7e00 3, 0x8a84a0, 0x8a8ed0, 0x8a9020, 0x8a9120, 0x8a9270, 0x8a95d0 2, 0x8a9950,
 * 0x8a9c20 2, 0x8a9cb0, 0x8a9d70, 0x8a9e90, 0x8aa070, 0x8ab7e0 2, 0x8ac100), copying between the three teams of
 * one screen or between two screens (the dialogs 0x8a4840 and 0x8a6f80, the copy constructor). They find their
 * screens in a registry of live screens: a screen is added when its constructor has built its banks and removed
 * by its destructor. A registry rather than a reading of each site's registers: one rule for all 42 copies, and
 * nothing is written outside a screen that this file knows to be live and expanded (an address in no live screen
 * is left alone and reported once). Tactics_Team_Data exists only inside a screen: its bank is built by the
 * screen constructors only, and every user of the bank +0x18f1 is screen code (the TTD methods 0x5b27c0..0x5b7xxx
 * never read it; 0x5b2e80 walks a bank that its caller passes, screen +0x2735).
 */
#include "win.h"

extern int rt_heap_zone_once;   /* heap.c: the next allocation goes to the zone */

enum { MAX_SCREENS = 64 };
static uint32_t screens[MAX_SCREENS];
static int screen_count;

static const uint32_t teams[3] = {BENCH_TACTICS_TEAM_0, BENCH_TACTICS_TEAM_1, BENCH_TACTICS_TEAM_2};

uint32_t rt_bench_tactics_alloc(void)
{
    if (rt_bench_screen_on) rt_heap_zone_once = 1;   /* taken by the HeapAlloc of operator new 0x944cf1 */
    return rt_bench_tactics_bytes();
}

static void forget(int n)
{
    screens[n] = screens[--screen_count];
}

uint32_t rt_bench_tactics_screen_of(uint32_t addr)
{
    for (int n = 0; n < screen_count; n++)
        if (addr - screens[n] < BENCH_TACTICS_EXPANDED_BYTES) return screens[n];
    return 0;
}

static void each_extra_row(uint32_t root, uint32_t fn)
{
    for (uint32_t bank = 0; bank < 3; bank++)
        for (uint32_t row = BENCH_ORIGINAL_PLAYERS; row < BENCH_EXPANDED_PLAYERS; row++) {
            Cpu saved = cpu;
            cpu.ecx = rt_bench_tactics_row(root, bank, row);
            rt_callback(fn, 0, NULL);
            cpu = saved;
        }
}

/* The constructor 0x8a7440 (at 0x8a7544) or 0x8a7e00 (at 0x8a7f02) has built the three banks. */
void rt_bench_tactics_built(uint32_t root)
{
    if (!rt_bench_screen_on || !root) return;
    for (int n = screen_count - 1; n >= 0; n--)            /* a freed screen that was never destroyed */
        if (screens[n] - root < BENCH_TACTICS_EXPANDED_BYTES || root - screens[n] < BENCH_TACTICS_EXPANDED_BYTES)
            forget(n);
    if (screen_count == MAX_SCREENS) {
        fprintf(stderr, "recomp: bench screen: more than %d live tactics screens\n", MAX_SCREENS);
        return;
    }
    screens[screen_count++] = root;
    memset(g_mem + root + BENCH_TACTICS_EXT_ROSTER, 0, 4u * BENCH_EXPANDED_PLAYERS);
    each_extra_row(root, 0x6eada0u);
}

/* The destructor 0x8a2ca0 (at 0x8a2cc7) or one of its copies inlined in 0x899a50 (0x899bd0, 0x899cb0) and
 * 0x89f710 (0x89ff92, 0x8a008c, 0x8a29e4, 0x8a2b18). */
void rt_bench_tactics_destroyed(uint32_t root)
{
    if (!rt_bench_screen_on) return;
    for (int n = 0; n < screen_count; n++)
        if (screens[n] == root) {
            each_extra_row(root, 0x6ebd60u);
            forget(n);
            return;
        }
}

/* The team of a live screen at addr: its root, or 0 with *bank unset. */
static uint32_t team_of(uint32_t addr, uint32_t *bank)
{
    uint32_t root = rt_bench_tactics_screen_of(addr);
    for (uint32_t b = 0; root && b < 3; b++)
        if (addr == root + teams[b]) {
            *bank = b;
            return root;
        }
    return 0;
}

void rt_bench_tactics_team_copy(uint32_t dst, uint32_t src, uint32_t dwords, uint32_t site)
{
    if (!rt_bench_screen_on || dwords != 0xf07u || dst == src) return;
    uint32_t to_bank = 0, from_bank = 0;
    uint32_t to = team_of(dst, &to_bank), from = team_of(src, &from_bank);
    if (!to || !from) {
        static int told;
        if (!told++)
            fprintf(stderr, "recomp: bench screen: team copy at %#x from %#x to %#x outside a live screen\n",
                    site, src, dst);
        return;
    }
    memmove(g_mem + rt_bench_tactics_row(to, to_bank, BENCH_ORIGINAL_PLAYERS),
            g_mem + rt_bench_tactics_row(from, from_bank, BENCH_ORIGINAL_PLAYERS), BENCH_TACTICS_EXT_BANK_BYTES);
}
