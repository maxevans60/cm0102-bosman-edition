/* The Danish 2nd Divisions by season: the plan (season_den_second_plan.h). */
#include "season_den_second_plan.h"

#include <stdio.h>
#include <string.h>

int season_den2_plan(int season, Den2Plan *p)
{
    static const struct {
        int first, last;
        Den2Plan p;
    } rows[] = {
        {2005, 2005, {2, 14, DEN2_NO_STAGE, 0, 1, 2, 2, DEN2_EAST, 0, 0}},
        {2006, 2006, {2, 14, DEN2_NO_STAGE, 0, 1, 0, 2, DEN2_EAST, 0, 0}},          /* Hvidovre v FC Fyn */
        {2007, 2007, {2, 16, DEN2_NO_STAGE, 0, 1, 2, 2, DEN2_WEST, 0, 0}},          /* Brabrand v Fremad Amager */
        {2008, 2008, {2, 16, DEN2_NO_STAGE, 0, 1, 1, 2, DEN2_EAST, 15, DEN2_WEST}}, /* B.93 v Brabrand, Naesby v Skovlunde */
        {2009, 2009, {2, 16, DEN2_NO_STAGE, 0, 1, 0, 2, DEN2_EAST, 16, DEN2_WEST}}, /* B.93 v Hobro, Otterup v Skjold */
        {2010, 2010, {2, 16, DEN2_NO_STAGE, 0, 0, 4, 1, DEN2_EAST, 0, 0}},          /* Nordvest v Blokhus */
        {2011, 2011, {2, 16, DEN2_NO_STAGE, 0, 0, 4, 1, DEN2_WEST, 0, 0}},          /* FC Fyn v HIK */
        {2012, 2012, {2, 16, DEN2_NO_STAGE, 0, 1, 2, 0, 0, 14, DEN2_EAST}},         /* Fremad Amager v Kjellerup */
        {2013, 2013, {2, 16, DEN2_NO_STAGE, 0, 1, 3, 0, 0, 0, 0}},
        {2014, 2014, {2, 16, DEN2_NO_STAGE, 0, 1, 5, 0, 0, 11, DEN2_WEST}},         /* Middelfart v Rishoj */
        {2015, 2015, {3, 8, DEN2_CARRY_MUTUAL, 4, 3, 2, 0, 0, 0, 0}},
        {2016, 2017, {3, 8, DEN2_CARRY_MUTUAL, 4, 2, 4, 0, 0, 0, 0}},
        {2018, 2018, {2, 12, DEN2_CARRY_ALL, 6, 2, 4, 0, 0, 0, 0}},
        {2019, 2019, {2, 12, DEN2_CARRY_ALL, 6, 1, 2, 0, 0, 0, 0}},
        {2020, 2020, {2, 14, DEN2_NO_STAGE, 0, 1, 8, 0, 0, 0, 0}},
    };
    for (unsigned i = 0; i < sizeof rows / sizeof rows[0]; i++)
        if (season >= rows[i].first && season <= rows[i].last) {
            *p = rows[i].p;
            return 1;
        }
    return 0;
}

int season_den2_up(const Den2Plan *p) { return p->stage ? p->up : p->groups * p->up; }
int season_den2_down(const Den2Plan *p) { return p->stage ? p->down : p->groups * p->down; }

int season_den2_section(const Den2Plan *p, int place) { return place < p->top ? 0 : 1; }

static void add(Den2Rounds *r, int round, int home, int away)
{
    if (round >= DEN2_ROUNDS_MAX || r->count[round] >= DEN2_PAIRS_MAX) return;
    int k = r->count[round]++;
    r->home[round][k] = home;
    r->away[round][k] = away;
    if (round >= r->rounds) r->rounds = round + 1;
}

/* One round robin of m clubs (list) from `from`, by the circle: the last club (or the bye of an odd count) stays. `flip`
 * gives the return matches. Returns the rounds. */
static int circle(Den2Rounds *r, const int *list, int m, int from, int flip)
{
    int even = m + (m & 1), days = even - 1;
    for (int d = 0; d < days; d++)
        for (int k = 0; k < even / 2; k++) {
            int a = k ? (d + k) % days : d, b = k ? (d + days - k) % days : even - 1, swap = k ? k & 1 : d & 1;
            if (a >= m || b >= m) continue;         /* a bye */
            if (swap ^ flip) add(r, from + d, list[b], list[a]);
            else add(r, from + d, list[a], list[b]);
        }
    return m > 1 ? days : 0;
}

static int members(const int *of, int n, int which, int *list)
{
    int m = 0;
    for (int i = 0; i < n; i++)
        if (of[i] == which) list[m++] = i;
    return m;
}

int season_den2_first(const Den2Plan *p, const int *group, int n, Den2Rounds *r)
{
    memset(r, 0, sizeof *r);
    for (int g = 0; g < p->groups; g++) {
        int list[DEN2_CLUBS_MAX], m = members(group, n, g, list);
        int days = circle(r, list, m, 0, 0);
        circle(r, list, m, days, 1);
    }
    return r->rounds;
}

