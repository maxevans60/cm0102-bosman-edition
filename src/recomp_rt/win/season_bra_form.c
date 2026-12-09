/* The calls of the forms of the Brazilian state championships (0.7.4 slice 21d, item S17): season_bra_form.h. No game
 * memory, no game call, and nothing random: the same form gives the same fixtures in every run. */
#include "season_bra_form.h"

#include <string.h>

/* ---- The overall order and the references ---- */

/* The overall order over the played stages before stage limit; returns how many such stages the mask holds. */
static int overall(const BraForm *f, const BraSeason *s, uint16_t mask, int limit, int *order) {
    int key[BRA_CLUBS_MAX][4], used = 0;
    memset(key, 0, sizeof key);
    for (int j = 0; j < limit; j++) {
        const BraPlayed *p = &s->stage[j];
        if (p->done != 1 || (mask && !(mask >> j & 1)))
            continue;
        used++;
        for (int c = 0; c < f->clubs; c++) {
            key[c][0] += p->points[c];
            key[c][1] += p->wins[c];
            key[c][2] += p->gd[c];
            key[c][3] += p->gf[c];
        }
    }
    for (int c = 0; c < f->clubs; c++) {
        int at = c;
        for (; at > 0; at--) {
            const int *a = key[order[at - 1]];
            int k = 0;
            while (k < 4 && a[k] == key[c][k])
                k++;
            if (k == 4 || a[k] > key[c][k])
                break;
            order[at] = order[at - 1];
        }
        order[at] = c;
    }
    return used;
}

void season_bra_form_overall(const BraForm *f, const BraSeason *s, uint16_t mask, int *order) {
    overall(f, s, mask, f->stages, order);
}

/* A played table stage, or NULL. */
static const BraPlayed *table_stage(const BraForm *f, const BraSeason *s, int i) {
    if (i < 0 || i >= f->stages || f->stage[i].kind != BRA_TABLE || s->stage[i].done != 1)
        return NULL;
    return &s->stage[i];
}

int season_bra_form_group(const BraForm *f, const BraSeason *s, int i, int g, int *club) {
    const BraPlayed *p = table_stage(f, s, i);
    if (!p || g < 0 || g >= f->stage[i].groups)
        return -1;
    int first = 0, n = 0;
    for (int k = 0; k < g; k++)
        first += f->stage[i].size[k];
    for (int k = 0; k < p->n; k++)
        for (int m = first; m < first + f->stage[i].size[g] && m < p->n; m++)
            if (p->club[m] == p->order[k]) {
                club[n++] = p->order[k];
                break;
            }
    return n;
}

static int holds(const int *list, int n, int club) {
    for (int k = 0; k < n; k++)
        if (list[k] == club)
            return 1;
    return 0;
}

/* The club of a reference that may read the stages before limit only: a list of stage i means the season before it, also
 * when it is asked for again later. */
static int ref_before(const BraForm *f, const BraSeason *s, BraRef r, const int *taken, int ntaken, int limit) {
    if (r.stage == BRA_FIELD)
        return r.what == BRA_PLACE && r.a >= 1 && r.a <= f->clubs ? r.a - 1 : -1;
    if (r.stage == BRA_ALL) {
        int order[BRA_CLUBS_MAX];
        if (!overall(f, s, 0, limit, order))
            return -1;
        if (r.what == BRA_PLACE)
            return r.a >= 1 && r.a <= f->clubs ? order[r.a - 1] : -1;
        if (r.what == BRA_LAST)
            return r.a >= 1 && r.a <= f->clubs ? order[f->clubs - r.a] : -1;
        for (int k = 0; r.what == BRA_NEXT && k < f->clubs; k++)
            if (!holds(taken, ntaken, order[k]))
                return order[k];
        return -1;
    }
    if (r.stage == BRA_SUM) {               /* the clubs of the sum: those that the stages hold */
        int order[BRA_CLUBS_MAX], in[BRA_CLUBS_MAX], n = 0;
        for (int j = 0; j < 8; j++)
            if ((r.b >> j & 1) && (j >= limit || s->stage[j].done != 1))
                return -1;
        if (!overall(f, s, r.b, limit, order))
            return -1;
        for (int k = 0; k < f->clubs; k++)
            for (int j = 0, found = 0; j < 8 && !found; j++)
                if ((r.b >> j & 1) && holds(s->stage[j].club, s->stage[j].n, order[k])) {
                    in[n++] = order[k];
                    found = 1;
                }
        if (r.a < 1 || r.a > n)
            return -1;
        return r.what == BRA_PLACE ? in[r.a - 1] : r.what == BRA_LAST ? in[n - r.a] : -1;
    }
    if (r.stage < 0 || r.stage >= limit || s->stage[r.stage].done != 1)
        return -1;
    const BraPlayed *p = &s->stage[r.stage];
    if (f->stage[r.stage].kind == BRA_TIES) {
        if ((r.what != BRA_WIN && r.what != BRA_LOSE) || r.a < 1 || r.a > p->n / 2 || r.a > BRA_TIES_MAX)
            return -1;
        return r.what == BRA_WIN ? p->win[r.a - 1] : p->lose[r.a - 1];
    }
    int club[BRA_CLUBS_MAX], n;
    switch (r.what) {
    case BRA_PLACE:
        return r.a >= 1 && r.a <= p->n ? p->order[r.a - 1] : -1;
    case BRA_LAST:
        return r.a >= 1 && r.a <= p->n ? p->order[p->n - r.a] : -1;
    case BRA_GROUP:
        n = season_bra_form_group(f, s, r.stage, r.a, club);
        return r.b >= 1 && r.b <= n ? club[r.b - 1] : -1;
    case BRA_RANKED: {
        int placed[BRA_GROUPS_MAX], count = 0;
        for (int g = 0; g < f->stage[r.stage].groups; g++) {
            n = season_bra_form_group(f, s, r.stage, g, club);
            if (r.a >= 1 && r.a <= n)
                placed[count++] = club[r.a - 1];
        }
        int left = r.b;
        for (int k = 0; k < p->n; k++)
            if (holds(placed, count, p->order[k]) && --left == 0)
                return p->order[k];
        return -1;
    }
    default:
        return -1;
    }
}

