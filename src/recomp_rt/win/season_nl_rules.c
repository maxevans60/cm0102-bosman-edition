/* The Nations League rules (0.6.0 slice 28, season_nl.h). This file reads no game memory, so the unit test
 * tests/seasons/test_season_nl.c builds it alone. Research and evidence: docs/research/2026-10-18-nations-league.md.
 */
#include "season_nl.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* F422 (season_gold_cup_loaded): a count of matches of each team that League::check_complete 0x689ad0 made for
 * another club count ((k - 1) x meetings, k != clubs). */
int season_gold_cup_matches_stale(int matches, int meetings, int clubs)
{
    return clubs >= 2 && meetings > 0 && matches > 0 && matches % meetings == 0 && matches / meetings + 1 != clubs;
}

int season_nl_weekday(int day, int month, int year)
{
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (month < 1 || month > 12) return 0;
    if (month < 3) year--;
    int sunday0 = (year + year / 4 - year / 100 + year / 400 + t[month - 1] + day) % 7;
    return (sunday0 + 6) % 7;
}

const SeasonNlEdition *season_nl_first(const char *confed, int s)
{
    for (int i = 0; i < season_nl_edition_count; i++)
        if (!strcmp(season_nl_editions[i].confed, confed) && season_nl_editions[i].season >= s)
            return &season_nl_editions[i];
    return NULL;
}

/* Item 209 (season_nl.h). */
int season_nl_held_after(const char *confed, int last, int year, int (*wc)(int))
{
    if (!confed || year <= last) return 0;
    if (!strcmp(confed, "CONCACAF") && wc) return !wc(year + 1) && !wc(year + 2);
    return (year - last) % 2 == 0;
}

int season_nl_next_after(const char *confed, int last, int year, int (*wc)(int))
{
    for (int y = (year < last ? last : year) + 1; y <= year + 8; y++)
        if (season_nl_held_after(confed, last, y, wc)) return y;
    return 0;
}

const SeasonNlEdition *season_nl_draw_of(const char *confed, int year, int (*wc)(int))
{
    const SeasonNlEdition *last = NULL, *same = NULL;
    for (int i = 0; confed && i < season_nl_edition_count; i++) {
        const SeasonNlEdition *e = &season_nl_editions[i];
        if (strcmp(e->confed, confed)) continue;
        last = e;
        if (wc && !wc(e->year) == !wc(year)) same = e;
    }
    return confed && !strcmp(confed, "CONCACAF") && same ? same : last;
}

