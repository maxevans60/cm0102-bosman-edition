/* Faults of the original that long games reach (0.6.2 slice 11, tools/recomp/original_faults.py). */
#include "market_par.h"
#include "win.h"
#include "holiday_rules.h"
#include "rules.h"
#include "inflation.h"
#include "money_offer.h"
#include "season.h"
#include "season_intl.h"
#include "season_names.h"
#include "fa_verdicts.h"
#include "season_wcq26.h"
#include "../rt.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../rt_host.h"

#define CLUB_COUNT 0xae235cu     /* clubs, national teams and under-21 teams */
#define NATION_COUNT 0xae2350u

enum { MANAGERS, MONEY, AGE, OLYMPICS, IRE_SUPER, NSL, HOLIDAY, CALLUPS, WC_POTS, CONFED, CLUB_REGULARS, MATCH_NUMBERS,
       SQUAD_MOVES, SQUAD_LOANS, CLUB_KEYS, CALLUP_COUNTS, SQUAD_TWICE, PERMIT_LOANS, CLOSE_SEASON,
       RELEASE_OFFERS, FA_VERDICTS, GROUPS };

static int fixes_on_group(int group)
{
    static int on[GROUPS] = {-1};
    if (on[0] < 0) {
        static const char *const names[GROUPS] = {"managers", "money", "age", "olympics", "ire_super", "nsl",
                                                   "holiday", "callups", "wc_pots", "confed", "club_regulars",
                                                   "match_numbers", "squad_moves", "squad_loans", "club_keys",
                                                   "callup_counts", "squad_twice", "permit_loans",
                                                   "close_season", "release_offers", "fa_verdicts"};
        const char *v = getenv("RECOMP_ORIGINAL_FAULTS");
        if (v && strcmp(v, "keep") && strncmp(v, "keep:", 5))
            fprintf(stderr, "recomp: RECOMP_ORIGINAL_FAULTS=%s is not keep or keep:<groups>: every fix acts\n", v);
        const char *list = v && !strncmp(v, "keep:", 5) ? v + 5 : "";
        for (const char *p = list; *p; p += strcspn(p, ",") + (p[strcspn(p, ",")] == ',')) {
            size_t n = strcspn(p, ",");
            int known = 0;
            for (int g = 0; g < GROUPS; g++) known |= n == strlen(names[g]) && !strncmp(p, names[g], n);
            if (n && !known)        /* a typo would leave its fixes on, and a same-save run would still pass */
                fprintf(stderr,
                        "recomp: RECOMP_ORIGINAL_FAULTS: unknown group %.*s (managers, money, age, olympics, "
                        "ire_super, nsl, holiday, callups, wc_pots, confed, club_regulars, match_numbers, "
                        "squad_moves, squad_loans, club_keys, callup_counts, squad_twice, permit_loans, "
                        "close_season, release_offers, fa_verdicts)\n",
                        (int)n, p);
        }
        for (int g = 0; g < GROUPS; g++) {
            on[g] = 1;
            if (v && !strcmp(v, "keep")) on[g] = 0;
            if (v && !strncmp(v, "keep:", 5)) {
                size_t n = strlen(names[g]);
                for (const char *p = v + 5; *p; p += strcspn(p, ",") + (p[strcspn(p, ",")] == ',')) {
                    if (strcspn(p, ",") == n && !strncmp(p, names[g], n)) on[g] = 0;
                }
            }
        }
    }
    return on[group];
}

/* A club in season up to its last match after its nation's end (issue 225, close_season.c). */
int win_close_season_fix_on(void)
{
    return fixes_on_group(CLOSE_SEASON);
}

/* The background matches' own numbers (item 155, match_numbers.c). */
int win_match_numbers_fix_on(void)
{
    return fixes_on_group(MATCH_NUMBERS);
}

static int money_fixes_on(void)    /* the fixes of money above 2,147,483,647 (faults 27 and 28) */
{
    return fixes_on_group(MONEY);
}

/* A name of the game for a log line, with each byte above 0x7e as '?': the test scripts read the log as UTF-8, and
 * the game's names are Latin-1 ("S\xe3o Tom\xe9"). */
static const char *log_name(uint32_t at)
{
    static char out[64];
    size_t i = 0;
    for (const char *p = win_str(at); *p && i < sizeof out - 1; p++)
        out[i++] = (unsigned char)*p > 0x7e ? '?' : *p;
    out[i] = 0;
    return out;
}

/* `game_run_to_start_date` 0x5cc850 (called from create_game at 0x829fd9) plays the days of a new game up to its
 * start date, across a change of month. */
static int creating;

void o_005cc850(void);

RT_WRAP(005cc850, run_to_start_date)
{
    creating = 1;
    o_005cc850();
    creating = 0;
}

/* 1 when a vacancy opens for this club although `club_can_be_managed` 0x544820 refuses it: a senior national team, by
 * the club id range of 0x544835..0x544857, with a nation (+0x53, 0x54482e) that exists. */
uint32_t rt_national_vacancy(uint32_t club, uint32_t site)
{
    static const char *const why[] = {"the vacancy", "a retirement", "a move to another national team", "the month check",
                                       "a departure"};
    if (!fixes_on_group(MANAGERS) || creating || !club) return 0;
    uint32_t nation = rd32(g_mem, club + 0x53u);
    if (!nation || !rd32(g_mem, nation + 0x71u)) return 0;
    int32_t id = (int32_t)rd32(g_mem, club), clubs = (int32_t)rd32(g_mem, CLUB_COUNT);
    int32_t nations = (int32_t)rd32(g_mem, NATION_COUNT);
    if (id < clubs - 2 * nations || id >= clubs - nations) return 0;
    if (site)    /* site 0, the bound in add_job_vacancy: no line (it mostly follows one of the others) */
        fprintf(stderr, "recomp: national manager: a vacancy for %s after %s (%d players)\n", log_name(club + 4u),
                why[site < 5u ? site : 0u], (int32_t)rd32(g_mem, nation + 0x88u));
    return 1;
}

/* `database_get_staff_age` 0x53ab90 (cdecl: staff, date) gives the age in ax (0x53ac0a..0x53ac3a), and its callers
 * keep al. */
void o_0053ab90(void);

RT_WRAP(0053ab90, staff_age)
{
    uint32_t staff = rt_arg(0);
    o_0053ab90();
    if (rt_unwinding || !fixes_on_group(AGE) || !staff) return;
    if ((int16_t)(cpu.eax & 0xffffu) > 127) cpu.eax = (cpu.eax & 0xffff0000u) | 127u;
}

/* Olympic squads (open item 102). `NationalTeams::select_squad` 0x76c120 picks the Olympic squad in slot 2 (the
 * under-21 side, 0x76c26d). */
#define NATIONAL_TEAMS 0xb74318u
#define OLYMPICS_KEY 0x9cf7a0u
#define TODAY 0xae2c90u

uint32_t rt_olympic_keeps_senior(uint32_t player, uint32_t nation, uint32_t slot, uint32_t fixture)
{
    if ((slot & 0xffu) == 0 || !player || !nation || !fixture) return 0;
    uint32_t teams = rd32(g_mem, NATIONAL_TEAMS);
    if (rd32(g_mem, fixture) != rd32(g_mem, OLYMPICS_KEY) || !teams) return 0;
    uint32_t senior = rd32(g_mem, teams + 4u) + 110u * rd32(g_mem, nation);     /* slot 0 record, as 0x76dd16 */
    int end_day = (int16_t)rd16(g_mem, senior + 0x3au), end_year = (int16_t)rd16(g_mem, senior + 0x3cu);
    int day = (int16_t)rd16(g_mem, TODAY), year = (int16_t)rd16(g_mem, TODAY + 2u);
    if (end_year < year || (end_year == year && end_day < day)) return 0;
    int on = fixes_on_group(OLYMPICS);
    if ((int8_t)g_mem[player + 0x18u] > 23) return (uint32_t)on;     /* too old for this pick anyway (0x76cee3) */
    char name[32];
    snprintf(name, sizeof name, "%s", log_name(nation + 4u));
    fprintf(stderr, "recomp: olympic squad: %s %s staff %d %s its senior squad on day %d of %d (window to day %d of "
                    "%d)\n", name, on ? "keeps" : "may take", (int32_t)rd32(g_mem, player), on ? "in" : "from", day,
            year, end_day, end_year);
    return (uint32_t)on;
}

/* The Irish Super Cup (open item 127, tools/recomp/original_faults.py). */
uint32_t rt_ire_super_has(uint32_t cup, uint32_t club, uint32_t rows)
{
    uint32_t table = rd32(g_mem, cup + 0xb1u);
    int found = 0;
    for (uint32_t i = 0; table && i < rows && i < 4u && !found; i++) found = rd32(g_mem, table + 0x3bu * i) == club;
    if (!found) return 0;
    int on = fixes_on_group(IRE_SUPER);
    fprintf(stderr, "recomp: Irish Super Cup %d: %s %s, already in the table\n", (int16_t)rd16(g_mem, cup + 0x40u),
            on ? "skips" : "takes again", log_name(club + 4u));
    return (uint32_t)on;
}