int season_bra_form_ref(const BraForm *f, const BraSeason *s, BraRef r, const int *taken, int ntaken) {
    return ref_before(f, s, r, taken, ntaken, f->stages);
}

/* ---- The stages ---- */

int season_bra_form_clubs(const BraForm *f, const BraSeason *s, int i, int *club) {
    if (i < 0 || i >= f->stages)
        return -1;
    const BraStage *g = &f->stage[i];
    if (g->all) {
        for (int c = 0; c < f->clubs; c++)
            club[c] = c;
        return f->clubs;
    }
    for (int k = 0; k < g->from_count; k++) {
        int c = ref_before(f, s, g->from[k], club, k, i);
        if (c < 0 || holds(club, k, c))
            return -1;
        club[k] = c;
    }
    return g->from_count;
}

int season_bra_form_when(const BraForm *f, const BraSeason *s, int i) {
    if (i < 0 || i >= f->stages)
        return -1;
    const BraStage *g = &f->stage[i];
    if (!g->when)
        return 1;
    int a = ref_before(f, s, g->when_a, NULL, 0, i), b = ref_before(f, s, g->when_b, NULL, 0, i);
    if (a < 0 || b < 0)
        return -1;
    return (g->when == 2) == (a == b);
}

/* A stage whose condition has no club is not skipped: it comes back, and the caller reads the fault from
 * season_bra_form_when. */
int season_bra_form_next(const BraForm *f, BraSeason *s, int i) {
    for (i = i < -1 ? 0 : i + 1; i < f->stages; i++) {
        if (s->stage[i].done)
            continue;
        if (season_bra_form_when(f, s, i) != 0)
            return i;
        s->stage[i].done = 2;
    }
    return f->stages;
}

/* The clubs by "better ranked" of ties stage i, best first. One table stage is its own table (the game's order, with carry,
 * bonus and its level rules), its clubs before the others. Anything else counts the matches. */
static void ranking(const BraForm *f, const BraSeason *s, int i, int *order) {
    uint16_t mask = f->stage[i].rank & (uint16_t)~BRA_RANK_PLACE;
    overall(f, s, mask, i, order);
    if (!mask || (mask & (mask - 1)))
        return;
    int j = 0;
    while (!(mask >> j & 1))
        j++;
    const BraPlayed *p = j < i ? table_stage(f, s, j) : NULL;
    if (!p)
        return;
    int list[BRA_CLUBS_MAX], n = 0;
    for (int k = 0; k < p->n; k++)
        list[n++] = p->order[k];
    for (int k = 0; k < f->clubs; k++)
        if (!holds(p->order, p->n, order[k]))
            list[n++] = order[k];
    memcpy(order, list, (size_t)f->clubs * sizeof *order);
    if (!(f->stage[i].rank & BRA_RANK_PLACE))
        return;
    n = 0;                                  /* the group winners, then the seconds, and so on; each in the order above */
    for (int place = 0; place < BRA_CLUBS_MAX; place++)
        for (int k = 0; k < f->clubs; k++)
            for (int g = 0; g < f->stage[j].groups; g++) {
                int group[BRA_CLUBS_MAX], m = season_bra_form_group(f, s, j, g, group);
                if (place < m && group[place] == order[k])
                    list[n++] = order[k];
            }
    for (int k = p->n; k < f->clubs; k++)
        list[n++] = order[k];
    memcpy(order, list, (size_t)f->clubs * sizeof *order);
}

