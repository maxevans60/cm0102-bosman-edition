/* Season ticket money in the first season (0.8.0 slice 16, RULE_FIRST_SEASON_TICKETS, GitHub issue 131).
 *
 * FinanceTable::daily_update 0x59b9c0 calls finance_get_days_to_season_start 0x59b4c0 for each club on a Sunday
 * (0x59bfc6). In the two months before the club's league season, Finance::sell_season_tickets 0x599a20 runs
 * (0x59bfd6) with the flag that 0x59b4c0 sets from the year Y + 1 of a game that starts in year Y (0x59b561..
 * 0x59b583: 2002 for a split season, which the season code moves to Y + 1, else the year of g_game_start_date plus
 * one). With the flag 0 the sale raises the holders (+0x18) and the share of season ticket holders (+0x160), which
 * calc_gate_receipts 0x59af40 takes off the gate, and books the merchandising. It leaves out the season ticket money:
 * the test at 0x599d55 skips the balance (+0x00) and the slots of this month (+0xac) and this year (+0x14c).
 *
 * With the rule option on, the original gets the flag 1, and books each sale once, as in each later season. The random
 * numbers stay the same: 0x599a20 draws them before the test and after it, whatever the flag is. With the option off
 * the flag is the original's. A game has the option from its start, so no game begins to pay in the middle of sales. */
#include "win.h"
#include "inflation.h"
#include "rules.h"

void o_00599a20(void);

/* Finance::sell_season_tickets 0x599a20, thiscall, 1 argument (ret 4 at 0x599df7). Its one caller is 0x59bfd6. */
RT_WRAP(00599a20, ticket_money_sell)
{
    if (!rt_arg(0) && rule_on(RULE_FIRST_SEASON_TICKETS)) wr32(g_mem, cpu.esp + 4, 1);
    if (!infl_on()) {
        o_00599a20();
        return;
    }
    uint32_t fin = cpu.ecx;             /* 0.8.0 slice 13: the fixed price of a ticket at today's level */
    int mark = infl_open();
    infl_hold_finance(fin, INFL_INCOME);
    o_00599a20();
    infl_close(mark);
}
