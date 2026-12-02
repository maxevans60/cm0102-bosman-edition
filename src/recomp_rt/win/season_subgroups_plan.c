/* The subgroups shape, pure part (season_subgroups.h): the rows, the subgroups, the sections and the match plans.
 * Host code only; ctest season_subgroups. */
#include "season_subgroups.h"
#include "season_rules.h"

#include <stddef.h>
#include <string.h>

/* S14. Segunda División B 2020/21 (row spa-156): the groups split into two subgroups that play a double round robin;
 * then the 1st to 3rd of each subgroup (the promotion groups, "C"), the 4th to 6th (the groups for places in the
 * Primera División RFEF, "D") and the rest (the groups of permanence, "E") play the clubs of the other subgroup of
 * their section home and away, with the points and goals of the first phase (es.wikipedia "Segunda División B de
 * España 2020-21": "comenzando cada equipo su fase específica con los puntos y goles obtenidos"; en.wikipedia
 * "2020-21 Segunda División B"). In a subgroup of 11 the 4th to 7th play for the Primera RFEF places and the 8th to
 * 11th in E (es.wikipedia: groups II-D and III-D of 7 clubs, 26 matches each). */
const SeasonSubgroups season_subgroups_rows[] = {
    {"spa_second_b", 2020, 2020, "first phase in subgroups", 2, 2, 3, {3, 6}, 10},
};

const int season_subgroups_row_count = (int)(sizeof season_subgroups_rows / sizeof season_subgroups_rows[0]);

const SeasonSubgroups *season_subgroups_find(const char *file, int season)
{
    if (!file) return NULL;
    const SeasonRule *r = season_rules_row_of(file, season);
    if (!r) return NULL;
    for (int i = 0; i < season_subgroups_row_count; i++) {
        const SeasonSubgroups *s = &season_subgroups_rows[i];
        if (strcmp(s->file, file) || r->season < s->first || (s->last && r->season > s->last)) continue;
        if (s->text && !(r->split_text && strstr(r->split_text, s->text))) continue;
        return s;
    }
    return NULL;
}

int season_subgroups_section(const SeasonSubgroups *s, int place, int size)
{
    int k = 0, more = s->base && size > s->base ? size - s->base : 0;
    while (k < s->sections - 1 && place >= s->cut[k] + (k ? more : 0)) k++;
    return k;
}

void season_subgroups_sizes(int n, int size[2])
{
    size[1] = n / 2;
    size[0] = n - size[1];
}

static void add(SubgroupsPlan *p, int r, int home, int away)
{
    if (r >= p->rounds) p->rounds = r + 1;
    int k = p->count[r]++;
    p->home[r][k] = (signed char)home;
    p->away[r][k] = (signed char)away;
}

/* A round robin of the m clubs in idx (the circle method: idx[0] fixed, the others turn), `meetings` times, on rounds
 * from 0. Meeting k + 1 is meeting k with home and away swapped. */
static int round_robin(SubgroupsPlan *p, const int *idx, int m, int meetings)
{
    int ring[SUBGROUPS_CLUBS_MAX + 1], size = m + (m & 1);
    for (int i = 0; i < m; i++) ring[i] = idx[i];
    if (m & 1) ring[m] = -1;                    /* a rest */
    int per = size - 1;
    for (int r = 0; r < per; r++) {
        for (int i = 0; i < size / 2; i++) {
            int a = ring[i], b = ring[size - 1 - i];
            if (a < 0 || b < 0) continue;
            /* The fixed club alternates; the others by their slot, so that each club is at home about half the time. */
            int a_home = i == 0 ? (r % 2 == 0) : (i % 2 == 1);
            for (int k = 0; k < meetings; k++) {
                int h = (a_home ^ (k & 1)) ? a : b;
                add(p, r + k * per, h, h == a ? b : a);
            }
        }
        /* Turn every slot but the first. */
        int last = ring[size - 1];
        for (int i = size - 1; i > 1; i--) ring[i] = ring[i - 1];
        ring[1] = last;
    }
    return per * meetings;
}

/* Each of the a clubs of x meets each of the b clubs of y `meetings` times: max(a, b) rounds a meeting. */
static int cross(SubgroupsPlan *p, const int *x, int a, const int *y, int b, int meetings)
{
    int R = a > b ? a : b;
    for (int r = 0; r < R; r++)
        for (int i = 0; i < R; i++) {
            int j = (i + r) % R;
            if (i >= a || j >= b) continue;
            int x_home = (r + i) % 2 == 0;
            for (int k = 0; k < meetings; k++) {
                int home_x = x_home ^ (k & 1);
                add(p, r + k * R, home_x ? x[i] : y[j], home_x ? y[j] : x[i]);
            }
        }
    return R * meetings;
}

static int bad(int n, const int *sub)
{
    if (n < 4 || n > SUBGROUPS_CLUBS_MAX || !sub) return 1;
    for (int i = 0; i < n; i++)
        if (sub[i] != 0 && sub[i] != 1) return 1;
    return 0;
}

int season_subgroups_plan1(int n, const int *sub, int meetings, SubgroupsPlan *p)
{
    memset(p, 0, sizeof *p);
    if (bad(n, sub) || meetings < 1) return 0;
    for (int g = 0; g < 2; g++) {
        int idx[SUBGROUPS_CLUBS_MAX], m = 0;
        for (int i = 0; i < n; i++)
            if (sub[i] == g) idx[m++] = i;
        if (m < 2) return p->rounds = 0;
        if ((m + (m & 1) - 1) * meetings > SUBGROUPS_ROUNDS_MAX) return p->rounds = 0;
        round_robin(p, idx, m, meetings);
    }
    return p->rounds;
}

int season_subgroups_plan2(int n, const int *sub, const int *section, int meetings, SubgroupsPlan *p)
{
    memset(p, 0, sizeof *p);
    if (bad(n, sub) || !section || meetings < 1) return 0;
    for (int s = 0; s < SUBGROUPS_SECTIONS_MAX; s++) {
        int x[SUBGROUPS_CLUBS_MAX], y[SUBGROUPS_CLUBS_MAX], a = 0, b = 0;
        for (int i = 0; i < n; i++)
            if (section[i] == s) {
                if (sub[i] == 0) x[a++] = i;
                else y[b++] = i;
            }
        if (!a && !b) continue;
        if (!a || !b) return p->rounds = 0;     /* a section with one side has no match */
        if ((a > b ? a : b) * meetings > SUBGROUPS_ROUNDS_MAX) return p->rounds = 0;
        cross(p, x, a, y, b, meetings);
    }
    return p->rounds;
}

int season_subgroups_matches(const SubgroupsPlan *p, int i)
{
    int m = 0;
    for (int r = 0; r < p->rounds; r++)
        for (int k = 0; k < p->count[r]; k++) m += p->home[r][k] == i || p->away[r][k] == i;
    return m;
}

int season_subgroups_days(int dates, int r1, int r2, int *day1, int *day2)
{
    if (r1 < 1 || r2 < 1 || r1 + r2 > dates) return 0;
    int before = dates - r2;
    for (int k = 0; k < r1; k++) day1[k] = k * before / r1;
    for (int k = 0; k < r2; k++) day2[k] = before + k;
    return 1;
}