/* ---- Stages at the same time ---- */

/* The earlier stages that a reference reads: '*' reads every stage before stage i. */
static uint16_t ref_needs(BraRef r, int i) {
    if (r.stage == BRA_ALL)
        return (uint16_t)((1u << i) - 1);
    if (r.stage == BRA_SUM)
        return r.b;
    return r.stage >= 0 ? (uint16_t)(1u << r.stage) : 0;
}

static int stage_size(const BraForm *f, int i) {
    return f->stage[i].all ? f->clubs : f->stage[i].from_count;
}

/* The place from the top of A.3 and A.last2 (a table stage), else 0. */
static int place_of(const BraForm *f, BraRef r) {
    if (r.what == BRA_PLACE)
        return r.a;
    return r.what == BRA_LAST ? stage_size(f, r.stage) + 1 - r.a : 0;
}

/* 1 when two references can never name the same club. */
static int distinct(const BraForm *f, BraRef a, BraRef b, int depth) {
    if (depth > 2 * BRA_STAGES_MAX || a.stage == BRA_ALL || a.stage == BRA_SUM || b.stage == BRA_ALL ||
        b.stage == BRA_SUM)
        return 0;
    if (a.stage == b.stage) {
        if (a.stage == BRA_FIELD || f->stage[a.stage].kind == BRA_TIES)  /* a club is in one tie only */
            return a.what != b.what || a.a != b.a;
        int pa = place_of(f, a), pb = place_of(f, b);
        if (pa && pb)
            return pa != pb;
        if (a.what == b.what && (a.what == BRA_GROUP || a.what == BRA_RANKED))
            return a.a != b.a || a.b != b.b;
        if (a.what == BRA_RANKED && b.what == BRA_GROUP)    /* the place in the group */
            return a.a != b.b;
        if (a.what == BRA_GROUP && b.what == BRA_RANKED)
            return a.b != b.a;
        return 0;
    }
    if (b.stage > a.stage) {
        BraRef t = a;
        a = b;
        b = t;
    }
    /* a's club is one of the clubs that its stage takes in: the two of its tie, or any of its list */
    const BraStage *g = &f->stage[a.stage];
    int first = 0, count = g->from_count;
    if (g->all)
        return 0;
    if (g->kind == BRA_TIES && g->pair == BRA_PAIR_LISTED) {
        first = 2 * (a.a - 1);
        count = 2;
        if (a.a < 1 || first + 2 > g->from_count)
            return 0;
    }
    for (int k = first; k < first + count; k++)
        if (!distinct(f, g->from[k], b, depth + 1))
            return 0;
    return 1;
}

static int stages_apart(const BraForm *f, int i, int j) {
    const BraStage *a = &f->stage[i], *b = &f->stage[j];
    if (a->all || b->all)
        return 0;
    for (int k = 0; k < a->from_count; k++)
        for (int m = 0; m < b->from_count; m++)
            if (!distinct(f, a->from[k], b->from[m], 0))
                return 0;
    return 1;
}

void season_bra_form_links(const BraForm *f, BraLinks *l) {
    memset(l, 0, sizeof *l);
    for (int i = 1; i < f->stages && i < BRA_STAGES_MAX; i++) {
        const BraStage *g = &f->stage[i];
        uint16_t m = g->carry;
        for (int k = 0; k < g->from_count; k++)
            m |= ref_needs(g->from[k], i);
        if (g->when)
            m |= ref_needs(g->when_a, i) | ref_needs(g->when_b, i);
        for (int k = 0; k < g->bonus_count; k++)
            m |= ref_needs(g->bonus[k].who, i);
        if (g->kind == BRA_TIES) {
            uint16_t rank = g->rank & (uint16_t)~BRA_RANK_PLACE;
            m |= rank ? rank : (uint16_t)((1u << i) - 1);
        }
        l->needs[i] = m & (uint16_t)((1u << i) - 1);
        for (int j = 1; j < i; j++)
            if (stages_apart(f, i, j)) {
                l->apart[i] |= (uint16_t)(1u << j);
                l->apart[j] |= (uint16_t)(1u << i);
            }
    }
}

