/* The plans of Portugal's third tier after its series (0.7.4 slices 12 and 12b). See season_por_third_plan.h. */
#include "season_por_third_plan.h"
#include "season_po_plan.h"

#include <stdio.h>
#include <string.h>

/* Each row names the rules rows of docs/research/rules-0.6.0/por.tsv that it covers and a part of their text. */
const PorFormRow season_por_third_rows[] = {
    {2001, 2003, POR_PLAYOUT3, 'p', "16th of each zone to a three-club play-off"},            /* por-3, -12, -21 */
    {2005, 2006, POR_KO4, 'p', "series winners to championship play-off"},                   /* por-39, -48 */
    {2007, 2007, POR_GROUPS_KO4, 'p', "top 6 of each series to a promotion group, the rest to two relegation groups"},
    /* por-57 */
    {2008, 2008, POR_GROUPS_KO4_ONE, 'p', "top 6 of each series to a promotion group, the rest to a relegation group"},
    /* por-66 */
    {2009, 2011, POR_GROUP3, 'p', "zone winners to a play-off"},                             /* por-75, -84, -93 */
    {2013, 2014, POR_GROUPS_TIE, 's', "promotion and relegation groups"},                    /* por-111, -120 */
    {2015, 2015, POR_GROUPS_TIE2, 's', "promotion and relegation groups"},                   /* por-129 */
    {2016, 2016, POR_GROUPS_CROSS, 's', "promotion and relegation groups"},                  /* por-138 */
    {2017, 2017, POR_KO8, 'p', "5 series winners and the 3 best runners-up"},                /* por-147 */
    {2018, 2018, POR_KO8, 'p', "top 2 of each series to two-legged play-offs"},              /* por-156 */
    {2019, 2019, POR_BEST2, 'u', "most points of all series"},                               /* por-165 (L22) */
    {2020, 2020, POR_GROUPS2, 'p', "series winners to 2 promotion series of 4"},             /* por-174 */
    {2021, 2022, POR_LIGA3_TWO, 'p', "promotion-series runners-up play each other"},         /* por-184, -193 */
    {2023, 0, POR_LIGA3_ONE, 'p', "3rd of promotion series v 16th of Liga Portugal 2"},      /* por-202 on */
};
const int season_por_third_row_count = (int)(sizeof season_por_third_rows / sizeof season_por_third_rows[0]);

PorForm season_por_third_form(int season, const char *playoffs_text, const char *split_text, const char *up_text)
{
    for (int i = 0; i < season_por_third_row_count; i++) {
        const PorFormRow *r = &season_por_third_rows[i];
        if (season < r->first || (r->last && season > r->last)) continue;
        const char *text = r->field == 's' ? split_text : r->field == 'u' ? up_text : playoffs_text;
        return text && strstr(text, r->part) ? r->form : POR_NONE;
    }
    return POR_NONE;
}

int season_por_third_playout_down(const char *playoffs_text)
{
    return playoffs_text && strstr(playoffs_text, "the last club goes down") ? 1 : 2;
}