/* Days from 1 January 1970 of a date (the civil calendar), for the gaps below. */
static long nl_days(int y, int m, int d)
{
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    long yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

/* Item 215 (season_nl.h). */
int season_nl_late_window(const char *confed, int y, int m, int d)
{
    const SeasonNlEdition *prev = NULL;
    long day = nl_days(y, m, d);
    for (int i = 0; confed && i < season_nl_edition_count; i++) {
        const SeasonNlEdition *e = &season_nl_editions[i];
        if (strcmp(e->confed, confed)) continue;
        long draw = nl_days(e->year + e->draw.year, e->draw.month, e->draw.day);
        if (prev) {
            long after = nl_days(prev->year + prev->final.year, prev->final.month, prev->final.day) + 1;
            if (prev->late1.month)          /* C31: the late ties end the edition (season_nl.c) */
                after = nl_days(prev->year + prev->late1.year, prev->late1.month, prev->late1.day) + prev->late_gap + 1;
            if (after > draw) draw = after;
        }
        prev = e;
        if (draw < day - NL_FRIENDLY_AHEAD) continue;
        for (int k = 0; k < 6; k++) {
            long md = nl_days(e->year + e->md[k].year, e->md[k].month, e->md[k].day);
            if (e->md[k].month && labs(md - day) <= NL_FRIENDLY_NEAR) return 1;
        }
    }
    return 0;
}

/* C31: the same with changing rules off, where the edition of the start season (season `start`) is played again every
 * two years (season_nl.c edition) and its late ties can end after the draw day of the next one. */
int season_nl_late_window_repeat(const char *confed, int start, int y, int m, int d)
{
    const SeasonNlEdition *e = confed ? season_nl_first(confed, start) : NULL;
    if (!e || !e->late1.month) return 0;
    long day = nl_days(y, m, d);
    for (int year = e->year + 2; year <= y + 1; year += 2) {
        long draw = nl_days(year + e->draw.year, e->draw.month, e->draw.day);
        long after = nl_days(year - 2 + e->late1.year, e->late1.month, e->late1.day) + e->late_gap + 1;
        if (after > draw) draw = after;
        if (draw < day - NL_FRIENDLY_AHEAD) continue;
        for (int k = 0; k < 6; k++) {
            long md = nl_days(year + e->md[k].year, e->md[k].month, e->md[k].day);
            if (e->md[k].month && labs(md - day) <= NL_FRIENDLY_NEAR) return 1;
        }
    }
    return 0;
}

/* The table is sorted by confederation, then season (make_nl.py). */
const SeasonNlEdition *season_nl_after(const SeasonNlEdition *e)
{
    if (!e) return NULL;
    return season_nl_first(e->confed, e->season + 1);
}

/* The overall ranking (season_nl.h). */
/* A new nation (pos 0) ranks after the nations of its league. */
static int place_key(const SeasonNlRow *r) { return r->pos > 0 ? r->pos : 1000; }

static int rank_cmp(const void *a, const void *b)
{
    const SeasonNlRow *x = a, *y = b;
    if (x->league != y->league) return x->league - y->league;
    if (x->pos != y->pos) return place_key(x) - place_key(y);
    if (x->points != y->points) return y->points - x->points;
    if (x->gd != y->gd) return y->gd - x->gd;
    if (x->gf != y->gf) return y->gf - x->gf;
    return x->nation - y->nation;
}

void season_nl_rank(SeasonNlRow *rows, int n)
{
    if (rows && n > 1) qsort(rows, (size_t)n, sizeof *rows, rank_cmp);
}

/* The last place of a row's group: the largest place of that league and group. */
static int group_size(const SeasonNlRow *rows, int n, int league, int group)
{
    int last = 0;
    for (int i = 0; i < n; i++)
        if (rows[i].league == league && rows[i].group == group && rows[i].pos > last) last = rows[i].pos;
    return last;
}

int season_nl_next_leagues(const SeasonNlEdition *from, const SeasonNlEdition *to, SeasonNlRow *rows, int n,
                           int *next)
{
    if (!from || !to || !rows || !next || n <= 0 || n > NL_MAX_NATIONS) return 0;
    season_nl_rank(rows, n);

    /* 1. The moves that the edition gives: each nation's league after promotion and relegation. */
    int moved[NL_MAX_NATIONS];
    int lowest_left[NL_MAX_LEAGUES];
    for (int l = 0; l < NL_MAX_LEAGUES; l++) lowest_left[l] = from->down_lowest[l];
    /* The play-outs of 2020-21 and 2022-23 decide the places that the lowest of League C take without them (the
     * play-outs were cancelled, or a build of 0.7.3 or older played the edition). */
    if (from->ties == NL_TIES_2020 || from->ties == NL_TIES_2022)
        for (int i = 0; i < n; i++)
            if (rows[i].league == 2 && rows[i].tie) lowest_left[2] = 0;
    for (int i = n - 1; i >= 0; i--) {             /* from the bottom of the ranking: the lowest first */
        const SeasonNlRow *r = &rows[i];
        int l = r->league;
        moved[i] = l;
        if (l < 0 || l >= from->leagues || r->pos <= 0) continue;     /* a new nation has no place to move by */
        if (r->tie) {                               /* 0.7.4 C31: a tie between leagues decides */
            if (r->tie == 1 && l > 0) moved[i] = l - 1;
            else if (r->tie == -1 && l + 1 < from->leagues) moved[i] = l + 1;
        } else if (from->up_winners && l > 0 && r->pos == 1) moved[i] = l - 1;
        else if (l + 1 < from->leagues && from->down_last[l] && r->pos > 1 &&
                 (from->down_last[l] > 1 ? r->pos >= from->down_last[l] : r->pos == group_size(rows, n, l, r->group)))
            moved[i] = l + 1;
        else if (l + 1 < from->leagues && lowest_left[l] > 0 && r->pos > 1) {
            moved[i] = l + 1;
            lowest_left[l]--;
        }
    }

    /* The best runners-up that go up too (rows are ranked, so the first found are the best). */
    for (int l = 1; l < from->leagues && l < NL_MAX_LEAGUES; l++)
        for (int i = 0, left = from->up_second[l]; i < n && left > 0; i++)
            if (rows[i].league == l && rows[i].pos == 2 && moved[i] == l) {
                moved[i] = l - 1;
                left--;
            }

    /* 2. Fill the leagues of `to` in order: the nations of each moved league, in the ranking (rows are ranked
     * by their old league, so a nation that came down from above comes first, then those that stay, then those
     * that came up). A league with room takes the best of the next moved league. A full league passes the
     * lowest of its order down, which can be a nation that came up (no edition of the table does this: the
     * sizes of each edition fit its moves). The last league takes all that are left. */
    int order[NL_MAX_NATIONS], k = 0;
    for (int l = 0; l <= NL_MAX_LEAGUES; l++)
        for (int pass = 0; pass < 3; pass++)
            for (int i = 0; i < n; i++) {
                if (rows[i].pos <= 0) continue;
                if (moved[i] != l && !(l == NL_MAX_LEAGUES && (moved[i] < 0 || moved[i] >= NL_MAX_LEAGUES)))
                    continue;
                /* pass 0: came down, 1: stays, 2: came up */
                int kind = rows[i].league < moved[i] ? 0 : rows[i].league == moved[i] ? 1 : 2;
                if (kind == pass) order[k++] = i;
            }
    int league = 0, used = 0, size[NL_MAX_LEAGUES] = {0};
    for (int j = 0; j < k; j++) {
        while (league < to->leagues - 1 && used >= to->size[league]) {
            league++;
            used = 0;
        }
        next[order[j]] = league;
        size[league]++;
        used++;
    }

    /* 3. A nation new to the competition (pos 0, open item 183) takes the room that the nations of the edition
     * before leave: in the league of its row if that league has room, else in the first league below with room,
     * else in the last league. So it moves no nation of the edition before, and no league grows past its size
     * while a league below has room (a league of 17 in four groups gave a group of five). */
    for (int i = 0; i < n; i++) {
        if (rows[i].pos > 0) continue;
        int l = rows[i].league < 0 ? 0 : rows[i].league;
        if (l > to->leagues - 1) l = to->leagues - 1;
        while (l < to->leagues - 1 && size[l] >= to->size[l]) l++;
        next[i] = l;
        size[l]++;
    }
    return n;
}

int season_nl_swiss(int n, int *each, int8_t home[NL_SWISS_DAYS][3], int8_t away[NL_SWISS_DAYS][3])
{
    static const char *const six[] = {"65 14 23", "45 21 36", "51 43 62", "12 34 56"};
    static const char *const five[] = {"52 34", "13 45", "24 51", "35 12", "41 23"};
    static const char *const four[] = {"12 34", "23 41", "21 43", "32 14"};
    const char *const *list = n == 6 ? six : n == 5 ? five : n == 4 ? four : NULL;
    int days = n == 5 ? 5 : 4;
    if (!list) return 0;
    *each = n / 2;
    for (int d = 0; d < days; d++)
        for (int i = 0; i < n / 2; i++)
            home[d][i] = (int8_t)(list[d][3 * i] - '1'), away[d][i] = (int8_t)(list[d][3 * i + 1] - '1');
    return days;
}

/* ---- The ties between leagues and the quarter-finals (0.7.4 slice 29, C31) ---- */

#define LAST_PLACE 0

/* The rows (indexes) of a league that hold a group place (LAST_PLACE: the last of their group), in the ranking. */
static int places(const SeasonNlRow *rows, int n, int league, int pos, int *out)
{
    int k = 0;
    for (int i = 0; i < n && k < 8; i++) {
        if (rows[i].league != league || rows[i].pos < 1) continue;
        int want = pos == LAST_PLACE ? group_size(rows, n, league, rows[i].group) : pos;
        if (rows[i].pos == want && (pos != LAST_PLACE || want > 1)) out[k++] = i;
    }
    return k;
}

static int draw_below(int (*rnd)(int), int n)
{
    int r = n > 1 && rnd ? rnd(n) : 0;
    return r < 0 || r >= n ? 0 : r;
}

/* The higher sides against the lower sides, drawn; the higher side is at home in the second leg. */
static int draw_ties(const SeasonNlRow *rows, const int *high, int nh, const int *low, int nl, int (*rnd)(int),
                     SeasonNlTie *out, int at)
{
    int pot[8], left = nl;
    for (int i = 0; i < nl; i++) pot[i] = low[i];
    for (int i = 0; i < nh && left > 0 && at < NL_MAX_TIES; i++) {
        int k = draw_below(rnd, left);
        out[at++] = (SeasonNlTie){rows[pot[k]].nation, rows[high[i]].nation};
        pot[k] = pot[--left];
    }
    return at;
}

/* Every order of four runners-up against four winners of other groups, then one of them by rnd: each order has the
 * same chance, as in the real draw with its one condition. */
static int draw_quarter_finals(const SeasonNlRow *rows, const int *w, const int *r, int n, int (*rnd)(int),
                               SeasonNlTie *out)
{
    int orders[24][4], count = 0;
    if (n != 4) return 0;
    for (int code = 0; code < 256; code++) {
        int o[4] = {code & 3, code >> 2 & 3, code >> 4 & 3, code >> 6 & 3}, ok = 1;
        for (int i = 0; i < 4; i++) {
            ok &= rows[w[i]].group != rows[r[o[i]]].group;
            for (int j = 0; j < i; j++) ok &= o[i] != o[j];
        }
        if (ok && count < 24) memcpy(orders[count++], o, sizeof o);
    }
    if (!count) return 0;
    const int *o = orders[draw_below(rnd, count)];
    for (int i = 0; i < 4; i++) out[i] = (SeasonNlTie){rows[r[o[i]]].nation, rows[w[i]].nation};
    return 4;
}

int season_nl_ties(const SeasonNlEdition *e, const SeasonNlRow *rows, int n, int stage, int (*rnd)(int),
                   SeasonNlTie *out)
{
    int a[8], b[8], na, nb, at = 0;
    if (!e || !rows || !out || n <= 0 || n > NL_MAX_NATIONS) return 0;
    if (stage == NL_STAGE_QF) {
        if (!e->qf) return 0;
        na = places(rows, n, 0, 1, a);
        nb = places(rows, n, 0, 2, b);
        return na == nb ? draw_quarter_finals(rows, a, b, na, rnd, out) : 0;
    }
    if (stage == NL_STAGE_MARCH && e->ties == NL_TIES_2024) {
        na = places(rows, n, 0, 3, a), nb = places(rows, n, 1, 2, b);
        at = draw_ties(rows, a, na, b, nb, rnd, out, at);
        na = places(rows, n, 1, 3, a), nb = places(rows, n, 2, 2, b);
        return draw_ties(rows, a, na, b, nb, rnd, out, at);
    }
    if (stage == NL_STAGE_MARCH && e->ties == NL_TIES_2026) {
        int t[8], l[8], nt = places(rows, n, 0, 3, t), nl = places(rows, n, 0, LAST_PLACE, l);
        na = 0;
        for (int i = nt > 2 ? nt - 2 : 0; i < nt; i++) a[na++] = t[i];
        for (int i = 0; i < nl && i < 2; i++) a[na++] = l[i];
        nb = places(rows, n, 1, 2, b);
        at = draw_ties(rows, a, na, b, nb, rnd, out, at);
        na = places(rows, n, 1, LAST_PLACE, a), nb = places(rows, n, 2, 2, b);
        return draw_ties(rows, a, na, b, nb, rnd, out, at);
    }
    if (stage == NL_STAGE_LATE && (e->ties == NL_TIES_2020 || e->ties == NL_TIES_2022)) {
        na = places(rows, n, 2, LAST_PLACE, a);
        if (e->ties == NL_TIES_2022) {
            if (na < 2) return 0;
            out[0] = (SeasonNlTie){rows[a[na - 1]].nation, rows[a[na - 2]].nation};
            return 1;
        }
        for (int i = 0; i < na / 2; i++) out[at++] = (SeasonNlTie){rows[a[na - 1 - i]].nation, rows[a[i]].nation};
        return at;
    }
    if (stage == NL_STAGE_LATE && e->ties == NL_TIES_2024) {
        na = places(rows, n, 2, LAST_PLACE, a), nb = places(rows, n, 3, 2, b);
        return draw_ties(rows, a, na < 2 ? na : 2, b, nb, rnd, out, at);
    }
    return 0;
}

/* The rank of row i among the rows of its league and group place, from 1 (the rows are ranked). */
static int place_rank(const SeasonNlRow *rows, int i)
{
    int k = 1;
    for (int j = 0; j < i; j++) k += rows[j].league == rows[i].league && rows[j].pos == rows[i].pos;
    return k;
}

void season_nl_ties_text(const SeasonNlRow *rows, int n, const SeasonNlTie *ties, int count, char *out, int room)
{
    int at = 0;
    if (room > 0) *out = 0;
    for (int k = 0; k < count && at < room; k++) {
        int h = -1, l = -1;
        for (int i = 0; i < n; i++) {
            if (rows[i].nation == ties[k].second) h = i;
            if (rows[i].nation == ties[k].first) l = i;
        }
        if (h < 0 || l < 0) continue;
        at += snprintf(out + at, (size_t)(room - at), "%s%c%d#%d-%c%d", at ? "," : "", 'A' + rows[h].league, rows[h].pos,
                       place_rank(rows, h), 'A' + rows[l].league, rows[l].pos);
        if (rows[h].league == rows[l].league && rows[h].pos == rows[l].pos && at < room)
            at += snprintf(out + at, (size_t)(room - at), "#%d", place_rank(rows, l));
    }
}

void season_nl_tie_result(SeasonNlRow *rows, int n, int winner, int loser)
{
    SeasonNlRow *w = NULL, *l = NULL;
    for (int i = 0; i < n; i++) {
        if (rows[i].nation == winner) w = &rows[i];
        if (rows[i].nation == loser) l = &rows[i];
    }
    if (!w || !l || w == l) return;
    w->tie = w->league > l->league ? 1 : 2;
    l->tie = w->league >= l->league ? -1 : 2;
}

int season_nl_paths(const SeasonNlRow *rows, int n, int paths, int per, int *out)
{
    if (!rows || !out || paths <= 0 || per <= 0 || paths > NL_MAX_LEAGUES || n > NL_MAX_NATIONS) return 0;
    char taken[NL_MAX_NATIONS] = {0};
    for (int i = 0; i < paths * per; i++) out[i] = -1;
    int placed = 0, have[NL_MAX_LEAGUES] = {0};
    /* 1. Each path takes its league's group winners, then its other nations, in the ranking. */
    for (int p = 0; p < paths; p++)
        for (int pass = 0; pass < 2; pass++)
            for (int i = 0; i < n && have[p] < per; i++) {
                const SeasonNlRow *r = &rows[i];
                if (taken[i] || r->qualified || r->league != p || (pass == 0) != (r->pos == 1)) continue;
                out[p * per + have[p]++] = r->nation;
                taken[i] = 1;
                placed++;
            }
    /* 2. The places left go to the best nations of the ranking that no path holds, path A first. */
    for (int p = 0; p < paths; p++)
        for (int i = 0; i < n && have[p] < per; i++) {
            if (taken[i] || rows[i].qualified) continue;
            out[p * per + have[p]++] = rows[i].nation;
            taken[i] = 1;
            placed++;
        }
    return placed;
}

void season_nl_path_pairs(const int *path, int *pairs)
{
    pairs[0] = path[0];
    pairs[1] = path[3];
    pairs[2] = path[1];
    pairs[3] = path[2];
}
