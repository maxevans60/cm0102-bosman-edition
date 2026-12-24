# Injuries, bans, morale, future transfers and contract ends in a save (Bosman Editor slice GE4)

Date 2026-12-23. Original: `clean-3968/cm0102.exe` 3.9.68, virtual addresses, read in the disassembly. Test save:
`test-fixtures/schema-cp-2008.sav` (a July 2008 checkpoint of the 0.8.3 turbo sweep, data version 0x3e047, 96,900
staff rows, 9,476 club rows). Schema: `save.walked_parts` and the new records of `packaging/schema.json`
(`src/cm3/database.c`, `tools/schema/make_schema.c`). Reader test: `tests/schema/walked_check.py` (ctest
`schema_walked`).

## Result

| State | Where the save holds it | Remove it |
|---|---|---|
| Current injury | `injury.dat`: the fitness record of the staff row names an injury record | free the injury, clear the link (section 2) |
| Suspension or ban | `discipline.dat`: the player's slot names an entry of a ruling body, the entry names a ban | unlink and free each ban, drop his nation ban row (section 3) |
| Unhappiness | `contract.dat`: the contract's `happiness` and `grievance_flags`, the transfer request bit | clear the grievances, set happiness, clear the request (section 4) |
| Club morale | nowhere: morale is per player, `player.dat` +0x45 | set each squad player's morale (section 5) |
| Agreed future transfer | `transfer.dat`: an offer in state 19 and a future transfer row; `contract.dat`: the new contract as a contract offer; `general.dat`: the offer count | remove all four pieces (section 6) |
| Contract end | `contract.dat`, `club.dat`, `staff.dat`, `general.dat`, `transfer.dat` | as the game's free release does (section 7) |

The three parts do not store all their counts: the fitness and discipline records come one per staff row, the club
records of `transfer.dat` one per club row, and `discipline.dat` holds one block per ruling body that the game built,
with no count. `sectioned_parts` cannot say that, so the schema has a new key `save.walked_parts` (growth within
version 1): the same sections with three more ways to count (`rows_of`, `rows_where`, `repeat_of`) and, for
`discipline.dat`, the list of the 43 ruling bodies with the rule that builds each. The schema also names the morale
byte of the player record (`player_names_1`). `tests/schema/walked_check.py` reads the three parts of a save through
the schema to their last byte and checks the links between their records.

Each edit below was made by a small script on the test save and played (section 8): the game loads the save with no
box, its own save holds the change, and a turbo 6 season with `RECOMP_CHECKS=1` plays with no box and no check line.

## 1. Data version

The first s32 of `general.dat` is the data version; the code compares its absolute value (read 0x82ad36, stored in
0xdd7110 at 0x82ad4e). `save_game_data` 0x82e430 always writes 0xfffc1fb9 (0x3e047). Older saves have other layouts:
injury records of 0x2c bytes below 0x3e024 (0x62ad57), no Asia ruling body block below 0x3e044 (0x55e0ac) and no
South Korea block below 0x3e047 (0x55e15b), other short list and free release layouts below 0x3e017 (0x83a9d0,
0x8bd073). Each walked part gives its `min_data_version`; an app refuses an edit below it.

## 2. Injuries: injury.dat

`Injury::load` 0x62ab00 (from the constructor 0x62a680), `Injury::save` 0x62b2d0 (from 0x82e430). Object pointer
0xb63d28.

| Section | Count | Record | Evidence |
|---|---|---|---|
| fitness | one per staff row | `fitness`, 0x1f | 0x62ab00 `zread(rows, 0x1f, [0xae2364])` |
| injuries | s32 | `injury`, 0x30 | 0x62acc1 reads the count; free slots stay in the array |
| news | s32 | `injury_news`, 0x16 | 0x62af87 |
| outbreaks | s32 | `illness_outbreak`, 0x11 | 0x62e820 adds them |
| match_injuries | s16 | `match_injury`, 6 | 0x62be00; emptied at the start of each day (0x62b7b0) |