/* The stages of each phase: {promotion stages, stages that decide who goes down (or the qualification groups)}. */
static const int stages[POR_FORM_LAST + 1][3][2] = {
    [POR_PLAYOUT3] = {{0, 1}},                          /* the play-out group */
    [POR_KO4] = {{1, 0}},                               /* the knockout of four */
    [POR_GROUP3] = {{1, 0}},                            /* the group of the zone winners */
    [POR_GROUPS_KO4] = {{4, 8}, {1, 0}},                /* 4 promotion groups, 2 relegation groups a series; the
                                                         * knockout */
    [POR_GROUPS_KO4_ONE] = {{4, 4}, {1, 0}},            /* 4 promotion groups, 4 relegation groups; the knockout */
    [POR_GROUPS_TIE] = {{2, 8}, {2, 4}},                /* 2 promotion groups of 8, 8 relegation groups; the
                                                         * runners-up
                                                         * tie,
                                                         * the
                                                         * final,
                                                         * 4
                                                         * play-out
                                                         * ties.
                                                         * */
    [POR_GROUPS_TIE2] = {{2, 8}, {2, 4}, {0, 2}},       /* the same; the second play-out round */
    [POR_GROUPS_CROSS] = {{2, 8}, {3, 4}, {0, 2}},      /* the same groups; 2 cross ties, the final, 4 play-out ties;
                                                         * the second play-out round */
    [POR_GROUPS2_NOQ] = {{2, 0}, {1, 0}},               /* 2020/21 with no Liga 3 next season: no qualification */
    [POR_KO8] = {{4, 0}, {1, 0}},                       /* 4 quarter-finals; the knockout of four */
    [POR_GROUPS2] = {{2, 8}, {1, 0}},                   /* 2 promotion groups, 8 qualification groups; the final */
    [POR_LIGA3_TWO] = {{2, 4}, {2, 0}, {1, 0}},         /* 2 promotion series, 4 relegation series; the final, the
                                                         * runners-up
                                                         * tie;
                                                         * the
                                                         * tie
                                                         * with
                                                         * the
                                                         * 16th
                                                         * above.
                                                         * */
    [POR_LIGA3_ONE] = {{1, 2}, {1, 0}},                 /* the promotion series, 2 relegation series; the tie */
};

int season_por_third_phase_stages(PorForm form, int k, int *promo, int *rel)
{
    if ((int)form <= 0 || form > POR_FORM_LAST || k < 0 || k > 2) return 0;
    *promo = stages[form][k][0];
    *rel = stages[form][k][1];
    return *promo + *rel > 0;
}

int season_por_third_phases(PorForm form, int base, int first[3], int last[3])
{
    int n = 0, at = base, p, r;
    while (n < 3 && season_por_third_phase_stages(form, n, &p, &r)) {
        first[n] = at;
        last[n] = at + p + r - 1;
        at = last[n] + 1;
        n++;
    }
    return n;
}

int season_por_third_count(PorForm form, int base)
{
    if (form == POR_BEST2) return base + 1;
    int first[3], last[3], n = season_por_third_phases(form, base, first, last);
    return n ? last[n - 1] + 2 : 0;
}

void season_por_third_rank(const int *points, const int *matches, int n, int *out)
{
    for (int i = 0; i < n; i++) {
        int j = i;
        /* a better than b: points[a] / matches[a] > points[b] / matches[b], by cross products (no matches: 0). */
        for (; j > 0; j--) {
            int a = i, b = out[j - 1];
            long long pa = (long long)points[a] * (matches[b] > 0 ? matches[b] : 1);
            long long pb = (long long)points[b] * (matches[a] > 0 ? matches[a] : 1);
            if (matches[a] <= 0) pa = 0;
            if (matches[b] <= 0) pb = 0;
            if (pa <= pb) break;
            out[j] = out[j - 1];
        }
        out[j] = i;
    }
}

int season_por_third_snake(int n, int *a, int *b)
{
    int k = n / 2, out[8];
    if ((n != 8 && n != 4) || !season_por_third_snake_groups(2, k, out)) return 0;
    for (int i = 0; i < k; i++) a[i] = out[i], b[i] = out[k + i];
    return k;
}

int season_por_third_snake_groups(int g, int size, int *out)
{
    if (g < 1 || g > 8 || size < 2 || size > 8) return 0;
    for (int r = 0; r < size; r++)
        for (int i = 0; i < g; i++) {
            int grp = r % 2 == 0 ? i : g - 1 - i;
            out[grp * size + r] = r * g + i;
        }
    return g;
}

int season_por_third_rel_groups(PorForm form)
{
    switch (form) {
    case POR_GROUPS_KO4: return 2;
    case POR_GROUPS_KO4_ONE:
    case POR_GROUPS_TIE:
    case POR_GROUPS_TIE2:
    case POR_GROUPS_CROSS: return 1;
    default: return 0;
    }
}