/* Irish Super Cup, saves of a game that met the fault (open item 127). */
void o_0063b300(void);
static int ire_super_seen;              /* the game year at the last update; 0 after a load or a new game */

void rt_ire_super_forget(void)
{
    ire_super_seen = 0;
}

/* 1 when the table of the cup (+0xb1, rows of 0x3b bytes, club at +0) holds one club twice in its four rows: the
 * state that the fault leaves. */
static int ire_super_broken(uint32_t cup)
{
    uint32_t table = rd32(g_mem, cup + 0xb1u);
    if (!table) return 0;
    for (uint32_t i = 0; i < 4u; i++)
        for (uint32_t j = i + 1; j < 4u; j++) {
            uint32_t a = rd32(g_mem, table + 0x3bu * i);
            if (a && a == rd32(g_mem, table + 0x3bu * j)) return 1;
        }
    return 0;
}

RT_WRAP(0063b300, ire_super_update)
{
    uint32_t self = cpu.ecx;
    int game = (int16_t)rd16(g_mem, rd32(g_mem, 0xde1f58u) + 0x439u);
    int year = (int16_t)rd16(g_mem, self + 0x40u);
    int turned = ire_super_seen && game == ire_super_seen + 1;
    ire_super_seen = game;
    if (turned && year < game && ire_super_broken(self)) {
        int on = fixes_on_group(IRE_SUPER);
        fprintf(stderr, "recomp: Irish Super Cup: the cup of %d is %s in %d\n", year, on ? "restarted" : "left stopped",
                game);
        if (on) {
            Cpu saved = cpu;
            cpu.ecx = self;
            rt_callback(0x63b550u, 0, NULL);
            if (rt_unwinding) return;
            cpu = saved;
            if (!rd32(g_mem, self + 0x45u) && (int16_t)rd16(g_mem, self + 0x40u) < game)
                wr16(g_mem, self + 0x40u, (uint16_t)game);
        }
    }
    cpu.ecx = self;
    o_0063b300();
}

/* Australian NSL stages. */
#define NSL_STAGES 0xcu
#define NSL_STAGE_COUNT 0x2cu
#define NSL_STAGE_NOW 0x30u

void rt_aus_nsl_new_season(uint32_t self)
{
    if (!fixes_on_group(NSL)) return;
    int32_t now = (int32_t)rd32(g_mem, self + NSL_STAGE_NOW), count = (int32_t)rd32(g_mem, self + NSL_STAGE_COUNT);
    uint32_t stages = rd32(g_mem, self + NSL_STAGES);
    if (now < 0) return;
    for (int32_t i = 0; stages && i <= now && i < count; i++) {
        uint32_t stage = rd32(g_mem, stages + 4u * (uint32_t)i);
        if (!stage) continue;
        wr32(g_mem, stages + 4u * (uint32_t)i, 0u);
        Cpu saved = cpu;
        cpu.ecx = stage;
        const uint32_t one = 1u;
        rt_callback(rd32(g_mem, rd32(g_mem, stage)), 1, &one);      /* the scalar deleting destructor, slot 0 */
        if (rt_unwinding) return;
        cpu = saved;
    }
    wr32(g_mem, self + NSL_STAGE_NOW, 0xffffffffu);
    fprintf(stderr, "recomp: aus nsl: a new season from stage %d of %d on day %d of %d\n", now, count,
            (int16_t)rd16(g_mem, TODAY), (int16_t)rd16(g_mem, TODAY + 2u));
}

/* Money. `Finance::get_transfer_budget` 0x598800 works on a 64-bit budget, but cuts three values to 32 bits. */
uint32_t rt_budget_hi(uint32_t lo, uint32_t hi)
{
    return money_fixes_on() ? hi : (uint32_t)((int32_t)lo >> 31);
}

/* The third is the floor R = balance - 10m (or 15m) (0x599135, 0x599185), a 32-bit value in [esp+0x5c] that the
 * budget falls back to (0x5991d0..0x599201: above R only a tenth counts). */
static int64_t floor_wide;
static int floor_on, floor_used;

uint32_t rt_budget_floor(uint32_t finance, uint32_t less)
{
    int64_t r = (int64_t)rd64(g_mem, finance) - (int64_t)less;
    floor_on = money_fixes_on() && r > INT32_MAX;
    if (!floor_on) return rd32(g_mem, finance);
    floor_wide = r;
    return (uint32_t)INT32_MAX + less;      /* the sub that follows leaves 2,147,483,647 */
}

uint32_t rt_budget_floor_low(uint32_t r)
{
    floor_used = floor_on && r == (uint32_t)INT32_MAX;
    return floor_used ? (uint32_t)floor_wide : r;
}

uint32_t rt_budget_floor_high(uint32_t lo)
{
    return floor_used ? (uint32_t)((uint64_t)floor_wide >> 32) : (uint32_t)((int32_t)lo >> 31);
}

int64_t rt_budget_floor_wide(uint32_t r)
{
    return floor_on && r == (uint32_t)INT32_MAX ? floor_wide : (int64_t)(int32_t)r;
}

/* The 37 callers of 0x598800 (by the return address): these 14 keep the 64-bit result (the docs file), three of them
 * only to show it (0x463b20, 0x808ee9, 0x8ea2b4, with rt_cash_wide). */
static const uint32_t budget_wide_callers[] = {
    0x463afdu, 0x463b20u, 0x4d7541u, 0x6970a3u, 0x6a3b8cu, 0x7b6d5fu, 0x7b6e25u, 0x808ee9u, 0x8c0eb6u, 0x8e74a7u,
    0x8e83a1u, 0x8ea2b4u, 0x8f4b28u, 0x8f4bd5u,
};

void o_00598800(void);

static uint32_t news_club;    /* the club of the last budget above 2,147,483,647 that a caller got clamped */
static int64_t news_full;

/* The full budget of the last call, for the three callers above that pass 2,147,483,647 (money_offer.h). */
#define OFFER_CHECK_CALLER 0x8cfe32u       /* check_offer_restrictions, call 0x8cfe2d */
static struct money_budget_keep budget_keep;

static int money_log(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_MONEY_LOG") != NULL;
    return on;
}

RT_WRAP(00598800, get_transfer_budget)
{
    uint32_t from = rd32(g_mem, cpu.esp), finance = cpu.ecx;
    floor_on = floor_used = 0;
    int mark = -1;
    if (infl_on()) {        /* 0.8.0 slice 13: the fixed sums of the budget at today's level */
        uint32_t club = rd32(g_mem, 0xae23b4u) + rd32(g_mem, finance + 8u) * 0x245u;
        uint32_t staff_count = rd32(g_mem, 0xae2364u);
        mark = infl_open();
        infl_hold_budget(finance, INFL_INCOME);
        cpu.ecx = finance = mp_held(finance);         /* a worker of market_par.c: the copy */
        if (rt_arg(1))      /* the values of the listed players count (0x598877) */
            for (uint32_t i = 0; i < 50u; i++) {
                uint32_t staff = rd32(g_mem, club + 0xd7u + 4u * i);
                if (staff && rd32(g_mem, staff) < staff_count) infl_hold32(staff + 0x52u, INFL_INCOME);
            }
    }
    o_00598800();
    if (mark >= 0) {
        int64_t b = infl_result64(mark, INFL_INCOME, (int64_t)(((uint64_t)cpu.edx << 32) | cpu.eax));
        cpu.eax = (uint32_t)b, cpu.edx = (uint32_t)((uint64_t)b >> 32);
        infl_close(mark);
    }
    if (rt_unwinding) return;
    int64_t v = (int64_t)(((uint64_t)cpu.edx << 32) | cpu.eax);
    int wide = 0;
    for (size_t i = 0; i < sizeof budget_wide_callers / sizeof budget_wide_callers[0]; i++)
        wide |= from == budget_wide_callers[i];
    money_budget_note(&budget_keep, from, money_fixes_on(), v);
    if (money_fixes_on() && !wide) {
        if (v > INT32_MAX) {
            cpu.eax = (uint32_t)INT32_MAX, cpu.edx = 0;
            news_club = rd32(g_mem, finance + 8u);    /* rt_news_wide: a news item may carry this budget */
            news_full = v;
        } else if (rd32(g_mem, finance + 8u) == news_club) {
            news_full = 0;    /* the club's budget fits now: an amount of exactly 2,147,483,647 is its own */
        }
        else if (v < INT32_MIN) cpu.eax = 0x80000000u, cpu.edx = 0xffffffffu;
    }
    /* test switch (tests/seasons/original_faults_run.py money): the budgets of a club above 2,147,483,647 */
    if (money_log() && (int64_t)rd64(g_mem, finance) > INT32_MAX) {
        uint32_t club = rd32(g_mem, 0xae23b4u) + rd32(g_mem, finance + 8u) * 0x245u;
        fprintf(stderr, "recomp: money budget: %s from 0x%x: %lld, the caller sees %lld\n", log_name(club + 4u), from,
                (long long)v, wide ? (long long)v : (long long)(int32_t)cpu.eax);
    }
}

