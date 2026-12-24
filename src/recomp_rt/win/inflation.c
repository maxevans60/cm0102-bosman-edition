/* Inflation (0.8.0 slice 13, RULE_INFLATION, GitHub issue 65): the money routines of the original.
 *
 * Each wrap opens a frame (inflation_frame.c) when the rule option is on and the season's level is above 2001/02, and
 * else only calls the original. docs/research/2026-12-02-inflation-0.8.0.md lists the routines. The wraps of
 * get_transfer_budget 0x598800 (original_faults.c), sell_season_tickets 0x599a20 (ticket_money.c) and
 * upgrade_stadium_for_league 0x599e00 (season_sizes_eng.c) hold the frames of those three. The yearly level, the
 * first balance, the month end and the running cost are the sites of tools/recomp/inflation.py. */
#include "market_par.h"
#include "win.h"
#include "native.h"
#include "inflation.h"

#define CLUBS 0xae23b4u
#define CLUB_SIZE 0x245u
#define CLUB_COUNT 0xae235cu
#define FINANCE_SIZE 0x167u
#define STAFF_PLAYER 0x61u              /* the player record of a person, 0 for none */
#define STAFF_CLUB 0x39u
#define STAFF_WAGE 0x4eu                /* the database wage; sign_contract 0x4cf720 sets it to the new wage (0x4d002f) */
#define STAFF_TABLE 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define STAFF_VALUE 0x52u
#define CLUB_STADIUM 0x69u
#define CLUB_OWNS 0x6du                 /* byte: the club owns its stadium */
#define LINKED_CLUB 0x540a50u           /* (club, &out, 1), cdecl: the club whose finance a B team uses */

/* The finance record of a club, as FinanceTable::get_club_finance 0x5a0590 finds it (0x5a060e..0x5a063c). */
static uint32_t club_finance(uint32_t table, uint32_t club)
{
    if (!club) return 0;
    Cpu saved = cpu;
    cpu.esp -= 16;
    uint32_t flag = cpu.esp;
    wr32(g_mem, flag, 0);
    uint32_t a[] = { club, flag, 1u };
    uint32_t main_club = rt_callback(LINKED_CLUB, 3, a);
    int other = main_club && !rd32(g_mem, flag);
    cpu = saved;
    if (other) club = main_club;
    return rd32(g_mem, table) + rd32(g_mem, club) * FINANCE_SIZE;
}

static void hold_club(uint32_t table, uint32_t club, int kind)
{
    uint32_t own = rd32(g_mem, table) + rd32(g_mem, club) * FINANCE_SIZE, linked = club_finance(table, club);
    infl_hold_finance(own, kind);
    if (linked != own) infl_hold_finance(linked, kind);
}

#define FINANCES 0xae2a38u             /* the FinanceTable: +0 the records */

/* ---- Values and prices: the transfer factor ---- */
void o_004d0c60(void);

/* contract_manager_calc_player_value 0x4d0c60, (staff, club, ...), ret 0x14: the value from the fixed bases 6,000,000
 * to 13,000,000, at most an active release clause. A person with no player record gets 0x8d0780, the compensation
 * from the wage, which already is at today's level. */
RT_WRAP(004d0c60, infl_player_value)
{
    uint32_t staff = rt_arg(0);
    if (!infl_on() || (!infl_depth() && (!staff || !rd32(g_mem, staff + STAFF_PLAYER)))) {
        o_004d0c60();
        return;
    }
    int mark = infl_open();
    infl_hold_staff(staff);
    o_004d0c60();
    cpu.eax = (uint32_t)infl_result(mark, INFL_FEE, (int32_t)cpu.eax);
    infl_close(mark);
}

void o_00840d80(void);

/* Shortlist_Manager::value_player_for_club 0x840d80, ret 0x18: the bases 6,000,000 to 13,000,000 with fixed caps. */
RT_WRAP(00840d80, infl_value_for_club)
{
    if (!infl_on()) {
        NATIVE_OR(00840d80);
        return;
    }
    int mark = infl_open();
    NATIVE_OR(00840d80);
    cpu.eax = (uint32_t)infl_result(mark, INFL_FEE, (int32_t)cpu.eax);
    infl_close(mark);
}

void o_0084b230(void);

/* shortlist_manager_max_fee_for_squad_status 0x84b230, ret 0xc: 110 to 550 a point of the reputation. */
RT_WRAP(0084b230, infl_max_fee)
{
    NATIVE_OR(0084b230);
    if (infl_on() && !infl_depth() && (int32_t)cpu.eax > 0) cpu.eax = rt_infl_fee(cpu.eax);
}