int season_por_third_rel_places(PorForm form, int size, int down_each, int *flags)
{
    int down = 0;
    for (int j = 0; j < size; j++) flags[j] = 0;
    switch (form) {
    case POR_GROUPS_KO4:
        /* The last two of a group of 4 (its runner-up may go down too: flag 3); the last of a group of 3. */
        down = size >= 4 ? 2 : 1;
        if (size >= 3) flags[1] = 3;
        break;
    case POR_GROUPS_KO4_ONE: down = size > 3 ? 3 : size - 1; break;  /* 4th to 6th of a group of 6: the last three */
    case POR_GROUPS_TIE:
    case POR_GROUPS_TIE2:
    case POR_GROUPS_CROSS:
        down = size > 2 ? 2 : size - 1;                      /* 7th and 8th of 8; the 6th plays a play-out tie */
        if (size >= 3) flags[size - 3] = 2;
        break;
    case POR_LIGA3_TWO:
    case POR_LIGA3_ONE: down = down_each; break;
    default: return 0;
    }
    if (down > size) down = size;
    for (int j = size - down; j < size; j++) flags[j] = 1;
    return down;
}

int season_por_third_carry(PorForm form, int rel, int points)
{
    if (points <= 0) return 0;
    if (form == POR_GROUPS_KO4 || form == POR_GROUPS_KO4_ONE) return (points + 1) / 2;
    if (!rel) return 0;
    if (form == POR_GROUPS_TIE || form == POR_GROUPS_TIE2) return (points + 1) / 2;
    if (form == POR_GROUPS_CROSS) return (points + 3) / 4;
    return 0;
}

int season_por_third_liga3_bonus(PorForm form, int season, int place, int points)
{
    if (form == POR_LIGA3_TWO && place >= 5 && place <= 12) return 13 - place;
    if (form != POR_LIGA3_ONE || place < 5 || place > 10) return 0;
    if (season < 2024) return 11 - place;
    if (points < 10) return 0;
    return 11 - place + (points >= 25 ? 3 : points >= 20 ? 2 : points >= 15 ? 1 : 0);
}

int season_por_third_liga3_cross(int g, int place) { return place == 0 || place == 3 ? g : 1 - g; }

int season_por_third_liga3_rel(int g, int j, int *series)
{
    *series = g / 2;
    return 5 + g % 2 + 2 * j;
}

int season_por_third_upper_first(int season, int i) { return season == 2016 ? i == 0 : season >= 2025; }

int season_por_third_runner_first(int season) { return season == 2013 || season == 2015; }

int season_por_third_playout_ties(int season, int *home, int *away)
{
    static const int ties[4][4][2] = {{{0, 7}, {1, 6}, {2, 5}, {3, 4}}, {{3, 1}, {0, 2}, {5, 4}, {7, 6}},
                                      {{3, 6}, {4, 7}, {2, 1}, {0, 5}}, {{4, 1}, {5, 0}, {2, 6}, {3, 7}}};
    if (season < 2013 || season > 2016) return 0;
    for (int i = 0; i < 4; i++) home[i] = ties[season - 2013][i][0], away[i] = ties[season - 2013][i][1];
    return 4;
}

int season_por_third_playout_second(int season, int *home, int *away)
{
    static const int ties[2][2][2] = {{{2, 1}, {0, 3}}, {{2, 0}, {1, 3}}};
    if (season != 2015 && season != 2016) return 0;
    for (int i = 0; i < 2; i++) home[i] = ties[season - 2015][i][0], away[i] = ties[season - 2015][i][1];
    return 2;
}

/* The numbers of a text up to `end` (NULL: its end). */
static int numbers(const char *p, const char *end, int *out, int max)
{
    int n = 0;
    while (*p && (!end || p < end)) {
        if (*p < '0' || *p > '9') {
            p++;
            continue;
        }
        int v = 0;
        while (*p >= '0' && *p <= '9') v = v * 10 + (*p++ - '0');
        if (n < max) out[n++] = v;
    }
    return n;
}

