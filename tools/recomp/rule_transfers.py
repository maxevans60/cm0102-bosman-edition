"""The transfer and contract rule options (0.8.0 slice 26, GitHub issue 213; src/recomp_rt/win/rule_transfers.c,
docs/research/2026-12-02-transfer-loan-rules-0.8.0.md). Each site is the original's when the rule option is off.

YOUNG_ACCEPT: Shortlist_Manager::staff_interest_in_joining_club 0x846920 refuses (0x846c70) a player under 18 (0x847ef2)
    of another nation than the club's continent record when his pull is low. 0x847ef8 goes on as for 18 and over.
FEWER_REJECTIONS: MANAGER_MANAGER::check_board_transfer_veto 0x696b10. The board's judgement of the fee against the
    player's value (0x800 and a cut of the board's confidence) is not made: the sale at 0x696f36, the purchase at
    0x6970e5, both to its own exit with 0 at 0x69722c. The physios' veto (0x2000), the squad size veto of a sale
    (0x200) and the test of a fee against the club's transfer budget (0x6970cf) stay.
WAGE_ASKED: contract_screens_build_basic_terms_tab 0x4e06e0 names the wage only to an interested player. 0x4e0f19,
    0x4e0f2e and 0x4e0f37 go on to the sentence of the wage (0x4e0f44). Not for contract type 1 (0x4e0f42), which
    the original leaves without the sentence.
HALF_SIGNING_FEES: STAFF_CONTRACT::set_to_desired_contract 0x85fc50 has the fee in this+8 at 0x86017e, where all its
    paths for the fee meet.
NO_NATION_BIAS: Finance::get_transfer_budget 0x598800. Germany's 5 more weeks of reserve (0x598b54), the cap of
    40,000,000 for a list of nations (0x5990ba), the 15,000,000 for Germany (0x599119) and the cuts of the budget by
    nation (0x59930d) are passed over. The forecasts of income by nation (0x598f00 on) stay: they follow the income.
FAR_FUTURE_TRANSFERS: player_setup_apply_line 0x7a3a10 refuses a FUTURE_TRANSFER after 2010 (0x7a4cb6).
JANUARY_CL: EUROPE_RULES::get_ineligibility_code 0x5832e0 gives code 8 without the registration mark 2 of the player
    (staff +0x6d at 0x5833e1).
SHORT_FA_APPEAL: DISPUTE::file_complaint 0x56a100 sets the hearing random(20) + 2 days ahead (0x56a319..0x56a323).
    The draw stays, the hearing is 2 days ahead."""

INSNS = {
    0x847EF8: ("jge 0x847f1f", "if (!cc_l(F) || rt_transfer_rule(5u)) goto L_847f1f;"),
    0x696F36: ("jle 0x69722c", "if (cc_le(F) || rt_transfer_rule(6u)) goto L_69722c;"),
    0x6970E5: ("jle 0x69722c", "if (cc_le(F) || rt_transfer_rule(6u)) goto L_69722c;"),
    0x4E0F19: ("je 0x4e0ff9", "if (cc_e(F) && !rt_wage_asked(R8(edi + 0x35u))) goto L_4e0ff9;"),
    0x4E0F2E: ("jne 0x4e0fa9", "if (!cc_e(F) && !rt_wage_asked(R8(edi + 0x35u))) goto L_4e0fa9;"),
    0x4E0F37: ("jge 0x4e0fa9", "if (!cc_l(F) && !rt_wage_asked(R8(edi + 0x35u))) goto L_4e0fa9;"),
    0x86017E: ("mov al, byte ptr [esi + 0x3d]",
               "W32(ebp + 8u, rt_signing_fee(R32(ebp + 8u))); eax = (eax & 0xffffff00u) | R8(esi + 0x3du);"),
    0x598B54: ("jne 0x598b58", "if (!cc_e(F) || rt_transfer_rule(9u)) goto L_598b58;"),
    0x5990BA: ("mov edx, dword ptr [0x9cf4a8]",
               "if (rt_transfer_rule(9u)) goto L_599109; edx = R32(0x9cf4a8u);"),
    0x599119: ("je 0x59916b", "if (cc_e(F) && !rt_transfer_rule(9u)) goto L_59916b;"),
    0x59930D: ("mov eax, dword ptr [eax]", "if (rt_transfer_rule(9u)) goto L_5994a8; eax = R32(eax);"),
    0x7A4CB6: ("jg 0x7a4d06", "if (!cc_le(F) && !rt_transfer_rule(10u)) goto L_7a4d06;"),
    0x5833E1: ("mov al, byte ptr [esi + 0x6d]",
               "eax = (eax & 0xffffff00u) | rt_euro_mark(esi, edi, R8(esi + 0x6du));"),
    0x56A323: ("add eax, 2", "eax = rt_hearing_days(eax + 2u);"),
}
