/* Inflation (0.8.0 slice 13, RULE_INFLATION, GitHub issue 65): the factors of the game date, and the frames.
 *
 * The factors follow from the game date and the start season alone, so the save holds nothing of them. They step on
 * 1 July, with changing rules on or off.
 *
 * The original's money routines mix hundreds of fixed 2001 sums with sums of the game: balances, wages, clauses and
 * fees. Each of them is, but for rounding, a formula of which every term is money. So a frame runs the original's own
 * code in 2001 pounds. It divides the game's sums that the routine reads by the factor, calls the original, and
 * multiplies the result and what the routine wrote. Every fixed sum counts at today's level in that way. A sum that
 * the routine did not change comes back exactly as it was, so an agreed sum never scales. A change
 * of a held sum comes back as that change at today's level.
 * Frames nest: a wrapped routine inside a frame works in 2001 pounds too, and gives its result in them.
 * With the option off, or in 2001/02, no frame opens and the constants are the original's. */
#include "market_par.h"
#include "win.h"
#include "inflation.h"
#include "rules.h"
#include "season.h"

#include <math.h>

#define GAME_DATE 0xae2c90u             /* s16 day of the year (0 = 1 January), s16 year */
#define STAFF_COUNT 0xae2364u
#define STAFF_STATE 0xae2d0cu           /* 0x4f bytes a person: s32 contract, s32 second contract (0x4cf5f0) */
#define CONTRACTS 0xae1050u             /* the contract manager: +0 the contracts, 0x50 bytes each */

static double factors[INFL_KINDS];
static int factors_season;

static double factor(int kind)
{
    if (!rule_on(RULE_INFLATION)) return 1.0;
    int season = infl_season((int16_t)rd16(g_mem, GAME_DATE), (int16_t)rd16(g_mem, GAME_DATE + 2u), season_start_year());
    if (season <= INFL_FIRST) return 1.0;
    if (season != factors_season) {
        for (int k = 0; k < INFL_KINDS; k++) factors[k] = infl_factor(k, season);
        factors_season = season;
    }
    return factors[kind];
}

int infl_on(void)
{
    return factor(INFL_FEE) != 1.0 || factor(INFL_WAGE) != 1.0 || factor(INFL_INCOME) != 1.0;    /* fees stay to 2007 */
}

double infl_income_now(void) { return factor(INFL_INCOME); }

double infl_wage_now(void) { return factor(INFL_WAGE); }

/* A sum that a frame holds. adds: a balance or total, which the code adds to; else a sum that it sets.
 * fills: the code always sets it. */
typedef struct { uint32_t addr; int wide, kind, adds, fills; int64_t real, base; } Held;

static Held held[1024];
static int held_n, depth;
static int alias_mark[64];              /* a worker of market_par.c: the copies made before each open frame */

int infl_depth(void) { return depth; }

int infl_open(void)
{
    if (mp_worker) {
        if (depth == (int)(sizeof alias_mark / sizeof *alias_mark)) mp_bail();
        alias_mark[depth] = mp_alias_n;
    }
    depth++;
    return held_n;
}

static int64_t held_read(const Held *h)
{
    return h->wide ? (int64_t)rd64(g_mem, h->addr) : (int32_t)rd32(g_mem, h->addr);
}

static void held_write(const Held *h, int64_t v)
{
    if (h->wide) {
        wr64(g_mem, h->addr, (uint64_t)v);
        return;
    }
    if (v > INT32_MAX) v = INT32_MAX;
    if (v < INT32_MIN) v = INT32_MIN;
    wr32(g_mem, h->addr, (uint32_t)v);
}

/* 0 and above while the parts of one record are held, which are different: the sums held before it. */
static int block_start = -1;

static void hold(uint32_t addr, int wide, int kind, int adds)
{
    for (int i = (block_start >= 0 ? block_start : held_n) - 1; i >= 0; i--)
        if (held[i].addr == addr) return;           /* a frame around this one holds it */
    if (held_n == (int)(sizeof held / sizeof held[0])) rt_fatal("inflation: too many sums held");
    Held h = { addr, wide, kind, adds, 0, 0, 0 };
    h.real = h.base = held_read(&h);
    if (adds || h.real > 0) {                       /* 0 and -1 are no sum: none, or not set */
        h.base = infl_div(h.real, factor(kind));
        if (!adds && h.base < 1) h.base = 1;
    }
    held[held_n++] = h;
    held_write(&h, h.base);
}

