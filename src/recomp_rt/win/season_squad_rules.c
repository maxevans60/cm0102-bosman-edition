/* Squad registration rules without game memory: season_squad_rules.h. */
#include "season_squad_rules.h"

#include <stdlib.h>

int squad_uefa_minimum(int season, int *club)
{
    int all = season < SQUAD_UEFA_FIRST ? 0 : season == 2006 ? 4 : season == 2007 ? 6 : 8;
    if (club) *club = all / 2;
    return all;
}

/* The season in which a player turns 21 starts in born + 21 for a birthday from July on, else in born + 20. */
static int turns_21_season(int born, int born_day) { return born + (born_day >= 181 ? 21 : 20); }

int squad_youth_season(int y, int born, int born_day)
{
    return born > 1900 && y >= turns_21_season(born, born_day) - 6 && y <= turns_21_season(born, born_day);
}

int squad_under_21(int born, int season) { return born >= season - 21; }

void squad_youth_add(SquadYouth *t, int y, int born, int born_day, int in_assoc, int at_club)
{
    if (!squad_youth_season(y, born, born_day)) return;
    uint32_t bit = 1u << (y - born - 14);
    if (in_assoc) t->assoc |= bit;
    else t->away |= bit;
    if (at_club) t->club |= bit;
}

static int bits(uint32_t v)
{
    int n = 0;
    for (; v; v &= v - 1) n++;
    return n;
}

int squad_home_grown(const SquadYouth *t, int national)
{
    return bits(t->assoc) >= 3 || (national && !t->away);
}

int squad_club_trained(const SquadYouth *t) { return bits(t->club) >= 3; }

void squad_month_day(int yday, int year, int *month, int *day)
{
    static const int len[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0), m = 0;
    while (m < 11 && yday >= len[m] + (m == 1 && leap)) yday -= len[m] + (m == 1 && leap), m++;
    *month = m + 1;
    *day = yday + 1;
}

int squad_last_point(const SquadWindow *w, int n, int year, int month, int day)
{
    int today = year * 10000 + month * 100 + day, best = 0;
    for (int i = -1; i < n; i++) {
        int point = i < 0 ? 701 : w[i].em * 100 + w[i].ed;
        if (point / 100 == 6) continue;          /* June belongs to the season that ends: no list then */
        for (int y = year - 1; y <= year; y++) {
            int at = y * 10000 + point;
            if (at <= today && at > best) best = at;
        }
    }
    return best;
}

int squad_window_open(const SquadWindow *w, int n, int month, int day, int summer)
{
    int at = month * 100 + day;
    for (int i = 0; i < n; i++) {
        if (summer && (w[i].em < 7 || w[i].em > 9)) continue;
        int from = w[i].sm * 100 + w[i].sd, to = w[i].em * 100 + w[i].ed;
        if (from <= to ? at >= from && at < to : at >= from || at < to) return 1;
    }
    return 0;
}

static int order(const void *a, const void *b)
{
    const SquadMan *x = a, *y = b;
    if (x->first != y->first) return y->first - x->first;
    if (x->ability != y->ability) return x->ability < y->ability ? 1 : -1;
    return x->id < y->id ? -1 : x->id > y->id;
}

void squad_list(SquadMan *m, int n, int max_list, int max_other, int max_not_club)
{
    if (n > 1) qsort(m, (size_t)n, sizeof *m, order);
    int listed = 0, other = 0, not_club = 0;
    for (int i = 0; i < n; i++) {
        m[i].listed = 0;
        if (listed >= max_list || (!m[i].home_grown && other >= max_other) ||
            (!m[i].club_trained && not_club >= max_not_club))
            continue;
        m[i].listed = 1;
        listed++;
        other += !m[i].home_grown;
        not_club += !m[i].club_trained;
    }
}

int squad_over_limit(SquadCount before, SquadCount after, int max_list, int max_other, int max_not_club)
{
    return (after.in > max_list && after.in > before.in) || (after.other > max_other && after.other > before.other) ||
           (after.not_club > max_not_club && after.not_club > before.not_club);
}
