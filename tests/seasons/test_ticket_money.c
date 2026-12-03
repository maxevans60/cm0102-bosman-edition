/* Season ticket money in the first season (0.8.0 slice 16; src/recomp_rt/win/ticket_money.c): with the rule
 * option on each sale passes the flag 1 to 0x599a20, with it off the original's flag. The stub of the original raises the holders and books the money as 0x599a20 does. */
#include "win.h"
#include "inflation.h"
#include "rules.h"

#include <stdio.h>
#include <stdlib.h>

Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;

static int option_on;
int rule_on(int id) { return id == RULE_FIRST_SEASON_TICKETS && option_on; }

int infl_on(void) { return 0; }         /* the rule option inflation is off (0.8.0 slice 13) */
int infl_open(void) { return 0; }
void infl_close(int mark) { (void)mark; }
void infl_hold_finance(uint32_t fin, int kind) { (void)fin, (void)kind; }

#define FIN 0x1000u
#define STACK 0x3000u

static uint32_t flag_seen, calls;

void o_00599a20(void)
{
    calls++;
    flag_seen = rt_arg(0);
    wr32(g_mem, cpu.ecx + 0x18, rd32(g_mem, cpu.ecx + 0x18) + 100);
    if (flag_seen) wr32(g_mem, cpu.ecx + 0x14c, rd32(g_mem, cpu.ecx + 0x14c) + 2000);
}

void f_00599a20(void);

static int failed;
#define CHECK(c, what) do { if (!(c)) { failed++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)

static uint32_t sell(uint32_t flag)
{
    cpu.ecx = FIN;
    cpu.esp = STACK;
    wr32(g_mem, STACK + 4, flag);
    flag_seen = 99;
    f_00599a20();
    return flag_seen;
}

static void record(uint32_t holders, uint32_t this_year, uint32_t last_year)
{
    wr32(g_mem, FIN + 0x18, holders);
    wr32(g_mem, FIN + 0x14c, this_year);
    wr32(g_mem, FIN + 0xfc, last_year);
}

int main(void)
{
    g_mem = calloc(1, 0x10000);
    if (!g_mem) return 1;
    record(0, 0, 0);                            /* the option off: the original */
    for (int i = 0; i < 8; i++) CHECK(sell(0) == 0, "off: the original's flag");
    CHECK(rd32(g_mem, FIN + 0x14c) == 0 && rd32(g_mem, FIN + 0x18) == 800 && calls == 8, "off: no money");
    CHECK(sell(1) == 1, "off, a later season: the original's flag");
    option_on = 1;
    calls = 0;
    record(0, 0, 0);                            /* on: each sale of the first season */
    for (int i = 0; i < 8; i++) CHECK(sell(0) == 1, "on: a sale books its money");
    CHECK(rd32(g_mem, FIN + 0x14c) == 16000 && calls == 8, "on: each sale runs and books once");
    record(800, 0, 16000);                      /* a season end in the middle of the sales */
    CHECK(sell(0) == 1, "after a season end the sales go on with money");
    CHECK(sell(1) == 1 && rd32(g_mem, FIN + 0x14c) == 4000, "a later season: the original's flag, booked once");
    if (!failed) printf("ok ticket money\n");
    return failed != 0;
}