/* A worker of market_par.c holds the sums in a copy of the record. */
#define FINANCE_SIZE 0x167u
#define CONTRACT_SIZE 0x50u
static uint32_t record(uint32_t addr, uint32_t size) { return mp_worker ? mp_alias(addr, size) : addr; }

void infl_hold32(uint32_t addr, int kind) { hold(addr, 0, kind, 0); }

void infl_hold_balance(uint32_t fin, int kind) { hold(record(fin, FINANCE_SIZE), 1, kind, 1); }

void infl_hold_limits(uint32_t fin, int kind)
{
    fin = record(fin, FINANCE_SIZE);
    hold(fin, 1, kind, 1);
    hold(fin + 0x0cu, 0, kind, 1);                     /* the wage bill, the top wage and the wage limit */
    hold(fin + 0x10u, 0, kind, 1);
    hold(fin + 0x14u, 0, kind, 1);
}

void infl_hold_budget(uint32_t fin, int kind)
{
    fin = record(fin, FINANCE_SIZE);
    infl_hold_limits(fin, kind);
    hold(fin + 0x110u, 1, kind, 1);
    hold(fin + 0x118u, 1, kind, 1);
}

void infl_hold_finance(uint32_t fin, int kind)
{
    fin = record(fin, FINANCE_SIZE);
    static const uint32_t blocks[] = { 0x20u, 0x70u, 0xc0u, 0x110u };   /* last month, month, last year, year */
    block_start = held_n;
    infl_hold_limits(fin, kind);
    for (int b = 0; b < 4; b++) {
        hold(fin + blocks[b], 1, kind, 1);             /* players bought and sold */
        hold(fin + blocks[b] + 8u, 1, kind, 1);
        for (uint32_t s = 0x10u; s < 0x50u; s += 4u) hold(fin + blocks[b] + s, 0, kind, 1);
    }
    block_start = -1;
}

void infl_hold_contract(uint32_t contract)
{
    /* -1 in a bonus: none. +0x08 is the signing-on fee: set_to_desired_contract 0x85fc50 sets it to a fifth of the
     * value (0x85ffc8..0x85ffe2) and steps it by reputation (0x86003d); sign_contract's callers pay it
     * (pay_sign_on_fee 0x5998e0 from 0x8c39c4 and 0x8ca758). Issue 240: before 0.8.3 the frame did not hold it, so it
     * stayed in 2001 pounds. */
    static const struct { uint32_t at; int kind; } sums[] = {
        { 0x08u, INFL_FEE }, { 0x0cu, INFL_WAGE }, { 0x10u, INFL_WAGE }, { 0x14u, INFL_WAGE }, { 0x18u, INFL_WAGE },
        { 0x21u, INFL_FEE },
    };
    for (int i = 0; i < 6; i++) hold(contract + sums[i].at, 0, sums[i].kind, 0);
}

/* A contract of which the code writes every sum: what comes out is new, also when it equals what went in. */
void infl_hold_new_contract(uint32_t contract)
{
    int n = held_n;
    infl_hold_contract(contract);
    for (; n < held_n; n++) held[n].fills = 1;
}

void infl_hold_staff(uint32_t staff)
{
    if (!staff) return;
    uint32_t id = rd32(g_mem, staff);
    if ((int32_t)id < 0 || (int32_t)id >= (int32_t)rd32(g_mem, STAFF_COUNT)) return;
    uint32_t state = rd32(g_mem, STAFF_STATE) + id * 0x4fu, manager = rd32(g_mem, CONTRACTS);
    uint32_t contracts = manager ? rd32(g_mem, manager) : 0;
    if (!contracts) return;
    for (uint32_t i = 0; i < 2; i++) {
        int32_t n = (int32_t)rd32(g_mem, state + 4u * i);
        if (n < 0) continue;
        uint32_t c = record(contracts + (uint32_t)n * CONTRACT_SIZE, CONTRACT_SIZE);
        hold(c + 0x0cu, 0, INFL_WAGE, 0);
        hold(c + 0x21u, 0, INFL_FEE, 0);
    }
}