/* `check_offer_restrictions` 0x8cfe56, in place of cdq after `Cash::round` 0x43f4e0: the budget that the funds check
 * of a deal compares with the fee (issue 281, money_offer.h). */
int64_t rt_offer_budget(uint32_t rounded)
{
    int64_t full;
    int clamped = money_budget_take(&budget_keep, OFFER_CHECK_CALLER, &full);
    int64_t b = money_offer_budget(money_fixes_on(), clamped, full, rounded);
    if (money_log())     /* test switch */
        fprintf(stderr, "recomp: money offer: the Cash round gave %d, the check uses %lld\n", (int32_t)rounded,
                (long long)b);
    return b;
}

/* `handle_board_request` 0x6a8e56. */
uint32_t rt_board_funds(uint32_t from, uint32_t budget, uint32_t spend_lo, uint32_t spend_hi)
{
    int64_t full;
    int clamped = money_budget_take_board(&budget_keep, from, &full);
    int64_t spend = (int64_t)(((uint64_t)spend_hi << 32) | spend_lo);
    uint32_t r = money_board_funds(money_fixes_on(), clamped, full, budget, spend);
    if (money_log())     /* test switch */
        fprintf(stderr, "recomp: money board 0x%x: budget %d, spend %lld, the check uses %d\n", from, (int32_t)budget,
                (long long)spend, (int32_t)r);
    return r;
}

/* The money text. */
static uint32_t wide_at, wide_reads, wide_stored;
static int64_t wide_amount;

/* The Cash at cash holds stored; its next reads give amount. */
static void cash_wide(uint32_t cash, uint32_t stored, int64_t amount, uint32_t reads)
{
    wide_reads = money_fixes_on() && amount != (int64_t)(int32_t)stored ? reads : 0u;
    wide_at = cash;
    wide_stored = stored;
    wide_amount = amount;
}

void rt_cash_wide(uint32_t cash, uint32_t lo, uint32_t hi, uint32_t reads)
{
    cash_wide(cash, lo, (int64_t)(((uint64_t)hi << 32) | lo), reads);
}

/* The bid screen (0x8ea2c0): the Cash keeps the budget clamped to 2,147,483,647, because the fee colour reads it
 * again (0x8ea54c, 0x8eaf95, 0x8eb3b0); only the text read gives the full amount. */
uint32_t rt_cash_wide_clamped(uint32_t cash, uint32_t lo, uint32_t hi, uint32_t reads)
{
    int64_t v = (int64_t)(((uint64_t)hi << 32) | lo);
    uint32_t stored = !money_fixes_on() ? lo : v > INT32_MAX ? (uint32_t)INT32_MAX : v < INT32_MIN ? 0x80000000u : lo;
    cash_wide(cash, stored, v, reads);
    return stored;
}

void rt_cash_wide_end(void)
{
    wide_reads = 0;
}

int64_t rt_cash_amount(uint32_t cash)
{
    uint32_t lo = rd32(g_mem, cash);
    if (wide_reads && cash == wide_at && lo == wide_stored) {
        wide_reads--;
        if (money_log())     /* test switch: tests/seasons/original_faults_run.py money */
            fprintf(stderr, "recomp: money text: %lld\n", (long long)wide_amount);
        return wide_amount;
    }
    return (int64_t)(int32_t)lo;
}

/* `Finance. */
static uint32_t wage_high, wage_low, wage_set;

void rt_max_wage_high(uint32_t edx, uint32_t eax)
{
    wage_high = edx;
    wage_low = eax;
    wage_set = 1;
}

uint32_t rt_max_wage_sum(uint32_t term, uint32_t lo)
{
    int had = wage_set && lo == wage_low;
    wage_set = 0;
    if (!money_fixes_on() || !had) return term + lo;
    int64_t sum = (int64_t)(int32_t)term + (int64_t)(((uint64_t)wage_high << 32) | lo);
    return sum > INT32_MAX ? (uint32_t)INT32_MAX : term + lo;
}

/* News. */
#define NEWS_SLOT(item, n) ((item) + 5u + 4u * (n))

void rt_news_wide(uint32_t item, uint32_t club, uint32_t value)
{
    if (!money_fixes_on() || value != (uint32_t)INT32_MAX || club != news_club || news_full <= INT32_MAX) return;
    wr32(g_mem, NEWS_SLOT(item, 8u), (uint32_t)news_full);
    wr32(g_mem, NEWS_SLOT(item, 9u), (uint32_t)((uint64_t)news_full >> 32));
}

/* The text writers read slot 2 (0x6a51dd, 0x59f5ab) and later put it into a Cash (0x6a533d, 0x59f5c7). */
static int64_t news_pending;

void rt_news_read(uint32_t item, uint32_t value)
{
    uint64_t full = ((uint64_t)rd32(g_mem, NEWS_SLOT(item, 9u)) << 32) | rd32(g_mem, NEWS_SLOT(item, 8u));
    news_pending = money_fixes_on() && value == (uint32_t)INT32_MAX && (int64_t)full > INT32_MAX ? (int64_t)full : 0;
}

void rt_cash_news(uint32_t cash, uint32_t value)
{
    if (news_pending && value == (uint32_t)INT32_MAX) cash_wide(cash, value, news_pending, 1u);
    news_pending = 0;
}

/* Holiday offers (open item 132, original_faults.py). */
#define HUMANS 0xb63c98u          /* the human manager object: +0xc the count of humans on holiday */
#define STAFF_RECORDS 0xae23bcu
#define IS_HUMAN_CLUB 0x600a50u   /* cdecl (club, ignore_holiday, quick, manager, any) */
#define CLUB_MANAGER 0x53ca90u    /* cdecl (club) */
#define ON_HOLIDAY 0x5fd210u      /* thiscall HUMANS (manager) */
#define HOLIDAY_OPTION 0x5fea50u  /* thiscall HUMANS (option, manager) */
#define RELEASE_CLAUSE 0x867b50u  /* thiscall contract: a release clause in force */

/* The value of option 0 when a human manager on holiday runs the club, else 0. */
static uint32_t holiday_option(uint32_t club, uint32_t contract)
{
    if (!fixes_on_group(HOLIDAY) || !club || !rd32(g_mem, rd32(g_mem, HUMANS) + 0xcu)) return 0;
    Cpu saved = cpu;
    uint32_t r = 0;
    uint32_t a[5] = {club, 1u, 1u, 0u, 0u};
    if (!rt_callback(IS_HUMAN_CLUB, 5, a) || rt_unwinding) goto done;
    if (contract) {
        cpu.ecx = contract;
        if (rt_callback(RELEASE_CLAUSE, 0, NULL) || rt_unwinding) goto done;
    }
    uint32_t m[1] = {club};
    uint32_t manager = rt_callback(CLUB_MANAGER, 1, m);
    if (rt_unwinding) goto done;
    uint32_t h[1] = {manager};
    cpu.ecx = rd32(g_mem, HUMANS);
    if (!rt_callback(ON_HOLIDAY, 1, h) || rt_unwinding) goto done;
    uint32_t o[2] = {0u, manager};
    cpu.ecx = rd32(g_mem, HUMANS);
    r = rt_callback(HOLIDAY_OPTION, 2, o) & 0xffu;
done:
    if (rt_unwinding) return 0;
    cpu = saved;
    return r == 1u || r == 2u ? r : 0;
}

/* The predictor 0x84af00 for a transfer. */
/* RECOMP_TRANSFER_LOG=1 (transfer_log.c) also logs each answer of the two predictor hooks below that is not 0, so a
 * test sees that the code which runs (native 0x84af00 by default, native_bids.c, or the recompiled code) makes them.
 * */
static void holiday_hook_log(const char *what, uint32_t club, uint32_t player, uint32_t r)
{
    static int on = -1;
    if (on < 0) { const char *e = getenv("RECOMP_TRANSFER_LOG"); on = e && !strcmp(e, "1"); }
    if (on && r)
        fprintf(stderr, "recomp: transfer log: holiday %s: club %.25s player %u answer %u\n", what, win_str(club + 4u),
                player ? (player - rd32(g_mem, STAFF_RECORDS)) / 0x6eu : 0u, r);
}

static uint32_t holiday_predict(uint32_t club, uint32_t contract, uint32_t player)
{
    uint32_t opt = holiday_option(club, contract);
    if (opt == 2u && holiday_sell_listed_only() && !holiday_player_listed(player)) return 1;   /* reject: not listed */
    if (opt == 2u && (int32_t)rd32(g_mem, player + 0x52u) <= 0) return 0;
    return opt;
}

uint32_t rt_holiday_predict(uint32_t club, uint32_t contract, uint32_t player)
{
    uint32_t r = holiday_predict(club, contract, player);
    if (!rt_unwinding) holiday_hook_log("predict", club, player, r);
    return r;
}

