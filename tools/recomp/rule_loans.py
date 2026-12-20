"""The loan rule options (0.8.0 slice 27, GitHub issue 214; src/recomp_rt/win/rule_loans.c,
docs/research/2026-12-02-transfer-loan-rules-0.8.0.md). Each site is the original's when the rule option is off.

NON_EU_LOANS: staff_screens_handle_profile_action 0x888260 refuses the Loan action for a player who needs a work permit,
    with the permits he holds left out (TRANSFER_MANAGER::player_needs_work_permit 0x8c7560 with flag 1, 0x8893a1).
    The loan signs at once in handle_player_accepted_terms 0x8c2180 (0x8c2684), with no permit decision, so a loan
    player without a permit could never play. At 0x8c2689, when he needs one (0x8c7560 with flag 0), he gets one through update_work_permit_on_move 0x8c7e20, as
    move_player_to_club 0x8c9720 does (0x8ca82f) and as add_config_loan 0x8bf400 gives one to each loan of the file.
NO_EU_LOAN_RULE: also the same test for a player on loan at the club: is_player_available_for_match 0x45cbe0
    (0x45ccd9), get_player_status_code 0x4849f0 (0x484bf1), MATCH_MAN::pick_team 0x6dbc50 (0x6dcb37), the team selection
    0x725f70 (0x7263a4), and the AI's loan targets in the shortlists (bit 0 of entry +0x24): fill_shortlist_slot 0x83f3a0
    (0x83fdca; 0x83fde4 for NON_EU_LOANS too, as the next two), try_add_player_to_club_shortlist 0x842e10 (0x843250), club_wants_player 0x843800 (0x843a54).
MORE_LOANS: ENGLAND_RULES::can_loan_player 0x579d60 allows 5 loans in a season (0x579e58) and 2 at one time (0x579f16),
    IRELAND_RULES::can_loan_player 0x63c3d0 5 in a season (0x63c3ea), ITALY_RULES::can_loan_player 0x661770 4 at one time
    (0x6618a3). No other rule set has a number. The messages name the new number (after each call of 0x66f4e0).
NO_LOAN_4_MONTHS: ENGLAND_RULES::get_loan_period 0x579c70 gives a player of 24 or older, and every player up to 19 May,
    a loan of 4 months at most (0x579cb2, 0x579cbc); SCOTLAND_RULES::get_loan_period 0x7f6530 a player of 22 or older
    (0x7f6580). No other nation has the limit: the two months that the function gives are the first and last month that
    the loan may end in (try_loan_offer_for_player 0x842740), so the + 3 of Northern Ireland 0x793870 and Russia 0x7ec8e0
    is a least length, and 0x5a9a80, 0x90f1a0 and 0x8e8bd0 end at the season's end. The loan takes the original's other branch, the end of the season.
LOANS_IN_EUROPE: the players on loan at the club are kept on the European squad screen (squad_numbers_screen_build
    0x475520 at 0x4758e4) and in the AI's choice (SQUAD_MANAGER::select_euro_registered_players 0x85aae0 at 0x85ab9f), there only with the cup clause of the loan
    (+0x1c): without it 0x8e8a60 gives code 10. At the start of a loan (0x8c2689) a mark 4 of his own club becomes 0x10,
    as the original's 2, and a 1 becomes 0.
    CONTRACT_MANAGER::end_loan 0x4d07e0 at 0x4d0b33: a mark that the loan club gave ends with the loan."""

_PERMIT = "eax = rt_loan_permit({p}, {c}, eax); SETF(K_RES | SZ4, 0, 0, eax, 0);"


def _test(p, c):
    return _PERMIT.format(p=p, c=c)


def _ai(entry, label):
    return f"if (cc_e(F) || rt_ai_loan_type(R8({entry} + 0x24u))) goto L_{label};"


INSNS = {
    0x88939F: ("test eax, eax", "eax = rt_loan_offer_permit(eax); SETF(K_RES | SZ4, 0, 0, eax, 0);"),
    0x8C2689: ("cmp byte ptr [ebx + 0x6d], 2",
               "SYNC(); rt_loan_signed(ebx); RT_AFTER_CALL(); t0 = R8(ebx + 0x6du); "
               "SETF(K_SUB | SZ1, t0, 2u, (t0 - 2u) & 0xffu, 0);"),
    0x45CCD9: ("neg eax", "t0 = rt_loan_permit(esi, edi, eax); eax = 0u - t0; SETF(K_SUB | SZ4, 0, t0, eax, 0);"),
    0x484BF1: ("test eax, eax", _test("esi", "ebp")),
    0x6DCB37: ("test eax, eax", _test("esi", "R32(ebp + 0x2fu)")),
    0x7263A4: ("test eax, eax", _test("esi", "edi")),
    0x83FDCA: ("je 0x840a81",
               "if (cc_e(F) && !rt_ai_loan_permit(R8(R32(ebp + 8u) + 0x24u))) goto L_840a81;"),
    0x83FDE4: ("je 0x83fdfe", _ai("R32(ebp + 8u)", "83fdfe")),
    0x843250: ("je 0x843267", _ai("esi", "843267")),
    0x843A54: ("je 0x843a6b", _ai("ebp", "843a6b")),
    0x579E5C: ("jl 0x579e9c", "if ((int8_t)R8(ecx + eax) < (int32_t)rt_loan_limit(5u)) goto L_579e9c;"),
    0x579E7E: ("add esp, 0x14", "rt_loan_message(R32(esp), 5u); esp += 0x14u;"),
    0x579F18: ("jle 0x579f58", "if ((int8_t)eax < (int32_t)rt_loan_limit(2u)) goto L_579f58;"),
    0x579F3A: ("add esp, 0x14", "rt_loan_message(R32(esp), 2u); esp += 0x14u;"),
    0x63C3EE: ("jl 0x63c425", "if ((int8_t)R8(eax + edx) < (int32_t)rt_loan_limit(5u)) goto L_63c425;"),
    0x63C40D: ("add esp, 0x14", "rt_loan_message(R32(esp), 5u); esp += 0x14u;"),
    0x6618A5: ("jl 0x6618e2", "if ((int8_t)eax < (int32_t)rt_loan_limit(4u)) goto L_6618e2;"),
    0x6618C4: ("add esp, 0x14", "rt_loan_message(R32(esp), 4u); esp += 0x14u;"),
    0x579CB2: ("jle 0x579cf6", "if (cc_le(F) && !rt_loan_rule(23u)) goto L_579cf6;"),
    0x579CBC: ("jge 0x579cf6", "if (!cc_l(F) && !rt_loan_rule(23u)) goto L_579cf6;"),
    0x7F6580: ("jge 0x7f65aa", "if (!cc_l(F) && !rt_loan_rule(23u)) goto L_7f65aa;"),
    0x4758E4: ("jne 0x47590d", "if (!cc_e(F) && !rt_loan_rule(25u)) goto L_47590d;"),
    0x85AB9F: ("jne 0x85abe3", "if (!cc_e(F) && !rt_ai_loan_euro(eax)) goto L_85abe3;"),
    # The squad screen hides players on loan and of contract type 5 from a European list (0x4758c2). The Premier
    # League list on the same screen shows them: they need places (season_squads.c).
    0x4758C7: ("jne 0x475915", "if (!cc_e(F) || rt_squad_picking()) goto L_475915;"),
    0x4D0B33: ("cmp byte ptr [esi + 0x6d], 0x10",
               "rt_loan_end_mark(esi); t0 = R8(esi + 0x6du); SETF(K_SUB | SZ1, t0, 0x10u, (t0 - 0x10u) & 0xffu, 0);"),
}