Test save: 96,900 x 0x1f + 4 + 14,500 x 0x30 + 4 + 0 + 4 + 10 x 0x11 + 2 + 0 = 3,700,084 bytes, the part size.

Fitness record: last update date +0, fitness +8 and match condition +0xa (0 to 10000), fatigue +0xc,
`current_injury` +0xe (s32, -1 fit), recurring injury type +0x12 and level +0x13, history head and tail +0x14 and
+0x18 (places in `injury_history.tmp`), light training news sent +0x1c, last injury type +0x1d, training load +0x1e.
`Injury::reset_player` 0x62bfa0 writes each of them (0x62c035..0x62c077).

Injury record: type +0 (-1 a free slot, 0x4d to 0x4f treatments, 0x51 a holiday, 0x631550), the match where it
happened +1 (0x7e4750), start date +0x20, days to full fitness +0x28, days to training +0x2a, and two day counts
+0x2c and +0x2e (0x62b7b0 lowers them each day). The record holds no staff: only the fitness record links a player to
it. `get_player_injury_status` 0x62c400 gives 2 (injured) while the days since the start are below +0x2a, 1 while he
regains match fitness, 0 fit.

How the game ends an injury: `update_player_fitness` 0x62c680 calls `end_player_injury` 0x62e700 when the days since
the start reach +0x28. That appends the first 0x2c bytes to the player's history (not for a holiday), posts return
news to a human club (0x630ee0), sets the injury type to -1 and `current_injury` to -1. Fitness then comes back over
the next days. Test save: 1,809 players are injured, each names a live injury, no injury is named twice.

Edit: for staff row s with injury e = `current_injury`:
1. injury e: type = -1.
2. fitness s: `current_injury` = -1, light training news sent = 0.
3. To make him fit at once: fitness = 10000, match condition = 10000, fatigue = 0 (as 0x62bfa0).
4. Drop his rows from `news` and `match_injuries` and lower their counts.

Keep the injury count and the recurring injury fields. Refuse when `current_injury` is out of range or names a free
injury, or the part does not read to its end. A player who keeps `current_injury` -1 with a live injury record left
behind is fit for the game, but the slot is lost for good: free it.

## 3. Suspensions and bans: discipline.dat

`Discipline::load` 0x555860, `Discipline::save` 0x555dd0. Object pointer 0xae28f0.

| Section | Count | Record | Evidence |
|---|---|---|---|
| players | one per staff row | `discipline_player`, 0x1d | 0x555860 `zread(0x1d, [0xae2364])` |
| bodies | one per ruling body built, slot order | group: entries (s32, `ruling_body_entry` 0xe), pending (s16, `pending_ban` 0x70) | `RulingBody::load` 0x7e78a0, save 0x7e7b80 |
| bans | s16 | `ban`, 0x14 | 0x555860 |
| nation_bans | s16 | `nation_ban`, 8 | sorted by nation, then staff (0x55e5f0) |
| held_bans | s16 | `held_ban`, 10 | 0x5563f0 |

Which ruling bodies exist: `Discipline::create_rule_sets` 0x55d420 fills a table of 43 slots. International,
Europe, South America and Asia always; a key nation's league and cup bodies when byte 0x11c of that nation in
`nation.dat` is not 0 (for example 0x55d574); Oceania (slot 35) when a key nation on the Oceania continent is
selected (0x6699d0). The slot is the body id that player slots and bans name. The file has no block count and an
empty block has no bytes that name it, so an app works the blocks out from this rule (`ruling_bodies` in the schema).
Test save: all 27 key nations are selected and Australia is on the Asia continent, so 42 blocks, Oceania absent.