int season_bra_form_needs_done(const BraLinks *l, const BraSeason *s, int i) {
    for (int j = 0; j < i; j++)
        if ((l->needs[i] >> j & 1) && !s->stage[j].done)
            return 0;
    return 1;
}

void season_bra_form_skip(const BraForm *f, const BraLinks *l, BraSeason *s) {
    for (int again = 1; again;) {
        again = 0;
        for (int i = 1; i < f->stages; i++)
            if (!s->stage[i].done && season_bra_form_needs_done(l, s, i) && season_bra_form_when(f, s, i) == 0) {
                s->stage[i].done = 2;
                again = 1;
            }
    }
}

int season_bra_form_wave(const BraForm *f, const BraLinks *l, BraSeason *s, uint16_t busy, int *wave) {
    int n = 0;
    season_bra_form_skip(f, l, s);
    for (int j = 1; j < f->stages; j++) {
        if (s->stage[j].done || (busy >> j & 1) || !season_bra_form_needs_done(l, s, j))
            continue;
        int ok = 1;
        for (int i = 1; i < j && ok; i++)
            if (!s->stage[i].done && !(l->apart[j] >> i & 1))
                ok = 0;
        if (ok)
            wave[n++] = j;
    }
    return n;
}

int season_bra_form_ties(const BraForm *f, const BraSeason *s, int i, const int *lots, int *home, int *away, int *better) {
    int club[BRA_CLUBS_MAX], order[BRA_CLUBS_MAX], rank[BRA_CLUBS_MAX], named[BRA_CLUBS_MAX];
    if (i < 0 || i >= f->stages || f->stage[i].kind != BRA_TIES)
        return -1;
    const BraStage *g = &f->stage[i];
    int n = season_bra_form_clubs(f, s, i, club);
    if (n < 2 || n % 2 || n > 2 * BRA_TIES_MAX)
        return -1;
    ranking(f, s, i, order);
    for (int k = 0; k < f->clubs; k++)
        rank[order[k]] = k;
    for (int k = 0; k < n; k++)
        named[club[k]] = k;
    if (g->pair == BRA_PAIR_BEST)
        for (int k = 1; k < n; k++)
            for (int m = k; m > 0 && rank[club[m]] < rank[club[m - 1]]; m--) {
                int c = club[m];
                club[m] = club[m - 1];
                club[m - 1] = c;
            }
    for (int k = 0; k < n / 2; k++) {
        int a = g->pair == BRA_PAIR_BEST ? club[k] : club[2 * k];
        int b = g->pair == BRA_PAIR_BEST ? club[n - 1 - k] : club[2 * k + 1];
        if (named[b] < named[a]) {      /* "the first named" is the first in the list, also when the pairs are drawn by rank */
            int c = a;
            a = b;
            b = c;
        }
        better[k] = rank[a] < rank[b] ? a : b;
        /* the side that the home rule names: at home in the only leg or in the second one */
        int side = a;
        if (g->home == BRA_HOME_BETTER)
            side = better[k];
        else if (g->home == BRA_HOME_SECOND || (g->home == BRA_HOME_LOT && lots && lots[k] & 1))
            side = b;
        int other = side == a ? b : a;
        home[k] = g->legs == 2 ? other : side;
        away[k] = g->legs == 2 ? side : other;
    }
    return n / 2;
}

/* ---- The end of the season ---- */

/* A reference of the champion or the relegation: '*' counts every match, so it has no club before the last stage. */
static int ref_final(const BraForm *f, const BraSeason *s, BraRef r, const int *taken, int ntaken) {
    for (int j = 0; r.stage == BRA_ALL && j < f->stages; j++)
        if (!s->stage[j].done)
            return -1;
    return season_bra_form_ref(f, s, r, taken, ntaken);
}

/* The place in form->champion that counts, or -1. */
static int champion_ref(const BraForm *f, const BraSeason *s) {
    for (int k = 0; k < f->champions; k++) {
        BraRef r = f->champion[k];
        if (r.stage < 0 || r.stage >= f->stages || s->stage[r.stage].done != 2)
            return k;
    }
    return -1;
}

int season_bra_form_champion(const BraForm *f, const BraSeason *s) {
    int k = champion_ref(f, s);
    return k < 0 ? -1 : ref_final(f, s, f->champion[k], NULL, 0);
}

