/* The rounds of a play-off ladder and the ladder of a division in a season (0.7.4 slice 2, season_ladder.h). Host
 * code: no game memory, so the unit test tests/seasons/test_season_ladder.c runs it alone. */
#include "season_ladder.h"
#include "season_rules.h"

#include <string.h>

int season_ladder_plan(int n, SeasonLadderPlan *p)
{
    memset(p, 0, sizeof *p);
    if (n < 2 || n > SEASON_LADDER_MAX) return 0;
    int k = 0;
    if (n == 2) {
        /* A final alone. */
        p->type[0] = LADDER_ROUND_FINAL, p->clubs[0] = 2, p->ties[0] = 1, p->add[0] = 2, p->from[0] = 0;
        p->order[0] = 0, p->order[1] = 1;
        return p->rounds = 1;
    }
    if (n == 3) {
        /* The 2nd v the 3rd, the winner v the 1st in the final. */
        p->type[0] = LADDER_ROUND_PRE, p->clubs[0] = 2, p->ties[0] = 1, p->add[0] = 2, p->from[0] = 0;
        p->type[1] = LADDER_ROUND_FINAL, p->clubs[1] = 2, p->ties[1] = 1, p->add[1] = 1, p->from[1] = 2;
        p->order[0] = 1, p->order[1] = 2, p->order[2] = 0;
        return p->rounds = 2;
    }
    if (n == 4) {
        p->type[0] = LADDER_ROUND_SEMI, p->clubs[0] = 4, p->ties[0] = 2, p->add[0] = 4, p->from[0] = 0;
        for (int t = 0; t < 2; t++) {
            int hi, lo;
            season_ladder_pair(2, t, &hi, &lo);
            p->order[2 * t] = hi, p->order[2 * t + 1] = lo;
        }
        k = 1;
    } else {
        /* 5 to 8: n - 4 preliminary ties of the lower places; the 8 - n higher places wait for the semi-finals. */
        int pre = n - 4, byes = 8 - n;
        p->type[0] = LADDER_ROUND_PRE, p->clubs[0] = 2 * pre, p->ties[0] = pre, p->add[0] = 2 * pre, p->from[0] = 0;
        for (int t = 0; t < pre; t++) p->order[2 * t] = byes + t, p->order[2 * t + 1] = n - 1 - t;
        for (int b = 0; b < byes; b++) p->order[2 * pre + b] = b;
        p->type[1] = LADDER_ROUND_SEMI, p->clubs[1] = 4, p->ties[1] = 2, p->add[1] = byes, p->from[1] = 2 * pre;
        k = 2;
    }
    p->type[k] = LADDER_ROUND_FINAL, p->clubs[k] = 2, p->ties[k] = 1, p->add[k] = 0, p->from[k] = 0;
    return p->rounds = k + 1;
}

#define FLAG_PEN 0x0001u
#define FLAG_ET 0x0002u
#define FLAG_NO_AWAY 0x0004u
#define FLAG_PEN2 0x0020u
#define FLAG_GOLDEN 0x0080u
#define FLAG_HOME_THROUGH 0x0800u
#define FLAG_AWAY_THROUGH 0x1000u
#define DECIDE_BITS (FLAG_PEN | FLAG_ET | FLAG_PEN2 | FLAG_GOLDEN | FLAG_HOME_THROUGH | FLAG_AWAY_THROUGH)

void season_ladder_round_flags(int level, int legs, unsigned first_in, unsigned decide_in, unsigned *first,
                               unsigned *decide, unsigned *extra)
{
    *first = first_in, *decide = decide_in, *extra = 0;
    if (level == LADDER_HIGHER_PLACE) {
        if (legs == 2) *decide = (decide_in & ~DECIDE_BITS) | FLAG_HOME_THROUGH | FLAG_NO_AWAY;
        else *first = (first_in & ~DECIDE_BITS) | FLAG_HOME_THROUGH;
    } else if (level == LADDER_ET_HIGHER) {
        if (legs == 2) {
            *decide = (decide_in & ~DECIDE_BITS) | FLAG_ET | FLAG_NO_AWAY;
            *extra = FLAG_HOME_THROUGH;
        } else {
            *first = (first_in & ~DECIDE_BITS) | FLAG_HOME_THROUGH | FLAG_ET;
        }
    }
}

int season_ladder_leg_gap(const SeasonLadder *l, int type, int eng_gap)
{
    if (type == LADDER_ROUND_PRE) return 0;
    if (type == LADDER_ROUND_SEMI) return l->semi_legs == 2 ? eng_gap : 0;
    if (l->final_at != LADDER_TWO_LEGS) return 0;
    return l->final_gap > 0 ? l->final_gap : eng_gap;
}

void season_ladder_pair(int k, int tie, int *high, int *low)
{
    *high = tie;
    *low = 2 * k - 1 - tie;
}

const SeasonLadder *season_ladder_find(const char *file, int season)
{
    if (!file) return NULL;
    const SeasonRule *r = season_rules_row_of(file, season);
    if (!r) return NULL;
    for (int i = 0; i < season_ladder_row_count; i++) {
        const SeasonLadder *l = &season_ladder_rows[i];
        if (strcmp(l->file, file) || r->season < l->first || (l->last && r->season > l->last)) continue;
        if (l->text && !(r->playoffs_text && strstr(r->playoffs_text, l->text))) continue;
        if (l->playout_direct > 0 && l->playout_text && !(r->down_text && strstr(r->down_text, l->playout_text)))
            continue;
        return l;
    }
    return NULL;
}

unsigned season_ladder_points_decide(unsigned decide, int level_on_points)
{
    return level_on_points ? (decide & ~DECIDE_BITS) | FLAG_ET | FLAG_PEN | FLAG_NO_AWAY : decide;
}