Player record: four slots (league, cup, continental, international), each a body id (0xff none) and the index of his
entry in that body (`set_slot` 0x55cb20); ban history head and tail +0x14, +0x18; held count +0x1c. At the season
start `RulingBody::start_new_season` 0x7e7ed0 frees each entry with no ban: it calls `set_slot` with the same body
id and entry -1 (0x7e7f40 to 0x7e7f4b), or sets the entry of a held record to -1 (0x7e7f26). So a slot or held
record with a body id and entry -1 has no entry. The July 2009 saves of section 8 hold such slots; the test save
holds none.

Entry: staff +0 (-1 a hole), yellow cards +4 and red cards +5 (0x7dd010), ban +6 (s16, -1 none; `attach_ban`
0x7e8510, `detach_ban` 0x7e8590), points +8, flags +0xd. Ban: matches +0 (-1 for a timed ban), served +1, days +2
(-1 for a match ban), start date +4, four body ids +0xc, reason +0x10 (`get_reason_text` 0x55d0a0: 0 points, 1 yellow
cards, 2 red card, 3 misconduct, 4 successive yellows, 5 drugs, 6 false passport). matches -1 with days -1 is a free
slot; the count never goes down and `add_ban` 0x556940 reuses the first free one. The ban holds no staff.

How a ban ends: `update_ban_progress` 0x556e90 adds a served match (0x556f2d) or sees the date pass (0x556f91). At the
end it writes the ban to the history and calls `release_ban` 0x556d00: +6 = -1 in the entry of each body that the ban
names (0x556d46), the player's nation ban row is removed and the rows stay sorted (0x556e34, 0x556e5b), then ban +0 =
0xff and +2 = 0xffff (0x556e75, 0x556e78). The game's own transfer, `clear_bans_invalid_for_club` 0x556270 (from
`move_player_to_club` 0x8c9720), keeps bans of the new club's nation (0x5562d7), international bans and bans of the
club's continent (0x5562e7, 0x556306), and for the others releases the ban, sets the slot to 0xff and -1 (0x5563b9,
0x5563c0) and makes the entry a hole (0x5563c8).

Edit: remove every ban of staff s.
1. Find his entries: each slot with a body id, and each held ban with staff s. Each entry must hold s.
2. For each entry with ban b: +6 = -1 in his entry of every body that ban b names.
3. If ban b has an international body (+0xf not 0xff): remove his row (s, nation) or (s, nation2) from `nation_bans`
   and lower the count. Without the row the game shows an error box at the end of the ban (0x556de5).
4. Ban b: +0 = 0xff, +2..+3 = 0xffff.
5. Remove his `pending` rows in every body and lower those counts.

Keep the ban count, the entries, the slots and the held bans. The part gets shorter by the rows removed. Refuse when
the part does not read to its end with the ruling body rule, a slot names an entry of another player, or a ban is
free already. Test save worked example: staff 45162 has a drugs ban of 882 days (international, ban 0, nation ban row
19); staff 53814 has a two match ban for three yellow cards in the Swedish league (body 28, ban 99).

## 4. Unhappiness: contract.dat

`happiness` (s8 +0x44, -100 to 100) and `grievance_flags` (u32 +0x45) are fields of the contract record that the
schema has already. `STAFF_CONTRACT::wants_to_leave` 0x866f60 returns no at once when the grievance flags are 0. The
flags are the reasons on his Transfer screen; `apply_event_flags` 0x867700 sets them and starts a transfer request
(`handle_transfer_request` 0x4d8610). `check_transfer_request_withdrawal` 0x867240 withdraws a request: it clears bit
3 of `transfer_status` (+0x4e), sets happiness to professionalism + loyalty + 5, sets contract byte `unknown_3e`
(+0x3e) to 0, raises `unknown_3d` (+0x3d, s8) to at least 15 and posts a news item (0x4d9460). I don't know what the
two bytes mean. The daily update 0x4cb0a0 caps happiness: the cap is 100, or 50 with flag 0x02, and flags 0x01,
0x08, 0x20, 0x40, 0x80 and 0x100 each lower it by 50. Flags 0x04 and 0x10 do not lower it. AWOL needs happiness below -99 (`AWOL::miss_training` 0x41a360).

