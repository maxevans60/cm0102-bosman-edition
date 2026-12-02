/* Season ticket money in the first season (0.8.0 slice 16, GitHub issue 131): a fix of the original, in every game.
 *
 * FinanceTable::daily_update 0x59b9c0 calls finance_get_days_to_season_start 0x59b4c0 for each club on a Sunday
 * (0x59bfc6). In the two months before the club's league season, Finance::sell_season_tickets 0x599a20 runs
 * (0x59bfd6) with the flag that 0x59b4c0 sets from the year Y + 1 of a game that starts in year Y (0x59b561..
 * 0x59b583: 2002 for a split season, which the season code moves to Y + 1, else the year of g_game_start_date plus
 * one). With the flag 0 the sale raises the holders (+0x18) and the share of season ticket holders (+0x160), which
 * calc_gate_receipts 0x59af40 takes off the gate, and books the merchandising. It leaves out the season ticket money:
 * the test at 0x599d55 skips the balance (+0x00) and the slots of this month (+0xac) and this year (+0x14c).
 *
 * The fix passes the flag 1 to the original, which books each sale once, as in each later season. The random numbers
 * stay the same. 0x599a20 draws them before the test and after it, whatever the flag is.
 *
 * A save of an older build can hold a first season in the middle of its sales, with holders and no money. The sales
 * of such a club stay without money until 0x59b9c0 clears the holders (0x59bfe0), so no club gets a part of it. Once
 * a sale is booked, +0x14c is above 0. Season end 0x59cdd0 moves this year to last year (+0xfc) and clears it, so
 * the rule reads both. Both are 0 in a new game (Finance::init_for_club 0x5961d0).
 *
 * RECOMP_TICKET_MONEY=original keeps the original (the same-save run ticket-money-off). */
#include "win.h"
#include "inflation.h"
#include "ticket_money.h"

#include <stdlib.h>
#include <string.h>

#define FIN_HOLDERS 0x18u           /* season ticket holders, cleared outside the sales */
#define FIN_LAST_YEAR 0xfcu         /* Season Tickets, last year */
#define FIN_THIS_YEAR 0x14cu        /* Season Tickets, this year */

int ticket_money_books(int past_first, int32_t holders, int32_t this_year, int32_t last_year)
{
    return past_first || holders == 0 || this_year != 0 || last_year != 0;
}

void o_00599a20(void);

/* Finance::sell_season_tickets 0x599a20, thiscall, 1 argument (ret 4 at 0x599df7). Its one caller is 0x59bfd6. */
RT_WRAP(00599a20, ticket_money_sell)
{
    static int fix = -1;
    if (fix < 0) {
        const char *v = getenv("RECOMP_TICKET_MONEY");
        fix = !(v && !strcmp(v, "original"));
    }
    if (fix && !rt_arg(0)) {
        uint32_t fin = cpu.ecx;
        if (ticket_money_books(0, (int32_t)rd32(g_mem, fin + FIN_HOLDERS), (int32_t)rd32(g_mem, fin + FIN_THIS_YEAR),
                               (int32_t)rd32(g_mem, fin + FIN_LAST_YEAR)))
            wr32(g_mem, cpu.esp + 4, 1);
    }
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