void o_004d1600(void);

/* contract_manager_calc_asking_price 0x4d1600, (club, buyer, staff, ...), ret 0x18. The balance of the club is
 * compared with fixed bands (0x9a7f48): it counts at the club factor, so a rich club is rich as it was. */
RT_WRAP(004d1600, infl_asking_price)
{
    uint32_t club = rt_arg(0), staff = rt_arg(2);
    if (!infl_on() || !club || !staff) {
        o_004d1600();
        return;
    }
    uint32_t table = rd32(g_mem, FINANCES), fin = table ? club_finance(table, club) : 0;
    int mark = infl_open();
    if (fin) infl_hold_balance(fin, INFL_INCOME);
    infl_hold_staff(staff);
    /* a human's price, given back as it is (0x4d1600); its three reads go through rt_held32 */
    infl_hold32(mp_worker ? mp_alias(staff + STAFF_VALUE, 4u) : staff + STAFF_VALUE, INFL_FEE);
    o_004d1600();
    cpu.eax = (uint32_t)infl_result(mark, INFL_FEE, (int32_t)cpu.eax);
    infl_close(mark);
}

uint32_t rt_held(uint32_t record) { return mp_held(record); }
uint32_t rt_held_wage(uint32_t contract) { return rd32(g_mem, mp_held(contract) + 0xcu); }
uint32_t rt_held32(uint32_t addr) { return rd32(g_mem, mp_held(addr)); }

/* ---- Wages: the wage factor ---- */
static void hold_wage_club(uint32_t club)
{
    uint32_t table = rd32(g_mem, FINANCES);
    if (table && club) infl_hold_limits(club_finance(table, club), INFL_WAGE);
}

void o_00864550(void);

/* STAFF_CONTRACT::default_staff_contract 0x864550, (staff, club, ...), ret 0x18: the wage in st(0). */
RT_WRAP(00864550, infl_default_wage)
{
    if (!infl_on()) {
        o_00864550();
        return;
    }
    uint32_t staff = rt_arg(0), club = rt_arg(1);
    int mark = infl_open();
    infl_hold_staff(staff);
    hold_wage_club(club);
    o_00864550();
    ST(0) = infl_result_d(mark, INFL_WAGE, ST(0));
    infl_close(mark);
}

void o_00862720(void);

/* staff_contract_calc_unset_default_wage 0x862720: a near copy of 0x864550. */
RT_WRAP(00862720, infl_unset_wage)
{
    if (!infl_on()) {
        o_00862720();
        return;
    }
    uint32_t staff = rt_arg(0), club = rt_arg(1);
    int mark = infl_open();
    infl_hold_staff(staff);
    hold_wage_club(club);
    o_00862720();
    ST(0) = infl_result_d(mark, INFL_WAGE, ST(0));
    infl_close(mark);
}

void o_0085fc50(void);

/* STAFF_CONTRACT::set_to_desired_contract 0x85fc50, (this, staff, club, ...), ret 0x1c: the terms that a person asks
 * for go into this contract; eax is their worth a week. */
RT_WRAP(0085fc50, infl_desired_contract)
{
    if (!infl_on()) {
        o_0085fc50();
        return;
    }
    uint32_t contract = cpu.ecx, staff = rt_arg(0), club = rt_arg(1);
    int mark = infl_open();
    infl_hold_staff(staff);
    infl_hold_contract(contract);
    hold_wage_club(club);
    o_0085fc50();
    /* The cap of a demand: the wage +0xc, and the same amount off the worth a week. Before the frame closes, both are
     * in 2001 pounds, whether this frame holds the contract or one around it does. */
    int32_t wage = (int32_t)rd32(g_mem, contract + 0xcu);
    int32_t over = infl_demand_over(wage, infl_wage_now());
    if (over) {
        wr32(g_mem, contract + 0xcu, (uint32_t)(wage - over));
        if ((int32_t)cpu.eax > over) cpu.eax -= (uint32_t)over;
    }
    cpu.eax = (uint32_t)infl_result(mark, INFL_WAGE, (int32_t)cpu.eax);
    infl_close(mark);
}

void o_0085e960(void);

