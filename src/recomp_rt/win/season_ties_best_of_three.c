/* Best-of-three ties, the game part (season_best_of_three.h).
 *
 * The original plays a level two-leg tie with no penalties in its second leg again: the tie code 0x51f2f0 returns 4,
 * and process_fixture makes a third match from the second leg's fixture (0x51ac80) with the round's +0x11 flags. A
 * best-of-three round uses that: its second leg has no extra time, penalties or away goals. The one case where real life
 * differs is one win each with a level or unlevel aggregate, so the four leg scores of the tie (+0x14, +0x15, +0x1e,
 * +0x1f) are set to 0 around the call and put back after it. A win and a draw, or two wins, keep the aggregate, which
 * gives the same club.
 *
 * The third match copies the second leg with its sides swapped, unless the fixture's flag 0x2000 is set (0x51ad97), so
 * the flag is set on the played second leg when that leg's home side hosts the third match. That also puts the third
 * match 4 days after the second leg, not 7 (0x51acb8). */
#include "win.h"
#include "season_best_of_three.h"
#include "season_europe_po.h"
#include "season_ned_playoff.h"

#include <stdio.h>

#define TIE_LEG 0x33u                   /* u8: 1 after the first leg (0x51f30d) */
#define FIXTURE_ROUND 0x34u             /* s16 */
#define FIXTURE_FLAGS 0x38u             /* u16 */
#define KEEP_SIDES 0x2000u

static const uint32_t score_at[4] = {0x14, 0x15, 0x1e, 0x1f};

int season_best_of_three_before(uint32_t cup, uint32_t tie, uint32_t fixture, SeasonBestOfThree *saved)
{
    saved->tie = 0;
    if (tie < 0x10000u || fixture < 0x10000u || g_mem[tie + TIE_LEG] != 1) return 0;
    int round = (int16_t)rd16(g_mem, fixture + FIXTURE_ROUND);
    if (!season_ned_playoff_best_of_three(cup, round) && !season_europe_po_best_of_three(cup)) return 0;
    for (int i = 0; i < 4; i++) saved->score[i] = g_mem[tie + score_at[i]];
    int h2 = (int8_t)saved->score[0], a2 = (int8_t)saved->score[1];
    int h1 = (int8_t)saved->score[2], a1 = (int8_t)saved->score[3];
    int host;
    if (!season_best_of_three_third(h2, a2, h1, a1, &host)) return 0;
    saved->tie = tie;
    for (int i = 0; i < 4; i++) g_mem[tie + score_at[i]] = 0;
    if (host == 0) wr16(g_mem, fixture + FIXTURE_FLAGS, rd16(g_mem, fixture + FIXTURE_FLAGS) | KEEP_SIDES);
    fprintf(stderr, "recomp: best of three\tthird match\tfirst leg %d:%d\tsecond leg %d:%d\thost: the second leg's %s "
                    "side\n", h1, a1, h2, a2, host ? "away" : "home");
    return 1;
}

void season_best_of_three_after(const SeasonBestOfThree *saved)
{
    for (int i = 0; saved->tie && i < 4; i++) g_mem[saved->tie + score_at[i]] = saved->score[i];
}
