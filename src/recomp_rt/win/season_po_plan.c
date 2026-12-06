/* The plans of the play-off group and the stage final (0.7.4 slice 4). See season_po_plan.h. */
#include "season_po_plan.h"

#include <string.h>

int season_po_group_text(const char *playoffs_text)
{
    return playoffs_text && strstr(playoffs_text, "promotion play-off group") != NULL;
}

/* The start points of the Greek second tier's promotion play-off group, 2009/10 to 2012/13 (item P49). The season
 * page of 2009/10 gives the rule: the last club of the group starts at 0 and each other club with its league points
 * above it divided by 4, rounded (en.wikipedia.org 2009-10 Beta Ethniki: 62, 53, 52 and 50 points give OFI 3, Ethnikos
 * Piraeus 1, Panserraikos 1, Pierikos 0). 2010/11 says "rounded to the nearest whole number" (2010-11 Football League
 * (Greece): 69, 60, 56 and 52 points give OFI +4, Levadiakos +2, Doxa Drama +1, Diagoras 0). The pages of 2011/12 and
 * 2012/13 give no rule, and their start points are those of the same rule (64, 61, 60, 57: 2, 1, 1, 0; 73, 73, 71, 68:
 * 1, 1, 1, 0). Slice 14: rounded to the nearest (slice 4 rounded down). */
static const struct { const char *file; int first, last, divisor; } divisors[] = {
    {"gre_second", 2009, 2012, 4},
};

int season_po_group_divisor(const char *file, int season)
{
    for (size_t i = 0; file && i < sizeof divisors / sizeof divisors[0]; i++)
        if (!strcmp(file, divisors[i].file) && season >= divisors[i].first && season <= divisors[i].last)
            return divisors[i].divisor;
    return 0;
}

void season_po_group_start(const int *points, int n, int divisor, int *start)
{
    int low = 0;
    for (int i = 0; i < n; i++)
        if (i == 0 || points[i] < low) low = points[i];
    for (int i = 0; i < n; i++) start[i] = divisor > 0 ? (2 * (points[i] - low) + divisor) / (2 * divisor) : 0;
}

int season_po_group_rounds(int n, int meetings)
{
    if (n < 2 || meetings < 1) return 0;
    return meetings * (n + (n & 1) - 1);
}

int season_po_knockout_round_days(int n, int semi_legs, int final_legs, int round, int *draw, int *play)
{
    int rounds = n == 4 ? 2 : n == 2 ? 1 : 0;
    if (round < 0 || round >= rounds) return 0;
    (void)final_legs;
    if (round == 0) {
        *draw = 1;
        *play = 4;
        return 1;
    }
    /* The semi-finals end on day 4 (one match) or day 4 + the gap (two legs). */
    int semis_end = 4 + (semi_legs == 2 ? SEASON_PO_LEG_GAP : 0);
    *draw = semis_end + 1;
    *play = *draw + 3;
    return 1;
}

int season_po_knockout_days(int n, int semi_legs, int final_legs)
{
    int rounds = n == 4 ? 2 : n == 2 ? 1 : 0, draw, play;
    if (!rounds || !season_po_knockout_round_days(n, semi_legs, final_legs, rounds - 1, &draw, &play)) return 0;
    return play + (final_legs == 2 ? SEASON_PO_LEG_GAP : 0);
}

static int place(const int *order, int n, int club)
{
    for (int i = 0; i < n; i++)
        if (order[i] == club) return i;
    return n;
}

int season_po_stage_four(const int *order, int n, int w1, int w2, int out[4])
{
    if (n < 4) return 0;
    if (w1 == w2) {
        /* One club won both stages: the best club of the aggregate table that is not it takes the second place. */
        w2 = -1;
        for (int i = 0; i < n && w2 < 0; i++)
            if (order[i] != w1) w2 = order[i];
    }
    int q[2], k = 0;
    for (int i = 0; i < n && k < 2; i++)
        if (order[i] != w1 && order[i] != w2) q[k++] = order[i];
    if (k < 2 || w2 < 0) return 0;
    /* The better placed stage winner plays the lower qualifier (q[1]). */
    int first_better = place(order, n, w1) < place(order, n, w2);
    out[0] = w1;
    out[1] = first_better ? q[1] : q[0];
    out[2] = w2;
    out[3] = first_better ? q[0] : q[1];
    return 4;
}

int season_po_group_meetings(const char *text) { return text && strstr(text, "single round robin") ? 1 : 2; }

int season_po_group_neutral(const char *text) { return text && strstr(text, "neutral venue") != NULL; }

int season_po_open_tie(const unsigned char *ties, int count)
{
    for (int t = 0; ties && t < count; t++)
        if (ties[SEASON_PO_TIE_SIZE * t + 0x34]) return -1;
    for (int t = 0; ties && t < count; t++)
        for (int k = 0; k < 2; k++) {
            const unsigned char *s = ties + SEASON_PO_TIE_SIZE * t;
            int slot = (short)(s[2 * k] | s[2 * k + 1] << 8), from = (short)(s[0x0a + 2 * k] | s[0x0b + 2 * k] << 8);
            if (slot < 0 && from >= 0) return from;
        }
    return -1;
}

void season_po_day_on(int year, int *day, int *off)
{
    int y = year + *off, len = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0 ? 366 : 365;
    if (++*day >= len) *day = 0, ++*off;
}