/* STAFF_CONTRACT::generate_initial_contract 0x85e960, (this, staff, value), ret 8. The wage at +0x4e is at today's
 * level (0x4c7560 below), and the test against 15 x the rating (0x85eb84) sees it in 2001 pounds. A wage that it keeps
 * comes out unchanged, or with the original's caps of some nations at today's level. */
RT_WRAP(0085e960, infl_initial_contract)
{
    if (!infl_on() || !rt_arg(0) || !rd32(g_mem, rt_arg(0) + STAFF_CLUB)) {     /* no club: no sum (0x85eaa4) */
        o_0085e960();
        return;
    }
    uint32_t contract = cpu.ecx, staff = rt_arg(0), value = cpu.esp + 8u;
    int mark = infl_open();
    infl_hold_new_contract(contract);
    infl_hold32(staff + STAFF_WAGE, INFL_WAGE);
    infl_hold32(value, INFL_FEE);       /* the argument: 0x4c7560 gives the value at today's level */
    o_0085e960();
    infl_close(mark);
}

void o_004c7560(void);

/* The wage factor that the wages of the staff table hold. */
static double wages_at = 1.0;

void infl_data_forget(void) { wages_at = 1.0; }

/* CONTRACT_MANAGER::initialise_all_staff_contracts 0x4c7560: the first contract of each person of a new game, its one
 * caller is create_game (0x829809). The database wages of every season are near the level of 2001, so they first go to
 * the level of the start season, each person's once, players and staff. Every reader of +0x4e in the game is
 * 0x85e960, and sign_contract writes today's wages there, so the field has one level. A new game that fails later (no
 * disk space, 0x82981a) keeps the tables, so the next one sees which level they hold. */
RT_WRAP(004c7560, infl_first_contracts)
{
    double now = infl_wage_now();
    if (now != wages_at) {
        uint32_t staff = rd32(g_mem, STAFF_TABLE);
        int32_t n = (int32_t)rd32(g_mem, STAFF_COUNT);
        for (int32_t i = 0; staff && i < n; i++, staff += STAFF_SIZE) {
            int32_t wage = (int32_t)rd32(g_mem, staff + STAFF_WAGE);
            if (wage <= 0) continue;                            /* 0: no wage */
            wage = infl_sum(INFL_WAGE, (int32_t)infl_div(wage, wages_at), now);
            wr32(g_mem, staff + STAFF_WAGE, (uint32_t)wage);
        }
        wages_at = now;
    }
    o_004c7560();
}

void o_005968d0(void);

/* Finance::get_max_wage 0x5968d0, (this, staff, status), ret 8: fixed tables and caps against balance and wage bill. */
RT_WRAP(005968d0, infl_max_wage)
{
    if (!infl_on()) {
        o_005968d0();
        return;
    }
    uint32_t fin = cpu.ecx, staff = rt_arg(0);
    int mark = infl_open();
    infl_hold_limits(fin, INFL_WAGE);
    infl_hold_staff(staff);
    cpu.ecx = mp_held(cpu.ecx);
    o_005968d0();
    cpu.eax = (uint32_t)infl_result(mark, INFL_WAGE, (int32_t)cpu.eax);
    infl_close(mark);
}

void o_00597db0(void);

/* Finance::get_max_staff_wage 0x597db0, ret 4. */
RT_WRAP(00597db0, infl_max_staff_wage)
{
    if (!infl_on()) {
        o_00597db0();
        return;
    }
    uint32_t fin = cpu.ecx;
    int mark = infl_open();
    infl_hold_limits(fin, INFL_WAGE);
    cpu.ecx = mp_held(cpu.ecx);
    o_00597db0();
    cpu.eax = (uint32_t)infl_result(mark, INFL_WAGE, (int32_t)cpu.eax);
    infl_close(mark);
}

/* ---- Club money: the income factor ---- */
void o_005986b0(void);

/* Finance::get_wealth_band 0x5986b0: the balance against fixed steps of the reputation. */
RT_WRAP(005986b0, infl_wealth_band)
{
    if (!infl_on()) {
        NATIVE_OR(005986b0);
        return;
    }
    uint32_t fin = cpu.ecx;
    int mark = infl_open();
    infl_hold_balance(fin, INFL_INCOME);
    cpu.ecx = mp_held(cpu.ecx);
    NATIVE_OR(005986b0);
    infl_close(mark);
}

static void scale_arg(uint32_t at)
{
    if (!infl_on()) return;
    wr32(g_mem, at, (uint32_t)infl_sum(INFL_INCOME, (int32_t)rd32(g_mem, at), infl_income_now()));
}

