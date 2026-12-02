/* The Serie C promotion play-offs, the pure part (season_ita_c_plan.h). Host code: no game memory. */
#include "season_ita_c_plan.h"

#include <string.h>

int ita_c_form(int year, const char *text)
{
    if (!text) return ITA_C_NONE;
    if (year == 2013 && strstr(text, "2nd to 9th")) return ITA_C_GROUP8;
    if ((year == 2014 || year == 2015) && strstr(text, "two best 4th")) return ITA_C_CROSS8;
    if (year == 2016 && strstr(text, "28 clubs")) return ITA_C_NAT16;
    if (year >= 2017 && strstr(text, "28 clubs")) return ITA_C_NAT;
    return ITA_C_NONE;
}

int ita_c_cup_dates(int year, ItaCCupDates *d)
{
    /* The semi-finals' first leg (day, month) and gap, the final's first leg and gap, from 2016/17. */
    static const int dates[][6] = {
        {22, 2, 14, 29, 3, 28}, {21, 2, 13, 11, 4, 14}, {27, 3, 14, 24, 4, 14}, {29, 1, 14, 8, 4, 14},
        {29, 1, 14, 8, 4, 14},  {19, 1, 42, 9, 3, 28},  {18, 1, 28, 2, 3, 40},  {24, 1, 35, 19, 3, 14},
        {22, 1, 21, 25, 3, 14}, {14, 1, 14, 18, 3, 14}};
    static const int len[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year < 2016) return 0;
    const int *x = dates[year > 2025 ? 9 : year - 2016];
    d->semi_day = x[0], d->semi_month = x[1], d->semi_gap = x[2];
    d->day = x[3], d->month = x[4], d->gap = x[5];
    d->draw_day = x[0] + x[2] + 3, d->draw_month = x[1];
    while (d->draw_day > len[d->draw_month - 1]) d->draw_day -= len[d->draw_month - 1], d->draw_month++;
    return 1;
}

int ita_c_better(const ItaCEntrant *a, const ItaCEntrant *b)
{
    if (a->place != b->place) return a->place < b->place;
    if (a->points != b->points) return a->points > b->points;
    if (a->gd != b->gd) return a->gd > b->gd;
    if (a->gf != b->gf) return a->gf > b->gf;
    return a->group < b->group;
}

static ItaCEntrant entrant(const ItaCGroup *g, int group, int place, int kind, int pool)
{
    ItaCEntrant e = {group, place, g[group].points[place - 1], g[group].gd[place - 1], g[group].gf[place - 1], kind,
                     pool};
    return e;
}

/* Sorts e[0..n-1] best first (insertion sort: at most 28). */
static void sort_entrants(ItaCEntrant *e, int n)
{
    for (int i = 1; i < n; i++)
        for (int j = i; j > 0 && ita_c_better(&e[j], &e[j - 1]); j--) {
            ItaCEntrant t = e[j];
            e[j] = e[j - 1], e[j - 1] = t;
        }
}

static void round_set(ItaCPlan *p, int r, int pairing, int legs, int level, int home, int add, int name)
{
    ItaCRound *x = &p->round[r];
    x->pairing = pairing, x->legs = legs, x->level = level, x->home = home, x->add = add, x->name = name;
}

/* The clubs, ties and list slots of each round from the adds. */
static int finish(ItaCPlan *p)
{
    int winners = 0, from = 0;
    for (int r = 0; r < p->rounds; r++) {
        ItaCRound *x = &p->round[r];
        x->from = from;
        x->clubs = winners + x->add;
        if (x->clubs < 2 || x->clubs % 2) return 0;
        x->ties = x->clubs / 2;
        winners = x->ties;
        from += x->add;
    }
    return from == p->n && winners == p->up;
}

/* A place that the cup's club may take: `lowest` (3rd in 2016/17, else 4th) or lower, above the play-out and relegation rows. */
static int cup_ok(const ItaCGroup *g, int groups, ItaCCupClub c, int lowest)
{
    return c.group >= 0 && c.group < groups && c.place >= lowest && c.place < g[c.group].first_down &&
           c.place <= g[c.group].clubs;
}

