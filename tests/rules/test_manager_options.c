/* The manager rule options (0.8.0 slice 8; src/recomp_rt/win/manager_options.c) against stubs of the original. */
#include "win.h"
#include "rules.h"
#include "manager_options.h"

#include <stdio.h>
#include <stdlib.h>

Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;
const uint32_t rt_site_job_apply = 1, rt_site_job_pick = 2, rt_site_job_rumour = 3;
const uint32_t rt_site_button_apply = 4, rt_site_button_control = 5, rt_site_job_list = 6, rt_site_job_missing = 7;

static int on[RULE_IDS];
int rule_on(int id) { return on[id]; }

static int draws, draw_gives;
static uint32_t draw_range;
uint32_t rt_callback(uint32_t fn, int n, const uint32_t *args)
{
    (void)fn; (void)n;
    draws++;
    draw_range = args[0];
    return (uint32_t)draw_gives;
}

#define STACK 0x3000u
#define STAFF 0x10000u          /* 20 rows, the last 16 are the human rows */
#define ROWS 20u
#define HUMAN (STAFF + 4 * 0x6eu)
#define NP 0x9000u
#define ENG 0x20000u
#define SPA 0x21000u
#define CLUB 0x22000u
#define TEAM 0x23000u           /* a national team */
#define FIX 0x24000u
#define COMP 0x25000u
#define FRIEND 0x26000u
#define FCOMP 0x27000u

static int runs, unwinds;
void o_0069d1b0(void)           /* a home manager scores 900, a foreign one 100; writes argument 3 */
{
    uint32_t staff = rt_arg(0), club = rt_arg(1);
    runs++;
    if (unwinds) rt_unwinding = 1;
    cpu.eax = rd32(g_mem, staff + 0x1a) == rd32(g_mem, club + 0x53) ? 900 : 100;
    wr32(g_mem, cpu.esp + 0xc, 0xdead);
    cpu.esp += 0x14;
}
void o_00544820(void) { cpu.eax = (g_mem[rd32(g_mem, rt_arg(0) + 0x53) + 0x11c] & 2) != 0; }
void o_00826f20(void) { }
void o_0069ebc0(void)           /* the demotion of the old club's nation */
{
    uint32_t old = rd32(g_mem, rt_arg(1) + 0x39);
    if (old) {
        uint8_t *f = &g_mem[rd32(g_mem, old + 0x53) + 0x11c];
        *f = (uint8_t)((*f & ~2) | 1);
        wr32(g_mem, rt_arg(1) + 0x39, 0);
    }
    cpu.esp += 12;
}
void f_0069ebc0(void);
void o_00695240(void) { cpu.esp += 0x14; if (unwinds) rt_unwinding = 1; }
void f_0069d1b0(void);
/* The native switch of the AI transfer search (native.h): off in this test. */
#include "native.h"
int native_mode, native_in_child;
uint8_t native_ok[NI_COUNT];
void native_run(uint32_t addr, RtFn orig, RtFn adapter) { (void)addr; (void)adapter; orig(); }
void a_0069d1b0(void) { }
void f_00544820(void);
void f_00826f20(void);
void f_00695240(void);

static int failed;
#define CHECK(c) do { if (!(c)) { failed++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static uint32_t call(void (*f)(void), uint32_t ret, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    cpu.esp = STACK;
    wr32(g_mem, STACK, ret);
    wr32(g_mem, STACK + 4, a);
    wr32(g_mem, STACK + 8, b);
    wr32(g_mem, STACK + 12, c);
    wr32(g_mem, STACK + 16, d);
    runs = 0;
    f();
    return cpu.eax;
}

static void played(int home_goals, int away_goals, uint32_t home, int gives)
{
    g_mem[FIX + 0x43] = (uint8_t)home_goals;
    g_mem[FIX + 0x44] = (uint8_t)away_goals;
    draws = 0;
    draw_gives = gives;
    call(f_00695240, 0, CLUB, FIX, 0, home);
}

