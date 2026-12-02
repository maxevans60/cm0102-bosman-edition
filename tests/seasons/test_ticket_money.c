/* Season ticket money in the first season (0.8.0 slice 16; src/recomp_rt/win/ticket_money.c): which sales pass the
 * flag 1 to 0x599a20. The stub of the original raises the holders and books the money as 0x599a20 does. */
#include "win.h"
#include "inflation.h"
#include "ticket_money.h"

#include <stdio.h>
#include <stdlib.h>

Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;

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

int main(int argc, char **argv)
{
    (void)argv;
    g_mem = calloc(1, 0x10000);
    if (!g_mem) return 1;
    if (argc > 1) {                             /* the switch is read once: its own process */
        setenv("RECOMP_TICKET_MONEY", "original", 1);
        record(0, 0, 0);
        CHECK(sell(0) == 0, "switch on: the flag of the original");
        CHECK(sell(1) == 1, "switch on, later season: the flag of the original");
        return failed != 0;
    }
    record(0, 0, 0);                            /* a new game: each sale of the first season */
    for (int i = 0; i < 8; i++) CHECK(sell(0) == 1, "new game: a sale books its money");
    CHECK(rd32(g_mem, FIN + 0x14c) == 16000 && calls == 8, "new game: each sale runs and books once");
    record(800, 0, 16000);                      /* a season end in the middle of the sales */
    CHECK(sell(0) == 1, "after a season end the sales go on with money");
    record(300, 0, 0);                          /* a save of an older build in the middle of its sales */
    CHECK(sell(0) == 0 && sell(0) == 0, "older save: the rest of the sales books no money");
    CHECK(rd32(g_mem, FIN + 0x14c) == 0, "older save: no money");
    record(0, 0, 0);                            /* an older save with no sale yet */
    CHECK(sell(0) == 1, "older save without a sale: the whole sum");
    record(300, 0, 0);                          /* later seasons keep the flag */
    CHECK(sell(1) == 1, "a later season: the original's flag");
    CHECK(ticket_money_books(1, 300, 0, 0) && !ticket_money_books(0, 300, 0, 0), "the rule");
    if (!failed) printf("ok ticket money\n");
    return failed != 0;
}