/* The predictor 0x84af00 for a loan. */
uint32_t rt_holiday_loan(uint32_t club, uint32_t contract)
{
    uint32_t r = contract && (rd8(g_mem, contract + 0x4eu) & 2u) && holiday_loan_listed(club) ? 2u
                 : holiday_option(club, 0) == 1u;
    if (!rt_unwinding) holiday_hook_log("loan", club, 0, r);
    return r;
}

/* The bid reply 0x8c8090 at 0x8c8264, after its human and holiday tests. */
uint32_t rt_holiday_below_asking(uint32_t option, uint32_t slot)
{
    if (!fixes_on_group(HOLIDAY) || (option & 0xffu) != 2u) return 0;
    uint32_t offer = rd32(g_mem, slot);
    if (!offer) return 0;
    uint32_t player = rd32(g_mem, STAFF_RECORDS) + rd32(g_mem, offer + 0xcu) * 0x6eu;
    if (holiday_sell_listed_only() && !holiday_player_listed(player)) return 1;    /* holiday_sell_listed_only */
    int32_t ask = (int32_t)rd32(g_mem, player + 0x52u), fee = (int32_t)rd32(g_mem, offer + 0x1bu);
    return ask > 0 && fee < ask;
}

/* Senior call-ups. */
uint32_t rt_callup_released(uint32_t slot)
{
    return fixes_on_group(CALLUPS) && (slot & 0xffu) == 0u;
}

/* The draw of the 2002 World Cup. */
void rt_wc2002_pots(uint32_t cup)
{
    int ff = 0, on = fixes_on_group(WC_POTS);
    for (uint32_t k = 2; k < 8u; k++) {
        uint32_t at = cup + 0xeeu + 5u * k + 4u;
        if (rd8(g_mem, at) != 0xffu) continue;
        ff++;
        if (on) wr8(g_mem, at, 0);
    }
    if (ff)
        fprintf(stderr, "recomp: World Cup 2002 draw: %d pot 1 slots hold 0xff, the pots are %s\n", ff,
                on ? "cleared" : "kept");
}

/* The Confederations Cup in June. */
int season_intl_confed_june(void)
{
    return fixes_on_group(CONFED);
}

/* Group club_regulars (open item 160, original_faults.py) has two patches, and keep:club_regulars turns off both:
 * these marks, and the new pick of a kept squad (rt_squad_kept below). */
uint32_t rt_callup_mark_all(void)
{
    return (uint32_t)fixes_on_group(CLUB_REGULARS);
}

/* Group callup_counts (open item 300 of 0.6.2, original_faults.py). */
uint32_t rt_callup_count_last(uint32_t club)
{
    return club && fixes_on_group(CALLUP_COUNTS) && season_game_changes();
}

/* A kept squad is picked again for a match when one of its players is a regular of a club with a continental match
 * within a day (open item 160, group club_regulars, original_faults.py). */
#define SQUAD_AT 0xd7u
#define SQUAD_SLOTS 50
#define STAFF_CLUB 0x39u
#define STAFF_ROWS 0xae2d0cu
#define STAFF_COUNT 0xae2364u
#define CONTRACTS 0xae1050u
#define MOOD 0x3du

static int pointer(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static long abs_day(int year, int doy)          /* days from 1 January 1900, for the dates of the game */
{
    long n = doy;
    for (int y = 1900; y < year; y++) n += 365 + ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0);
    return n;
}

#define TODAY 0xae2c90u
#define AHEAD 14                    /* daily_update's day: two weeks ahead (0x54c770 with 2 at 0x76b126) */

/* The same for the B squad (slot 1: window end +0x4e, the keep tests 0x76bc76 and 0x76bec7) and the under-21 squad
 * (slot 2: window end +0x62, the keep tests 0x76bd34 and 0x76bf85), open item 299 of 0.6.2. */
#define SQUAD_FLAG 0x5eu
#define SIDE_SIZE 0x245u

uint32_t rt_squad_kept(uint32_t nt, uint32_t side, uint32_t record, uint32_t fixture)
{
    return rt_squad_kept_at(nt, side, record, fixture, 0x3au);
}

uint32_t rt_squad_kept_at(uint32_t nt, uint32_t side, uint32_t record, uint32_t fixture, uint32_t window)
{
    if (!fixes_on_group(CLUB_REGULARS) || !pointer(nt) || !pointer(side) || !pointer(record) || !pointer(fixture))
        return 1;
    uint32_t key = rd32(g_mem, fixture);
    if (key != rd32(g_mem, 0x9cf668u) && key != rd32(g_mem, 0x9cf794u) && key != rd32(g_mem, 0x9cf798u)) return 1;
    int ty = (int16_t)rd16(g_mem, TODAY + 2u), td = (int16_t)rd16(g_mem, TODAY);
    int wy = (int16_t)rd16(g_mem, record + window + 2u), wd = (int16_t)rd16(g_mem, record + window);
    int fy = (int16_t)rd16(g_mem, fixture + 0x28u), fd = (int16_t)rd16(g_mem, fixture + 0x2au);
    if (ty < 1900 || wy < 1900 || fy < 1900 || ty > 3000 || wy > 3000 || fy > 3000) return 1;
    long today = abs_day(ty, td);
    if (today < abs_day(wy, wd) || abs_day(fy, fd) != today + AHEAD) return 1;
    uint32_t marks = rd32(g_mem, nt + 0x24u), nation = rd32(g_mem, side + 0x53u);
    int nations = (int)rd32(g_mem, NATION_COUNT), all = (int)rd32(g_mem, CLUB_COUNT), clubs = all - 2 * nations;
    if (!pointer(marks) || !pointer(nation)) return 1;
    int32_t nid = (int32_t)rd32(g_mem, nation);
    int32_t at = (window == 0x62u ? all - nations : clubs) + nid;
    if (nid < 0 || nid >= nations || at < 0 || at >= all) return 1;
    uint32_t squad = rd32(g_mem, 0xae23b4u) + (uint32_t)at * SIDE_SIZE;
    uint8_t flag = window == 0x4eu ? 8u : 4u;
    for (uint32_t k = 0; k < SQUAD_SLOTS; k++) {
        uint32_t st = rd32(g_mem, squad + SQUAD_AT + 4u * k);
        if (!pointer(st) || !(g_mem[st + SQUAD_FLAG] & flag)) continue;
        uint32_t club = rd32(g_mem, st + STAFF_CLUB);
        if (!pointer(club)) continue;
        int32_t id = (int32_t)rd32(g_mem, club);
        if (id < 0 || id >= clubs || g_mem[marks + (uint32_t)id] != 3u) continue;
        int32_t sid = (int32_t)rd32(g_mem, st);
        if (sid < 0 || sid >= (int32_t)rd32(g_mem, STAFF_COUNT)) continue;
        int32_t ci = (int32_t)rd32(g_mem, rd32(g_mem, STAFF_ROWS) + (uint32_t)sid * 79u);
        if (ci < 0) continue;
        uint32_t contract = rd32(g_mem, rd32(g_mem, CONTRACTS)) + (uint32_t)ci * 80u;
        if ((int8_t)g_mem[contract + MOOD] > -10) {
            if (getenv("RECOMP_DUTY_LOG")) {
                char who[64];
                snprintf(who, sizeof who, "%s", log_name(squad + 4u));
                fprintf(stderr, "recomp: duty: %s picks its squad again: a regular of %s has a continental match "
                                "within a day\n", who, log_name(club + 4u));
            }
            return 0;
        }
    }
    return 1;
}

/* The day before a linked match. */
#define MARK_CLUBS 0x7775c0u
static uint8_t *link_copy;
static uint32_t link_marks, link_count;

