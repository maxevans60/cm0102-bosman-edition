/* Inflation (0.8.0 slice 13, GitHub issue 65): the growth table, the limits of the 32-bit sums, the frames and some
 * wraps with stubs of the original. */
#include "win.h"
#include "inflation.h"
#include "bid_list.h"
#include "rules.h"
#include "season.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Cpu cpu;
Fpu fpu;
uint8_t *g_mem;
int rt_unwinding;

static int option_on = 1, start_year = 2001;

int rule_on(int id) { return id == RULE_INFLATION && option_on; }
int season_start_year(void) { return start_year; }
uint32_t rt_callback(uint32_t target, int n, const uint32_t *a) { (void)target, (void)n, (void)a; return 0; }
void rt_fatal(const char *fmt, ...) { printf("%s\n", fmt); exit(1); }

#define STACK 0x3000u
#define FIN 0x1000u
#define TABLE 0x0f00u
#define CLUB 0x2000u
#define CLUB2 0x2400u
#define STAFF 0x4000u
#define PLAYER 0x4100u
#define STATE 0x4200u
#define MANAGER 0x4300u
#define CONTRACTS 0x4400u
#define NEWC 0x4800u
#define PEOPLE 0xa000u
#define STATES 0xa400u
#define RECORD 0x5000u
#define MATCH 0x5100u

static void arg(int i, uint32_t v) { wr32(g_mem, cpu.esp + 4u + 4u * (uint32_t)i, v); }
static void add32(uint32_t a, int32_t v) { wr32(g_mem, a, rd32(g_mem, a) + (uint32_t)v); }
static void add64(uint32_t a, int64_t v) { wr64(g_mem, a, rd64(g_mem, a) + (uint64_t)v); }

/* The stubs of the original. */
static int64_t seen;
static int clause_case, nested;
static uint32_t person = STAFF;
static uint32_t demand = 5000;          /* the wage that set_to_desired_contract asks, in 2001 pounds */
void f_004d0c60(void);
void f_005968d0(void);
void o_004d0c60(void)
{
    int32_t clause = (int32_t)rd32(g_mem, CONTRACTS + 0x21u), v = 10000000;
    cpu.eax = (uint32_t)(clause_case && clause < v ? clause : v);
}
/* As 0x85fc50: the signing-on fee +0x08 is a fifth of the value (0x85ffe2), in 2001 pounds inside the frame. */
void o_0085fc50(void)
{
    wr32(g_mem, cpu.ecx + 0x08u, 2000000u);
    wr32(g_mem, cpu.ecx + 0x0cu, demand);
    cpu.eax = demand;
}
void o_0085e960(void)
{
    uint32_t c = cpu.ecx, wage = rd32(g_mem, person + 0x4eu);
    seen = rt_arg(1);
    if (wage == 0 || wage > 15u * 1000u) wage = 2000;       /* as 0x85eb84 and 0x864550 */
    wr32(g_mem, c + 0x0cu, wage);
    wr32(g_mem, c + 0x10u, 0xffffffffu);
    wr32(g_mem, c + 0x14u, wage / 20u + 25u);
    wr32(g_mem, c + 0x18u, 0xffffffffu);
    wr32(g_mem, c + 0x21u, 250000u);
}
void o_005968d0(void) { cpu.eax = 5000; seen = (int64_t)rd64(g_mem, cpu.ecx); }
void o_00864550(void)
{
    if (nested) {
        Cpu s = cpu;
        cpu.ecx = FIN;
        cpu.esp = STACK - 0x100u;
        arg(0, STAFF);
        f_005968d0();
        seen = (int32_t)cpu.eax;
        cpu = s;
    }
    fpush(20000.0);
}
void o_0059a5d0(void)
{
    int32_t gate = (int32_t)rd32(g_mem, RECORD + 0x38u), net = gate - 1000;
    add64(FIN, net + 25000);
    add32(FIN + 0xa0u, net), add32(FIN + 0x140u, net);
    add32(FIN + 0xb8u, 25000), add32(FIN + 0x158u, 25000);
}
void o_005999a0(void) { seen = (int32_t)rt_arg(0); }
void o_0048e3e0(void) { seen = (int64_t)rd64(g_mem, cpu.esp + 8u); }
void o_005986b0(void) { seen = (int64_t)rd64(g_mem, cpu.ecx); cpu.eax = seen > 5000000 ? 2 : 0; }
void o_0059cfa0(void)
{
    if (rd32(g_mem, CLUB + 0x69u) && !g_mem[CLUB + 0x6du]) {        /* the sale of a stadium */
        add64(FIN, -20000000), add32(FIN + 0x12cu, 20000000);
        add64(FIN + 0x167u, 20000000), add32(FIN + 0x167u + 0x154u, 20000000);
    }
}
void o_0043f620(void) { wr32(g_mem, cpu.ecx, cpu.eax = 1000000); }
#define STUB(a) void o_00##a(void) { }
STUB(840d80) STUB(84b230) STUB(4d1600) STUB(862720) STUB(597db0) STUB(5987c0) STUB(48ea40) STUB(59af40)
STUB(59b7e0) STUB(59dd40) STUB(59e050) STUB(59e5a0) STUB(59e940) STUB(59f300) STUB(59fe10) STUB(6a8810) STUB(6aca50)
STUB(43f720)
void o_004c0720(void) { seen = (int64_t)rd64(g_mem, FIN); }