int season_bra_form_runner_up(const BraForm *f, const BraSeason *s) {
    int champion = season_bra_form_champion(f, s), list[BRA_CLUBS_MAX], n;
    if (champion < 0)
        return -1;
    BraRef r = f->champion[champion_ref(f, s)];
    if (r.stage == BRA_FIELD)
        return -1;
    if (r.stage == BRA_SUM) {
        r.what = BRA_PLACE;
        for (r.a = 1; r.a <= f->clubs; r.a++) {
            int c = ref_final(f, s, r, NULL, 0);
            if (c != champion)
                return c;
        }
        return -1;
    }
    if (r.stage == BRA_ALL) {
        season_bra_form_overall(f, s, 0, list);
        n = f->clubs;
    } else if (f->stage[r.stage].kind == BRA_TIES) {
        const BraPlayed *p = &s->stage[r.stage];
        return r.what == BRA_WIN ? p->lose[r.a - 1] : p->win[r.a - 1];
    } else if (r.what == BRA_GROUP) {
        n = season_bra_form_group(f, s, r.stage, r.a, list);
    } else {
        n = s->stage[r.stage].n;
        memcpy(list, s->stage[r.stage].order, sizeof list);
    }
    for (int k = 0; k < n; k++)
        if (list[k] != champion)
            return list[k];
    return -1;
}

int season_bra_form_down(const BraForm *f, const BraSeason *s, int k) {
    int list[8], n = 0, club = -1;
    if (k < 0 || k >= f->downs)
        return -1;
    for (int j = 0; j <= k; j++) {
        club = ref_final(f, s, f->down[j], list, n);
        if (club >= 0)
            list[n++] = club;
    }
    return club;
}

void season_bra_form_extra(const BraForm *f, const BraSeason *s, int i, int *points) {
    int club[BRA_CLUBS_MAX], given[4], ngiven = 0;
    memset(points, 0, (size_t)f->clubs * sizeof *points);
    if (i < 0 || i >= f->stages || f->stage[i].kind != BRA_TABLE)
        return;
    const BraStage *g = &f->stage[i];
    int n = season_bra_form_clubs(f, s, i, club);
    for (int j = 0; j < i; j++)
        for (int k = 0; (g->carry >> j & 1) && s->stage[j].done == 1 && k < n; k++)
            points[club[k]] += s->stage[j].points[club[k]];
    for (int k = 0; k < g->bonus_count; k++) {
        int c = ref_before(f, s, g->bonus[k].who, given, ngiven, i);
        if (c < 0)
            continue;
        given[ngiven++] = c;
        if (holds(club, n, c))
            points[c] += g->bonus[k].points;
    }
}

/* ---- The fixtures ---- */

#define EDGES_MAX (BRA_CLUBS_MAX * (BRA_CLUBS_MAX - 1) / 2)

/* One meeting of every pair: of the groups (inside) or between them. */
typedef struct {
    int count, rounds;
    int round[EDGES_MAX];
    uint8_t end[EDGES_MAX][2];
} Single;

/* Inside: the circle method in each group, all from round 0 (a position with no opponent rests). */
static void inside_rounds(const BraStage *g, Single *x) {
    int first = 0;
    for (int k = 0; k < g->groups; first += g->size[k++]) {
        int m = g->size[k] + (g->size[k] & 1);
        if (m - 1 > x->rounds)
            x->rounds = m - 1;
        for (int r = 0; r < m - 1; r++)
            for (int j = 0; j < m / 2; j++) {
                int a = j ? (r + j) % (m - 1) : m - 1, b = (r + m - 1 - j) % (m - 1);
                if (a >= g->size[k] || b >= g->size[k])
                    continue;
                x->round[x->count] = r;
                x->end[x->count][0] = (uint8_t)(first + a);
                x->end[x->count++][1] = (uint8_t)(first + b);
            }
    }
}

/* The edges of a complete multipartite graph and their colours. at[v][c]: the edge of vertex v with colour c, or -1. */
typedef struct {
    Single *x;
    int colours, at[BRA_CLUBS_MAX][BRA_CLUBS_MAX];
    uint32_t seed;
} Colouring;

/* The same numbers in every run. */
static int draw(Colouring *q, int below) {
    q->seed ^= q->seed << 13;
    q->seed ^= q->seed >> 17;
    q->seed ^= q->seed << 5;
    return (int)((q->seed >> 8) % (uint32_t)below);
}

/* Swaps two colours along the path that starts at v with colour c (v has no edge of colour d). Does nothing and returns 0
 * when the path ends at stop. */