void o_005987c0(void);
void o_005999a0(void);
void o_0048e3e0(void);
void o_0048ea40(void);

/* Finance::add_tv_revenue 0x5987c0 and add_prize_money 0x5999a0 (this, sum): every caller gives a sum fixed in the
 * code. Their news carries the same sum: send_prize_money_news 0x48e3e0 (club, low, high, ...) and
 * send_tv_rights_news 0x48ea40 (club, sum). */
RT_WRAP(005987c0, infl_tv)
{
    scale_arg(cpu.esp + 4u);
    o_005987c0();
}

RT_WRAP(005999a0, infl_prize)
{
    scale_arg(cpu.esp + 4u);
    o_005999a0();
}

RT_WRAP(0048e3e0, infl_prize_news)
{
    if (infl_on()) {
        int64_t v = infl_mul((int64_t)rd64(g_mem, cpu.esp + 8u), infl_income_now());
        wr64(g_mem, cpu.esp + 8u, (uint64_t)v);
    }
    o_0048e3e0();
}

RT_WRAP(0048ea40, infl_tv_news)
{
    scale_arg(cpu.esp + 8u);
    o_0048ea40();
}

void o_0059af40(void);

/* FinanceTable::calc_gate_receipts 0x59af40, ret 8: attendance x a price from the reputation. */
RT_WRAP(0059af40, infl_gate)
{
    o_0059af40();
    if (infl_on()) cpu.eax = rt_infl_income(cpu.eax);
}

void o_0059a5d0(void);

/* FinanceTable::process_match_income 0x59a5d0, (this, match, record), ret 8. The gate of the record (+0x38) is at
 * today's level; the costs, the TV sums and the rest are fixed sums. */
RT_WRAP(0059a5d0, infl_match_income)
{
    uint32_t table = cpu.ecx, match = rt_arg(0), record = rt_arg(1);
    if (!infl_on() || !match || !record) {
        o_0059a5d0();
        return;
    }
    uint32_t home = rd32(g_mem, match + 0x1cu), away = rd32(g_mem, match + 0x20u);
    int mark = infl_open();
    if (home) hold_club(table, home, INFL_INCOME);
    if (away) hold_club(table, away, INFL_INCOME);
    infl_hold32(record + 0x38u, INFL_INCOME);
    o_0059a5d0();
    infl_close(mark);
}

void o_0059b7e0(void);
void o_0059cfa0(void);

/* FinanceTable::add_weekly_merchandising_income 0x59b7e0, (this, club), ret 4. */
RT_WRAP(0059b7e0, infl_merchandising)
{
    uint32_t table = cpu.ecx, club = rt_arg(0);
    if (!infl_on() || !club) {
        o_0059b7e0();
        return;
    }
    int mark = infl_open();
    hold_club(table, club, INFL_INCOME);
    o_0059b7e0();
    infl_close(mark);
}

/* The club that owns the stadium that this club rents, as 0x59cfa0 finds it: the first one in club order. */
static uint32_t stadium_owner(uint32_t club)
{
    uint32_t stadium = rd32(g_mem, club + CLUB_STADIUM), c = rd32(g_mem, CLUBS);
    if (!stadium || g_mem[club + CLUB_OWNS]) return 0;
    for (int32_t i = 0; i < (int32_t)rd32(g_mem, CLUB_COUNT); i++, c += CLUB_SIZE)
        if (c != club && rd32(g_mem, c + CLUB_STADIUM) == stadium && g_mem[c + CLUB_OWNS]) return c;
    return 0;
}

/* FinanceTable::season_end_club_update 0x59cfa0, (this, club), ret 4: stadium and training works, the dividend, and
 * the sale of a stadium, which also pays its owner. */
RT_WRAP(0059cfa0, infl_season_end)
{
    uint32_t table = cpu.ecx, club = rt_arg(0);
    if (!infl_on() || !club) {
        o_0059cfa0();
        return;
    }
    uint32_t owner = stadium_owner(club);
    int mark = infl_open();
    hold_club(table, club, INFL_INCOME);
    if (owner) hold_club(table, owner, INFL_INCOME);
    o_0059cfa0();
    infl_close(mark);
}

/* The board's money: try_board_debt_payment 0x59dd40, try_finance_boost_event 0x59e050, try_cash_injection 0x59e5a0 and
 * try_board_takeover 0x59e940, each (club, finance), ret 8. */