void f_0085e960(void);
void f_004c7560(void);
/* As 0x4c78a2: the contract of each person. */
void o_004c7560(void)
{
    for (uint32_t i = 0; i < rd32(g_mem, 0xae2364u); i++) {
        Cpu s = cpu;
        cpu.esp = STACK, cpu.ecx = NEWC + i * 0x50u;
        arg(0, PEOPLE + i * 0x6eu), arg(1, 8000000);
        person = PEOPLE + i * 0x6eu;
        f_0085e960();
        cpu = s;
    }
    person = STAFF;
}
void f_00864550(void);
void f_0059a5d0(void);
void f_005999a0(void);
void f_0048e3e0(void);
void f_005986b0(void);
void f_0059cfa0(void);
void f_0043f620(void);
void f_004c0720(void);

static int failed;
#define CHECK(c, what) do { if (!(c)) { failed++; printf("FAIL line %d: %s\n", __LINE__, what); } } while (0)

static void date(int day, int year)
{
    wr16(g_mem, 0xae2c90u, (uint16_t)day);
    wr16(g_mem, 0xae2c92u, (uint16_t)year);
}

static int near(double a, double b, double part) { return fabs(a - b) <= part * fabs(b); }

static void table(void)
{
    for (int k = 0; k < INFL_KINDS; k++) {
        CHECK(infl_factor(k, 1990) == 1.0 && infl_factor(k, 2001) == 1.0, "2001/02 and before: exactly 1");
        for (int y = 2002; y <= 2040; y++)
            CHECK(infl_factor(k, y) >= infl_factor(k, y - 1), "no series falls");
        CHECK(infl_factor(k, 2100) == infl_factor(k, INFL_LAST), "flat after the last row");
    }
    CHECK(infl_factor(INFL_WAGE, 2002) == 1.084, "the first rise");
    CHECK(near(infl_factor(INFL_WAGE, 2024), 3.97, 0.01) && near(infl_factor(INFL_WAGE, 2026), 4.03, 0.01), "wages");
    CHECK(near(infl_factor(INFL_FEE, 2024), 3.64, 0.01) && near(infl_factor(INFL_FEE, 2026), 3.93, 0.01), "fees");
    CHECK(infl_factor(INFL_FEE, 2007) == 1.0 && infl_factor(INFL_WAGE, 2007) > 1.0, "fees stay to 2007, wages rise");
    for (int y = 2001; y <= 2030; y++)
        CHECK(infl_factor(INFL_INCOME, y) >= infl_factor(INFL_WAGE, y), "income at least the wages");
    CHECK(near(infl_factor(INFL_INCOME, 2002), 1.10, 0.0001), "income above wages in 2002/03");

    CHECK(infl_season(180, 2002, 2001) == 2001 && infl_season(181, 2002, 2001) == 2002, "1 July 2002");
    CHECK(infl_season(181, 2004, 2001) == 2003 && infl_season(182, 2004, 2001) == 2004, "1 July of a leap year");
    CHECK(infl_season(150, 2026, 2026) == 2026 && infl_season(0, 2027, 2026) == 2026, "a start in June 2026");
    CHECK(infl_season(100, 2001, 2001) == 2001, "before the start of a 2001 game");
}