int season_por_third_series(const char *text, int *sizes)
{
    int total = 0, v[POR_SERIES_MAX + 1], sum = 0;
    const char *open = text ? strchr(text, '(') : NULL, *close = open ? strchr(open, ')') : NULL;
    if (!close || numbers(text, open, &total, 1) != 1) return 0;
    int n = numbers(open, close, v, POR_SERIES_MAX + 1);
    const char *of = strstr(open, " of ");
    if (n == 2 && of && of < close) {
        if (v[0] > POR_SERIES_MAX) return 0;
        n = v[0];
        for (int i = 0, each = v[1]; i < n; i++) sizes[i] = each;
    } else {
        if (n > POR_SERIES_MAX) return 0;
        for (int i = 0; i < n; i++) sizes[i] = v[i];
    }
    if (n < 3) return 0;
    int whole = n == 3;
    for (int i = 0; i < n; i++) {
        if (sizes[i] < 8 || sizes[i] > 20) return 0;
        sum += sizes[i];
        whole &= sizes[i] == 20;
    }
    return sum == total && !whole ? n : 0;
}

int season_por_third_holds(PorForm form, int season, int n, const int *sizes)
{
    int series = 0, least = 2;
    switch (form) {
    case POR_PLAYOUT3:
    case POR_GROUP3: series = 3; break;
    case POR_KO4: series = 4; break;
    case POR_GROUPS_KO4: series = 4, least = 10; break;
    case POR_GROUPS_KO4_ONE: series = 4, least = 8; break;
    case POR_KO8: series = season == 2017 ? 5 : 4; break;
    case POR_GROUPS_TIE:
    case POR_GROUPS_TIE2:
    case POR_GROUPS_CROSS:
    case POR_GROUPS2:
    case POR_GROUPS2_NOQ: series = 8, least = 5; break;
    case POR_LIGA3_TWO: series = 2, least = 8; break;
    case POR_LIGA3_ONE: series = 2, least = 6; break;
    default: return 1;
    }
    if (n != series) return 0;
    for (int i = 0; i < n; i++)
        if (sizes[i] < least) return 0;
    return 1;
}

int season_por_third_few(int n, int *of, int count)
{
    for (;;) {
        int size[POR_SERIES_MAX] = {0}, one = -1, none = -1;
        for (int i = 0; i < count; i++)
            if (of[i] >= 0) size[of[i]]++;
        for (int s = n - 1; s >= 0; s--) {
            if (!size[s]) none = s;
            if (size[s] == 1) one = s;
        }
        if (none >= 0) {
            for (int i = 0; i < count; i++)
                if (of[i] > none) of[i]--;
            if (!--n) return 0;
            continue;
        }
        if (one < 0 || n == 1) return n;
        int to = one == 0 ? 1 : one == n - 1 ? n - 2 : size[one + 1] <= size[one - 1] ? one + 1 : one - 1;
        int gives = size[to] >= 20;
        for (int i = count - 1; i >= 0; i--)
            if (of[i] == (gives ? to : one)) {
                of[i] = gives ? one : to;
                break;
            }
    }
}

int season_por_third_short(int n, int *sizes, int have)
{
    int sum = 0;
    for (int i = 0; i < n; i++) sum += sizes[i];
    while (sum > have && sum > 0) {
        int most = 0;
        for (int i = 1; i < n; i++)
            if (sizes[i] >= sizes[most]) most = i;
        sizes[most]--;
        sum--;
    }
    return sum;
}

int season_por_third_down_cap(int size, int down) { return down > size / 2 ? size / 2 : down; }

