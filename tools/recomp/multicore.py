"""The sites of the simulated matches on several cores (src/recomp_rt/win/match_par.c). Off (no match seeds), each site does
what the original's instruction does."""

INSNS = {
    # SimulatedStats::play_daily_matches 0x84be20: a pair's fixture (edx) is ready. In the seed mode of match_par.c the
    # match waits for the end of the function, and the loop goes on to the next pair (0x84c498..0x84c4a2).
    0x84C339: ("call 0x90d2f0",
               "if (rt_sim_match(edx)) { esp += 12u; W32(esp + 0x14u, R32(esp + 0x14u) + 2u); edi += 8u; goto L_84c4a6; } "
               "esp -= 4; W32(esp, 0x84c33eu); SYNC(); f_0090d2f0(); LOAD(); RT_AFTER_CALL();"),
    0x84C4E3: ("mov ecx, dword ptr [esp + 0x2f0]", "SYNC(); rt_sim_play(); ecx = R32(esp + 0x2f0u);"),
}