static void limits(void)
{
    double f = infl_factor(INFL_FEE, 2026), w = infl_factor(INFL_WAGE, 2026);
    CHECK(infl_sum(INFL_FEE, 150000000, 1.0) == 150000000, "factor 1 is exact");
    CHECK(infl_sum(INFL_FEE, 150000000, 8.0) == INFL_SUM_CAP, "150m x 8 stays in a 32-bit sum");
    CHECK(infl_sum(INFL_FEE, INT32_MAX, f) == INT32_MAX && infl_sum(INFL_FEE, -INT32_MAX, f) == -INT32_MAX, "never less");
    CHECK(infl_sum(INFL_FEE, INT32_MIN, 1.0) == INT32_MIN, "the lowest sum");
    CHECK(infl_sum(INFL_WAGE, 250000, w) < INFL_WAGE_CAP, "the highest demand is below the cap");
    CHECK(infl_sum(INFL_WAGE, 500000, w) == INFL_WAGE_CAP, "the wage cap");
    CHECK(infl_demand_over(1007233, 1.0) == 407233 && infl_demand_over(600000, 1.0) == 0, "the demand cap today");
    CHECK(infl_demand_over(250000, 4.0) == 100000 && infl_demand_over(100000, 4.0) == 0, "the cap in 2001 pounds");
    CHECK((int64_t)INFL_WAGE_CAP * 100 < INT32_MAX && 50 * 52 * 800000LL < INT32_MAX, "percentages and a year of wages");
    CHECK(infl_sum(INFL_WAGE, 100000, w) < INFL_WAGE_CAP, "a wage of 100,000 is below the cap");
    CHECK(4 * (int64_t)INFL_SUM_CAP < INT32_MAX, "four sums add up in 32 bits");
    CHECK(infl_mul(20000000000LL, f) > 75000000000LL && infl_mul(-5, 1.0) == -5, "balances are 64-bit");
    int32_t last = 0;
    for (int32_t v = 0; v < 400000000; v += 1234567) {
        int32_t r = infl_sum(INFL_FEE, v, f);
        CHECK(r >= last && r >= v, "a higher sum stays at least as high");
        last = r;
    }
}

static void setup(void)
{
    cpu.esp = STACK;
    wr32(g_mem, 0xae2a38u, TABLE);
    wr32(g_mem, TABLE, FIN);
    wr32(g_mem, 0xae23b4u, CLUB);
    wr32(g_mem, 0xae235cu, 2);
    wr32(g_mem, CLUB, 0), wr32(g_mem, CLUB + 0x245u, 1);
    wr32(g_mem, 0xae2364u, 1);
    wr32(g_mem, 0xae2d0cu, STATE);
    wr32(g_mem, STATE, 0), wr32(g_mem, STATE + 4u, 0xffffffffu);
    wr32(g_mem, 0xae1050u, MANAGER);
    wr32(g_mem, MANAGER, CONTRACTS);
    wr32(g_mem, STAFF, 0);
    wr32(g_mem, STAFF + 0x61u, PLAYER);
    wr32(g_mem, STAFF + 0x39u, CLUB);
}

static int32_t value(void)
{
    cpu.esp = STACK;
    arg(0, STAFF);
    f_004d0c60();
    return (int32_t)cpu.eax;
}

static void contract(int32_t wage)
{
    cpu.esp = STACK;
    cpu.ecx = NEWC;
    arg(0, STAFF), arg(1, 8000000);
    wr32(g_mem, STAFF + 0x4eu, (uint32_t)wage);
    f_0085e960();
}

