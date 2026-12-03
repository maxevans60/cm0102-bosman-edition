# First-season ticket money (0.8.0 slice 16, issue 131)

Read in the disassembly of cm0102.exe 3.9.68.

| Address | What it does |
|---|---|
| 0x59b9c0 `FinanceTable::daily_update` | Each Sunday (0x59bf65), per club: wages, merchandising, then 0x59b4c0. A result above 0 calls 0x599a20. Result 0 clears the holders (+0x18) and the step (+0x164) at 0x59bfe0. The one caller of 0x599a20. |
| 0x59b4c0 | Days to the season start of the club's nation, when it falls within two months. Sets the flag to 1 from year Y + 1 (0x59b561 to 0x59b583). A split season compares with 2002 at 0x59b56b, which `tools/recomp/seasons.py` moves to Y + 1 for a later start. Other seasons compare with the game start year + 1. |
| 0x599a20 `Finance::sell_season_tickets` | One of up to 8 sales a season. Raises the holders and the season ticket share (+0x160), books merchandising. Flag 0 skips the money at 0x599d55 only (balance, +0xac, +0x14c). Draws the same random numbers with either flag. |
| 0x59af40 `calc_gate_receipts` | Takes the season ticket share off the gate of home league games, in the first season too. |
| 0x5961d0 `Finance::init_for_club` | New game: holders 0, all Season Tickets slots 0, step 3. |
| 0x59cdd0 | Season end: the year slots (+0x110) move to last year (+0xc0) and become 0. |

The change (`ticket_money.c`, rule option `first_season_tickets`, id 71, off by default): with the option on, 0x599a20
gets the flag 1 in the first season. The original books each sale once, week by week, as in later seasons. It is 1 in
later seasons already, so nothing is paid twice. With the option off the flag is the original's.

A nation whose season is under way at the start has no sales then. It gets nothing in year Y, as its sales came before
the game. Its next sales come in year Y + 1, with the flag 1 in the original. The step starts at 3, so a game that
starts in the middle of the sales sells half of the target on its first Sunday. The option leaves this.

A game has the option from its start, so a save of an older build never has it on.

The step of 3 and the flag suggest that the original's starting balance stands in for this money. That is inference: no
code says so. So the option is off by default (Max, 3 December 2026).

Check: the pair `smoke_run.py --same-save --tickets` plays a new game with the option off and on. `finance.dat` must
differ from the first Sunday with sales. Club money feeds the decisions of the clubs, so any other part can differ.
