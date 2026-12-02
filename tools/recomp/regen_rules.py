"""Constants of PLAYER_REGEN for the rule option RULE_REGEN_FIXES (0.8.0 slice 10, src/recomp_rt/win/regen_rules.c).

Each value is the original's when the option is off (docs/research/2026-12-02-regen-rules-0.8.0.md).
"""

# address: (constant in the original, C expression)
PATCHES = {
    0x7AD1BD: (0x32, "rt_regen_club_limit()"),      # cmp bl, 0x32: pick_best_club_for_player 0x7ad0e0
    0x7AD6AA: (0x32, "rt_regen_club_limit()"),      # cmp al, 0x32: pick_club_from_nation_list 0x7ad590
    0x7ABEA6: (0x15E, "rt_regen_older_limit()"),    # cmp eax, 0x15e: the older ages of 0x7abac0
}
INSNS = {}