void rt_link_marks(uint32_t nt, uint32_t fixture, uint32_t on)
{
    if (link_count) {                                   /* back as they were */
        if (pointer(link_marks)) memcpy(g_mem + link_marks, link_copy, link_count);
        link_count = 0;
    }
    if (!on || !fixes_on_group(CLUB_REGULARS) || !pointer(nt) || !pointer(fixture)) return;
    if (!(rd16(g_mem, fixture + 0x4du) & 0x300u)) return;
    uint32_t key = rd32(g_mem, fixture);                /* the linked copy itself (0x7e6773 copies the flags) */
    if (key == rd32(g_mem, 0x9cf794u) || key == rd32(g_mem, 0x9cf798u)) return;
    int nations = (int)rd32(g_mem, NATION_COUNT), clubs = (int)rd32(g_mem, CLUB_COUNT) - 2 * nations;
    uint32_t home = rd32(g_mem, fixture + 0x1cu), marks = rd32(g_mem, nt + 0x24u);
    if (!pointer(home) || !pointer(marks) || clubs <= 0) return;
    int32_t id = (int32_t)rd32(g_mem, home);
    if (id < clubs || id >= clubs + nations) return;   /* not a senior side */
    int fy = (int16_t)rd16(g_mem, fixture + 0x28u), fd = (int16_t)rd16(g_mem, fixture + 0x2au) - 2;
    if (fy < 1900 || fy > 3000) return;
    if (fd < 0) {
        fy--;
        fd += 365 + ((fy % 4 == 0 && fy % 100 != 0) || fy % 400 == 0);
    }
    uint8_t *copy = realloc(link_copy, (size_t)clubs);
    if (!copy) return;
    link_copy = copy;
    memcpy(link_copy, g_mem + marks, (size_t)clubs);
    link_marks = marks, link_count = (uint32_t)clubs;
    Cpu saved = cpu;
    cpu.esp -= 16;
    uint32_t date = cpu.esp;
    wr16(g_mem, date, (uint16_t)fd);
    wr16(g_mem, date + 2u, (uint16_t)fy);
    wr32(g_mem, date + 4u, (uint32_t)((fy % 4 == 0 && fy % 100 != 0) || fy % 400 == 0));
    cpu.ecx = nt;
    uint32_t a[1] = {date};
    rt_callback(MARK_CLUBS, 1, a);
    if (rt_unwinding) {
        link_count = 0;
        return;
    }
    cpu = saved;
    /* 0x7775c0 writes the day's mark over the one there (0x77770f, 0x777734, 0x777779): a mark 3 of the senior days
     * stays 3, and a club marked before keeps its mark, so the new day only adds marks. */
    for (uint32_t i = 0; i < link_count; i++) {
        uint8_t was = link_copy[i], now = g_mem[marks + i];
        if (was == 3u || (was && now != 3u)) g_mem[marks + i] = was;
    }
}

/* Issue 132: the known crash sites of the original. */
void rt_crash_site(uint32_t site)
{
    static uint32_t seen[16];
    static unsigned n;
    for (unsigned i = 0; i < n; i++)
        if (seen[i] == site) return;
    if (n < sizeof seen / sizeof seen[0]) seen[n++] = site;
    fprintf(stderr, "recomp: crash site %#x reached, day %d, year %d (issue 132)\n", site, (int16_t)rd16(g_mem, 0xae2c90u),
            (int16_t)rd16(g_mem, 0xae2c92u));
}

/* The move of a one-contract player to or from the linked side (open item 187, tools/recomp/original_faults.py at
 * 0x4cc03d). */
#define CONTRACT_INDEX 0xae2d0cu  /* per staff id, 0x4f bytes: +0 the contract index, +4 the second contract index */
#define STAFF_COUNT 0xae2364u

void rt_squad_move_set(uint32_t manager, uint32_t staff, int down)
{
    if (!fixes_on_group(SQUAD_MOVES) || !manager || !staff) return;
    uint32_t id = rd32(g_mem, staff);
    if (id >= rd32(g_mem, STAFF_COUNT)) return;
    int32_t index = (int32_t)rd32(g_mem, rd32(g_mem, CONTRACT_INDEX) + id * 0x4fu);
    if (index < 0) return;
    uint32_t contract = rd32(g_mem, manager) + (uint32_t)index * 0x50u;
    if (down) g_mem[contract + 0x35u] |= 0x40u;
    else g_mem[contract + 0x35u] &= 0xbfu;
}

/* RECOMP_SQUAD_MOVE_TEST=1 (tests/seasons/squad_move_run.py): at the first start report (season_report.c) the game
 * data is loaded. */
#define CLUBS 0xae23b4u
#define CLUB_SIZE 0x245u
#define CONTRACTS 0xae1050u      /* the CONTRACT_MANAGER */

static uint32_t call_this(uint32_t self, uint32_t target, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(target, n, args);
    if (!rt_unwinding) cpu = saved;   /* an unwind leaves cpu as it is (rt.c) */
    return r;
}

static int squad_slots(uint32_t club, uint32_t staff)
{
    int n = 0;
    for (uint32_t k = 0; k < 50u; k++) n += rd32(g_mem, club + 0xd7u + 4u * k) == staff;
    return n;
}

void rt_squad_move_test(void)
{
    static int done;
    if (done || !getenv("RECOMP_SQUAD_MOVE_TEST")) return;
    done = 1;
    uint32_t manager = rd32(g_mem, CONTRACTS), clubs = rd32(g_mem, CLUBS), flag = rt_alloc(4);
    uint32_t count = rd32(g_mem, CLUB_COUNT), index = rd32(g_mem, CONTRACT_INDEX);
    for (uint32_t c = 0; manager && clubs && c < count; c++) {
        uint32_t club = clubs + c * CLUB_SIZE;
        wr32(g_mem, flag, 0);
        uint32_t args[3] = {club, flag, 1};
        uint32_t b = rt_callback(0x540a50u, 3, args);
        if (rt_unwinding) return;
        if (!b || !rd32(g_mem, flag)) continue;          /* the flag: this club is the senior side (0x4cbbe6) */
        /* The B side must not lead back to the club. */
        uint32_t bargs[3] = {b, flag, 1};
        uint32_t back = rt_callback(0x540a50u, 3, bargs);
        if (rt_unwinding) return;
        if (back == club) continue;
        for (uint32_t k = 0; k < 50u; k++) {
            uint32_t p = rd32(g_mem, club + 0xd7u + 4u * k);
            if (!p || rd32(g_mem, p + 0x39u) != club || !rd32(g_mem, p + 0x61u)) continue;
            uint32_t id = rd32(g_mem, p);
            if (id >= rd32(g_mem, STAFF_COUNT) || (int32_t)rd32(g_mem, index + id * 0x4fu) < 0 ||
                (int32_t)rd32(g_mem, index + id * 0x4fu + 4u) >= 0)
                continue;
            uint32_t pa[2] = {p, club};
            uint32_t before = call_this(manager, 0x4cbb60u, 2, pa) & 0xffu;
            if (rt_unwinding) return;
            if (before != 4u) continue;              /* 4: at the senior club of a linked side (0x4cbbf6) */
            call_this(manager, 0x4cc0f0u, 2, pa);
            if (rt_unwinding) return;
            uint32_t after = call_this(manager, 0x4cbb60u, 2, pa) & 0xffu;
            if (rt_unwinding) return;
            call_this(manager, 0x4cc0f0u, 2, pa);
            if (rt_unwinding) return;
            fprintf(stderr, "recomp: squad move test: club %u B side %u staff %u placement %u then %u, "
                    "B side slots %d, club slots %d\n", rd32(g_mem, club), rd32(g_mem, b), id, before, after,
                    squad_slots(b, p), squad_slots(club, p));
            return;
        }
    }
    fprintf(stderr, "recomp: squad move test: no senior club with a one-way B side and a one-contract player at placement 4\n");
}

/* A club in two key ids. */
static int club_keys_season_game(void)
{
    if (!season_code_on()) return 0;
    return season_start_year() != SEASON_FIRST_YEAR || (season_game_on() ? season_changing_rules() : season_next_rules());
}

static void club_key_follow(uint32_t key, uint32_t old_row, uint32_t new_row)
{
    if (rd32(g_mem, key) != old_row) return;
    wr32(g_mem, key, new_row);
    if (getenv("RECOMP_SEASON_LOG"))
        fprintf(stderr, "recomp: club key %#x follows row %u to row %u\n", key, old_row, new_row);
}

void rt_club_key_twins(uint32_t old_row, uint32_t new_row, uint32_t hit)
{
    if (!hit || old_row == new_row || !club_keys_season_game() || !fixes_on_group(CLUB_KEYS)) return;
    for (uint32_t key = 0x9d00a4u; key <= 0x9d0524u; key += 4u)
        if (key != 0x9d0300u && key != 0x9d034cu) club_key_follow(key, old_row, new_row);
    for (uint32_t key = 0xb63c9cu; key <= 0xb63d00u; key += 4u) club_key_follow(key, old_row, new_row);
}

/* RECOMP_CLUB_KEY_TEST=1. */
void rt_club_key_test(void)
{
    static int done;
    if (done || !getenv("RECOMP_CLUB_KEY_TEST")) return;
    done = 1;
    static const uint32_t pairs[4][2] = {{0x9d0170u, 0x9d04c8u}, {0x9d0174u, 0x9d04ccu}, {0x9d03b4u, 0x9d04c0u}, {0x9d03b8u, 0x9d04c4u}};
    static const uint32_t rows[] = {1215u, 1216u, 3230u, 6678u, 6679u};
    uint32_t clubs = rd32(g_mem, 0xae23b4u), count = rd32(g_mem, CLUB_COUNT);
    for (int i = 0; i < 4; i++)
        fprintf(stderr, "recomp: club key test: keys %#x %#x hold rows %d %d\n", pairs[i][0], pairs[i][1],
                (int)rd32(g_mem, pairs[i][0]), (int)rd32(g_mem, pairs[i][1]));
    for (size_t i = 0; i < sizeof rows / sizeof rows[0] && rows[i] < count; i++) {
        uint32_t club = clubs + rows[i] * 581u, args[3] = {club, 0u, 0u};
        uint32_t b = rt_callback(0x540a50u, 3, args);
        if (rt_unwinding) return;
        uint32_t row = b ? (b - clubs) / 581u : 0u;
        if (!b) fprintf(stderr, "recomp: club key test: row %u '%.50s' has no B side\n", rows[i], (const char *)(g_mem + club + 4u));
        else if (row >= count) fprintf(stderr, "recomp: club key test: row %u '%.50s' has a B side past the table, row %u\n", rows[i],
                                       (const char *)(g_mem + club + 4u), row);
        else fprintf(stderr, "recomp: club key test: row %u '%.50s' has the B side row %u '%.50s'\n", rows[i],
                     (const char *)(g_mem + club + 4u), row, (const char *)(g_mem + b + 4u));
    }
    fprintf(stderr, "recomp: club key test: done\n");
}

