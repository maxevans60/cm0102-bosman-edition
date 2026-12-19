/* Man of the match for the winning side (issue 280; rule option motm_winning_side, off).
 *
 * pick_man_of_the_match 0x6d0f80, thiscall (match engine), takes every player of both sides who took part
 * (record +0x19 negative and +0x20 of -1: did not play) and keeps the one with a higher score whose rating is not
 * lower than that of the best so far. The score (0x6d0fd8..0x6d1029) is the rating points (+0x35, the rating
 * times 1000) + 125 * (2 * [+0xc] + [+0x10]) + 50 * [+3] + 35 * [+6]. It stores the person id in
 * [engine + 0x477a].
 * With the rule option on and a winner, the same choice is made for each side apart. The loser gets the award only
 * with a rating 1.0 above the winner's man. The goals are the bytes +0xf5bd and +0xf5f3 (get_goal_margin
 * 0x6ce368). */
#include "win.h"
#include "rules.h"

#define PLAYERS 0x4796u
#define SIDE_BYTES 0x22d8u
#define PLAYER_BYTES 0x1beu
#define MOTM 0x477au
#define FIXTURE 0x4792u
#define HOME_GOALS 0xf5bdu
#define AWAY_GOALS 0xf5f3u

typedef struct {
    uint32_t player;
    int16_t score, rating;
    int points;
} Best;

static Best best_of(uint32_t engine, int side)
{
    Best best = {0, 0, 0, 0};
    int count = (int8_t)((g_mem[rd32(g_mem, engine + FIXTURE) + 0x4d] & 0xf) + 11);
    for (int k = 0; k < count; k++) {
        uint32_t p = engine + PLAYERS + (uint32_t)side * SIDE_BYTES + (uint32_t)k * PLAYER_BYTES;
        if ((int8_t)g_mem[p + 0x19] < 0 && (int8_t)g_mem[p + 0x20] == -1) continue;
        int points = (int16_t)rd16(g_mem, p + 0x35);
        int goals = 2 * g_mem[p + 0xc] + g_mem[p + 0x10];
        int16_t score = (int16_t)(points + 125 * goals + 50 * g_mem[p + 3] + 35 * g_mem[p + 6]);
        int16_t rating = (int16_t)(points * 0.001);
        if (!best.player || (score > best.score && rating >= best.rating))
            best = (Best){p, score, rating, points};
    }
    return best;
}

void o_006d0f80(void);
RT_WRAP(006d0f80, pick_man_of_the_match)
{
    uint32_t engine = cpu.ecx;
    o_006d0f80();
    if (rt_unwinding || !rule_on(RULE_MOTM_WINNERS)) return;
    int home = (int8_t)g_mem[engine + HOME_GOALS], away = (int8_t)g_mem[engine + AWAY_GOALS];
    if (home == away) return;
    Best win = best_of(engine, home > away ? 0 : 1), lose = best_of(engine, home > away ? 1 : 0);
    if (!win.player) return;
    uint32_t p = lose.player && lose.points - win.points >= 1000 ? lose.player : win.player;
    wr32(g_mem, engine + MOTM, rd32(g_mem, rd32(g_mem, p + 0x69)));
}