static int swap_path(Colouring *q, int v, int c, int d, int stop) {
    int path[BRA_CLUBS_MAX], len = 0, w = v;
    for (int k = c; q->at[w][k] >= 0; k = c + d - k) {
        int e = path[len++] = q->at[w][k];
        w = q->x->end[e][0] == w ? q->x->end[e][1] : q->x->end[e][0];
    }
    if (w == stop)
        return 0;
    for (int k = 0; k < len; k++)
        for (int j = 0; j < 2; j++)
            q->at[q->x->end[path[k]][j]][k & 1 ? d : c] = -1;
    for (int k = 0; k < len; k++)
        for (int j = 0; j < 2; j++)
            q->at[q->x->end[path[k]][j]][k & 1 ? c : d] = path[k];
    return 1;
}

/* Across: in the least number of colours. That is the most meetings of one position, and one more only when the matches
 * do not fit (Hoffman and Rodger, 1992). An edge with no free colour takes one after a swap of two colours along a path.
 * When the path is of no use the edge pushes another one out, and now and then a swap elsewhere changes the colouring. It
 * works on the groups largest first, so that the order of the groups has no part in it (the ctest runs every set of
 * sizes, so that no set runs out of steps). */
static int across_rounds(const BraStage *g, int n, Single *x) {
    uint8_t vertex[BRA_CLUBS_MAX], group[BRA_CLUBS_MAX];    /* a position, and its place in the order of the sizes */
    int by[BRA_GROUPS_MAX], start[BRA_GROUPS_MAX], first = 0, v = 0;
    for (int k = 0; k < g->groups; first += g->size[k++]) {
        start[k] = first;
        int m = k;
        for (; m > 0 && g->size[by[m - 1]] < g->size[k]; m--)
            by[m] = by[m - 1];
        by[m] = k;
    }
    for (int k = 0; k < g->groups; k++)
        for (int j = 0; j < g->size[by[k]]; j++, v++) {
            vertex[v] = (uint8_t)(start[by[k]] + j);
            group[v] = (uint8_t)k;
        }
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            if (group[a] != group[b]) {
                x->end[x->count][0] = (uint8_t)a;
                x->end[x->count++][1] = (uint8_t)b;
            }
    if (!x->count)
        return 0;
    int colours = n - g->size[by[g->groups - 1]], per = n / 2;
    if ((x->count + per - 1) / per > colours)
        colours = (x->count + per - 1) / per;

    Colouring q = {.x = x, .colours = colours, .seed = 1};
    int stack[EDGES_MAX], waiting = 0;
    memset(q.at, -1, sizeof q.at);
    for (int e = x->count - 1; e >= 0; e--)
        stack[waiting++] = e;
    for (long step = 0; waiting; step++) {
        if (step > 2000000)
            return 0;
        int e = stack[--waiting], turn = draw(&q, 2), a = x->end[e][turn], b = x->end[e][!turn];
        int free_a[BRA_CLUBS_MAX], free_b[BRA_CLUBS_MAX], na = 0, nb = 0, use = -1;
        for (int c = 0; c < colours; c++) {
            if (q.at[a][c] < 0)
                free_a[na++] = c;
            if (q.at[b][c] < 0)
                free_b[nb++] = c;
            if (use < 0 && q.at[a][c] < 0 && q.at[b][c] < 0)
                use = c;
        }
        if (use < 0 && !draw(&q, 4)) {
            int v = draw(&q, n), c = draw(&q, colours), d = draw(&q, colours);
            if (q.at[v][c] >= 0 && q.at[v][d] < 0)
                swap_path(&q, v, c, d, -1);
            stack[waiting++] = e;
            continue;
        }
        if (use < 0) {      /* a vertex has fewer coloured edges than there are colours: na and nb are not 0 */
            use = free_a[draw(&q, na)];
            if (!swap_path(&q, b, use, free_b[draw(&q, nb)], a)) {
                int out = q.at[b][use];
                q.at[x->end[out][0]][use] = q.at[x->end[out][1]][use] = -1;
                stack[waiting++] = out;
            }
        }
        q.at[a][use] = q.at[b][use] = e;
    }
    for (int v = 0; v < n; v++)
        for (int c = 0; c < colours; c++)
            if (q.at[v][c] >= 0)
                x->round[q.at[v][c]] = c;
    for (int e = 0; e < x->count; e++)
        for (int j = 0; j < 2; j++)
            x->end[e][j] = vertex[x->end[e][j]];
    x->rounds = colours;
    return 1;
}

/* Home and away: each position's matches go in pairs, in the order of the rounds and one of each pair at home. The pairs
 * link the matches into paths and rings, which are walked in one direction (end[0] at home). Inside and across make their
 * pairs apart, and the two that are left over make the last pair, so each of the three counts is within one. */