Edit: in his main contract, `grievance_flags` = 0, happiness = min(100, professionalism + loyalty + 5), bit 3 of
`transfer_status` cleared, `unknown_3e` = 0 and `unknown_3d` = max(`unknown_3d`, 15), as 0x867240 does. Leave bit 0 (transfer listed) to the user. `general.dat` holds two staff opinion links per
staff (row at offset 4007 + s x 0x4f, +0x27/+0x37 and +0x3b/+0x4b, 0x549cf0, 0x549d60): clear a link whose flag is a
grievance bit; the test save has none. An AWOL player (`awol.dat`, AWOL::load 0x418670) or a contract dispute
(`dispute.dat`, DISPUTE::load 0x569910) is a state of its own: refuse it, or remove it as 0x4196a0 and 0x56a090 do.

The edit clears the state, not its cause: in the 14 day leg of section 8, 8 of the 20 players had a grievance again,
which the game raised from the same cause. The edit of that leg did not set `unknown_3d` and `unknown_3e`, so I don't
know if those two bytes play a part. No run of section 8 tests that part of the recipe.

## 5. Club morale

The game stores no morale for a club: no field, no save part and no screen text names one. Morale is per player:
`player.dat` +0x45 (s8, 1 to 20; schema `player_names_1` names it `morale`). `staff_adjust_morale` 0x544710 keeps it
in 1 to 20 (0x5447b8), and its words come from `contract_manager_write_morale_text` 0x4cc2e0 (Very Low below 4, Low below 8, Ok below 12, Good below 15,
Very Good below 18, else Superb). `game_spread_squad_morale_by_leadership` 0x5ce0b0 works out the leadership
weighted happiness of each squad every day and moves each player's morale by 1; it stores nothing.

Edit: to set a club's morale, write +0x45 of the player record of each squad player (club `squad`, staff `player`).
The game then moves it day by day as for any player.

## 6. Agreed future transfers: transfer.dat

`TRANSFER_MANAGER::load_from_disk` 0x8bc020, `save_to_disk` 0x8bd4b0, object pointer 0xde1f54. The offer record:
`TRANSFER_OFFER::load` 0x8e5790, save 0x8e5b30. The 54 sections of the schema (offers, negotiations, the schedule
ring of 150 lists, the short lists of `Shortlist_Manager` 0x83a9d0, past and future transfers, one info record per
staff row, the clause, club, free release, work permit and loan contract lists) read the test save's 18,385,265 bytes
exactly. The short list block needs the club rows of `club.dat` and `nat_club.dat` together (9,476).

An offer is 0x41 bytes, then its rivals (u16 count of s32 offer indexes) and its exchange players (u16 count of 7
bytes). It holds the buying club +8, the player +0xc, the fee +0x1b, its index +0x20 and the state +0x2c. The
selling club is the club of the player's contract (0x8ca8a0); wage and length are in the contract offer of
`contract.dat` whose `transfer_slot` is the offer's index.

An agreed future transfer: `add_future_transfer` 0x8cb9a0 sets the state to 19, adds a future transfer row (move
date, offer index; sorted by date) and sets bit 0x10 of the player's staff info. `process_due_future_transfers`
0x8cbbe0 makes the move on the date (`finalise_transfer` 0x8c9390, state 20). For a free transfer from
`player_setup.cfg` the player's contract also gets `leaving_on_free` (+0x49) = 1 and an end date of the move date
less one day (0x8bf3b1..0x8bf3c6). `general.dat` staff row +8 counts his contract offers (u8,
`remove_contract_offer` 0x4cca70 lowers it at 0x4ccb19). Test save: 15 offers in state 19, each with one future
transfer row, one contract offer and staff info flags 0x11.

The game's own cancel, `cancel_offers_for_released_player` 0x8df9b0 and `collapse_offer` 0x8c44e0, calls
`remove_future_transfer` 0x8cbf70 (row out, bit 0x10 cleared), sets the state to 16, removes the contract offer
(0x4cca70) and ten days later removes the offer (`remove_offer` 0x8d0f60: the offer count of the staff info, the slot,
the count).