/* Three groups of 4 clubs that meet only the clubs of the other groups, home and away, in 16 rounds. Each group is two
 * halves of 2. The six halves, of which the two of a group never meet, make 4 pairings of three pairs of halves; the 2 x
 * 2 clubs of a pair play 2 rounds, and all of it once more with the grounds changed. */
static void cross_groups(Den2Rounds *r, const int *list, const int *group)
{
    static const int pairing[4][3][2] = {
        {{0, 2}, {1, 4}, {3, 5}}, {{0, 3}, {1, 5}, {2, 4}}, {{0, 4}, {1, 3}, {2, 5}}, {{0, 5}, {1, 2}, {3, 4}}};
    int half[6][2], n[3] = {0, 0, 0};
    for (int i = 0; i < DEN2_STAGE; i++) {
        int g = group[list[i]], at = n[g]++;
        half[2 * g + at / 2][at % 2] = list[i];
    }
    for (int d = 0; d < 8; d++)
        for (int k = 0; k < 3; k++) {
            const int *a = half[pairing[d / 2][k][0]], *b = half[pairing[d / 2][k][1]];
            for (int j = 0; j < 2; j++) {
                int x = a[j], y = b[(j + d) & 1], swap = (d + k + j) & 1;
                add(r, d, swap ? y : x, swap ? x : y);
                add(r, d + 8, swap ? x : y, swap ? y : x);
            }
        }
}

static int compact(const int *from)        /* the clubs of a section by group: 4, 4 and 4 */
{
    return from[0] == 4 && from[1] == 4 && from[2] == 4;
}

int season_den2_second(const Den2Plan *p, const int *group, const int *section, int n, Den2Rounds *r)
{
    memset(r, 0, sizeof *r);
    if (!p->stage) return 0;
    for (int s = 0; s < 2; s++) {
        int list[DEN2_CLUBS_MAX], m = members(section, n, s, list), from[DEN2_GROUPS_MAX] = {0};
        for (int i = 0; i < m; i++) from[group[list[i]]]++;
        if (p->stage == DEN2_CARRY_ALL) {
            circle(r, list, m, 0, 0);
        } else if (compact(from)) {
            cross_groups(r, list, group);
        } else {
            /* A section that lacks clubs: the rounds of a double round robin less the pairs of one group. */
            static Den2Rounds all;
            memset(&all, 0, sizeof all);
            int days = circle(&all, list, m, 0, 0);
            circle(&all, list, m, days, 1);
            for (int d = 0; d < all.rounds; d++)
                for (int k = 0; k < all.count[d]; k++)
                    if (group[all.home[d][k]] != group[all.away[d][k]]) add(r, d, all.home[d][k], all.away[d][k]);
        }
    }
    return r->rounds;
}

int season_den2_second_rounds(const Den2Plan *p, const int *size)
{
    if (!p->stage) return 0;
    int most = 0;
    for (int s = 0; s < 2; s++) {
        int m = 0, from[DEN2_GROUPS_MAX] = {0};
        for (int g = 0; g < p->groups; g++) {
            int top = size[g] < p->top ? size[g] : p->top;
            from[g] = s ? size[g] - top : top;
            m += from[g];
        }
        int days = m > 1 ? m + (m & 1) - 1 : 0;
        int rounds = p->stage == DEN2_CARRY_ALL ? days : compact(from) ? 16 : 2 * days;
        if (rounds > most) most = rounds;
    }
    return most;
}

int season_den2_matches(const Den2Plan *p, const int *group, const int *section, int n, int club)
{
    int own = 0, both = 0, other = 0;
    for (int i = 0; i < n; i++) {
        if (i == club) continue;
        own += group[i] == group[club];
        if (!section || section[i] != section[club]) continue;
        both += group[i] == group[club];
        other += group[i] != group[club];
    }
    if (!p->stage || !section) return 2 * own;
    return p->stage == DEN2_CARRY_ALL ? 2 * own + both + other : 2 * both + 2 * other;
}

const char *season_den2_text(const Den2Plan *p, char *out, size_t size)
{
    static const char side[2] = {'W', 'E'};
    size_t at = 0;
    if (size) out[0] = 0;
    if (p->promo_place)
        at += (size_t)snprintf(out, size, "%c%dv%c%d.2", side[p->promo_first], p->promo_place, side[!p->promo_first],
                               p->promo_place);
    if (p->releg_place && at < size)
        snprintf(out + at, size - at, "%s%c%dv%c%d.2", at ? "," : "", side[p->releg_first], p->releg_place,
                 side[!p->releg_first], p->releg_place);
    return out;
}

int season_den2_real_group(int season, const char *club)
{
    for (int i = 0; i < season_den2_club_count; i++)
        if (season_den2_clubs[i].season == season && !strcmp(season_den2_clubs[i].club, club))
            return season_den2_clubs[i].group;
    return -1;
}
