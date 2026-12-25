/* Which club leaves a division that holds more clubs than its class takes (0.8.8): the lowest reputation (club
 * +0x80), and a reserve or B side before any first team. */
#ifndef SEASON_CUT_H
#define SEASON_CUT_H

/* The index of the club that leaves, or -1. rep_of gives the reputation of club i, or SEASON_CUT_STAYS for a club
 * that cannot leave (another division, or a club that a list keeps). */
#define SEASON_CUT_STAYS 0x10000

/* The value rep_of gives for a club that can leave: a reserve side ranks below every first team. */
static inline int season_cut_rank(int reputation, int reserve)
{
    return reserve ? reputation - 0x10000 : reputation;
}

static inline int season_cut_pick(int count, int (*rep_of)(int i, const void *ctx), const void *ctx)
{
    int pick = -1, low = 0;
    for (int i = 0; i < count; i++) {
        int rep = rep_of(i, ctx);
        if (rep != SEASON_CUT_STAYS && (pick < 0 || rep <= low)) pick = i, low = rep;
    }
    return pick;
}

#endif