Edit: cancel offer I (state 19) of player P to club B.
1. `transfer.dat`: remove the offer (with its two lists), lower the offer count, and remove I from the rivals of any
   other offer.
2. Remove the future transfer row that names I and lower the count.
3. Staff info of P: clear bit 0x10, lower `offers` by 1, and clear bit 0x01 when no offer is left.
4. `contract.dat`: remove the contract offer of P with club B and `transfer_slot` I, lower the count; clear staff info
   bit 0x40 if its state was 2.
5. `general.dat` staff row P +8: lower by 1.
6. To keep the player, set `leaving_on_free` of his contract to 0, and `unknown_4a` (+0x4a) to -1 when it holds
   I: `add_future_transfer` 0x8cb9a0 writes the offer index there, and `sign_contract` 0x4cf720 clears both. Without that he leaves on a free at the contract
   end (0x4c9cfb, 0x4c9d21). The game cannot give back the old end date.

Refuse when the offer is not in state 19 or has no future transfer row, has exchange players, a negotiation
(+0x28 not -1) or a loan (+0x1f = 1), or when its contract offer is missing. The schedule ring may keep the index: the
game skips an empty slot.

## 7. Terminating a contract

The game's paths: the Terminate Contract dialog 0x4e5610, the Release dialog 0x8f8b00 (through the free release
queue, `process_free_transfer_queue` 0x8c18c0) and a contract that ends with `leaving_on_free` set (0x4c9d21). Each
ends in `free_transfer_staff` 0x8c1af0, which does nothing for a player with a loan contract (0x4cf6d0) and otherwise:
- adds a past transfer (type 3) and archives his stats (0x7c5fe0);
- pays compensation (days left x wage / 7 for a normal contract) out of the club balance into the wages of this month
  and season (`Finance::pay_wages` 0x599920);
- takes him out of the tactics of a human club (`Tactics::remove_player_from_selection` 0x896c60, twice: the
  selection, the playmakers and the set piece takers, saved in `tactics.dat`; 0x8982b0 finds a club's tactics only
  for a human club, `human_manager_is_human_club` 0x600a50);
- updates the shortlists that name him (`Shortlist_Manager::update_staff_status` 0x843e10);
- takes him out of the club (`database_remove_staff_from_club` 0x53c190, by `club_job`, staff +0x3d: 1 the slot at
  club +0xbf, 2 to 4 the three slots at +0xc3, 5 the manager +0xcf, 6 and 7 the assistant +0xd3, 8 the five slots at
  +0x19f, 9 the seven at +0x1b3, 10 the three at +0x1cf, 11 the squad +0xd7, 12 the manager and the squad, 13 the
  assistant and the squad, 15 a +0x19f slot and the squad), then staff.club = -1;