void season_por_third_series_down(const char *text, int n, int *down)
{
    int v[POR_SERIES_MAX + 1], k = 0;
    for (int i = 0; i < n; i++) down[i] = 0;
    if (!text) return;
    const char *each = strstr(text, "bottom "), *open = strchr(text, '(');
    if (!each) each = strstr(text, "last ");
    if (each && numbers(each, NULL, v, 1) == 1) {
        k = 1;
    } else if (open) {
        k = numbers(open, strchr(open, ')'), v, POR_SERIES_MAX + 1);
        if (strstr(open, " per ")) k = k ? 1 : 0;
    }
    if (k != 1 && k != n) return;
    for (int i = 0; i < n; i++) down[i] = v[k == 1 ? 0 : i];
}

int season_por_third_worst(const char *text)
{
    int v = 0;
    const char *p = text ? strstr(text, " worst 12th") : NULL;
    if (!p) return 0;
    while (p > text && p[-1] >= '0' && p[-1] <= '9') p--;
    return numbers(p, NULL, &v, 1) ? v : 0;
}

void season_por_third_ko4_tree(int season, int *tree)
{
    tree[0] = 1, tree[1] = 0;
    tree[2] = season == 2007 ? 2 : 3, tree[3] = season == 2007 ? 3 : 2;
}

int season_por_third_qualify(int g, int j, int *series)
{
    int low = g / 2 * 2, second = g % 2;
    *series = low + (j < 2 ? second : 1 - second);
    return 2 + j;
}

int season_por_third_rel8(int season, int g, int j, int *series)
{
    *series = season == 2016 && j >= 4 ? (g ^ 1) : g;
    return 3 + j;
}

static int group_span(int clubs, int meetings) { return 7 * season_po_group_rounds(clubs, meetings) + 2; }

int season_por_third_need_days(PorForm form)
{
    int tie = 1 + season_po_knockout_days(2, 1, 2), final = 1 + season_po_knockout_days(2, 1, 1);
    int ko4 = 1 + season_po_knockout_days(4, 2, 1);
    switch (form) {
    case POR_PLAYOUT3: return group_span(3, 1);
    case POR_KO4: return ko4;
    case POR_GROUP3: return group_span(3, 2);
    case POR_GROUPS_KO4: return group_span(6, 2) + ko4;
    case POR_GROUPS_KO4_ONE: return group_span(6, 2) + ko4;
    case POR_GROUPS_TIE: return group_span(8, 2) + (tie > final ? tie : final);
    case POR_GROUPS_TIE2:
    case POR_GROUPS_CROSS: return group_span(8, 2) + 2 * tie;
    case POR_KO8: return tie + ko4;
    case POR_GROUPS2:
    case POR_GROUPS2_NOQ: return group_span(4, 2) + final;
    case POR_LIGA3_TWO: return group_span(4, 2) + 2 * tie;
    case POR_LIGA3_ONE: return group_span(8, 2) + tie;
    default: return 0;
    }
}

int season_por_third_zone_dates(int base, const int *days, int n, int target, int mode, SeasonTemplateDate *out,
                                char *why, int why_size)
{
    int kept[SEASON_TEMPLATE_MAX], from[SEASON_TEMPLATE_MAX], k = 0;
    if (n < 1 || n > SEASON_TEMPLATE_MAX) {
        snprintf(why, (size_t)why_size, "%d dates", n);
        return 0;
    }
    for (int i = 0; i < n; i++) {
        int seen = 0;
        for (int j = 0; j < k; j++) seen |= kept[j] == days[i];
        if (days[i] > target || seen) continue;
        from[k] = i;
        kept[k++] = days[i];
    }
    if (k < 2) {
        snprintf(why, (size_t)why_size, "%d class dates before the target", k);
        return 0;
    }
    if (season_template_plan_from(base, kept, k, n, mode, SEASON_TEMPLATE_EARLIER, out, why, why_size) != n) return 0;
    for (int i = 0; i < n; i++) {
        out[i].from = from[out[i].from];
        if (out[i].day > target) {
            snprintf(why, (size_t)why_size, "a date after the target");
            return 0;
        }
    }
    return n;
}
