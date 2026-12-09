"""Inflation (0.8.0 slice 13, GitHub issue 65; src/recomp_rt/win/inflation.c and inflation_frame.c): the money
constants of the original that no wrap covers. Each site reads its constant through rt_infl_fee (transfer factor),
rt_infl_wage or rt_infl_income (club factor). With the rule option off they give the constant of the original.
docs/research/2026-12-02-inflation-0.8.0.md says what each site is."""
import re

REGS = ("eax", "ecx", "edx", "ebx", "ebp", "esi", "edi", "esp")


def _address(text):
    """The C of a memory operand, "[esp + 0x2c]"."""
    terms = re.split(r"\s*([+-])\s*", text)
    out, sign = [], "+"
    for t in terms:
        if t in ("+", "-"):
            sign = t
            continue
        assert t in REGS or re.fullmatch(r"0x[0-9a-f]+|\d+", t), text
        out.append((" %s " % sign if out else "") + (t if t in REGS else t + "u"))
    return "(uint32_t)(%s)" % "".join(out)


def _scaled(text, factor):
    """The C code of one instruction with its money constant scaled."""
    call = "rt_infl_" + factor
    m = re.fullmatch(r"(cmp|sub|add|mov) (\w+|dword ptr \[([^]]+)\]), (0x[0-9a-f]+)", text)
    if m:
        op, operand, mem, value = m.groups()
        value = "%s(%su)" % (call, value)
        if op == "mov":
            return "W32(%s, %s);" % (_address(mem), value) if mem else "%s = %s;" % (operand, value)
        kind, sign = ("K_ADD", "+") if op == "add" else ("K_SUB", "-")
        code = "t0 = %s; t1 = %s; t2 = t0 %s t1; SETF(%s | SZ4, t0, t1, t2, 0);" % (
            "R32(%s)" % _address(mem) if mem else operand, value, sign, kind)
        return code if op == "cmp" else code + " %s = t2;" % operand
    m = re.fullmatch(r"push (0x[0-9a-f]+)", text)
    if m:
        return "t0 = %s(%su); esp -= 4; W32(esp, t0);" % (call, m[1])
    m = re.fullmatch(r"lea (\w+), \[(\w+) - (0x[0-9a-f]+)\]", text)
    if m:
        return "%s = %s - %s(%su);" % (m[1], m[2], call, m[3])
    m = re.fullmatch(r"(fadd|fsub|fld|fcom) (qword|dword) ptr \[(0x[0-9a-f]+)\]", text)
    assert m, text
    value = "%s_d(%s(M, %su))" % (call, "rdf64" if m[2] == "qword" else "rdf32", m[3])
    return {"fadd": "ST(0) = ST(0) + %s;", "fsub": "ST(0) = ST(0) - %s;", "fld": "fpush(%s);",
            "fcom": "fcompare(ST(0), %s);"}[m[1]] % value


