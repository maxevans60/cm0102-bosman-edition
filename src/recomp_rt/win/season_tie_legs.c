/* The two legs of a qualifying tie (item 207 of 0.6.2). */
#include "season_tie_legs.h"

/* 1 when b is SEASON_TIE_GAP_MIN to SEASON_TIE_GAP_MAX days after a and every day from a to b is a FIFA day. */
static int pair_in_window(long a, long b, SeasonStageFifa fifa, void *ctx)
{
    if (b - a < SEASON_TIE_GAP_MIN || b - a > SEASON_TIE_GAP_MAX) return 0;
    for (long z = a; z <= b; z++)
        if (!fifa(z, ctx)) return 0;
    return 1;
}

/* The second leg for a first leg on day a: its own day leg2 when the pair is in one window, else the earliest day
 * that is, no later than last; 0 when none. */
static long second_leg(long a, long leg2, long last, SeasonStageFifa fifa, void *ctx)
{
    if (leg2 <= last && pair_in_window(a, leg2, fifa, ctx)) return leg2;
    for (long b = a + SEASON_TIE_GAP_MIN; b <= a + SEASON_TIE_GAP_MAX && b <= last; b++)
        if (pair_in_window(a, b, fifa, ctx)) return b;
    return 0;
}

int season_tie_legs(long leg1, long leg2, long first, long draw, SeasonStageFifa fifa, SeasonTieFree free_fn,
                    void *ctx, long *out1, long *out2)
{
    *out1 = leg1, *out2 = leg2;
    if (leg2 <= leg1 || leg2 - leg1 > SEASON_STAGE_SPAN) return -1;
    if (leg1 >= first && pair_in_window(leg1, leg2, fifa, ctx)) return 0;
    long last = leg2;
    if (fifa(leg2, ctx))
        while (last < leg2 + SEASON_TIE_GAP_MAX && fifa(last + 1, ctx)) last++;
    if (draw && last >= draw) last = draw - 1 > leg2 ? draw - 1 : leg2;
    long fallback1 = 0, fallback2 = 0;
    for (long dist = 0; dist <= SEASON_STAGE_SPAN; dist++)
        for (int sign = -1; sign <= 1; sign += 2) {
            long a = leg1 + sign * dist;
            if ((dist == 0 && sign > 0) || a < first || a + SEASON_TIE_GAP_MIN > last) continue;
            if (!fifa(a, ctx)) continue;
            long b = second_leg(a, leg2, last, fifa, ctx);
            if (!b) continue;
            if (!free_fn || free_fn(a, b, ctx)) {
                *out1 = a, *out2 = b;
                return 1;
            }
            if (!fallback1) fallback1 = a, fallback2 = b;
        }
    if (!fallback1) return -1;
    *out1 = fallback1, *out2 = fallback2;
    return 2;
}