/* The best club of place `place` over the groups by points, goal difference and goals (-1 for none). */
static int best_of_place(const ItaCGroup *g, int groups, int place)
{
    int best = -1;
    for (int i = 0; i < groups; i++) {
        if (place > g[i].clubs) continue;
        if (best < 0) {
            best = i;
            continue;
        }
        ItaCEntrant a = entrant(g, i, place, 0, 0), b = entrant(g, best, place, 0, 0);
        if (ita_c_better(&a, &b)) best = i;
    }
    return best;
}

int ita_c_plan(int year, const char *text, const ItaCGroup *g, int groups, ItaCCupClub winner, ItaCCupClub runner_up,
               ItaCPlan *p)
{
    memset(p, 0, sizeof *p);
    p->form = ita_c_form(year, text);
    p->year = year;
    p->up = 1;
    if (p->form == ITA_C_NONE) return 0;
    for (int i = 0; i < groups; i++)
        if (g[i].clubs > ITA_C_CLUBS || g[i].first_down > g[i].clubs + 1) return 0;

    if (p->form == ITA_C_GROUP8) {
        if (groups != 1 || g[0].first_down <= 9 || g[0].clubs < 9) return 0;
        for (int pl = 2; pl <= 9; pl++) p->e[p->n++] = entrant(g, 0, pl, ITA_C_KIND_GROUP, 0);
        p->rounds = 3;
        round_set(p, 0, ITA_C_PAIR_RANK, 1, ITA_C_LEVEL_PEN, ITA_C_HOME_BETTER, 8, 120);
        round_set(p, 1, ITA_C_PAIR_BRACKET, 2, ITA_C_LEVEL_PEN, ITA_C_HOME_BETTER, 0, 130);
        round_set(p, 2, ITA_C_PAIR_BRACKET, 2, ITA_C_LEVEL_PEN, ITA_C_HOME_BETTER, 0, 150);
        return finish(p);
    }
    if (groups != ITA_C_GROUPS) return 0;

    if (p->form == ITA_C_CROSS8) {
        ItaCEntrant fourth[ITA_C_GROUPS];
        for (int i = 0; i < groups; i++) {
            if (g[i].first_down <= 4 || g[i].clubs < 5) return 0;
            p->e[p->n++] = entrant(g, i, 2, ITA_C_KIND_SECOND, 0);
            p->e[p->n++] = entrant(g, i, 3, ITA_C_KIND_THIRD, 0);
            fourth[i] = entrant(g, i, 4, ITA_C_KIND_FOURTH, 0);
        }
        sort_entrants(fourth, ITA_C_GROUPS);
        p->e[p->n++] = fourth[0];
        p->e[p->n++] = fourth[1];
        sort_entrants(p->e, p->n);
        p->rounds = 3;
        round_set(p, 0, ITA_C_PAIR_RANK, 1, ITA_C_LEVEL_PEN, ITA_C_HOME_BETTER, 8, 120);
        round_set(p, 1, ITA_C_PAIR_BRACKET, 2, ITA_C_LEVEL_PEN, ITA_C_HOME_BETTER, 0, 130);
        round_set(p, 2, ITA_C_PAIR_BRACKET, 2, ITA_C_LEVEL_PEN, ITA_C_HOME_BETTER, 0, 150);
        return finish(p);
    }

    /* NAT16 and NAT: the cup's club, then each group's phase. */
    int nat16 = p->form == ITA_C_NAT16, low = nat16 ? 3 : 4, high = 10;
    for (int i = 0; i < groups; i++)
        if (g[i].clubs < high + 1 || g[i].first_down <= high + 1) return 0;
    ItaCCupClub cup = {-1, 0};
    if (cup_ok(g, groups, winner, low)) cup = winner;
    else if (cup_ok(g, groups, runner_up, low)) cup = runner_up;
    else if (nat16) cup.group = best_of_place(g, groups, 3), cup.place = 3;
    else cup.group = year != 2017 && winner.group >= 0 && winner.group < groups ? winner.group
                                                                               : best_of_place(g, groups, 4),
         cup.place = 4;
    if (cup.group < 0) return 0;
    ItaCEntrant phase[ITA_C_GROUPS][8];
    int m[ITA_C_GROUPS] = {0, 0, 0};
    for (int i = 0; i < groups; i++) {
        int last = high + (cup.group == i && cup.place >= low && cup.place <= high ? 1 : 0);
        for (int pl = low; pl <= last; pl++)
            if (!(cup.group == i && cup.place == pl)) phase[i][m[i]++] = entrant(g, i, pl, ITA_C_KIND_GROUP, i);
    }
    if (nat16) {
        /* Round 0: the 3rd (or 4th) to the 10th (or 11th) of each group. Round 1: the three 2nd and the cup's club. */
        for (int i = 0; i < groups; i++)
            for (int k = 0; k < m[i]; k++) p->e[p->n++] = phase[i][k];
        for (int i = 0; i < groups; i++) p->e[p->n++] = entrant(g, i, 2, ITA_C_KIND_SECOND, 0);
        p->e[p->n++] = entrant(g, cup.group, cup.place, ITA_C_KIND_CUP, 0);
        p->rounds = 5;
        round_set(p, 0, ITA_C_PAIR_RANK, 1, ITA_C_LEVEL_HIGH, ITA_C_HOME_BETTER, 3 * 8, 10);
        round_set(p, 1, ITA_C_PAIR_FIXED16, 2, ITA_C_LEVEL_HIGH, ITA_C_HOME_BETTER, 4, 20);
        round_set(p, 2, ITA_C_PAIR_FREE, 2, ITA_C_LEVEL_PEN, ITA_C_HOME_DRAWN, 0, 120);
        round_set(p, 3, ITA_C_PAIR_BRACKET, 1, ITA_C_LEVEL_PEN, ITA_C_HOME_NEUTRAL, 0, 130);
        round_set(p, 4, ITA_C_PAIR_BRACKET, 1, ITA_C_LEVEL_PEN, ITA_C_HOME_NEUTRAL, 0, 150);
        return finish(p);
    }
    /* NAT. Round 0: the 2nd to the 7th club of each group's phase; round 1: its 1st; round 2: the three 3rd and the
     * cup's club; round 3: the three 2nd. */
    for (int i = 0; i < groups; i++)
        for (int k = 1; k < m[i]; k++) p->e[p->n++] = phase[i][k];
    for (int i = 0; i < groups; i++) p->e[p->n++] = phase[i][0];
    for (int i = 0; i < groups; i++) p->e[p->n++] = entrant(g, i, 3, ITA_C_KIND_THIRD, 0);
    p->e[p->n++] = entrant(g, cup.group, cup.place, ITA_C_KIND_CUP, 0);
    for (int i = 0; i < groups; i++) p->e[p->n++] = entrant(g, i, 2, ITA_C_KIND_SECOND, 0);
    int one = year == 2019, nat_legs = one ? 1 : 2, nat_level = year == 2018 ? ITA_C_LEVEL_RANK : ITA_C_LEVEL_HIGH;
    round_set(p, 0, ITA_C_PAIR_RANK, 1, ITA_C_LEVEL_HIGH, ITA_C_HOME_BETTER, 3 * 6, 10);
    round_set(p, 1, ITA_C_PAIR_RANK, 1, ITA_C_LEVEL_HIGH, ITA_C_HOME_BETTER, 3, 20);
    round_set(p, 2, ITA_C_PAIR_SEEDED, nat_legs, nat_level, ITA_C_HOME_BETTER, 4, 30);
    round_set(p, 3, ITA_C_PAIR_SEEDED, nat_legs, nat_level, ITA_C_HOME_BETTER, 3, 120);
    if (year == 2018) {
        /* The final four: two drawn ties of two legs, both winners up (one season). */
        p->rounds = 5, p->up = 2, p->intergroup = 1;
        round_set(p, 4, ITA_C_PAIR_FREE, 2, ITA_C_LEVEL_PEN, ITA_C_HOME_DRAWN, 0, 130);
        return finish(p);
    }
    p->rounds = 6;
    if (one) {
        round_set(p, 4, ITA_C_PAIR_FREE, 1, ITA_C_LEVEL_PEN, ITA_C_HOME_BETTER, 0, 130);
        round_set(p, 5, ITA_C_PAIR_BRACKET, 1, ITA_C_LEVEL_PEN, ITA_C_HOME_BETTER, 0, 150);
    } else if (year == 2017) {
        round_set(p, 4, ITA_C_PAIR_FREE, 2, ITA_C_LEVEL_PEN, ITA_C_HOME_DRAWN, 0, 130);
        round_set(p, 5, ITA_C_PAIR_BRACKET, 1, ITA_C_LEVEL_PEN, ITA_C_HOME_NEUTRAL, 0, 150);
    } else {
        round_set(p, 4, ITA_C_PAIR_FREE, 2, ITA_C_LEVEL_PEN, ITA_C_HOME_DRAWN, 0, 130);
        round_set(p, 5, ITA_C_PAIR_BRACKET, 2, ITA_C_LEVEL_PEN, ITA_C_HOME_DRAWN, 0, 150);
    }
    return finish(p);
}