/* A loan to the club's own linked B side (open item 280, group squad_loans). */
#define TOGGLE_PROFILE_RET 0x888765u      /* staff_screens_handle_profile_action 0x888260 */
#define TOGGLE_COMPARE_RET 0x88a122u      /* staff_screens_handle_compare_action 0x889c30 */
#define TOGGLE_OTHER_RET 0x4cb030u        /* the call at 0x4cb02b */
#define PROFILE_MENU_RET 0x8713ceu        /* staff_screens_build_profile_screen 0x870700 */

static uint32_t contract_club(uint32_t manager, int32_t index)
{
    if (index < 0) return 0xffffffffu;
    return rd32(g_mem, rd32(g_mem, manager) + (uint32_t)index * 0x50u + 4u);
}

static uint32_t linked_side(uint32_t club)
{
    uint32_t args[3] = {club, 0, 1};
    return rt_callback(0x540a50u, 3, args);
}

/* 1 while the player is on loan from one side of a linked pair to the other. Keeps cpu. *own and *loan: the two clubs. */
static int loan_inside_pair(uint32_t manager, uint32_t staff, uint32_t *own, uint32_t *loan)
{
    uint32_t count = rd32(g_mem, STAFF_COUNT), clubs_n = rd32(g_mem, CLUB_COUNT);
    uint32_t id = staff >= 0x10000u ? rd32(g_mem, staff) : 0xffffffffu;
    if (!fixes_on_group(SQUAD_LOANS) || !manager || id >= count) return 0;
    uint32_t index = rd32(g_mem, CONTRACT_INDEX) + id * 0x4fu;
    uint32_t own_id = contract_club(manager, (int32_t)rd32(g_mem, index));
    uint32_t loan_id = contract_club(manager, (int32_t)rd32(g_mem, index + 4u));
    if (own_id >= clubs_n || loan_id >= clubs_n || own_id == loan_id) return 0;
    uint32_t clubs = rd32(g_mem, CLUBS);
    *own = clubs + own_id * CLUB_SIZE;
    *loan = clubs + loan_id * CLUB_SIZE;
    Cpu saved = cpu;
    uint32_t a = linked_side(*own);
    uint32_t b = rt_unwinding ? 0 : linked_side(*loan);
    if (rt_unwinding) return 0;
    cpu = saved;
    return a == *loan || b == *own;
}

void o_004cbb60(void);
RT_WRAP(004cbb60, squad_loan_menu)        /* get_squad_placement, thiscall (staff, club), ret 8 */
{
    uint32_t own, loan;
    if (rd32(g_mem, cpu.esp) != PROFILE_MENU_RET || !loan_inside_pair(cpu.ecx, rt_arg(0), &own, &loan)) {
        if (!rt_unwinding) o_004cbb60();
        return;
    }
    cpu.eax &= 0xffffff00u;               /* no placement: the profile adds no move item */
    cpu.esp += 4 + 8;
}

/* Two LOAN lines of player_setup.cfg that add_config_loan must leave (faults F117 and F118, group squad_loans,
 * tools/recomp/original_faults.py at 0x8bf4fd). */
uint32_t rt_config_loan_refused(uint32_t staff, uint32_t b_side, uint32_t club)
{
    if (!fixes_on_group(SQUAD_LOANS) || staff < 0x10000u) return 0;
    uint32_t loan_club = b_side ? b_side : club;
    uint32_t own = rd32(g_mem, staff + 0x39u);
    int own_club = own && own == loan_club, no_nation = loan_club && !rd32(g_mem, loan_club + 0x53u);
    if (!own_club && !no_nation) return 0;
    static int logged;
    if (logged++ < 50)
        fprintf(stderr, "recomp: config loan: staff %u: the loan club '%s' is %s, the loan is not signed\n",
                rd32(g_mem, staff), log_name(loan_club + 4u), own_club ? "his own club" : "a club with no nation");
    return 1;
}

/* A config loan of a staff member who is not a player. */
#define FIND_BY_NAMES_LOAN_RET 0x7a4d51u   /* the call at 0x7a4d4c in player_setup_apply_line */
#define STAFF_TABLE 0xae23bcu
#define STAFF_ROW 0x6eu

static int name_differs(uint32_t field, uint32_t arg)
{
    if (!g_mem[arg] || !field) return 0;
    return strncmp((const char *)(g_mem + field), (const char *)(g_mem + arg), 0x1a) != 0;
}

void o_007a50f0(void);
RT_WRAP(007a50f0, config_loan_find)
{
    uint32_t ret = rd32(g_mem, cpu.esp), first = rt_arg(0), common = rt_arg(1), second = rt_arg(2), club = rt_arg(3);
    o_007a50f0();
    if (rt_unwinding || ret != FIND_BY_NAMES_LOAN_RET || !fixes_on_group(SQUAD_LOANS) || (club && g_mem[club])) return;
    uint32_t found = cpu.eax;
    if (!found || rd32(g_mem, found + 0x61u)) return;
    uint32_t table = rd32(g_mem, STAFF_TABLE), count = rd32(g_mem, STAFF_COUNT), pick = 0;
    for (uint32_t id = 0; id < count && !pick; id++) {
        uint32_t row = table + id * STAFF_ROW;
        if (!rd32(g_mem, row + 0x61u) || name_differs(rd32(g_mem, row + 4u), first) ||
            name_differs(rd32(g_mem, row + 8u), second) || name_differs(rd32(g_mem, row + 0xcu), common))
            continue;
        pick = row;
    }
    static int logged;
    if (logged++ < 50)
        fprintf(stderr, "recomp: config loan: staff %u, the first row of the names of a LOAN line with no club, is no "
                "player; the loan goes to %s %u\n", rd32(g_mem, found), pick ? "staff" : "nobody", pick ? rd32(g_mem, pick) : 0);
    cpu.eax = pick;
}

void o_004cbd20(void);
RT_WRAP(004cbd20, squad_loan_move)
{
    uint32_t ret = rd32(g_mem, cpu.esp), staff = rt_arg(0), out = rt_arg(2), own, loan;
    if (holiday_keep_after_match(ret, rt_arg(1))) {      /* holiday_keep_squad: no move to the reserves */
        if (out) wr32(g_mem, out, 0);
        cpu.eax = 0;
        cpu.esp += 4 + 0xc;
        return;
    }
    if (ret == TOGGLE_OTHER_RET || !loan_inside_pair(cpu.ecx, staff, &own, &loan)) {
        if (!rt_unwinding) o_004cbd20();
        return;
    }
    uint32_t id = rd32(g_mem, staff);
    static uint32_t logged[64];         /* one line per player (the assessment repeats while the loan lasts) */
    static unsigned next;
    int seen = 0;
    for (unsigned k = 0; k < 64u; k++) seen |= logged[k] == id + 1u;
    if (!seen) {
        logged[next++ % 64u] = id + 1u;
        char own_name[64];
        snprintf(own_name, sizeof own_name, "%s", log_name(own + 4u));
        fprintf(stderr, "recomp: squad loan: staff %u is on loan from %s to %s, a side of the same pair: no squad "
                        "move\n", id, own_name, log_name(loan + 4u));
    }
    if (out) wr32(g_mem, out, 0);
    cpu.eax = ret == TOGGLE_PROFILE_RET || ret == TOGGLE_COMPARE_RET;   /* no move: thiscall, ret 0xc */
    cpu.esp += 4 + 0xc;
}

/* RECOMP_SQUAD_LOAN_TEST=1. */
#define HUMAN_STAFF 0xb74c26u            /* per channel, 0x300 bytes apart: the human manager (0x8882cd) */
#define SCREEN_CHANNEL 0xb77c7au         /* s16 */
#define SCREEN_DISPLAY 0xb74c4cu         /* per channel: the screen manager (0x888713) */
#define WIDGET_ITEM_TYPE 0xba966u        /* per widget, 0x18c bytes apart: the item type (0x88871c) */
#define WIDGET_COUNT 0x12e9a0u           /* s16 on the screen manager: the widgets of this build (0x55f8ef, 0x55f999) */