static void frames(void)
{
    setup();
    date(200, 2001);
    CHECK(!infl_on() && value() == 10000000, "2001/02: the original's value");
    contract(700);
    CHECK(rd32(g_mem, NEWC + 0x0cu) == 700 && seen == 8000000, "2001/02: the original's contract");
    CHECK(rt_infl_fee(0x16e360u) == 0x16e360u && rt_infl_income_d(250000.0) == 250000.0, "2001/02: the constants");
    date(180, 2002);
    CHECK(!infl_on() && value() == 10000000, "30 June 2002: the original's value");
    date(181, 2002);
    CHECK(infl_on() && value() == 10000000, "1 July 2002: wages rise, fees not yet");
    CHECK(rt_infl_income((uint32_t)-1000) == (uint32_t)-1100, "a negative constant");
    date(182, 2008);
    CHECK(value() == 12450000, "1 July 2008: fees 24.5% more");

    /* A start in 2026/27. */
    start_year = 2026;
    date(170, 2026);
    double f = infl_factor(INFL_FEE, 2026), w = infl_factor(INFL_WAGE, 2026), inc = infl_factor(INFL_INCOME, 2026);
    CHECK(value() == (int32_t)llround(1e7 * f), "a 2026 start: the value has the level of 2026");
    clause_case = 1;
    wr32(g_mem, CONTRACTS + 0x21u, 33333333);
    CHECK(value() == 33333333, "a release clause caps the value with its own sum");
    CHECK(rd32(g_mem, CONTRACTS + 0x21u) == 33333333, "the clause stays");
    clause_case = 0;

    /* 0x85e960 alone scales no wage: the field is at today's level (0x4c7560). */
    for (int32_t wage = 1; wage <= 60000; wage += 37) {      /* 15 x 1,000 in 2001 pounds (the stub) */
        contract(wage);
        if ((int32_t)rd32(g_mem, NEWC + 0x0cu) != wage || (int32_t)rd32(g_mem, STAFF + 0x4eu) != wage) {
            CHECK(0, "a wage at today's level comes out as it is");
            break;
        }
    }
    CHECK(rd32(g_mem, NEWC + 0x10u) == 0xffffffffu && rd32(g_mem, NEWC + 0x18u) == 0xffffffffu, "no bonus stays none");
    CHECK((int32_t)rd32(g_mem, NEWC + 0x21u) == infl_sum(INFL_FEE, 250000, f), "the least clause has the level of 2026");
    CHECK(seen == infl_div(8000000, f), "the value that the caller gives is seen in 2001 pounds");
    contract(0);
    CHECK((int32_t)rd32(g_mem, NEWC + 0x0cu) == infl_sum(INFL_WAGE, 2000, w), "a wage of the formula has the level of 2026");

    /* A nested routine works in 2001 pounds. */
    nested = 1;
    cpu.esp = STACK;
    arg(0, STAFF), arg(1, CLUB);
    f_00864550();
    CHECK(seen == 5000 && near(ST(0), 20000.0 * w, 1e-9) && infl_depth() == 0, "nested: 2001 pounds inside");
    fpop();
    nested = 0;

    /* Match income: the gate is at today's level, the rest is fixed sums. The totals keep what they had. */
    wr64(g_mem, FIN, (uint64_t)-5000000001LL);
    wr32(g_mem, FIN + 0x140u, 777), wr32(g_mem, FIN + 0x0cu, 12345);
    wr32(g_mem, RECORD + 0x38u, 900001);
    wr32(g_mem, MATCH + 0x1cu, CLUB), wr32(g_mem, MATCH + 0x20u, CLUB + 0x245u);
    cpu.esp = STACK, cpu.ecx = TABLE;
    arg(0, MATCH), arg(1, RECORD);
    int32_t gate = (int32_t)llround(900001 / inc), net = gate - 1000;
    f_0059a5d0();
    CHECK((int64_t)rd64(g_mem, FIN) == -5000000001LL + llround((net + 25000) * inc), "the balance: 64-bit, the change only");
    CHECK((int32_t)rd32(g_mem, FIN + 0x140u) == 777 + llround(net * inc), "the gate of the year");
    CHECK((int32_t)rd32(g_mem, FIN + 0x158u) == llround(25000 * inc), "the TV of the year");
    CHECK(rd32(g_mem, FIN + 0x0cu) == 12345 && rd32(g_mem, RECORD + 0x38u) == 900001, "the wage bill and the gate stay");

    /* A slot near its end stays in 32 bits. */
    wr32(g_mem, FIN + 0x140u, 0x7fffffffu);
    f_0059a5d0();
    CHECK(rd32(g_mem, FIN + 0x140u) == 0x7fffffffu, "a full slot does not wrap");

    /* The sale of a stadium pays the owner the same sum. */
    wr64(g_mem, FIN, 900000000), wr64(g_mem, FIN + 0x167u, 5);
    wr32(g_mem, CLUB + 0x69u, 0x9000u), wr32(g_mem, CLUB + 0x245u + 0x69u, 0x9000u);
    g_mem[CLUB + 0x6du] = 0, g_mem[CLUB + 0x245u + 0x6du] = 1;
    arg(0, CLUB);
    f_0059cfa0();
    int64_t sale = llround(20000000 * inc);
    CHECK((int64_t)rd64(g_mem, FIN) == 900000000 - sale && (int64_t)rd64(g_mem, FIN + 0x167u) == 5 + sale, "the sale");

    /* A frame inside a frame that holds the same record, and a site inside a frame: each sum at today's level once. */
    wr64(g_mem, FIN, 900000000), wr64(g_mem, FIN + 0x167u, 5), wr32(g_mem, FIN + 0x12cu, 228782);
    g_mem[CLUB + 0x6du] = 0;
    int outer = infl_open();
    infl_hold_finance(FIN, INFL_INCOME);
    f_0059cfa0();
    add64(FIN, -(int32_t)rt_infl_income(1000u));
    infl_close(outer);
    CHECK((int64_t)rd64(g_mem, FIN) == 900000000 - llround(20001000 * inc) && infl_depth() == 0, "nested: the balance once");
    CHECK((int32_t)rd32(g_mem, FIN + 0x12cu) == 228782 + sale, "nested: the ground slot of the year once");
    CHECK((int64_t)rd64(g_mem, FIN + 0x167u) == 5 + sale, "nested: the other club once");

    /* Prizes and their news. */
    arg(0, 1200000);
    f_005999a0();
    CHECK(seen == infl_sum(INFL_INCOME, 1200000, inc), "a prize");
    arg(0, CLUB), arg(1, 1200000), arg(2, 0);
    f_0048e3e0();
    CHECK(seen == infl_sum(INFL_INCOME, 1200000, inc), "the same sum in the news");

    cpu.ecx = FIN;
    wr64(g_mem, FIN, 20000000);
    f_005986b0();
    CHECK(cpu.eax == 0 && rd64(g_mem, FIN) == 20000000, "20m is not rich in 2026");

    wr64(g_mem, FIN, 30000000);
    arg(0, CLUB);
    f_004c0720();
    CHECK(seen == infl_div(30000000, inc) && rd64(g_mem, FIN) == 30000000, "the strength score sees 2001 pounds");
    CHECK(rt_infl_fee_2001((uint32_t)llround(5000000 * f)) == 5000000, "a fee in 2001 pounds");
    CHECK(rt_infl_fee_2001(2500000) < 2500000 && rt_infl_fee_2001(0) == 0, "a fee of 2026 in the bands of 2001");
    CHECK(rt_infl_days_pay(1826, 2000000) == INT32_MAX && rt_infl_days_pay(30, 700) == 21000, "days x wage");
    CHECK((int32_t)rt_infl_pay(1000000) == llround(1000000 * w), "a sum of wages is not one wage");

    cpu.ecx = 0x6000u;
    f_0043f620();
    CHECK(cpu.eax % 100000u == 0 && fabs(cpu.eax - 1e6 * f) <= 50000 && rd32(g_mem, 0x6000u) == cpu.eax, "a list amount in two figures");
    /* The bid list: the original's amounts and the added ones rise together at the level of 2026. */
    uint32_t last = 0;
    for (int i = 0; i < BID_ORIGINAL; i++) {
        uint32_t v = infl_list_amount((uint32_t)bid_original[i]);
        CHECK(i ? v > last : v == 0, "an original amount of the bid list");
        last = v;
        for (int k = 0; k < BID_EXTRA; k++) {
            if (bid_extra[k].after != i) continue;
            v = infl_list_amount((uint32_t)bid_extra[k].pounds);
            if (!bid_shown(v, last)) {          /* 100 million: the cap, as 75 million before it */
                CHECK(v == INFL_SUM_CAP && last == INFL_SUM_CAP && i == BID_ORIGINAL - 1, "an amount left out");
                continue;
            }
            CHECK(v > (uint32_t)bid_extra[k].pounds, "an added amount of the bid list");
            last = v;
        }
    }

    option_on = 0;
    CHECK(!infl_on() && value() == 10000000 && rt_infl_fee(1000u) == 1000u && infl_list_amount(12345678u) == 12345678u, "the option off");
    option_on = 1;
}