_SITES = {
    "fee": {
        # AI bids and replies: build_bid 0x8e5d60, try_add_player_to_club_shortlist 0x842e10, predict_selling_club
        # 0x84af00, ai_respond_to_bid 0x8c8090, review_ai_club_bid 0x8c0810, selling_club_must_accept 0x8cd240.
        0x8E64FE: "lea ecx, [edi - 0x16e360]",
        0x8E6709: "push 0xf4240",
        0x8E6A11: "cmp edi, 0x186a0",
        0x843131: "sub eax, 0x16e360",
        0x84B113: "lea eax, [esi - 0x16e360]",
        0x8C86A4: "cmp eax, 0x1e8480",
        0x8C86C0: "cmp ecx, 0x186a0",
        0x8C0D91: "cmp eax, 0x7a120",
        0x8C0DAE: "cmp eax, 0x2625a0",
        0x8C0DB5: "fsub dword ptr [0x96b000]",
        0x8C0DBD: "fadd qword ptr [0x96aff8]",
        0x8C0DC5: "fsub dword ptr [0x96aff0]",
        0x8C0DD1: "fadd qword ptr [0x968e90]",
        0x8C0DF5: "cmp edx, 0x10b0760",
        0x8C0E1E: "cmp edx, 0x3d090",
        0x8CD3BA: "cmp ecx, 0x4e20",
        0x8CD3C2: "mov ecx, 0x4e20",
        0x8CD3D2: "cmp eax, 0xc350",
        # fill_shortlist_slot 0x83f3a0: the least sum of a slot.
        0x8403E1: "fld qword ptr [0x96a650]",
        0x8403F0: "fld qword ptr [0x96a650]",
        0x840432: "fld qword ptr [0x96a650]",
        0x840443: "fld qword ptr [0x96a650]",
        0x840CD2: "cmp dword ptr [esi + 7], 0xc350",
        # The daily update 0x5ce2d0: the same value ladder as 0x8c0810, and the 250,000 of an asking price.
        0x5D0F72: "cmp edi, 0x7a120",
        0x5D0F8A: "cmp edi, 0x2625a0",
        0x5D0F92: "fsub dword ptr [0x96b000]",
        0x5D0F9A: "fadd qword ptr [0x96aff8]",
        0x5D0FA2: "fsub dword ptr [0x96aff0]",
        0x5D0FAE: "fadd qword ptr [0x968e90]",
        0x5D1090: "cmp eax, 0x3d090",
        0x5D10B7: "cmp eax, 0x3d090",
        # The board: check_board_transfer_veto 0x696b10, assess_transfer_deal 0x696570, judge_player_release 0x697240.
        0x696DC8: "cmp eax, 0x249f0",
        0x696DD5: "mov dword ptr [esp + 0x2c], 0x249f0",
        0x696DEE: "cmp eax, 0x1e8480",
        0x696DF5: "mov dword ptr [esp + 0x2c], 0x1e8480",
        0x696F9A: "cmp ebx, 0x4c4b40",
        0x69717B: "fadd qword ptr [0x96d1f8]",
        0x697195: "fadd qword ptr [0x96d1f0]",
        0x69719D: "fadd qword ptr [0x968ea0]",
        0x6966A2: "cmp ebx, 0x3d090",
        0x696830: "cmp edi, 0x3d090",
        0x6972C2: "cmp eax, 0x2625a0",
        # contract_manager_offer_contract 0x4cda70: the least release clause.
        0x4CDCA5: "cmp eax, 0x4c4b40",
        0x4CDCAC: "add eax, 0xffb3b4c0",
        0x4CDCBF: "fadd qword ptr [0x968e28]",
        0x4CDCCC: "cmp eax, 0xf4240",
        0x4CDCD3: "add eax, 0xfff0bdc0",
        0x4CDCE6: "fadd qword ptr [0x968e20]",
        0x4CDCF3: "cmp eax, 0xc350",
        0x4CDCFA: "add eax, 0xffff3cb0",
        0x4CDD0D: "fadd qword ptr [0x9688f0]",
        0x4CDD1A: "cmp dword ptr [esp + 0x59], 0x186a0",
        0x4CDD24: "mov edi, 0x186a0",
        0x4CDD2F: "mov eax, 0xc350",
        0x4CDD5A: "mov eax, 0xc350",
        # calc_contract_value 0x866830: the release clause steps.
        0x866BDC: "mov ebx, 0xf4240",
        0x866BE1: "mov edx, 0x4c4b40",
        0x866C29: "cmp ecx, 0x7270e0",
        0x866C31: "cmp eax, 0x7270e0",
        # weekly_board_confidence_update 0x697c40: the sums spent on players that the board talks about.
        0x6985D7: "push 0x4c4b40",
        0x6985E5: "add eax, 0x2625a0",
        0x6985F5: "push 0x4c4b40",
        0x698601: "add eax, 0x7270e0",
        0x698662: "push 0x989680",
        0x69866C: "add eax, 0xe4e1c0",
        # Media::adjust_board_confidence 0x7386f0 and collect_offer_news_recipients 0x8d1130.
        0x738CD0: "cmp eax, 0x44aa20",
        0x8D1648: "cmp dword ptr [edx + 0x1b], 0xf4240",
        # The highest fee of the bid screen (100,000,000) and the highest price of the transfer status screen.
        0x8EA5F6: "cmp dword ptr [edi + 0x1b], 0x5f5e100",
        0x8EB051: "cmp eax, 0x5f5e100",
        0x8EB471: "cmp eax, 0x5f5e100",
        0x8ED0AD: "cmp eax, 0x5f5e100",
        0x8EE14D: "cmp eax, 0x5f5e100",
        0x8EE74A: "cmp eax, 0x5f5e100",
        0x8F7B92: "cmp edi, 0x1c9c380",
        0x8F7D40: "cmp edi, 0x1c9c380",
        # Signing-on fees on the Offer Contract screens: 5,000,000 and 3,000,000.
        0x4DE3B3: "cmp eax, 0x4c4b40",
        0x4DE3BA: "mov eax, 0x4c4b40",
        0x4DE826: "cmp eax, 0x4c4b40",
        0x4DE82D: "mov eax, 0x4c4b40",
        0x4E1E48: "cmp eax, 0x2dc6c0",
        0x4E1E4F: "mov eax, 0x2dc6c0",
    },
    "pay": {
        # transfer_manager_calc_compensation_fee 0x8d0780: 1,000 to 1,000,000, of a wage.
        0x8D082D: "cmp eax, 0x3e8",
        0x8D0834: "mov eax, 0x3e8",
        0x8D083E: "cmp eax, 0xf4240",
        0x8D0849: "mov eax, 0xf4240",
    },
    "wage": {
        # create_initial_shortlists 0x83a1b0: bounds of a wage.
        0x83A4AB: "fcom qword ptr [0x9688d0]",
        0x83A4BC: "fsub qword ptr [0x9688d0]",
        0x83A4C8: "fadd qword ptr [0x9688d0]",
        0x83A632: "fcom qword ptr [0x968888]",
        0x83A63F: "fsub qword ptr [0x968888]",
        0x83A64B: "fadd qword ptr [0x968888]",
    },
    "income": {
        # can_club_scout_nation 0x7f9190 and the board's reply news 0x6a9350: a balance of 1,000,000.
        0x7F9241: "cmp dword ptr [eax], 0xf4240",
        0x6A941F: "cmp dword ptr [edi], 0xf4240",
        # FinanceTable::daily_update 0x59b9c0: the balance bounds of a club with no division or in an unloaded nation.
        0x59C00A: "cmp eax, 0xffddaaf0",
        0x59C01F: "mov dword ptr [esi], 0x2ab98",
        0x59C02A: "mov dword ptr [esi], 0xffddaaf0",
        0x59C042: "cmp eax, 0x225510",
        0x59C05B: "mov dword ptr [esi], 0xfffd5468",
        0x59C069: "mov dword ptr [esi], 0x225510",
        0x59C07A: "cmp eax, 0xffffd8f0",
        0x59C081: "mov dword ptr [esi], 0xffffd8f0",
        0x59C095: "cmp eax, 0x9c4",
        0x59C09C: "mov dword ptr [esi], 0x9c4",
        0x59C0BA: "cmp eax, 0xfffc2f70",
        0x59C0C1: "mov dword ptr [esi], 0xfffc2f70",
        0x59C0D2: "cmp eax, 0x3d090",
        0x59C0D9: "mov dword ptr [esi], 0x3d090",
        0x59C0E7: "cmp eax, 0xffff9e58",
        0x59C0EE: "mov dword ptr [esi], 0xffff9e58",
        0x59C0FF: "cmp eax, 0x61a8",
        0x59C106: "mov dword ptr [esi], 0x61a8",
        # Finance::init_for_club 0x5961d0: the 250,000 of a South Korean club's first balance.
        0x596556: "fcom qword ptr [0x9688e0]",
        0x596563: "fsub qword ptr [0x9688e0]",
        0x59656F: "fadd qword ptr [0x9688e0]",
        # MANAGER_MANAGER::handle_fa_request 0x6a9e60: the fine of 25,000.
        0x6AA02A: "push 0x61a8",
    },
}


