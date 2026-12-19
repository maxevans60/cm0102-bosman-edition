"""The last scout rating (0.8.0 slice 21, issue 74; src/recomp_rt/win/scout_rating.c, option scout_rating).

PLAYER_SEARCH::report_on_player 0x7b62a0 at 0x7b69d5: edi the search, ebp the player, [esp+0x6d] and [esp+0x6e] the
ability and potential stars, [esp+0x300] the kind of report. The profile 0x870700 at 0x874ff7: ebx the staff record, the
Born line is in the text buffer 0xde1f64. The same place gets current and potential ability first (0.8.4 issue 231,
src/recomp_rt/win/ability.c, option show_ability)."""

INSNS = {
    0x7B69D5: ("mov dword ptr [esp + 0x14], 0",
               "W32(esp + 0x14u, 0u); "
               "rt_scout_rating(edi, ebp, R8(esp + 0x6du), R8(esp + 0x6eu), R8(esp + 0x300u));"),
    0x875463: ("add esp, 0x10", "esp += 0x10u; SYNC(); rt_profile_fit(ebx); RT_AFTER_CALL();"),
    0x7AF3F0: ("mov eax, dword ptr [edi + 0x1fa]", "eax = rt_finding_filtering() ? 0u : R32(edi + 0x1fau);"),
    0x874FF7: ("lea ecx, [esp + 0x3c]", "rt_profile_ability(ebx); rt_profile_born(ebx); ecx = esp + 0x3cu;"),
}