/* A new game: the database wages go to the level of the start season, once. Person 0 is a player, 1 is staff with a
 * kept wage of 1, 2 has no wage, 3 a wage above 15 x the rating, 4 the highest one that the test keeps. */
static const int32_t db_wage[5] = { 700, 1, 0, 15001, 15000 };

static void new_game(int season, int loaded)
{
    start_year = season;
    date(170, season);
    if (loaded) {
        infl_data_forget();
        for (uint32_t i = 0; i < 5; i++) wr32(g_mem, PEOPLE + i * 0x6eu + 0x4eu, (uint32_t)db_wage[i]);
    }
    f_004c7560();
}

static int wages_are(double w)
{
    int ok = 1;
    for (uint32_t i = 0; i < 5; i++) {
        uint32_t field = rd32(g_mem, PEOPLE + i * 0x6eu + 0x4eu), paid = rd32(g_mem, NEWC + i * 0x50u + 0x0cu);
        int kept = db_wage[i] && db_wage[i] <= 15000;
        ok &= (int32_t)field == llround(db_wage[i] * w) && (int32_t)paid == llround((kept ? db_wage[i] : 2000) * w);
    }
    return ok;
}

static void first_wages(void)
{
    double w = infl_factor(INFL_WAGE, 2026);
    memset(g_mem + PEOPLE, 0, 5 * 0x6eu);
    wr32(g_mem, 0xae23bcu, PEOPLE);
    wr32(g_mem, 0xae2364u, 5);
    wr32(g_mem, 0xae2d0cu, STATES);
    for (uint32_t i = 0; i < 5; i++) {
        wr32(g_mem, PEOPLE + i * 0x6eu, i);
        wr32(g_mem, PEOPLE + i * 0x6eu + 0x39u, CLUB);
        wr32(g_mem, STATES + i * 0x4fu, 0xffffffffu), wr32(g_mem, STATES + i * 0x4fu + 4u, 0xffffffffu);
        for (uint32_t k = 0; k < 0x50u; k += 4) wr32(g_mem, NEWC + i * 0x50u + k, 0);
    }
    new_game(2001, 1);
    CHECK(wages_are(1.0), "2001/02: the database wages");
    new_game(2026, 1);
    CHECK(wages_are(w) && near(w, 4.03, 0.005), "2026/27: the wage factor once");
    new_game(2026, 0);
    CHECK(wages_are(w), "a second new game on the same data: once");
    new_game(2010, 0);
    CHECK(wages_are(infl_factor(INFL_WAGE, 2010)), "the same data in another season: its factor once");
    option_on = 0;
    new_game(2026, 0);
    CHECK(wages_are(1.0), "the same data with the option off: the database wages");
    new_game(2026, 1);
    CHECK(wages_are(1.0), "the option off: the database wages");
    option_on = 1;
    new_game(2026, 1);
    /* A wage in a running game: the wage that sign_contract wrote does not scale. */
    wr32(g_mem, PEOPLE + 0x4eu, 40000);
    person = PEOPLE;
    cpu.esp = STACK, cpu.ecx = NEWC;
    arg(0, PEOPLE), arg(1, 8000000);
    date(200, 2028);
    f_0085e960();
    CHECK(rd32(g_mem, NEWC + 0x0cu) == 40000 && rd32(g_mem, PEOPLE + 0x4eu) == 40000, "a later contract: no second factor");
}

