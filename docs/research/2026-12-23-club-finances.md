# Club finances, attendance and ownership (Bosman Editor slice GE3)

Date 2026-12-23. Original: `clean-3968/cm0102.exe` 3.9.68, virtual addresses, read in the disassembly (capstone) and
in the Ghidra dossiers of the function map. Data: the 3.9.68 files of the game folder. Save: `test-fixtures/
schema-cp-2008.sav` (a new game of 2008, saved in July). Proof script: `tools/research/ge3_finance_proof.py`. Schema:
`club_names_1` in `tools/schema/make_schema.c`, the check in `tests/schema/named_check.py`.

## Result

- The club record holds four money and crowd values that the schema called unknown. `include/database.h` guessed that
  +0x073 to +0x07b are money. They are the three attendance figures. The money value is `cash` at +0x065, inside
  `unknown_064`. The record also holds the professional status (+0x064), whether the club owns its stadium (+0x06d)
  and whether it is a PLC (+0x082).
- No record holds a transfer budget or a wage budget. `Finance::get_transfer_budget` 0x598800 works the transfer
  budget out each time from the balance, the wage bill, the season's spending, a fee share (`unknown_1c`) and an
  extra amount from the board, which is the one stored input that is only a budget (man_conf.dat, below). The
  wage limits come from `Finance::get_max_wage` 0x5968d0, with `max_wage_floor` as their stored floor.
- Of the 81 fields of finance.dat that the editor does not use, 70 feed no decision: the four blocks of last and
  this month and last and this season, except this season's players bought and sold. The game adds to them and
  shows them on the Finances screen, and nothing else reads them. Nine fields feed the game (table below). The proof runs show it for unknown_1c,
  this_season_players_bought, crisis_state, finance_pressure and max_wage_floor, and for season_tickets_sold and
  season_ticket_ratio in one case. this_season_players_sold and season_ticket_sale_step rest on the code alone.
  The game works weekly_wage_bill and highest_wage out again each week, and no proof run shows an effect of them.
- CM 01/02 holds ownership only as the PLC byte. It has no members' club, no owner and no takeover state in any
  record. It has no affiliations: no table, part or field links a club to a feeder or parent club, apart from the
  reserve side links that the editor already knows.
- Attendance has a place in the data and in a save: average, minimum and maximum per club. The crowd of each match is
  worked out from them and not kept, apart from the records of club records.dat.
- `schema.json` gets the named record `club_names_1` (growth within version 1). Finance keeps its field names: the
  table note now says which fields feed the game.

## The club record (club.dat and nat_club.dat, 581 bytes)

