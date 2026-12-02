/* The three star players of a squad, without game memory, so that tests/starrank can test it
 * (star_players.c, 0.8.0 slice 15, issue 123). Input: a rating for each player (the best XI rating,
 * pick_score.h) and PICK_UNSCORED for a player with no visible key attribute. */
#ifndef RECOMP_STAR_RANK_H
#define RECOMP_STAR_RANK_H

#include <stdint.h>

#define STAR_COUNT 3

/* Puts the ids of the best STAR_COUNT players into out (0 for an empty place) and returns how many. A
 * player appears once, with his best rating, even when ids repeats him. A player with no rating (a negative
 * rating) is never a star. A tie goes to the lower id, so the answer does not depend on the input order. */
static inline int star_rank(const uint32_t *ids, const int *rating, int n, uint32_t out[STAR_COUNT])
{
    int count = 0, best[STAR_COUNT] = {0};
    for (int i = 0; i < STAR_COUNT; i++) out[i] = 0;
    for (int i = 0; i < n; i++) {
        if (!ids[i] || rating[i] < 0) continue;
        int dup = -1;
        for (int j = 0; j < count; j++)
            if (out[j] == ids[i]) dup = j;
        if (dup >= 0) {
            if (rating[i] <= best[dup]) continue;
            for (int j = dup; j + 1 < count; j++) { out[j] = out[j + 1]; best[j] = best[j + 1]; }
            count--;                      /* remove it, then insert at its new place below */
        }
        int at = count;
        while (at > 0 && (rating[i] > best[at - 1] || (rating[i] == best[at - 1] && ids[i] < out[at - 1]))) at--;
        if (at >= STAR_COUNT) continue;
        int last = count < STAR_COUNT ? count : STAR_COUNT - 1;
        for (int j = last; j > at; j--) { out[j] = out[j - 1]; best[j] = best[j - 1]; }
        out[at] = ids[i];
        best[at] = rating[i];
        if (count < STAR_COUNT) count++;
    }
    return count;
}

#endif