/* A sum in 2001 pounds that a frame gives out. A sum that is one of those the frame holds (a wage that the club pays
 * already, a release clause that caps a value) is that sum itself, and not its rounded product. */
static int64_t out(int mark, int kind, int64_t v, int wide)
{
    if (!v) return 0;
    for (int i = mark; i < held_n; i++)
        if (held[i].kind == kind && !held[i].wide && !held[i].fills && held[i].base == v) return held[i].real;
    double f = factor(kind);
    if (wide || v < INT32_MIN || v > INT32_MAX) return infl_mul(v, f);
    return infl_sum(kind, (int32_t)v, f);
}

int32_t infl_result(int mark, int kind, int32_t v)
{
    return depth > 1 ? v : (int32_t)out(mark, kind, v, 0);
}

int64_t infl_result64(int mark, int kind, int64_t v)
{
    return depth > 1 ? v : out(mark, kind, v, 1);
}

double infl_result_d(int mark, int kind, double v)
{
    if (depth > 1) return v;
    for (int i = mark; i < held_n; i++)
        if (held[i].kind == kind && !held[i].wide && !held[i].fills && v != 0.0 && (double)held[i].base == v) return (double)held[i].real;
    double r = v * factor(kind), cap = kind == INFL_WAGE ? INFL_WAGE_CAP : INFL_SUM_CAP;
    return r <= cap ? r : v > cap ? v : cap;
}

void infl_reset(void)
{
    for (int i = held_n - 1; i >= 0; i--) held_write(&held[i], held[i].real);
    held_n = depth = 0;
    block_start = -1;
}

void infl_close(int mark)
{
    for (int i = held_n - 1; i >= mark; i--) {
        Held *h = &held[i];
        int64_t now = held_read(h), v;
        if (now == h->base && !h->fills) v = h->real;
        else if (mp_worker) mp_bail();                 /* a change of the game: not in a worker */
        else if (h->adds) v = h->real + infl_mul(now - h->base, factor(h->kind));
        else if (now <= 0) v = now;
        else v = out(mark, h->kind, now, 0);
        held_write(h, v);
    }
    held_n = mark;
    depth--;
    if (mp_worker) mp_alias_n = alias_mark[depth];
}

/* ---- The sites of tools/recomp/inflation.py ---- */
static uint32_t constant(int kind, uint32_t v)
{
    return depth ? v : (uint32_t)infl_sum(kind, (int32_t)v, factor(kind));
}

uint32_t rt_infl_fee(uint32_t v) { return constant(INFL_FEE, v); }
uint32_t rt_infl_wage(uint32_t v) { return constant(INFL_WAGE, v); }
uint32_t rt_infl_income(uint32_t v) { return constant(INFL_INCOME, v); }

uint32_t rt_infl_pay(uint32_t v)
{
    return depth ? v : (uint32_t)infl_sum(INFL_INCOME, (int32_t)v, factor(INFL_WAGE));
}

uint32_t rt_infl_fee_2001(uint32_t v) { return (uint32_t)infl_div((int32_t)v, factor(INFL_FEE)); }

uint32_t rt_infl_days_pay(uint32_t days, uint32_t wage)
{
    int64_t v = (int64_t)(int32_t)days * (int32_t)wage;
    return infl_on() && v > INT32_MAX ? (uint32_t)INT32_MAX : (uint32_t)v;
}

double rt_infl_fee_d(double v) { return depth ? v : v * factor(INFL_FEE); }
double rt_infl_wage_d(double v) { return depth ? v : v * factor(INFL_WAGE); }
double rt_infl_income_d(double v) { return depth ? v : v * factor(INFL_INCOME); }

uint32_t rt_infl_pending(uint32_t v) { return depth ? (uint32_t)infl_div((int32_t)v, factor(INFL_INCOME)) : v; }
