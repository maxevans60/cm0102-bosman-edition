/* Country protection in the UEFA qualifying and play-off rounds: the repair of a drawn round
 * (season_uefa_protect.h). No game memory. */
#include "season_uefa_protect.h"

#include <string.h>

#define SIDES (2 * SEASON_PROTECT_MAX_TIES)

typedef struct {
    const SeasonProtectSide *side;
    const int *group;
    int ties;
    SeasonProtectRandom rnd;
    void *ctx;
    int stop;
} Repair;

static int rnd(Repair *p, int n)
{
    if (p->stop || n <= 1) return 0;
    int r = p->rnd(n, p->ctx);
    if (r < 0) {
        p->stop = 1;
        return 0;
    }
    return r < n ? r : n - 1;
}

int season_protect_key(int seeded, int slot, int tier)
{
    if (slot < 0) return -1;
    if (!seeded) return 0;
    return tier >= 0 && tier <= 255 ? tier : -3;
}

int season_protect_clash(const SeasonProtectSide *a, const SeasonProtectSide *b)
{
    for (int i = 0; i < a->nations && i < SEASON_PROTECT_MAX_NATIONS; i++)
        for (int j = 0; j < b->nations && j < SEASON_PROTECT_MAX_NATIONS; j++)
            if (a->nation[i] && a->nation[i] == b->nation[j]) return 1;
    return 0;
}

static int tie_clash(const Repair *p, const int *from, int t)
{
    return season_protect_clash(&p->side[from[2 * t]], &p->side[from[2 * t + 1]]);
}

int season_protect_clashes(const SeasonProtectSide *side, const int *from, int ties)
{
    int n = 0;
    for (int t = 0; t < ties; t++) n += season_protect_clash(&side[from[2 * t]], &side[from[2 * t + 1]]);
    return n;
}

static int count(const Repair *p, const int *from)
{
    return season_protect_clashes(p->side, from, p->ties);
}

/* Single swaps: each tie with a clash changes one side with a side of the same key in another tie of its group, so
 * that neither tie then has a clash. */
static int swaps(Repair *p, int *from)
{
    for (int pass = 0; pass < p->ties && !p->stop; pass++) {
        int fixed = 0;
        for (int a = 0; a < p->ties && !p->stop; a++) {
            if (!tie_clash(p, from, a)) continue;
            int start = rnd(p, p->ties), done = 0;
            for (int k = 0; k < p->ties && !done; k++) {
                int b = (start + k) % p->ties;
                if (b == a || p->group[b] != p->group[a]) continue;
                for (int ha = 0; ha < 2 && !done; ha++)
                    for (int hb = 0; hb < 2 && !done; hb++) {
                        int x = 2 * a + ha, y = 2 * b + hb;
                        if (p->side[from[x]].key != p->side[from[y]].key) continue;
                        int s = from[x];
                        from[x] = from[y], from[y] = s;
                        if (!tie_clash(p, from, a) && !tie_clash(p, from, b)) {
                            done = 1;
                        } else {
                            from[y] = from[x], from[x] = s;
                        }
                    }
            }
            fixed += done;
        }
        if (!count(p, from)) return 0;
        if (!fixed) break;
    }
    return count(p, from);
}

/* The sides of each group and key change places at random among their own places. */
static void shuffle(Repair *p, int *from)
{
    int places = 2 * p->ties, seen[SIDES] = {0}, at[SIDES];
    for (int i = 0; i < places && !p->stop; i++) {
        if (seen[i]) continue;
        int n = 0;
        for (int j = i; j < places; j++)
            if (!seen[j] && p->group[j / 2] == p->group[i / 2] && p->side[from[j]].key == p->side[from[i]].key)
                seen[j] = 1, at[n++] = j;
        for (int k = n - 1; k > 0; k--) {
            int m = rnd(p, k + 1), s = from[at[k]];
            from[at[k]] = from[at[m]], from[at[m]] = s;
        }
    }
}

int season_protect_round(const SeasonProtectSide *side, const int *group, int ties, SeasonProtectRandom rnd_fn,
                         void *ctx, int *from, int *moved)
{
    Repair p = {side, group, ties, rnd_fn, ctx, 0};
    int places = 2 * ties;
    *moved = 0;
    if (ties < 0 || ties > SEASON_PROTECT_MAX_TIES) return 0;
    for (int i = 0; i < places; i++) from[i] = i;
    int left = count(&p, from);
    if (!left) return 0;
    int best[SIDES], best_left;
    left = swaps(&p, from);
    memcpy(best, from, sizeof(int) * (size_t)places);
    best_left = left;
    for (int i = 0; best_left && i < SEASON_PROTECT_TRIES && !p.stop; i++) {
        int now[SIDES];
        memcpy(now, best, sizeof(int) * (size_t)places);
        shuffle(&p, now);
        left = swaps(&p, now);
        if (left < best_left) memcpy(best, now, sizeof(int) * (size_t)places), best_left = left;
    }
    if (p.stop) {
        for (int i = 0; i < places; i++) from[i] = i;
        return -1;
    }
    memcpy(from, best, sizeof(int) * (size_t)places);
    for (int i = 0; i < places; i++) *moved += from[i] != i;
    return best_left;
}