static int loan_test_click(uint32_t human, uint32_t club, uint32_t player)
{
    uint32_t channel = (uint32_t)(int16_t)rd16(g_mem, SCREEN_CHANNEL) * 0x300u;
    uint32_t old_club = rd32(g_mem, human + 0x39u);
    wr32(g_mem, human + 0x39u, club);
    uint32_t open[5] = {player, 1, 1, 0, 0};    /* the Profile tab, as the name click at 0x4173a6 */
    rt_callback(0x8702a0u, 5, open);
    if (rt_unwinding) return -1;
    screen_sweep_build_now();
    if (rt_unwinding) return -1;
    uint32_t display = rd32(g_mem, SCREEN_DISPLAY + channel);
    int found = -1;
    uint32_t widgets = rd16(g_mem, display + WIDGET_COUNT);
    for (uint32_t k = 0; k < widgets && k < 0x4afu && found < 0; k++)
        if ((int16_t)rd16(g_mem, display + WIDGET_ITEM_TYPE + k * 0x18cu) == 3) found = (int)k;
    if (found >= 0) {
        uint32_t click[1] = {(uint32_t)found};
        rt_callback(0x888260u, 1, click);
        if (rt_unwinding) return -1;
    }
    wr32(g_mem, human + 0x39u, old_club);
    return found;
}

/* One loan and four moves: a player of `from` goes on loan to `to`, the other side of a linked pair. 0: no such player. */
static int loan_test_case(uint32_t human, uint32_t from, uint32_t to)
{
    uint32_t manager = rd32(g_mem, CONTRACTS), index = rd32(g_mem, CONTRACT_INDEX);
    for (uint32_t k = 0; k < 50u; k++) {
        uint32_t p = rd32(g_mem, from + 0xd7u + 4u * k);
        if (!p || rd32(g_mem, p + 0x39u) != from || !rd32(g_mem, p + 0x61u)) continue;
        uint32_t id = rd32(g_mem, p);
        if (id >= rd32(g_mem, STAFF_COUNT) || (int32_t)rd32(g_mem, index + id * 0x4fu) < 0 ||
            (int32_t)rd32(g_mem, index + id * 0x4fu + 4u) >= 0 || squad_slots(to, p))
            continue;
        /* His contract must be with `from`: a player of a B side can hold his contract at the senior club (item 187). */
        if (contract_club(manager, (int32_t)rd32(g_mem, index + id * 0x4fu)) != rd32(g_mem, from)) continue;
        uint32_t contract = rt_alloc(0x50);
        uint32_t make[6] = {p, to, 0xae2c90u, 0, 1, 1};
        call_this(contract, 0x85e590u, 6, make);
        if (rt_unwinding) return 0;
        memcpy(g_mem + contract + 0x2du, g_mem + 0xae2c90u, 5);
        wr16(g_mem, contract + 0x2fu, (uint16_t)(rd16(g_mem, 0xae2c92u) + 1u));   /* the loan ends in a year */
        uint32_t sign[1] = {contract};
        call_this(manager, 0x4d01e0u, 1, sign);
        if (rt_unwinding) return 0;
        fprintf(stderr, "recomp: squad loan test: staff %u loaned from club %u to club %u, slots %d and %d\n", id,
                rd32(g_mem, from), rd32(g_mem, to), squad_slots(from, p), squad_slots(to, p));
        for (int move = 0; move < 4; move++) {
            uint32_t side = move % 2 ? to : from;
            int item = loan_test_click(human, side, p);
            if (rt_unwinding) return 0;
            fprintf(stderr, "recomp: squad loan test: staff %u move %d by the manager of club %u: item %d, slots %d "
                    "and %d\n", id, move, rd32(g_mem, side), item, squad_slots(from, p), squad_slots(to, p));
        }
        return 1;
    }
    return 0;
}

void rt_squad_loan_test(void)
{
    static int done;
    if (done || !getenv("RECOMP_SQUAD_LOAN_TEST")) return;
    done = 1;
    uint32_t clubs = rd32(g_mem, CLUBS), flag = rt_alloc(4), count = rd32(g_mem, CLUB_COUNT);
    uint32_t human = rd32(g_mem, HUMAN_STAFF + (uint32_t)(int16_t)rd16(g_mem, SCREEN_CHANNEL) * 0x300u);
    if (human < 0x10000u || !clubs || !rd32(g_mem, CONTRACTS)) {
        fprintf(stderr, "recomp: squad loan test: no human manager\n");
        return;
    }
    /* A loan along the link of 0x540a50 and one against it. */
    int down = 0, up = 0;
    for (uint32_t c = 0; c < count && !(down && up); c++) {
        uint32_t club = clubs + c * CLUB_SIZE;
        wr32(g_mem, flag, 0);
        uint32_t args[3] = {club, flag, 1};
        uint32_t b = rt_callback(0x540a50u, 3, args);
        if (rt_unwinding) return;
        if (!b || !rd32(g_mem, flag)) continue;          /* the flag: this club is the senior side (0x4cbbe6) */
        if (!down) down = loan_test_case(human, club, b);
        if (rt_unwinding) return;
        if (!up) up = loan_test_case(human, b, club);
        if (rt_unwinding) return;
    }
    fprintf(stderr, "recomp: squad loan test: done, %d loans\n", down + up);
}

/* Fault F322 probe, test only. */
void rt_squad_add_seen(uint32_t club, uint32_t staff, uint32_t esp)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_SQUAD_ADD_LOG") != NULL || getenv("RECOMP_CHECKS") != NULL;
    if (!on || !club || !staff) return;
    int slot = -1;
    for (uint32_t k = 0; k < 50u && slot < 0; k++)
        if (rd32(g_mem, club + 0xd7u + 4u * k) == staff) slot = (int)k;
    if (slot < 0) return;
    fprintf(stderr, "recomp: squad add twice: day %d of %d: club %u '%.50s' staff %u already in slot %d, his club %#x, "
            "caller %#x, stack:", (int16_t)rd16(g_mem, 0xae2c90u), (int16_t)rd16(g_mem, 0xae2c92u), rd32(g_mem, club),
            (const char *)(g_mem + club + 4u), rd32(g_mem, staff), slot, rd32(g_mem, staff + 0x39u),
            rd32(g_mem, esp + 0x210u));
    for (uint32_t k = 0; k < 300; k++) {
        uint32_t v = rd32(g_mem, esp + 4 * k);
        if (v >= 0x401000u && v < 0x944000u) fprintf(stderr, " %#x", v);
    }
    fprintf(stderr, "\n");
}

/* Fault F322, the repair at load (group squad_twice). */
void rt_squad_twice_repair(void)
{
    if (!fixes_on_group(SQUAD_TWICE)) return;
    uint32_t clubs = rd32(g_mem, CLUBS), count = rd32(g_mem, CLUB_COUNT);
    if (!clubs || count > 200000u) return;
    int fixed = 0;
    for (uint32_t c = 0; c < count; c++) {
        uint32_t squad = clubs + c * CLUB_SIZE + 0xd7u;
        for (uint32_t k = 1; k < 50u; k++) {
            uint32_t p = rd32(g_mem, squad + 4u * k);
            if (!p) continue;
            uint32_t j = 0;
            while (j < k && rd32(g_mem, squad + 4u * j) != p) j++;
            if (j == k) continue;
            fprintf(stderr, "recomp: load repair: club %u '%.50s' held staff %u in slots %u and %u; slot %u cleared "
                    "(F322)\n", c, (const char *)(g_mem + clubs + c * CLUB_SIZE + 4u), rd32(g_mem, p), j, k, k);
            wr32(g_mem, squad + 4u * k, 0);
            fixed++;
        }
    }
    if (fixed) fprintf(stderr, "recomp: load repair: %d squad slots cleared (F322)\n", fixed);
}

/* Fault F350 (issue 203), group permit_loans. */
uint32_t rt_permit_loan_played(uint32_t tm, uint32_t staff, uint32_t club)
{
    static int every = -1;
    static uint8_t *seen;
    if (every < 0) every = getenv("RECOMP_PERMIT_LOG") && *getenv("RECOMP_PERMIT_LOG") == '1';
    uint32_t id = rd32(g_mem, staff), rows = rd32(g_mem, tm + 0x86eu);
    if (!rows || id >= rd32(g_mem, 0xae2364u) || !(g_mem[rows + id * 8u] & 0x20u)) return 0;
    int on = fixes_on_group(PERMIT_LOANS);
    if (!seen) seen = calloc(rd32(g_mem, 0xae2364u) / 8u + 1u, 1);
    if (every || (seen && !(seen[id / 8u] & (1u << (id % 8u))))) {
        if (seen) seen[id / 8u] |= (uint8_t)(1u << (id % 8u));
        fprintf(stderr, "recomp: permit loans: staff %u played on loan for club %u '%.50s': %s (F350)\n", id,
                rd32(g_mem, club), (const char *)(g_mem + club + 4u),
                on ? "not counted as a missed game" : "counted as a missed game (original)");
    }
    return (uint32_t)on;
}

/* A human release of a player under a part-exchange offer (issue 132, fault F435, group release_offers,
 * tools/recomp/original_faults.py at 0x4e5670). */
