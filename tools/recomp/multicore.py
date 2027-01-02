"""The sites of the game day on several cores: the transfer market (src/recomp_rt/win/market_par.c, market_clubs.c,
inflation.c) and the simulated matches (match_par.c). Off (no RECOMP_MARKET_THREADS, no match seeds), each site does what
the original's instruction does."""

INSNS = {
    # try_add_player_to_club_shortlist 0x842e10: esi = the club's slots; a market worker takes a copy.
    0x84305D: ("mov esi, dword ptr [esi]", "esi = rt_market_slots(R32(esi));"),
    # TRANSFER_MANAGER::can_club_bid_for_player 0x8ce990 walks a list with the cursor in its head; a market worker takes a
    # copy of the head.
    0x8CEAB3: ("lea esi, [edi + 0x92c]", "esi = rt_list_head(edi + 0x92cu);"),
    # The two getters of a contract (0x4cf5a0, 0x4cf5f0), at their ends: the copy, while a worker's frame holds one.
    0x4CF5DD: ("add eax, edx", "eax = rt_held(eax + edx);"),
    0x4CF64B: ("mov eax, edi", "eax = rt_held(edi);"),
    0x4CF685: ("mov eax, edi", "eax = rt_held(edi);"),
    0x4CF69D: ("mov eax, esi", "eax = rt_held(esi);"),
    0x4CF6AF: ("mov eax, esi", "eax = rt_held(esi);"),
    0x4D0C59: ("mov eax, dword ptr [eax + 0xc]", "eax = rt_held_wage(eax);"),   # the wage of a player's contract
    # The asking price 0x4d1600: a player's value, which a market worker holds in a copy.
    0x4D16DD: ("mov eax, dword ptr [esi + 0x52]", "eax = rt_held32(esi + 0x52u);"),
    0x4D24F3: ("fild dword ptr [esi + 0x52]", "fpush((double)(int32_t)rt_held32(esi + 0x52u));"),
    0x4D255A: ("fild dword ptr [esi + 0x52]", "fpush((double)(int32_t)rt_held32(esi + 0x52u));"),
    # SimulatedStats::play_daily_matches 0x84be20: a pair's fixture (edx) is ready. In the seed mode of match_par.c the
    # match waits for the end of the function, and the loop goes on to the next pair (0x84c498..0x84c4a2).
    0x84C339: ("call 0x90d2f0",
               "if (rt_sim_match(edx)) { esp += 12u; W32(esp + 0x14u, R32(esp + 0x14u) + 2u); edi += 8u; goto L_84c4a6; } "
               "esp -= 4; W32(esp, 0x84c33eu); SYNC(); f_0090d2f0(); LOAD(); RT_AFTER_CALL();"),
    0x84C4E3: ("mov ecx, dword ptr [esp + 0x2f0]", "SYNC(); rt_sim_play(); ecx = R32(esp + 0x2f0u);"),
}
