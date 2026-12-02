"""Sites of the rule options for new players, retirements and the new game (0.8.0 slices 10 and 28,
src/recomp_rt/win/regen_rules.c).

Each value is the original's when the option is off (docs/research/2026-12-02-regen-rules-0.8.0.md).
"""

# address: (constant in the original, C expression)
PATCHES = {
    0x7AD1BD: (0x32, "rt_regen_club_limit()"),      # cmp bl, 0x32: pick_best_club_for_player 0x7ad0e0
    0x7AD6AA: (0x32, "rt_regen_club_limit()"),      # cmp al, 0x32: pick_club_from_nation_list 0x7ad590
    0x7ABEA6: (0x15E, "rt_regen_older_limit()"),    # cmp eax, 0x15e: the older ages of 0x7abac0
    # The new game's birth dates, database_player_initialisation 0x535a80: ages that stay. Players 14 to 50 (10 to 60
    # with the option), staff who do not play 29 to 75 (16 to 90).
    0x53684B: (0xE, "rt_any_age(0xeu, 10u)"),
    0x536850: (0x32, "rt_any_age(0x32u, 60u)"),
    0x537C71: (0x1D, "rt_any_age(0x1du, 16u)"),
    0x537C75: (0x4B, "rt_any_age(0x4bu, 90u)"),
    # Staff who do not play retire over 55 + rand(10) without a club, 61 + rand(5) with one (add al, imm), in
    # player_regen_check_retirement 0x7a7310 and the new game's check 0x7a79c0.
    0x7A73FF: (0x37, "rt_manager_retires(0x37u, 65u)"),
    0x7A743E: (0x3D, "rt_manager_retires(0x3du, 70u)"),
    0x7A7AB5: (0x37, "rt_manager_retires(0x37u, 65u)"),
    0x7A7AF3: (0x3D, "rt_manager_retires(0x3du, 70u)"),
    # The joint squad of a club and its B team at a new game, 0x541e60 (cmp bl, 0x30).
    0x541F06: (0x30, "rt_b_team_squad()"),
    0x541F14: (0x30, "rt_b_team_squad()"),
}

INSNS = {
    # The ages of 0x7abac0: the league flags and the start players of the nation whose ages the player gets.
    0x7ABE92: ("mov cl, byte ptr [eax + 0x11c]",
               "eax = rt_regen_age_nation(eax); ecx = (ecx & 0xffffff00u) | R8(eax + 0x11cu);"),
    # The made-up players of a new game, database_trim_staff_tables 0x524d70: the kept staff, players and preferences
    # are at esp + 0x20, 0x58 and 0x50.
    0x525F91: ("mov ebx, eax", "ebx = rt_new_game_regens(eax, R32(esp + 0x20u), R32(esp + 0x58u), R32(esp + 0x50u));"),
    # A complaint about training in a new position, TRAINING_MANAGER::update_player_training 0x8b1750.
    0x8B20B7: ("jge 0x8b2165", "if (!cc_l(F) || rt_no_position_complaints()) goto L_8b2165;"),
}