#define TRANSFER_MANAGER 0xde1f54u
#define CANCEL_RELEASED_OFFERS 0x8df9b0u
#define REMOVE_CONTRACT 0x4d0b50u
#define REMOVE_FROM_CLUB 0x53c190u
#define FREE_TRANSFER_STAFF 0x8c1af0u
#define CONTRACT_MANAGER 0xae1050u

static uint32_t part_exchange_offer(uint32_t tm, uint32_t id, int any)
{
    uint32_t list = rd32(g_mem, tm), count = rd32(g_mem, tm + 4u);
    if (!pointer(list) || count > 100000u) return 0;
    for (uint32_t i = 0; i < count; i++) {
        uint32_t offer = rd32(g_mem, list + 4u * i);
        if (!pointer(offer) || g_mem[offer + 0x2cu] == 0x10u) continue;
        if (id != 0xffffffffu && rd32(g_mem, offer + 0xcu) != id) continue;
        uint32_t px = rd32(g_mem, offer + 4u);
        if (any || (pointer(px) && rd32(g_mem, px + 2u))) return offer;
    }
    return 0;
}

static int release_test_any;     /* RECOMP_TEST_RELEASE=any: the test cancels the offers of any release */

void rt_release_offers(uint32_t staff)
{
    if (!fixes_on_group(RELEASE_OFFERS) || !pointer(staff)) return;
    uint32_t tm = rd32(g_mem, TRANSFER_MANAGER);
    if (!pointer(tm) || !part_exchange_offer(tm, rd32(g_mem, staff), release_test_any)) return;
    static int logged;
    if (logged++ < 20)
        fprintf(stderr, "recomp: release: staff %u: his offers are cancelled (%s)\n", rd32(g_mem, staff),
                release_test_any ? "test of any offer" : "a part-exchange offer");
    Cpu saved = cpu;
    cpu.ecx = tm;
    uint32_t a[1] = {staff};
    rt_callback(CANCEL_RELEASED_OFFERS, 1, a);
    if (rt_unwinding) return;
    cpu = saved;
}

/* RECOMP_TEST_RELEASE=1, test only. */
void release_test_turn(void)
{
    static int on = -1, done;
    if (on < 0) {
        const char *v = getenv("RECOMP_TEST_RELEASE");
        on = v != NULL;
        release_test_any = v && !strcmp(v, "any");
    }
    if (!on || done) return;
    uint32_t tm = rd32(g_mem, TRANSFER_MANAGER);
    uint32_t offer = pointer(tm) ? part_exchange_offer(tm, 0xffffffffu, release_test_any) : 0;
    if (!offer) return;
    uint32_t id = rd32(g_mem, offer + 0xcu);
    if (id >= rd32(g_mem, STAFF_COUNT)) return;
    uint32_t staff = rd32(g_mem, STAFF_TABLE) + id * STAFF_ROW, club = rd32(g_mem, staff + 0x39u);
    int32_t index = (int32_t)rd32(g_mem, rd32(g_mem, CONTRACT_INDEX) + id * 0x4fu);
    if (index < 0 || !pointer(club)) return;          /* the dialog releases a player with a contract */
    done = 1;
    fprintf(stderr, "recomp: test release: staff %u of club %u '%s', offer of club %u, day %d of %d\n", id,
            rd32(g_mem, club), log_name(club + 4u), rd32(g_mem, offer + 8u), (int16_t)rd16(g_mem, 0xae2c90u),
            (int16_t)rd16(g_mem, 0xae2c92u));
    Cpu saved = cpu;
    rt_release_offers(staff);
    uint32_t a1[1] = {staff};
    cpu.ecx = rd32(g_mem, CONTRACT_MANAGER);
    rt_callback(REMOVE_CONTRACT, 1, a1);
    uint32_t a2[5] = {club, staff, 0, 1, 0};
    if (!rt_unwinding) rt_callback(REMOVE_FROM_CLUB, 5, a2);
    uint32_t a3[5] = {staff, club, 0, 0, 1};
    cpu.ecx = tm;
    if (!rt_unwinding) rt_callback(FREE_TRANSFER_STAFF, 5, a3);
    if (rt_unwinding) return;
    cpu = saved;
}

/* Issue 282. */
void o_006a5610(void);

RT_WRAP(006a5610, fa_review)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_FA_REVIEW_LOG") != NULL;
    uint32_t self = cpu.ecx, comp_id = rt_arg(0), team = rt_arg(1);
    if (!on || !comp_id || !team) {
        o_006a5610();
        return;
    }
    int32_t id = (int32_t)rd32(g_mem, comp_id);
    uint32_t comp = id >= 0 ? rd32(g_mem, rd32(g_mem, 0xadadfcu) + 4u * (uint32_t)id) : 0u;
    uint32_t row = rd32(g_mem, self) + rd32(g_mem, team) * 0x49u;
    int before = (int16_t)rd16(g_mem, row + 6u), expect = (int16_t)rd16(g_mem, row + 0xeu), grade = 99;
    uint32_t manager = rd32(g_mem, team + 0xcfu), nation = rd32(g_mem, team + 0x53u), nt = rd32(g_mem, 0xb74318u);
    int32_t queued = nation && nt ? (int32_t)rd32(g_mem, rd32(g_mem, nt + 8u) + 4u * rd32(g_mem, nation)) : -2;
    uint8_t st[4] = {0, 0, 0, 0};
    if (comp && manager) {
        Cpu saved = cpu;
        uint32_t a[1] = {team};
        cpu.ecx = rd32(g_mem, comp + 8u);
        rt_callback(0x4a4850u, 1, a);         /* Comp_Stats::find_club_entry: the grade's own first read */
        uint32_t entry = cpu.eax;
        if (entry) memcpy(st, g_mem + entry + 0x72u, 4);
        cpu.ecx = comp;
        rt_callback(rd32(g_mem, rd32(g_mem, comp) + 0x74u), 1, a);
        grade = (int8_t)(cpu.eax & 0xffu);
        cpu = saved;
        if (rt_unwinding) return;
    }
    cpu.ecx = self;
    o_006a5610();
    if (rt_unwinding) return;
    fprintf(stderr, "recomp: fa review: %s, comp %d (vtable %#x), day %d of %d, expectation %d, grade %d, "
            "stats %d %d %d %d, queued %d, confidence %d -> %d%s\n", log_name(team + 4u), id,
            comp ? rd32(g_mem, comp) : 0u, (int16_t)rd16(g_mem, 0xae2c90u), (int16_t)rd16(g_mem, 0xae2c92u), expect,
            grade, st[0], st[1], st[2], st[3], queued, before, (int16_t)rd16(g_mem, row + 6u),
            manager ? "" : ", no manager");
}

/* The FA's verdict on a World Cup qualifying campaign (issue 282, group fa_verdicts). */
void o_00911ba0(void);
void o_00920260(void);

#define FA_AFRICA 0x970ad0u
#define FA_ASIA 0x970b70u

static int fa_places(uint32_t comp, uint32_t team, uint8_t *predicted, uint8_t *final_place)
{
    uint32_t stats = rd32(g_mem, comp + 8u);
    if (!pointer(stats) || !pointer(team)) return 0;
    Cpu saved = cpu;
    uint32_t a[1] = {team};
    cpu.ecx = stats;
    rt_callback(0x4a4850u, 1, a);         /* Comp_Stats::find_club_entry, the entry get_club_stat reads */
    uint32_t entry = cpu.eax;
    cpu = saved;
    if (rt_unwinding || !pointer(entry)) return 0;
    *predicted = rd8(g_mem, entry + 0x72u);
    *final_place = rd8(g_mem, entry + 0x73u);
    return 1;
}

RT_WRAP(00911ba0, fa_africa_grade)
{
    uint32_t comp = cpu.ecx, team = rt_arg(0);
    uint8_t predicted, final_place;
    if (fixes_on_group(FA_VERDICTS) && rd32(g_mem, comp) == FA_AFRICA && fa_places(comp, team, &predicted, &final_place)
        && predicted == 1u) {
        o_00911ba0();
        if (rt_unwinding) return;
        cpu.eax = (cpu.eax & ~0xffu) | ((unsigned)fa_africa_favourite_grade(final_place) & 0xffu);
        return;
    }
    if (rt_unwinding) return;
    cpu.ecx = comp;
    o_00911ba0();
}

RT_WRAP(00920260, fa_asia_grade)
{
    uint32_t comp = cpu.ecx, team = rt_arg(0);
    uint8_t predicted, final_place;
    int direct;
    if (fixes_on_group(FA_VERDICTS) && rd32(g_mem, comp) == FA_ASIA
        && (direct = season_wcq26_asia_final_direct(comp, team)) == 1 && fa_places(comp, team, &predicted, &final_place)) {
        o_00920260();
        if (rt_unwinding) return;
        cpu.eax = (cpu.eax & ~0xffu) | ((unsigned)fa_asia_qualified_grade(predicted) & 0xffu);
        return;
    }
    if (rt_unwinding) return;
    cpu.ecx = comp;
    o_00920260();
}
