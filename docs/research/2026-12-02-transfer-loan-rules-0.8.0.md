# Transfer, contract and loan rule options (0.8.0 slices 26 and 27)

Addresses of 3.9.68, read in the disassembly. Every site is listed in `tools/recomp/rule_transfers.py` and `tools/recomp/rule_loans.py`.

| Rule option | Function | What it does | What we change |
|---|---|---|---|
| Under-18s consider offers | `staff_interest_in_joining_club` 0x846920 | A player under 18 with a low pull (0x847efa) refuses a club whose nation has another +0x71 than his | 0x847ef8: as for 18 and over |
| Fewer rejected offers | `check_board_transfer_veto` 0x696b10 | The board stops a purchase far above the player's value or a sale far below it (0x800) and loses confidence | 0x8cdc55: the board stops no offer (value and budget). The cut of its confidence, 0x200 and the physios' 0x2000 stay. 0x8486eb in 0x846920: a player who joined less than (+0x59 + 8) * 15 days ago does not refuse at once. The codes 0x1b and 0x1c of 0x8cd240 mean that the selling club must accept, so they stay |
| Players ask for the wage they want | `contract_screens_build_basic_terms_tab` 0x4e06e0 | Names the wage only when the player is interested and the wage is under 175,000 | 0x4e0f19, 0x4e0f2e, 0x4e0f37: always names it, except contract type 1 |
| Half signing-on fees | `set_to_desired_contract` 0x85fc50 | The fee wanted, this+8 | 0x86017e: halved. The AI's offers, the human's first offer and the contract judgement read the same value |
| No nation bias in transfer budgets | `get_transfer_budget` 0x598800 | Germany 5 weeks more reserve (0x598b54), a cap of 40,000,000 for nine nations (0x5990ba), 15,000,000 for Germany (0x599119), cuts for 16 nations (0x59930d to 0x5994a6) | All passed over. The cap for a club with +0x82 set and the forecast of income by nation stay |
| Future transfers further ahead | `player_setup_apply_line` 0x7a3a10 | FUTURE_TRANSFER of `player_setup.cfg` takes years 1980 to 2010 | 0x7a4cb6: no last year |
| January signings in Champions League | `EUROPE_RULES::get_ineligibility_code` 0x5832e0 | Code 8 without registration mark 2 | 0x5833e1: a player who joined in January of this year (+0x3e) counts as registered in the Champions League |
| Shorter time limit for FA appeals | `DISPUTE::file_complaint` 0x56a100 | Hearing 2 to 21 days ahead | 0x56a323: 2 days ahead. A ban appeal (0x6ab800) is already 2 days. The three draws of 21 at 0x56a1a1 to 0x56a20b lower the player's reputations, not a time, and stay |
| Loans of non-EU players | `staff_screens_handle_profile_action` 0x888260, `handle_player_accepted_terms` 0x8c2180 | The Loan action refuses a player who needs a work permit. A loan signs with no permit decision | 0x88939f: allowed. 0x8c2689: the loan player gets a permit (0x8c7e20) when he needs one. AI clubs: 0x83fde4, 0x843250, 0x843a54 |
| No EU-only rule for loans | `player_needs_work_permit` 0x8c7560 at the match and squad sites and the AI's shortlists | A player without a permit cannot play | A player on loan at the club needs none. AI clubs also take such loans |
| More loans per club | England 0x579d60, Ireland 0x63c3d0, Italy 0x661770 | 5 in a season and 2 at one time, 5 in a season, 4 at one time | Each number at least the value of the option. The English message names the new number |
| No 4-month limit for loans | England 0x579c70, Scotland 0x7f6530 | 4 months up to 19 May or from age 24, 4 months from age 22 | To the end of the season. Northern Ireland 0x793870 and Russia 0x7ec8e0: + 3 is the least length, no limit |
| No loan protection | none | 3.9.68 has no such rule. Bids (0x8ce990), interest (0x846920) and the profile's actions (0x870650) have no test for a player on loan elsewhere. Id 24 stays reserved, with no row | Nothing |
| Loan players in European cups | 0x475520, 0x85aae0, `end_loan` 0x4d07e0 | Players on loan are left out of the European squad | 0x4758e4, 0x85ab9f: they can be registered, by AI clubs only with the cup clause. 0x8c2689: a mark 4 becomes 16 and 1 becomes 0. 0x4d0b33: a mark 2 becomes 8 (not for the parent club this season), 1 and 4 become 0. The cup clause of the loan contract (+0x1c, code 10) stays |

Fewer rejected offers, limit: the second budget stop stays. 0x8cfe84 refuses a fee above 1.1 times the transfer budget (code 3, 0x8cfea3) after the board veto is lifted at 0x8cdc55.
