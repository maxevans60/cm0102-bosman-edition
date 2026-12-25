/* The tactic list of the Formation drop-down of Best XI (views.h). */
#include "win.h"
#include "views.h"

#include <stdio.h>

#define HUMANS 0xb63c98u         /* this of 0x5fbd00 */
#define STORE 0xde1d08u          /* the tactic store: count +0x5fd, blocks +0x5f9 */
#define BLOCK 0x18e3u
#define MASKS 0x12du             /* block: 11 u16 position masks */

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static void from_block(uint32_t block, const char *prefix, Tactic *t)
{
    snprintf(t->name, sizeof t->name, "%s%s", prefix, (const char *)(g_mem + block));
    for (uint32_t s = 0; s < 11; s++) t->masks[s] = rd16(g_mem, block + MASKS + 2 * s);
}

int tactics_list(uint32_t manager, Tactic *out, int max)
{
    uint32_t m[1] = {manager};
    uint32_t current = manager ? call_this(0x5fbd00u, rd32(g_mem, HUMANS), 1, m) : 0;
    if (!current || max < 1) return 0;
    from_block(current, "Current: ", &out[0]);
    int n = 1;
    uint32_t store = rd32(g_mem, STORE);
    int count = store ? (int32_t)rd32(g_mem, store + 0x5fd) : 0;
    uint32_t base = store ? rd32(g_mem, store + 0x5f9) : 0;
    for (int i = 0; base && i < count && n < max; i++) from_block(base + (uint32_t)i * BLOCK, "", &out[n++]);
    return n;
}
