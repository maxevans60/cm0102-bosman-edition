/* The rule options "No unprotected contracts" and "Hide private bids" (src/recomp_rt/win/no_unprotected.c,
 * private_bids.c) with stubs of the originals. */
#include "win.h"
#include "rules.h"

#include "../../src/recomp_rt/rt.h"

#include <stdio.h>
#include <stdlib.h>

Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;

#define STACK 0x3000u
#define BOUNDARY 0x1000u
#define OFFER 0x2000u
#define CLUBS 0x4000u
#define MANAGER 0x5000u

static int on_id, failed;
static uint32_t calls, humans, others;
int rule_on(int id) { return id == on_id; }

void f_00868210(void);
void f_00842180(void);

void o_00868210(void)
{
    calls++;
    wr32(g_mem, BOUNDARY, 1);
    rt_ret_stdcall(0, 3);
}

void o_00842180(void)
{
    calls++;
    others = rt_arg(0) == 11 && rt_arg(1) == 12 && rt_arg(2) == 1 && rt_arg(4) == 1;
    humans = rt_arg(3);
    rt_ret_stdcall(0, 5);
}

#define CHECK(c) do { if (!(c)) { failed++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t protection(uint32_t boundary)
{
    cpu.esp = STACK;
    wr32(g_mem, STACK + 4, 0);
    wr32(g_mem, STACK + 8, boundary);
    wr32(g_mem, STACK + 12, 0);
    wr32(g_mem, BOUNDARY, 7);
    wr32(g_mem, 0, 55);
    calls = 0;
    f_00868210();
    CHECK(cpu.esp == STACK + 16);
    CHECK(rd32(g_mem, 0) == 55);
    return cpu.eax;
}

static uint32_t news(uint32_t from, uint8_t open)
{
    uint32_t args[5] = {11, 12, 1, 1, 1};
    cpu.esp = STACK;
    wr32(g_mem, STACK, from);
    for (uint32_t i = 0; i < 5; i++) wr32(g_mem, STACK + 4 + 4 * i, args[i]);
    wr32(g_mem, STACK + 0x18 + 0x2e4, OFFER);
    g_mem[OFFER + 0x2d] = open;
    calls = 0;
    f_00842180();
    CHECK(calls == 1 && others && cpu.esp == STACK + 24);
    return humans;
}

int main(void)
{
    g_mem = calloc(1, 0xb00000);
    if (!g_mem) return 1;
    wr32(g_mem, 0xae23b4u, CLUBS);
    wr32(g_mem, 0xae2364u, 1000);
    wr32(g_mem, OFFER + 8, 2);                               /* club 2 bids */
    uint32_t manager = CLUBS + 2 * 0x245u + 0xcfu;
    wr32(g_mem, manager, MANAGER);
    wr32(g_mem, MANAGER, 983);                               /* a computer manager */
    CHECK(protection(BOUNDARY) == 0 && calls == 1 && rd32(g_mem, BOUNDARY) == 1);   /* off: the original */
    on_id = RULE_NO_UNPROTECTED;
    CHECK(protection(BOUNDARY) == 1 && calls == 0 && rd32(g_mem, BOUNDARY) == 0);
    CHECK(protection(0) == 1 && calls == 0 && rd32(g_mem, BOUNDARY) == 7);
    CHECK(news(0x8d147eu, 0) == 1);                          /* the other option: no change of the news */
    on_id = RULE_HIDE_BIDS;
    CHECK(protection(BOUNDARY) == 0 && calls == 1);
    CHECK(news(0x8d147eu, 0) == 3);                          /* private */
    CHECK(news(0x8d147eu, 1) == 1 && news(0x8d147eu, 2) == 1); /* public */
    CHECK(news(0x4849f0u, 0) == 1);                          /* another caller */
    CHECK(rt_private_bid_hidden(OFFER) == 1);
    g_mem[OFFER + 0x2d] = 1;
    CHECK(rt_private_bid_hidden(OFFER) == 0);
    wr32(g_mem, manager, 0);                                 /* no manager: a computer club */
    CHECK(news(0x8d147eu, 0) == 3);
    wr32(g_mem, manager, MANAGER);
    wr32(g_mem, MANAGER, 984);                               /* the first human manager */
    CHECK(news(0x8d147eu, 0) == 1 && rt_private_bid_hidden(OFFER) == 0);
    wr32(g_mem, MANAGER, 983);
    on_id = 0;
    CHECK(rt_private_bid_hidden(OFFER) == 0);
    CHECK(news(0x8d147eu, 0) == 1);
    if (!failed) printf("ok contracts and bids\n");
    return failed != 0;
}