| Offset | Field | Type | Evidence | Range |
|---|---|---|---|---|
| 0x064 | professional_status | u8 | The Finances & Info screen shows Professional for 1, Semi-Professional for 2, Amateur for 3 (0x460ec6 to 0x460f16). The new game makes 3 into 2 for a club whose division or reserve division is played (0x596280 to 0x5962b0). The starting balance from the reputation table is times 1/3 for 2 and times 0.2 for 3 (0x5964bc to 0x5964d6). Below reputation 3500 the transfer budget is at most reputation x 500 for 1, x 250 for the others (0x598800). | 1 to 3. Another value shows Unknown on the screen. |
| 0x065 | cash | s32 | Read only while a new game is made. `Finance::init_for_club` 0x5961d0: when cash is not 0 and below 1.5 x reputation squared (0x5962be to 0x5962f1), or the name starts with "Rushde" (0x596347), the balance is cash + random(cash/10) - random(cash/10) (0x5962f3 to 0x59633c). Else the balance comes from the reputation table at 0x9c8290 (0x5963ba). `comp_util_get_club_strength_score` 0x4c0720 uses cash/400 while the finance table does not exist yet (0x4c074d). | Any s32 below 1.5 x reputation squared; below 0 is a debt (the data holds -27,500,000). `utils_random` 0x90cfc0 takes a negative range (0x90d026). A larger value is ignored. |
| 0x06d | owns_stadium | u8 | The screen shows "(Rented Stadium)" for 0, or "Ground owned by" the club with the same stadium and a value not 0 (0x4610d1 to 0x4611c0). The new game sets 1 for every club but those whose names start with "Bright" or "Wimble" (a 6-character compare), which get 0 (`create_game` 0x82992e to 0x82995c). So the value in a database has no effect. In a save it changes the attendance growth at the season end: an owner adds growth plus random(growth) (0x5d652a); after a gain in league place an owner gets 75n + random(75n) against 10n + random(25n) (0x5d6611 to 0x5d66e7), and with no gain random(50x) against random(25x) (0x5d66ec). The transfer budget takes off a stadium cost of capacity x weeks: times 2 without it (0x598c33); with it, times 1.25 above reputation 5750, 1.15 above 4250, 1.05 above 1250 for a professional club, else times 1 (0x598ba1 to 0x598c4d). 0x598ddc reads it again. The season end can move a club into a stadium and set it (0x59d12c, 0x59d1b9, 0x59d21e), and `daily_update` moves one scripted club into the Falmer stadium and sets it (0x59bae7 to 0x59bb61). | 0 or 1. |
| 0x073 | average_attendance | s32 | The home crowd of a match starts from it: `Stadium::calculate_match_attendance` 0x85cba0 multiplies it by a travel factor (0x85d2ef). The season end moves it by the league place, keeps it from 500 and within the minimum and maximum (`game_update_league_attendances` 0x5d6280). The new game sets a value below 1 from reputation squared, at least 250 (`create_game` 0x829984); a national team (0x53b900) gets other factors. The Falmer move raises it (0x59bae7 to 0x59bb61). | In practice up to the stadium capacity. The season end makes it at least 500. 0 in the data means the new game decides. |
| 0x077 | minimum_attendance | s32 | The lowest home crowd (0x85d537). Set from reputation squared, at least 75 (750 for a national team), when below 1 at the new game (0x8299e1). The season end can change it (0x5d6873, 0x5d68ae, 0x5d6a49). The Falmer move sets 3,750 (0x59bae7 to 0x59bb61). | Up to average_attendance; of the clubs where both are set, 11 break this (29 in all). |
| 0x07b | maximum_attendance | s32 | The highest home crowd (0x85d52c). Set from reputation squared, at least 12,500 (3,250 for a national team), plus a random part, when below 1 at the new game (0x829a40). The season end can change it (0x5d6590, 0x5d69ec). The Falmer move sets 30,000. | From average_attendance; of the clubs where both are set, 17 break this (704 in all). |
| 0x07f | training_facilities | s8 | Training Ground on the screen (0x4614cb). The new game sets a value outside 1 to 20 from the reputation (0x829ab5). The editor knows it as unknown_07f. | 1 to 20; 0 (7,686 clubs of the data) means the new game decides. |
| 0x082 | plc | u8 | Not 0: the club pays dividends at the season end when its balance is above max(8000 x reputation, 500,000) (0x59db79 to 0x59dbfd, booked at 0x59dcf2) and posts the dividend news (0x59fe10). Its starting max_wage_floor is lower (0x5961d0 end). `get_max_wage` 0x5968d0, the transfer budget (0x5990a6), the board (0x69aa22) and the contract wages (0x86342e, 0x865446) read it. A finance boost makes a club a PLC with the news "become a PLC" (0x59e3d9, 0x59e3de); a crisis ends it (0x59eee3). | 0 or not 0. The data holds 0 or 255, the game writes 1. |

Bytes still unknown: `unknown_037`, `unknown_052`, `unknown_05f`, `unknown_072`, `unknown_1db` (the European
competition a club qualified for: the cup entrant code compares it with competition ids, for example 0x584fa0,
0x902b90; not named here, it is not a finance value), `unknown_1df` and `unknown_230`.

Values in the 3.9.68 data (13,214 clubs): status 1 for 5,963, 2 for 2,367, 3 for 4,884; cash 0 for 9,603 (the
reputation table decides), from -27,500,000 to 102,000,000 for the others; attendance 0 for 9,408 averages, 10,156 minimums and 10,030 maximums (the new game
fills them); plc 255 for 158 clubs; owns_stadium 0 for all.

## Transfer and wage budgets

No field holds either budget.

`Finance::get_transfer_budget` 0x598800 (37 callers: the Finances screen, the bid screens, the AI shortlists and bids,
the board) works it out from:

| Input | Where | How |
|---|---|---|
| balance | finance +0x00 | the start of the sum (0x59885f) |
| weekly_wage_bill, offered wages, unknown_1c | finance +0x0c, +0x1c | takes off weeks x (weekly_wage_bill + the wages of open offers - 2/3 x unknown_1c) (0x598b6b to 0x598b89). Weeks is 16 without a chairman (0x598b3d); else a chairman value + 6, less the amount by which a second chairman value is above 15, plus 5 when the club's nation is the one at [0x9cf314] (0x598b13 to 0x598b56) |
| stadium | club +0x069, +0x06d | capacity x weeks, times 2 for a club that does not own its stadium, times 1 to 1.25 by reputation for an owner (0x598ba1 to 0x598c4d); 2500 x weeks with no stadium (0x598c3d) |
| this_season_players_bought, this_season_players_sold | finance +0x110, +0x118 | the net spending of the season above 8,000,000 comes off (0x598f1f to 0x598f31) |
| board extra | man_conf.dat club record +0x28 | added (0x59924b) |
| reputation, nation, professional_status, plc | club | caps and nation factors (0x598c4c on, 0x5990a6, 0x5993a7 on) |