- removes his contract offers (0x4cca70) and frees his contract (`remove_contract` 0x4d0b50: contract staff = -1 and
  `general.dat` staff row +0 = -1, then the club's wage bill, 0x598370);
- sets staff value (+0x52) and byte +0x6d to 0;
- removes his next sale and appearance money clauses and his work permit (0x8cb4f0, 0x8cb590, 0x8cb630, 0x8c7e20)
  and their staff info bits, and any AWOL record (0x4196a0).

A free agent is a staff with staff.club -1 and no contract (`general.dat` staff row +0 = -1); there is no free contract
record. The test save has 3,091.

Edit: terminate the contract of staff s at club C, from the move of Bosman Editor (slice 10) plus:
1. Set to -1 every staff slot of C that names him (the slots above, the squad and the first team), and staff.club
   = -1. Match the slots by staff, not by job: a slot that names him is his.
2. `contract.dat`: contract staff = -1; `general.dat` staff row s +0 = -1.
3. staff value = 0 and byte +0x6d = 0.
4. `transfer.dat`: remove his clause and work permit records and clear staff info bits 0x02, 0x04, 0x08, 0x20.
5. Optional: compensation in `finance.dat` (balance, wages of this month and season), a past transfer row.

Refuse when C has a human manager (the schema has no layout of `tactics.dat`), when C is a national team, or
when he has a loan contract (`general.dat` row +4 not -1), offers or an agreed future transfer (staff info
`offers` or `exchange_offers` not 0, bit 0x10; cancel those first), contract offers (`general.dat` +8 not 0), a row
in the free release queue, a decision date or squad status offer in `contract.dat`, or an AWOL record. The wage bill
of the club stays as it was until the game works it out again. The edit leaves the shortlist rows as they are;
I don't know if the game puts those rows right later. The season check below found no fault from either.

## 8. Proof runs

Program: `build/cm0102_recomp` of this branch. Game folder `clean-3968`. Each edited save was written by a script of
`savfile.py` from the test save, loaded with `tests/seasons/soak_run.py` (the game saves at once, or after 14 days)
and played one season from July 2008 with `tests/seasons/fanout_run.py` at `RECOMP_TURBO=6` and `RECOMP_CHECKS=1`
(the leg log shows all 19 checks on). Logs in `run-logs/ge4/`. The edit scripts are not in the repo; they find each
record through the same layouts as the schema.

| Run | Edit | Load | Season 2008/09 |
|---|---|---|---|
| control | none | no box | ok, 771 s, no check line; the July 2009 save has one squad slot on a staff with no club; 7 of the 15 agreed transfers took place by July 2009, 8 are still agreed |
| edit-a | 20 injuries removed, all bans of 10 players (the two worked examples), 20 grievances, morale 20 for the 29 players of one club | no box; the game's save holds every change (strict check passes) and walked_check passes | ok, 796 s, no check line |
| edit-a-14d | as edit-a, saved after 14 days | no box; 17 of 20 still fit (the other 3 have new injuries from days 199 to 206), 9 of 10 unbanned (one new red card ban, day 197), 12 of 20 with no grievance | |
| edit-c | 15 agreed future transfers cancelled, 10 contracts ended (2 at the human club, staff slots other than the squad and first team not cleared) | no box | ok, 405 s, no check line; no cancelled player moved to his buyer; 8 of the 10 free agents signed for new clubs; club 7389 kept its manager slot on staff 8, who had no club, all season |
| edit-c2 | the same 15 cancels; 10 contracts ended at computer clubs with the recipe of section 7 (7 players, one of them a player manager, job 12; one job 8 and two job 9 staff) | no box; the game's save holds every change (check passes) and walked_check passes | ok, 340 s, no check line; no cancelled player moved to his buyer; 8 of the 10 signed for new clubs; no club slot names an edited staff (check passes) |

edit-c is the run before review: it shows that a stale staff slot does not stop the game, and that the game does not
clear it. The control season also ends with one squad slot on a staff with no club (club 4990, staff 17179), so the
game itself leaves such slots. The edit-c2 check fails on a slot of any club that names an edited staff with no club,
and on a slot of his old club that names an edited staff, whatever his club is now.

The edit scripts find the discipline blocks by walking them, not through the `ruling_bodies` rule; `walked_check.py`
tests that rule on each save above. The test save has no rows in ten sections (walked_check prints them):
`match_injuries` and `news` of `injury.dat`, `pending` of `discipline.dat`, and `first_team_clauses`,
`international_clauses`, `next_sale_clauses`, `instalments`, `free_releases`, `loan_contracts` and the `exchange`
lists of the offers of `transfer.dat`. No run tests a record of those, and the contract end recipe was not run on a player with
a clause or a work permit.

Same game check: the new records change no game code path. `tests/smoke/smoke_run.py --same-save` (start.sav,
prematch.sav, a new game) and `--match`, each with `--ref-build` of main ea9ed963c, give PASS: every save equals the
reference build's save. Logs `run-logs/ge4/same-*.out`.
