/* Season ticket money in the first season (0.8.0 slice 16, RULE_FIRST_SEASON_TICKETS, GitHub issue 131). */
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
