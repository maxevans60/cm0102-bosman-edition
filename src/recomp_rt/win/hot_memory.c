/* A prefetch site for normal play (issue 76, speed track H9; tools/recomp/memory_prefetch.py), found by L1D miss
 * samples per function (docs/research/2026-12-05-memory-speed.md). A prefetch loads a cache line and gives the
 * program nothing, so the game cannot change. RECOMP_MEMPF=off turns it off in the same program, for a measure;
 * RECOMP_MEMPF=<rows> sets the distance in rows (a test aid). */
#include "../rt.h"

#include <stdlib.h>
#include <string.h>

static int mempf_mode = -1;
static uint32_t pf_rows = 8;

/* fill_shortlist_slot 0x83f3a0, the candidate loop (0x83fa28, edx = the rows of 12 bytes, ecx = the row, the end at
 * [esp + 0x8c] as at 0x83f9fc). For a candidate the loop calls get_future_transfer 0x8cca10 (0x83fecb, ecx =
 * [0xde1f54]), which tests bit 0x10 of [[this + 0x86e] + id * 8] (0x8cca3b..0x8cca4c). That byte is one of 8 per
 * staff member, so for a random candidate it misses the cache: it was the one hot miss of 0x8cca10 in the samples.
 * The prefetch loads it for the row pf_rows on. */
void rt_future_flag_prefetch(uint32_t rows, uint32_t row, uint32_t esp)
{
    if (__builtin_expect(mempf_mode < 0, 0)) {
        const char *v = getenv("RECOMP_MEMPF");
        mempf_mode = v && !strcmp(v, "off") ? 0 : 1;
        unsigned long d = v ? strtoul(v, NULL, 10) : 0;
        if (d && d < 1000) pf_rows = (uint32_t)d;
    }
    if (!mempf_mode) return;
    uint32_t n = rd32(g_mem, esp + 0x8cu);
    if (row + pf_rows < n) {
        uint32_t id = rd32(g_mem, rows + (row + pf_rows) * 12u);
        uint32_t tm = rd32(g_mem, 0xde1f54u), flags = rd32(g_mem, tm + 0x86eu);
        __builtin_prefetch(g_mem + (uint32_t)(flags + id * 8u));
    }
}