The result is never below 0. A club below reputation 3500 gets at most reputation x 500 (professional) or x 250.

The board extra is the money a board gives on a request for transfer funds (`MANAGER_MANAGER::handle_board_request`
0x6a8810, store 0x6a8fd0) or in an ultimatum (0x6aca50, store 0x6ad250). The season's expectations (0x6a43fb) and a
new job (0x69bc80) set it to 0. It lives in man_conf.dat: a u32 count of clubs (all club rows), one 0x49-byte record
per club, then lists (`MANAGER_MANAGER::save_man_conf` 0x68e920, load 0x68e180). The schema does not describe
man_conf.dat. It is 0 for every club in the test save. An app that wants to set a club's transfer budget sets the
balance (as the editor does now) or this field once its part is described.

The wage budget: `Finance::get_max_wage` 0x5968d0 works out the highest wage a club offers from the balance, the
reputation, the plc byte and `max_wage_floor` (finance +0x14). `Finance::adjust_max_wage` 0x598340 raises the floor
when the board grants wage funds (0x6a91b0), and `decide_ultimatum_response` 0x6aca50 reads it.

## finance.dat (359 bytes a club row)

The editor uses `balance` and `club`. For each other field: what reads it, and the proof run (section "Proof runs").

| Field | Feeds the game | Readers | Range |
|---|---|---|---|
| weekly_wage_bill | not proven | the transfer budget (0x598b6b); the weekly wage payment. `FinanceTable::daily_update` 0x59b9c0 works it out again on day 6 of each week (`update_wage_bill` 0x598370 at 0x59bf7f) and pays it, for a club with a division in a played nation or with reputation 5000 or more (0x59bf23 to 0x59bf58). A contract change also works it out again | a sum of wages; an edit lasts 6 days at most for those clubs |
| highest_wage | code only | `update_wage_bill` writes it at the same weekly point; the daily staff pass 0x5ce2d0; wage demands `set_to_desired_contract` 0x85fc50; the transfer screen | 0 to the highest wage |
| max_wage_floor | yes | `adjust_max_wage` 0x598340, `get_max_wage` 0x5968d0, `decide_ultimatum_response` 0x6aca50 | 0 to about 100,000 |
| season_tickets_sold | yes | `sell_season_tickets` 0x599a20 | 0 up to the capacity |
| unknown_1c | yes | the transfer budget (0x598b7c); the transfer payments add a share of each fee and instalment (0x8ca9f8, 0x8caa16, 0x8cafac to 0x8cafda) and the daily `pay_transfer_instalments` 0x8caee0 sets it to 0 for a club with no open instalments, and for some sign and flag mixes when one flag is set (0x8cb07e to 0x8cb0a1) | small against the fees; 0 in a new game |
| this_season_players_bought, this_season_players_sold | yes | the transfer budget (0x598f1f) | the season's fees |
| season_ticket_ratio | yes | the gate receipts 0x59af40 take it off league gates (0x59b191). `sell_season_tickets` works it out again from season_tickets_sold and the capacity (0x599c4f) | 0.0 to 0.875 (the cap at 0x599c62), 0.1 at the start |
| season_ticket_sale_step | yes | `sell_season_tickets` | 0 to 8, 3 at the start |
| crisis_state | yes | 0x59ed70 (0 none, 1 crisis, 2 recovering), the shortlists and bids (0x83f3a0, 0x842e10, 0x843800, 0x8e5d60), a forced sale (0x8cd240), the board (0x6978f0) | 0 to 2 |
| finance_pressure | yes | 0x59ed70; above 50 the club cuts its facilities (0x59f16c) | 5, 10 or 15 at the start |
| the other 70 fields of the four blocks | no | the game adds to this month and this season (0x5987c0 to 0x599dc6, 0x59c40b to 0x59c8af), copies this month to last month (0x59cc02) and this season to last season (0x59cef7), and shows them on the Finances screen through 0x4671b0 to 0x4671e0, whose only caller is 0x460590 | any; a large value shows as it is |

## Attendance, ownership and affiliations