static void board_event(void (*original)(void))
{
    uint32_t fin = rt_arg(1);
    if (!infl_on() || !fin) {
        original();
        return;
    }
    int mark = infl_open();
    infl_hold_finance(fin, INFL_INCOME);
    original();
    infl_close(mark);
}

void o_0059dd40(void);
void o_0059e050(void);
void o_0059e5a0(void);
void o_0059e940(void);

RT_WRAP(0059dd40, infl_debt_payment) { board_event(o_0059dd40); }
RT_WRAP(0059e050, infl_boost) { board_event(o_0059e050); }
RT_WRAP(0059e5a0, infl_injection) { board_event(o_0059e5a0); }
RT_WRAP(0059e940, infl_takeover) { board_event(o_0059e940); }

void o_0059f300(void);
void o_0059fe10(void);

/* finance_post_finance_boost_news 0x59f300 (club, sum, budget, kind) and the dividend news 0x59fe10 (club, sum) come
 * from inside a frame: their sums are in 2001 pounds. */
RT_WRAP(0059f300, infl_boost_news)
{
    if (infl_depth()) {
        scale_arg(cpu.esp + 8u);
        scale_arg(cpu.esp + 12u);
    }
    o_0059f300();
}

RT_WRAP(0059fe10, infl_dividend_news)
{
    if (infl_depth()) scale_arg(cpu.esp + 8u);
    o_0059fe10();
}

void o_004c0720(void);

/* comp_util_get_club_strength_score 0x4c0720, cdecl (club): balance / 300 counts beside the reputation and the squad. */
RT_WRAP(004c0720, infl_strength)
{
    uint32_t club = rt_arg(0), table = rd32(g_mem, FINANCES);
    if (!infl_on() || !club || !table) {
        o_004c0720();
        return;
    }
    uint32_t fin = club_finance(table, club);
    int mark = infl_open();
    infl_hold_balance(fin, INFL_INCOME);
    o_004c0720();
    infl_close(mark);
}

/* MANAGER_MANAGER::handle_board_request 0x6a8810, (this, club, request), and decide_ultimatum_response 0x6aca50,
 * (this, ultimatum, club, ...): the balance and the budget against fixed sums. The board amount that they store
 * (manager table +0x28) stays in 2001 pounds, and 0x598800, its only reader, adds it inside its frame. So it follows the level of 1 July
 * until set_season_expectations 0x6a3770 clears it for the season. */
static void board_answer(void (*original)(void), uint32_t club)
{
    uint32_t table = rd32(g_mem, FINANCES);
    if (!infl_on() || !club || !table) {
        original();
        return;
    }
    int mark = infl_open();
    hold_club(table, club, INFL_INCOME);
    original();
    infl_close(mark);
}

void o_006a8810(void);
void o_006aca50(void);

RT_WRAP(006a8810, infl_board_request) { board_answer(o_006a8810, rt_arg(0)); }
RT_WRAP(006aca50, infl_ultimatum) { board_answer(o_006aca50, rt_arg(1)); }

/* ---- Lists of amounts on the screens: the transfer factor, two figures. Also for the amounts that bid_list.c adds ---- */
uint32_t infl_list_amount(uint32_t v)
{
    if (!infl_on()) return v;
    uint32_t r = rt_infl_fee(v), step = 1;
    if (r == v) return v;
    while (r / step >= 100u) step *= 10u;
    return (r + step / 2u) / step * step;
}

void o_0043f620(void);
void o_0043f720(void);

/* Cash::set_from_preset_index 0x43f620 (the value search) and set_from_amount_table 0x43f720, (this, ...): the Cash
 * gets the amount, and eax too. Of the callers of 0x43f720, the release clause list (0x4dfd9a), the bid list
 * (0x8ec2c7) and the price list (0x8f7587) are fixed sums. The others make their lists from the terms on the screen. */
RT_WRAP(0043f620, infl_preset)
{
    uint32_t cash = cpu.ecx;
    o_0043f620();
    if (!infl_on()) return;
    cpu.eax = infl_list_amount(cpu.eax);
    wr32(g_mem, cash, cpu.eax);
}

RT_WRAP(0043f720, infl_list)
{
    uint32_t cash = cpu.ecx, from = rd32(g_mem, cpu.esp);
    o_0043f720();
    if (!infl_on() || (from != 0x4dfd9fu && from != 0x8ec2ccu && from != 0x8f758cu)) return;
    cpu.eax = infl_list_amount(cpu.eax);
    wr32(g_mem, cash, cpu.eax);
}