int main(void)
{
    g_mem = calloc(1, 0xc00000);
    if (!g_mem) return 1;
    wr32(g_mem, 0xae23bc, STAFF);
    wr32(g_mem, 0xae2364, ROWS);
    wr32(g_mem, 0xae235c, 100);
    wr32(g_mem, 0xae2350, 10);
    wr32(g_mem, CLUB, 7);
    wr32(g_mem, CLUB + 0x53, SPA);
    wr32(g_mem, TEAM, 85);
    wr32(g_mem, TEAM + 0x53, SPA);
    wr32(g_mem, HUMAN + 0x1a, ENG);
    wr32(g_mem, HUMAN + 0x69, NP);
    g_mem[HUMAN + 0x5f] = 1;

    /* Easier jobs abroad. */
    CHECK(call(f_0069d1b0, 1, HUMAN, CLUB, 0, 5) == 100 && runs == 1);
    on[RULE_JOBS_ABROAD] = 1;
    CHECK(call(f_0069d1b0, 1, HUMAN, CLUB, 0, 5) == 900 && cpu.esp == STACK + 0x14);
    CHECK(rd32(g_mem, HUMAN + 0x1a) == ENG);
    CHECK(call(f_0069d1b0, 9, HUMAN, CLUB, 0, 5) == 100 && runs == 1);       /* the sack */
    CHECK(call(f_0069d1b0, 1, HUMAN, CLUB, 0, 6) == 100);                    /* another job */
    CHECK(call(f_0069d1b0, 1, HUMAN, TEAM, 0, 5) == 100);                    /* a national team */
    wr32(g_mem, STAFF + 0x1a, ENG);
    CHECK(call(f_0069d1b0, 1, STAFF, CLUB, 0, 5) == 100 && runs == 1);       /* a computer manager */
    manager_vacancy_begin(CLUB);
    CHECK(rd32(g_mem, HUMAN + 0x1a) == SPA && rd32(g_mem, STAFF + 0x1a) == ENG);
    manager_vacancy_begin(CLUB);
    CHECK(call(f_0069d1b0, 2, HUMAN, CLUB, 0, 5) == 900 && rd32(g_mem, HUMAN + 0x1a) == SPA);
    manager_vacancy_end();
    CHECK(rd32(g_mem, HUMAN + 0x1a) == SPA);
    manager_vacancy_end();
    CHECK(rd32(g_mem, HUMAN + 0x1a) == ENG);
    manager_vacancy_begin(TEAM);
    CHECK(rd32(g_mem, HUMAN + 0x1a) == ENG);
    manager_vacancy_end();
    unwinds = 1;                                       /* the score ends the game: one run, the nation is back */
    call(f_0069d1b0, 1, HUMAN, CLUB, 0, 5);
    CHECK(runs == 1 && rd32(g_mem, HUMAN + 0x1a) == ENG);
    manager_vacancy_begin(CLUB);
    call(f_0069d1b0, 2, HUMAN, CLUB, 0, 5);
    manager_vacancy_end();
    CHECK(rd32(g_mem, HUMAN + 0x1a) == ENG);
    unwinds = rt_unwinding = 0;
    on[RULE_JOBS_ABROAD] = 0;
    manager_vacancy_begin(CLUB);
    CHECK(rd32(g_mem, HUMAN + 0x1a) == ENG);
    manager_vacancy_end();

    /* Potential grows. */
    wr16(g_mem, NP + 4, 55);
    wr16(g_mem, NP + 6, 155);
    wr32(g_mem, CLUB + 0xcf, HUMAN);
    wr32(g_mem, FIX + 0x14, COMP);
    wr32(g_mem, COMP, 3);
    wr32(g_mem, 0xae2378, 500);
    wr32(g_mem, 0xae2c74, FRIEND);
    wr32(g_mem, FRIEND + 4, FCOMP);
    wr32(g_mem, FCOMP, 4);
    wr32(g_mem, 0x9cf684, 50);
    wr32(g_mem, 0x9cf794, 51);
    wr32(g_mem, 0x9cf798, 52);
    g_mem[FIX + 0x47] = 0xff;
    call(f_00826f20, 0, HUMAN, CLUB, 0, 0);
    played(2, 0, 1, 0);
    CHECK(rd16(g_mem, NP + 4) == 55 && rd16(g_mem, NP + 6) == 155 && draws == 0);
    on[RULE_POTENTIAL_GROWS] = 1;
    call(f_00826f20, 0, HUMAN, 0, 0, 0);
    call(f_00826f20, 0, 0, CLUB, 0, 0);
    CHECK(rd16(g_mem, NP + 4) == 55 && rd16(g_mem, NP + 6) == 155);
    call(f_00826f20, 0, HUMAN, CLUB, 0, 0);
    CHECK(rd16(g_mem, NP + 4) == 10 && rd16(g_mem, NP + 6) == 10);
    played(2, 0, 1, 0);
    CHECK(rd16(g_mem, NP + 4) == 11 && rd16(g_mem, NP + 6) == 11 && draws == 1 && draw_range == 3);
    unwinds = 1;
    played(2, 0, 1, 0);
    CHECK(draws == 0 && rd16(g_mem, NP + 6) == 11);
    unwinds = rt_unwinding = 0;
    played(2, 0, 1, 1);
    CHECK(rd16(g_mem, NP + 6) == 11);
    played(2, 0, 0, 1);
    CHECK(draw_range == 10);
    played(1, 1, 1, 1);
    CHECK(draw_range == 10);
    played(0, 2, 0, 1);
    CHECK(draw_range == 3);
    g_mem[FIX + 0x47] = 4, g_mem[FIX + 0x48] = 5;      /* the shoot-out decides */
    played(1, 1, 0, 1);
    CHECK(draw_range == 3);
    g_mem[FIX + 0x47] = 0xfd;                          /* no result */
    played(1, 0, 1, 0);
    CHECK(draws == 0);
    g_mem[FIX + 0x47] = 0xff;
    wr32(g_mem, FIX + 0x14, FCOMP);
    played(1, 0, 1, 0);
    CHECK(draws == 0);
    wr32(g_mem, FIX + 0x14, COMP);
    wr32(g_mem, COMP, 373);                            /* a friendly tournament */
    played(1, 0, 1, 0);
    CHECK(draws == 0);
    wr32(g_mem, COMP, 50);
    played(1, 0, 1, 0);
    CHECK(draws == 0);
    wr32(g_mem, COMP, 3);
    wr32(g_mem, CLUB + 0xcf, STAFF);
    played(1, 0, 1, 0);
    CHECK(draws == 0);
    wr32(g_mem, CLUB + 0xcf, HUMAN);
    wr16(g_mem, NP + 4, 80);                           /* a save of an older game: the ability is kept */
    wr16(g_mem, NP + 6, 199);
    played(1, 0, 1, 0);
    CHECK(rd16(g_mem, NP + 4) == 81 && rd16(g_mem, NP + 6) == 200);
    played(1, 0, 1, 0);
    CHECK(draws == 0 && rd16(g_mem, NP + 6) == 200);

    /* Manage any team. */
    g_mem[SPA + 0x11c] = 1;
    CHECK(!call(f_00544820, 4, CLUB, 0, 0, 0));
    on[RULE_MANAGE_ANY_TEAM] = 1;
    CHECK(call(f_00544820, 4, CLUB, 0, 0, 0) && g_mem[SPA + 0x11c] == 1);
    CHECK(call(f_00544820, 5, CLUB, 0, 0, 0) && call(f_00544820, 6, CLUB, 0, 0, 0));
    CHECK(!call(f_00544820, 7, CLUB, 0, 0, 0) && !call(f_00544820, 9, CLUB, 0, 0, 0));
    g_mem[SPA + 0x11c] = 0;                            /* the nation of a club was not loaded, its division runs */
    CHECK(call(f_00544820, 4, CLUB, 0, 0, 0) && call(f_00544820, 7, CLUB, 0, 0, 0));
    CHECK(call(f_00544820, 9, CLUB, 0, 0, 0) && g_mem[SPA + 0x11c] == 0);   /* a human manages it */
    wr32(g_mem, CLUB + 0xcf, STAFF);
    CHECK(!call(f_00544820, 9, CLUB, 0, 0, 0));
    call(f_0069ebc0, 0, CLUB, STAFF, 0, 0);
    CHECK(rd32(g_mem, 0xa15704) == 0);
    call(f_0069ebc0, 0, CLUB, HUMAN, 0, 0);
    CHECK(rd32(g_mem, 0xa15704) == 1);
    wr32(g_mem, HUMAN + 0x39, CLUB);
    g_mem[SPA + 0x11c] = 4;                            /* the old nation was not loaded: its flags stay */
    call(f_0069ebc0, 0, TEAM, HUMAN, 0, 0);
    CHECK(g_mem[SPA + 0x11c] == 4);
    wr32(g_mem, HUMAN + 0x39, CLUB);
    g_mem[SPA + 0x11c] = 2;                            /* a foreground nation is demoted, as in the original */
    call(f_0069ebc0, 0, TEAM, HUMAN, 0, 0);
    CHECK(g_mem[SPA + 0x11c] == 1);
    wr32(g_mem, 0xa15704, 0);
    on[RULE_MANAGE_ANY_TEAM] = 0;
    call(f_0069ebc0, 0, CLUB, HUMAN, 0, 0);
    CHECK(rd32(g_mem, 0xa15704) == 0 && !call(f_00544820, 4, CLUB, 0, 0, 0));
    if (!failed) printf("manager options: ok\n");
    return failed != 0;
}