- Attendance: the three club fields above. A match's crowd is worked out at the match (0x85cba0) and goes into the gate
  receipts (0x59af40) and the club records. The data and a save both hold the three fields.
- Ownership: only `plc`. There is no field for a members' club, an owner, a chairman's wealth or a takeover state.
  The finance events have a "takeover" (`FinanceTable::try_board_takeover` 0x59e940), which adds money and posts news;
  it changes no ownership field.
- Affiliations: none. The club record links to its nation, divisions, stadiums, colours, staff, three clubs at +0x0b3
  (rivals: the crowd of a match between them is larger, 0x85d598 to 0x85d5fa) and its reserve sides through the competitions.
  No table or save part holds a feeder or parent club.

## Proof runs

All runs use the 3.9.68 recompiled build with seed 1 and RECOMP_TURBO=6. Logs and `result.txt` files are in
`run-logs/ge3/` of the work folder (outside the repo).

The save mode of `ge3_finance_proof.py` edits every club row of `schema-cp-2008.sav`, loads it, plays 40 days and
saves. Then it compares the stored bytes of each part with the end save of the unedited base. "same" means that
only finance.dat differs, and only in the fields that the case edited or in the month end and season end copies of
them. "differ" means that some other part differs, so the value changed a decision.

| Case | Edit | Want | Result |
|---|---|---|---|
| base2 | none, base again | same | same: no byte differs, so the runs repeat |
| rewrite | finance.dat written again | same | same |
| blocks | all 70 block fields set to 123,456 | same | same |
| last_month, this_month, last_season | one block | same | same |
| this_season | this season's block, not bought and sold | same | same (a first run failed: the check did not allow the season end copy to last season, which some nations reach in these 40 days) |
| unknown_1c | 777 | differ | differ |
| bought | this_season_players_bought 50,000,000 | differ | differ |
| attendance | the three club attendance values times 2 | differ | differ |
| crisis | crisis_state 1 | differ | differ |
| pressure | finance_pressure 60 | differ | differ |
| wage_bill | weekly_wage_bill times 2 | differ | same (see below) |
| wage_bill_50 | weekly_wage_bill times 50 | differ | same (see below) |
| floor | max_wage_floor 0 | differ | differ |
| tickets | season_tickets_sold 0 and season_ticket_ratio 0.5 | differ | differ |
| plc | plc 1 | differ | differ |
| owns | owns_stadium 0 | differ | differ |

weekly_wage_bill is not proven. Times 2 and times 50 changed no other part of the save. The game works the value
out again on day 6 of each week for the clubs in played nations and above reputation 5000, before it pays wages
(0x59bf7f), so there the edit lasts 6 days at most. 4,387 rows lost the edit by the end. The 4,358 rows that kept
it are mostly clubs that the weekly pass skips, and the transfer budget skips the wage term for them too (0x598afc,
0x598b0d). I don't know whether a budget read inside the 6 days changes a decision. An editor can treat it as a
value that the game works out again.

highest_wage has no case of its own, and the weekly pass works it out again too. Its readers come from the code only.

The database mode edits club.dat in a copy of the 3.9.68 Data folder, starts a new game of England in 2001, plays
one day and saves. The edited game is compared with an unedited game:

| Club | Edit | Result in the save |
|---|---|---|
| Arsenal (reputation 9000) | cash 3,000,000 | balance 2,917,521 (base 14,587,625 from cash 15,000,000): cash plus or minus a tenth |
| Arsenal | attendance 0, 0, 0 | 40,500, 8,100 and 84,194: reputation squared / 2000, / 10000, and / 1000 plus a random part |
| Arsenal | plc 255 | 255 kept; max_wage_floor 89,550 against 93,975 |
| Yeovil Town (2000) | cash 5,000,000, below 1.5 x 2000 squared | balance 5,005,188 |
| Yeovil Town | average_attendance 9,999 | 9,999 kept |
| Leeds United (8000) | cash 900,000,000, above 1.5 x 8000 squared | balance 9,265,111 from the reputation table; the cash is ignored |
| Chelsea | owns_stadium 1 | 1, as in the base: the new game sets it |
| Brighton and Hove Albion | owns_stadium 1 | 0, as in the base: the new game sets it |

## Limits

- The board extra (man_conf.dat) is not in the schema. Its other bytes are not researched.
- `unknown_1c` keeps its name: the code shows what feeds it and what reads it, not what the original calls it.
- The proof runs cover 40 game days from July 2008. A reader that runs only at a season end shows in them only for
  the nations whose season ends in those days. The code search above covers the season end functions (0x59cdd0,
  0x59cfa0).