/* ---- The ties of a round ---- */

static void shuffle(int *a, int n, int (*rnd)(int, void *), void *ctx)
{
    for (int i = n - 1; i > 0; i--) {
        int j = rnd(i + 1, ctx);
        if (j < 0 || j > i) j = i;
        int t = a[i];
        a[i] = a[j], a[j] = t;
    }
}

/* 1 when side a ranks above side b in round r: in a SEEDED round the seed (seed[] marks them), else by entrant. */
static int side_better(const ItaCPlan *p, const ItaCSide *s, const int *seed, int a, int b)
{
    if (seed && seed[a] != seed[b]) return seed[a];
    return ita_c_better(&p->e[s[a].entrant], &p->e[s[b].entrant]);
}

/* Writes tie t of sides a and b by the round's ground. */
static void place_tie(const ItaCPlan *p, int r, const ItaCSide *s, const int *seed, int a, int b, int t, int pair[][2],
                      int *through)
{
    const ItaCRound *x = &p->round[r];
    int better = side_better(p, s, seed, a, b) ? a : b, worse = better == a ? b : a;
    if (x->home == ITA_C_HOME_DRAWN) pair[t][0] = a, pair[t][1] = b;
    else if (x->home == ITA_C_HOME_BETTER && x->legs == 2) pair[t][0] = worse, pair[t][1] = better;
    else pair[t][0] = better, pair[t][1] = worse;
    int high = x->level == ITA_C_LEVEL_RANK && !side_better(p, s, NULL, better, worse) ? worse : better;
    through[t] = pair[t][0] == high ? 0 : 1;
}

