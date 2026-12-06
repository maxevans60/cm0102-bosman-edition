"""The rule options "More real fitness" and "Handling and reflexes less linked" (0.8.0 slice 29;
src/recomp_rt/win/fitness_keepers.c). The doc is docs/research/2026-12-02-fitness-keepers-0.8.0.md.

Fitness. Injury::update_player_fitness 0x62c680 asks key_nation_club_in_season 0x669bd0 (0x62c976) and keeps the
answer in 0xb63d30. Out of season (0x62c9ab not taken) the player's days count as days without training: they lower
the fitness and condition, and the days before the next season bring them back. With the option on a club is always
in season here, so the player recovers at the normal rate (0x62cb35). The test of the kept answer is the hook, because
the answer is kept for a club and a day and another game's answer could still be there. Injury::init_squad_fitness
0x62a920 takes up to 40 steps of condition from a club out of season at the start of the game (0x62a9a1..0x62a9d4);
with the option on it takes the path of a club in season (0x62a9d6). The other callers of 0x669bd0 (contracts,
transfers, injuries) keep the original's answer.

Goalkeepers. 0x538bc0 and 0x538ec0 end with a step for goalkeepers: each takes half the sum of Handling (+0x2a) and
Reflexes (+0x3a) from both, so one is always the negative of the other (0x538e7d..0x538e97, 0x539406..0x53941b).
With the option on neither step acts: 0x538e7b skips it, and at 0x539417 the half sum is 0 (the flags of the sar are
not read: 0x539419 sets them).
"""

INSNS = {
    # Also the close-season fix (issue 225, original_faults.py group close_season, win/close_season.c).
    0x62C9AB: ("je 0x62cb35", "if (cc_e(F) || rt_fitness_fix() || rt_close_season_fitness()) goto L_62cb35;"),
    0x62A9A1: ("jne 0x62a9d6", "if (!cc_e(F) || rt_fitness_fix()) goto L_62a9d6;"),
    0x538E7B: ("jl 0x538e9a", "if (cc_l(F) || rt_keepers_fix()) goto L_538e9a;"),
    0x539417: ("sar eax, 1", "eax = rt_keepers_fix() ? 0u : (uint32_t)((int32_t)eax >> 1);"),
}