/* Issue 240: the first balance from the database cash. The sites 0x59633c and 0x5963b1 (tools/recomp/inflation.py)
 * give the cash plus its random tenth through rt_infl_income_d, as the table balance at 0x596509: every season database
 * holds its cash at the level of 2001 (docs/research/2026-12-08-inflation-start-level.md). */
static double first_balance(double cash, double random_part) { return rt_infl_income_d(cash + random_part); }

static void first_cash(void)
{
    start_year = 2001;
    date(170, 2001);
    CHECK(first_balance(10000000.0, 480188.0) == 10480188.0 && first_balance(-24500000.0, 0.0) == -24500000.0,
          "2001/02: the database cash");
    for (int y = 2002; y <= INFL_LAST; y++) {
        start_year = y;
        date(170, y);
        double inc = infl_factor(INFL_INCOME, y);
        CHECK(near(first_balance(25000000.0, -1818308.0), 23181692.0 * inc, 1e-12), "a later start: the income level");
        CHECK(near(first_balance(-4000000.0, 0.0), -4000000.0 * inc, 1e-12), "a debt too");
        CHECK(inc >= infl_factor(INFL_WAGE, y), "the cash grows at least as much as the wages");
    }
    start_year = 2026;
    date(170, 2026);
    CHECK(near(first_balance(25000000.0, 0.0), 25000000.0 * infl_income_now(), 1e-12) && infl_income_now() > 4.0,
          "2026/27: Everton's 25m at the income level of 2026");
    option_on = 0;
    CHECK(first_balance(25000000.0, -1818308.0) == 23181692.0, "the option off: the database cash");
    option_on = 1;
}