/* The 2016/17 second round (it.wikipedia "Lega Pro 2016-2017"): the winners of the first round's ties by group (A
 * ties 0 to 3, B 4 to 7, C 8 to 11; in a group tie 0 is 3rd v 10th, 1 4th v 9th, 2 5th v 8th, 3 6th v 7th), the 2nd of
 * A, B and C and the cup's club. -1 - k names the new club k (0 to 2 the 2nd, 3 the cup's club). */
static const int FIXED16[8][2] = {{-1, 10}, {-2, 3}, {-3, 7}, {-4, 11}, {0, 9}, {4, 2}, {8, 6}, {1, 5}};

int ita_c_pairs(const ItaCPlan *p, int r, const ItaCSide *s, int n, int (*rnd)(int, void *), void *ctx, int pair[][2],
                int *through)
{
    if (r < 0 || r >= p->rounds || n != p->round[r].clubs || n > ITA_C_MAX) return 0;
    const ItaCRound *x = &p->round[r];
    int k = n / 2;
    for (int i = 0; i < n; i++)
        if (s[i].entrant < 0 || s[i].entrant >= p->n) return 0;
    if (x->pairing == ITA_C_PAIR_RANK) {
        int t = 0;
        for (int pool = 0; pool < ITA_C_GROUPS; pool++) {
            int idx[ITA_C_MAX], m = 0;
            for (int i = 0; i < n; i++)
                if (p->e[s[i].entrant].pool == pool) idx[m++] = i;
            if (m % 2) return 0;
            for (int i = 1; i < m; i++)
                for (int j = i; j > 0 && side_better(p, s, NULL, idx[j], idx[j - 1]); j--) {
                    int tmp = idx[j];
                    idx[j] = idx[j - 1], idx[j - 1] = tmp;
                }
            for (int i = 0; i < m / 2; i++, t++) place_tie(p, r, s, NULL, idx[i], idx[m - 1 - i], t, pair, through);
        }
        return t == k ? k : 0;
    }
    if (x->pairing == ITA_C_PAIR_BRACKET) {
        int by_tie[ITA_C_MAX];
        for (int i = 0; i < 2 * k; i++) by_tie[i] = -1;
        for (int i = 0; i < n; i++) {
            if (s[i].tie < 0 || s[i].tie >= 2 * k) return 0;
            by_tie[s[i].tie] = i;
        }
        for (int t = 0; t < k; t++) {
            int a = by_tie[t], b = by_tie[2 * k - 1 - t];
            if (a < 0 || b < 0) return 0;
            place_tie(p, r, s, NULL, a, b, t, pair, through);
        }
        return k;
    }
    if (x->pairing == ITA_C_PAIR_FIXED16) {
        if (k != 8) return 0;
        int won[12], fresh[4];
        for (int i = 0; i < 12; i++) won[i] = -1;
        for (int i = 0; i < 4; i++) fresh[i] = -1;
        for (int i = 0; i < n; i++) {
            const ItaCEntrant *e = &p->e[s[i].entrant];
            if (s[i].tie >= 0 && s[i].tie < 12) won[s[i].tie] = i;
            else if (s[i].tie < 0 && e->kind == ITA_C_KIND_SECOND && e->group >= 0 && e->group < 3) fresh[e->group] = i;
            else if (s[i].tie < 0 && e->kind == ITA_C_KIND_CUP) fresh[3] = i;
            else return 0;
        }
        for (int t = 0; t < 8; t++) {
            int a = FIXED16[t][0] < 0 ? fresh[-1 - FIXED16[t][0]] : won[FIXED16[t][0]], b = won[FIXED16[t][1]];
            if (a < 0 || b < 0) return 0;
            place_tie(p, r, s, NULL, a, b, t, pair, through);
        }
        return k;
    }
    if (x->pairing == ITA_C_PAIR_SEEDED) {
        int seed[ITA_C_MAX], best = -1, seeds[ITA_C_MAX], others[ITA_C_MAX], ns = 0, no = 0;
        for (int i = 0; i < n; i++) {
            seed[i] = s[i].tie < 0;
            if (!seed[i] && (best < 0 || side_better(p, s, NULL, i, best))) best = i;
        }
        if (best >= 0) seed[best] = 1;
        for (int i = 0; i < n; i++) {
            if (seed[i]) seeds[ns++] = i;
            else others[no++] = i;
        }
        if (ns != k || no != k) return 0;
        shuffle(others, no, rnd, ctx);
        for (int t = 0; t < k; t++) place_tie(p, r, s, seed, seeds[t], others[t], t, pair, through);
        return k;
    }
    if (x->pairing == ITA_C_PAIR_FREE) {
        int idx[ITA_C_MAX];
        for (int i = 0; i < n; i++) idx[i] = i;
        shuffle(idx, n, rnd, ctx);
        for (int t = 0; t < k; t++) place_tie(p, r, s, NULL, idx[2 * t], idx[2 * t + 1], t, pair, through);
        return k;
    }
    return 0;
}
