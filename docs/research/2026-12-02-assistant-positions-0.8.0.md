# Assistant and positions, 0.8.0 slice 20 (issues 75, 79, 108)

Display and planning views only. The runtime changes the text colour of a label, or which players a Best XI view lists. It writes no game record.

| Function | Address | What it does | What we change |
|---|---|---|---|
| staff_screens_draw_profile_tab | 0x87a510 | Profile build. Attribute name label `"  %s"` at 0x87aa09 (call site `profile_name`). The staff record is node slot 0 (`0x7ff010(0)`, the call at 0x87a636). | Option `key_attributes`: the name of a key attribute of the player's main position gets [0xaebde8] (light cyan) as text colour. |
| club_screen_draw_squad_tab | 0x456900 | Squad list. Positions text from `0x53ee50` as a label at 0x45c00e (Position view, colour [0xaebdec]) and 0x45c3ed (Positions column, colour [0xaebde8]). `edi` holds the staff record at both calls. | Option `position_colours`: for a player of the first eleven of the player's own club, the text colour is the colour of his fit for his slot. |
| Tactics::find_selection_slot | 0x8972c0 | thiscall on [0xde1d08] (club, staff, team): the slot 0 to 19, al 0xff for none. The list's own Pos column calls it at 0x45af13. | Read only, to find the slot of a player in the eleven. |
| is_player_available_for_match | 0x45cbe0 | The squad screen's test: injured (0x62c400 = 2), loaned, banned, national duty, competition rules. | Not changed. With `plan_injured` on, the wrap of 0x62c400 answers 0 during the picker's own call of this test. |
| Injury::get_player_injury_status | 0x62c400 | 2 is injured. | New wrap (picker.c). It acts only while the picker runs a planning view. |

## Decisions
- Position colours (75): green for a fit of 15 or more (natural and accomplished), amber for 10 to 14, red below 10. These are the game's own limits (15 natural, 10 able, picker.c). One colour for the whole positions text, because the label is one text: the colour is the fit for the slot the player plays now. A player outside the eleven, and every other club, keeps the original colour. The Best XI cards colour the name by the fit for the slot of the card.
- Key attributes (108): the lists are the Assistant's (position_keys.h, Q138 to Q140). The main position is the highest position rating, on a side when the left or right rating is above the centre rating. Only the profile changes. The squad list's Attributes view is not changed.
- Hide unavailable with no fixture (the reserves, none in 30 days): 0x45cbe0 returns at once (param 2 is 0), so a loan is tested directly (0x4cf6d0, 0x4cf5a0, as 0x45cbe0 does). A ban needs a competition, so with no next match none applies.
- The squad-list label at 0x45c00e is a shared tail; the runtime acts only when text_flags (argument 5) is 1, the positions text.
- Plan with injured (79): applies to the Best XI screen only (the pick and the cards' next two players). Pick best team, the stars and every match are unchanged.
- Hide unavailable (79, "grey players"): the issue does not say what grey means. The squad list shows only the filler players grey (0x45b970, 0x45b9a5), and the picker never lists them. So the option leaves out the players whom the Best XI cards tag Int or Out (national duty, a ban, a loan, the competition's rules). Injured players stay unless plan_injured is on. To confirm with Max.

Next match with an ineligibility code (checked 2 December 2026): with `plan_injured` on, an injured player whom the competition does not accept stays "Out". The injury test is ignored, but 0x8cf5e0 (get_ineligibility_code) gives 8 for him, as it does for fit players of the squad at that match. He counts as fit for a match with no such code.