static void home_and_away(Single *x, int n) {
    int link[EDGES_MAX][2], seen[EDGES_MAX] = {0};  /* the match after this one at that end, or -1 */
    memset(link, -1, sizeof link);
    for (int v = 0; v < n; v++) {
        int left[2] = {-1, -1};         /* the match with no partner, inside and across: 2 * the match + its end */
        for (int part = 0; part < 2; part++)
            for (int r = 0; r < x[part].rounds; r++)
                for (int e = 0; e < x[part].count; e++) {
                    if (x[part].round[e] != r || (x[part].end[e][0] != v && x[part].end[e][1] != v))
                        continue;
                    int me = 2 * (part * x[0].count + e) + (x[part].end[e][1] == v);
                    if (left[part] < 0) {
                        left[part] = me;
                        continue;
                    }
                    link[me / 2][me & 1] = left[part];
                    link[left[part] / 2][left[part] & 1] = me;
                    left[part] = -1;
                }
        if (left[0] >= 0 && left[1] >= 0) {
            link[left[0] / 2][left[0] & 1] = left[1];
            link[left[1] / 2][left[1] & 1] = left[0];
        }
    }
    int all = x[0].count + x[1].count;
    for (int pass = 0; pass < 2; pass++)            /* the paths from their ends, then the rings */
        for (int e = 0; e < all; e++) {
            if (seen[e] || (!pass && link[e][0] >= 0 && link[e][1] >= 0))
                continue;
            int from = pass || link[e][0] < 0 ? 0 : 1, m = e;
            while (!seen[m]) {
                seen[m] = 1;
                if (from) {
                    Single *y = &x[m >= x[0].count];
                    uint8_t *end = y->end[m >= x[0].count ? m - x[0].count : m], t = end[0];
                    end[0] = end[1];
                    end[1] = t;
                }
                int to = link[m][!from];
                if (to < 0)
                    break;
                m = to / 2;
                from = to & 1;
            }
        }
}

int season_bra_form_plan(const BraStage *g, int n, BraPlan *p) {
    Single x[2];
    int sum = 0;
    memset(p, 0, sizeof *p);
    memset(x, 0, sizeof x);
    if (g->kind != BRA_TABLE || n < 2 || n > BRA_CLUBS_MAX || g->groups < 1 || g->groups > BRA_GROUPS_MAX || g->in > 4 ||
        g->out > 4 || (!g->in && !g->out) || (g->groups == 1 && g->out))
        return 0;
    for (int k = 0; k < g->groups; k++) {
        if (g->size[k] < 2)
            return 0;
        sum += g->size[k];
    }
    if (sum != n)
        return 0;
    if (g->in)
        inside_rounds(g, &x[0]);
    if (g->out && !across_rounds(g, n, &x[1]))
        return 0;
    int times[2] = {g->in, g->out};
    if (times[0] * x[0].rounds + times[1] * x[1].rounds > BRA_ROUNDS_MAX)
        return 0;
    home_and_away(x, n);
    for (int part = 0; part < 2; part++)
        for (int t = 0; t < times[part]; t++)
            for (int r = 0; r < x[part].rounds; r++, p->rounds++)
                for (int e = 0; e < x[part].count; e++)
                    if (x[part].round[e] == r) {
                        uint8_t *m = p->at[p->rounds][p->matches[p->rounds]++];
                        m[0] = x[part].end[e][t & 1];
                        m[1] = x[part].end[e][!(t & 1)];
                    }
    return p->rounds;
}

int season_bra_form_tie_in(int weekday) {
    int in = BRA_TIE_DRAW_DAYS;
    while ((weekday + in) % 7 != 6) in++;
    return in;
}

int season_bra_form_plan_matches(const BraPlan *p, int k) {
    int n = 0;
    for (int r = 0; r < p->rounds; r++)
        for (int m = 0; m < p->matches[r]; m++)
            n += p->at[r][m][0] == k || p->at[r][m][1] == k;
    return n;
}

/* ---- Named groups (0.8.3) ---- */

static const char *const NAME_STOP[] = {"ec", "fc", "sc", "ac", "cr", "ce", "se", "ad", "aa", "ca", "cs", "ff",
                                        "esporte", "clube", "club", "futebol", "sport", "sociedade", "esportiva",
                                        "associacao", "atletica", "de", "do", "da", "dos", "das", "e"};

