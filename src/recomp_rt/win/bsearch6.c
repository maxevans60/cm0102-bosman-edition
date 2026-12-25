/* The bsearch of the original's CRT (MSVC 6, 0x946464) in host code (0.8.0 slice 2), for the compares that
 * qsort6_host_cmp knows and that push one register (esi): 0x757ea0, 0x844740 and 0x7c6d40. */
#include "qsort6.h"

static void put(uint8_t *mem, uint32_t at, uint32_t v)
{
    mem += at;
    mem[0] = (uint8_t)v; mem[1] = (uint8_t)(v >> 8); mem[2] = (uint8_t)(v >> 16); mem[3] = (uint8_t)(v >> 24);
}

int bsearch6(const bsearch6_call *c, uint32_t *eax)
{
    uint8_t *mem = c->mem;
    uint32_t e = c->esp, n = c->num, w = c->width, lo = c->base, hi = lo + (n - 1) * w;
    qsort6_cmp *cmp = c->cmp == 0x757ea0u || c->cmp == 0x844740u || c->cmp == 0x7c6d40u ? qsort6_host_cmp(c->cmp, w) : 0;
    /* A null key or row has its own path in the compares; a list that wraps has no host rows; rows or a key in the
     * stack words that the search writes would change under it. */
    uint64_t end = (uint64_t)lo + (uint64_t)n * w;
    if (!cmp || !c->key || !lo || end > 0x100000000u || (int32_t)n < 0) return 0;
    if (c->key < e + 0x10 && c->key + 8 > e - 0x20) return 0;
    if (lo < e + 0x10 && end > e - 0x20) return 0;

    const uint8_t *key = mem + c->key;
    uint32_t esi = c->esi, row = 0, from = 0, found = 0;
    put(mem, e - 4, c->ebp);
    put(mem, e - 8, c->ebx);
    put(mem, e - 0xc, c->esi);
    put(mem, e - 0x10, c->edi);
    uint32_t odd = c->num, pushed = esi;
    while (lo <= hi) {
        uint32_t half = n >> 1;
        if (!half) {
            if (!n) break;
            row = lo, from = 0x9464e3u, pushed = esi;
            if (!cmp(key, mem + row)) found = row;
            break;
        }
        odd = n & 1;
        row = lo + (odd ? half : half - 1) * w, from = 0x9464a4u, pushed = row;
        int r = cmp(key, mem + row);
        if (!r) { found = row; break; }
        if (r < 0) {
            hi = esi = row - w;
            n = odd ? half : half - 1;
        } else {
            lo = esi = row + w;
            n = half;
        }
    }
    c->regs[0] = row ? row : c->base;
    if (row) {
        c->regs[1] = qsort6_cmp_edx(c->cmp, key, c->key, mem + row, row);
        put(mem, e - 0x14, row);
        put(mem, e - 0x18, c->key);
        put(mem, e - 0x1c, from);
        put(mem, e - 0x20, pushed);
    }
    put(mem, e + 8, lo);
    put(mem, e + 0xc, odd);
    *eax = found;
    return 1;
}