/* Issue 240: the signing-on fee that set_to_desired_contract 0x85fc50 writes comes out at today's fee level. */
void f_0085fc50(void);
static void sign_on_fee(void)
{
    for (int y = 2001; y <= INFL_LAST; y += 5) {
        start_year = y;
        date(200, y);
        for (uint32_t k = 0; k < 0x50u; k += 4) wr32(g_mem, NEWC + k, 0);
        cpu.esp = STACK, cpu.ecx = NEWC;
        arg(0, STAFF), arg(1, CLUB);
        f_0085fc50();
        int64_t fee = (int32_t)rd32(g_mem, NEWC + 0x08u), wage = (int32_t)rd32(g_mem, NEWC + 0x0cu);
        CHECK(fee == infl_mul(2000000, infl_factor(INFL_FEE, y)) && wage == infl_mul(5000, infl_factor(INFL_WAGE, y)),
              "the signing-on fee at the fee level, the wage at the wage level");
    }
    option_on = 0;
    date(200, 2026);
    cpu.esp = STACK, cpu.ecx = NEWC;
    f_0085fc50();
    CHECK(rd32(g_mem, NEWC + 0x08u) == 2000000u, "the option off: the original's fee");
    option_on = 1;
}

/* The cap of a demand, also inside a frame around 0x85fc50, with and without the contract held by that frame. */
static void demand_cap(void)
{
    start_year = 2026;
    date(200, 2026);
    demand = 250000;
    for (int outer = 0; outer < 3; outer++) {     /* 0: none, 1: holds nothing, 2: holds the contract */
        for (uint32_t k = 0; k < 0x50u; k += 4) wr32(g_mem, NEWC + k, 0);
        int mark = outer ? infl_open() : 0;
        if (outer == 2) infl_hold_contract(NEWC);
        cpu.esp = STACK, cpu.ecx = NEWC;
        arg(0, STAFF), arg(1, CLUB);
        f_0085fc50();
        int32_t eax = (int32_t)cpu.eax;
        if (outer) infl_close(mark);
        int32_t wage = (int32_t)rd32(g_mem, NEWC + 0x0cu);
        CHECK(wage <= INFL_DEMAND_CAP && wage > INFL_DEMAND_CAP - 10, "the demand cap at today's level");
        if (!outer) CHECK(eax == wage, "the worth a week loses the same amount");
    }
    demand = 5000;
}

int main(void)
{
    g_mem = calloc(1, 0xb00000);
    if (!g_mem) return 1;
    table();
    limits();
    frames();
    first_wages();
    first_cash();
    sign_on_fee();
    demand_cap();
    if (!failed) printf("inflation: ok\n");
    return failed != 0;
}