static char fold(unsigned char c)
{
    static const char HI[] = "aaaaaaaceeeeiiiidnooooo-ouuuuyps" "aaaaaaaceeeeiiiidnooooo-ouuuuypy";   /* 0xc0 to 0xff */
    if (c >= 'A' && c <= 'Z') return (char)(c - 'A' + 'a');
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) return (char)c;
    if (c >= 0xc0) return HI[c - 0xc0] == '-' ? ' ' : HI[c - 0xc0];
    if (c == 0x8a || c == 0x9a) return 's';
    if (c == 0x8e || c == 0x9e) return 'z';
    return ' ';
}

void season_bra_form_name_key(const char *in, char *out, int size)
{
    char t[128];
    int n = 0;
    for (int i = 0; in[i] && n < (int)sizeof t - 1; i++) {
        /* a state code in brackets: "(AC)" */
        if (in[i] == '(' && in[i + 1] && in[i + 2] && in[i + 3] == ')' && fold((unsigned char)in[i + 1]) >= 'a' &&
            fold((unsigned char)in[i + 2]) >= 'a' && fold((unsigned char)in[i + 1]) <= 'z' &&
            fold((unsigned char)in[i + 2]) <= 'z') {
            t[n++] = ' ';
            i += 3;
            continue;
        }
        t[n++] = fold((unsigned char)in[i]);
    }
    t[n] = 0;
    int k = 0;
    out[0] = 0;
    for (char *w = t; *w;) {
        while (*w == ' ') w++;
        int len = 0;
        while (w[len] && w[len] != ' ') len++;
        if (!len) break;
        int stop = 0;
        for (size_t j = 0; j < sizeof NAME_STOP / sizeof NAME_STOP[0]; j++)
            stop |= (int)strlen(NAME_STOP[j]) == len && !strncmp(NAME_STOP[j], w, (size_t)len);
        if (!stop && k + len + 2 < size) {
            if (k) out[k++] = ' ';
            memcpy(out + k, w, (size_t)len);
            k += len;
            out[k] = 0;
        }
        w += len;
    }
}

int season_bra_form_name_meets(const char *page, const char *game)
{
    if (!*page) return 0;
    if (!strcmp(page, game)) return 2;
    const char *g = game;
    for (const char *w = page; *w;) {
        int len = 0;
        while (w[len] && w[len] != ' ') len++;
        int found = 0;
        while (*g && !found) {
            int gl = 0;
            while (g[gl] && g[gl] != ' ') gl++;
            found = gl == len && !strncmp(g, w, (size_t)len);
            g += gl;
            while (*g == ' ') g++;
        }
        if (!found) return 0;
        w += len;
        while (*w == ' ') w++;
    }
    return 1;
}

/* The key of name k of group g of a named list, or 0. */
static int named_key(const char *named, int g, int k, char *out, int size)
{
    const char *p = named;
    for (int i = 0; i < g && p; i++) {
        p = strchr(p, '|');
        if (p) p++;
    }
    for (int i = 0; i < k && p; i++) {
        const char *bar = strchr(p, '|'), *semi = strchr(p, ';');
        p = semi && (!bar || semi < bar) ? semi + 1 : NULL;
    }
    if (!p || !*p || *p == '|') return 0;
    int n = 0;
    while (p[n] && p[n] != ';' && p[n] != '|' && n < size - 1) out[n] = p[n], n++;
    out[n] = 0;
    return n > 0;
}

void season_bra_form_deal(const BraStage *s, int clubs, const char (*keys)[64], int *group)
{
    int used[BRA_GROUPS_MAX] = {0}, g = 0, step = 1;
    uint8_t met[BRA_GROUPS_MAX][BRA_CLUBS_MAX] = {{0}};         /* a name that a club took */
    for (int i = 0; i < clubs; i++) group[i] = -1;
    for (int pass = 2; s->named && pass >= 1; pass--)
        for (int gr = 0; gr < s->groups; gr++)
            for (int k = 0; k < BRA_CLUBS_MAX && used[gr] < s->size[gr]; k++) {
                char key[64];
                if (!named_key(s->named, gr, k, key, sizeof key)) break;
                for (int i = 0; i < clubs && !met[gr][k]; i++)
                    if (group[i] < 0 && season_bra_form_name_meets(key, keys[i]) == pass) {
                        group[i] = gr, used[gr]++;
                        met[gr][k] = 1;
                    }
            }
    for (int i = 0; i < clubs; i++) {
        if (group[i] >= 0) continue;
        for (int tries = 0; used[g] >= s->size[g] && tries < 4 * s->groups; tries++) {
            if (g + step < 0 || g + step >= s->groups) step = -step;
            else g += step;
        }
        group[i] = g, used[g]++;
        if (g + step < 0 || g + step >= s->groups) step = -step;
        else g += step;
    }
}