def _before(text, reg, code):
    """The sum in reg scaled just before an instruction that does not set it."""
    return text, "%s = rt_infl_income(%s); %s" % (reg, reg, code)


INSNS = {a: (t, _scaled(t, factor)) for factor, sites in _SITES.items() for a, t in sites.items()}
INSNS.update({
    # The month end of 0x59b9c0: each sum in eax just before it goes into the balance and the slots.
    0x59C40B: _before("mov edx, dword ptr [ebp + 0x12c]", "eax", "edx = R32(ebp + 0x12cu);"),    # heating
    0x59C48D: _before("mov edx, dword ptr [ebp + 0x8c]", "eax", "edx = R32(ebp + 0x8cu);"),      # training ground
    0x59C4E9: _before("mov edx, dword ptr [ebp + 0x140]", "eax", "edx = R32(ebp + 0x140u);"),    # gate, not simulated
    0x59C588: _before("cdq", "eax", "edx = (uint32_t)((int32_t)eax >> 31);"),                    # debt interest steps
    0x59C5C2: _before("cdq", "eax", "edx = (uint32_t)((int32_t)eax >> 31);"),
    0x59C70D: _before("mov edx, dword ptr [ebp + 0x80]", "eax", "edx = R32(ebp + 0x80u);"),      # other costs
    0x59C7EE: _before("mov ecx, dword ptr [ebp + 0xa4]", "eax", "ecx = R32(ebp + 0xa4u);"),      # other income
    0x59C893: _before("mov edx, dword ptr [ebp + 0x154]", "eax", "edx = R32(ebp + 0x154u);"),    # PLC income
    0x59CBC9: _before("mov esi, dword ptr [ebp + 0x8c]", "eax", "esi = R32(ebp + 0x8cu);"),      # ground maintenance
    # Finance::init_for_club 0x5961d0: the first balance from the reputation table 0x9c8290. A balance from the
    # database's club cash jumps over this place (0x5962f3 and 0x5963b5 to 0x596582).
    0x596509: ("fld qword ptr [esp + 0x10]",
               "wrf64(M, (uint32_t)(esp + 0x10u), rt_infl_income_d(rdf64(M, (uint32_t)(esp + 0x10u)))); "
               "fpush(rdf64(M, (uint32_t)(esp + 0x10u)));"),
    # The same function: a first balance from the database cash +0x65 (0x5962f3, and 0x59635e for Rushden, 0x9c877c):
    # the cash plus a random tenth of it. Every season database holds its cash at the level of 2001
    # (docs/research/2026-12-08-inflation-start-level.md), so it goes to the club income level of the start season,
    # as the table balance does (issue 240). The choice between cash and table (cash above 1.5 x reputation squared,
    # 0x5962e0) and the random numbers stay as they are.
    0x59633C: ("fadd qword ptr [esp + 0x10]",
               "ST(0) = rt_infl_income_d(ST(0) + rdf64(M, (uint32_t)(esp + 0x10u)));"),
    0x5963B1: ("fadd qword ptr [esp + 0x10]",
               "ST(0) = rt_infl_income_d(ST(0) + rdf64(M, (uint32_t)(esp + 0x10u)));"),
    # Finance::update_wage_bill 0x598370: the wages of a squad under 15 players, and the running cost.
    0x5985B1: ("add dword ptr [esi + 0xc], ecx", "W32(esi + 0xcu, R32(esi + 0xcu) + rt_infl_pay(ecx));"),
    0x598687: ("fiadd dword ptr [esi + 0xc]",
               "ST(0) = rt_infl_wage_d(ST(0)) + (double)(int32_t)R32(esi + 0xcu);"),
    # Finance::get_transfer_budget 0x598800: the pending fees and signing-on fees come from lists of their own.
    0x598946: ("mov eax, dword ptr [esi + edx + 0x14]", "eax = rt_infl_pending(R32(esi + edx + 0x14u));"),
    0x5989D3: ("mov eax, dword ptr [esi + edx + 0x14]", "eax = rt_infl_pending(R32(esi + edx + 0x14u));"),
    0x598ACB: ("mov ecx, dword ptr [esi + 8]", "ecx = rt_infl_pending(R32(esi + 8u));"),
    # Comp_Stats::record_match_result 0x49f570: the fines for cards (the same sum goes to the news).
    0x4A07B9: _before("push ebx", "ebx", "t0 = ebx; esp -= 4; W32(esp, t0);"),
    0x4A07E0: _before("push ebx", "ebx", "t0 = ebx; esp -= 4; W32(esp, t0);"),
    0x4A0809: _before("push ebx", "ebx", "t0 = ebx; esp -= 4; W32(esp, t0);"),
    0x4A0874: _before("push ebx", "ebx", "t0 = ebx; esp -= 4; W32(esp, t0);"),
    # move_player_to_club 0x8c9720: the fee against 2,500,000 and (750 + attributes) x reputation (0x8c9a0f).
    0x8C99EB: ("mov ecx, dword ptr [edi + 0x1b]", "ecx = rt_infl_fee_2001(R32(edi + 0x1bu));"),
    # The same function: the reputation that a club gains is a share of the value (0x8ca338 to 0x8ca372).
    0x8CA293: ("mov ebx, eax", "ebx = rt_infl_fee_2001(eax);"),
    # fill_shortlist_slot 0x83f3a0: the pay left of a person against (reputation + 500) x 10.
    0x83FC4C: ("shl eax, 1", "eax = rt_infl_pay(eax << 1);"),
    # set_season_expectations 0x6a3770: the budget against reputation x 250.
    0x6A3BA2: _before("cdq", "eax", "edx = (uint32_t)((int32_t)eax >> 31);"),
    # add_config_future_transfer 0x8bf060.
    0x8BF24A: ("lea eax, [esi + 0x3d090]", "eax = esi + rt_infl_fee(0x3d090u);"),
    # Days x weekly wage in 32 bits: compensation 0x8d0780, pay-off 0x8c1af0, shortlist 0x83f3a0, release dialog 0x8f8670.
    0x8D0819: ("imul ecx, dword ptr [esi + 0xc]", "ecx = rt_infl_days_pay(ecx, R32(esi + 0xcu));"),
    0x8D08AE: ("imul ecx, dword ptr [esi + 0xc]", "ecx = rt_infl_days_pay(ecx, R32(esi + 0xcu));"),
    0x8C1CE3: ("imul ecx, dword ptr [edi + 0xc]", "ecx = rt_infl_days_pay(ecx, R32(edi + 0xcu));"),
    0x83FC13: ("imul ecx, dword ptr [edi + 0xc]", "ecx = rt_infl_days_pay(ecx, R32(edi + 0xcu));"),
    0x8F87EC: ("imul ecx, edx", "ecx = rt_infl_days_pay(ecx, edx);"),
    # Club_Records::offer_breaks_fee_record 0x4486c0: rep x 25 + 250,000, doubled.
    0x448708: ("lea edx, [eax + ecx*8 + 0x2710]", "edx = rt_infl_fee(eax + ecx * 8u + 0x2710u);"),
})
