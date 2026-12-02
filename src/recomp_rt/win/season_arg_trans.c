/* The promotion of the Argentine second division's transition of 2014 (0.7.4 slice 22b; docs/research/
 * 2026-12-02-argentina-calendar.md): two zones of 11, two meetings, the first five of each zone go up, none goes down.
 * Clubs level on points on the line of the fifth place play for it at a neutral ground: one match between two clubs
 * (Huracan v Atletico Tucuman, extra time), a single round-robin between more (Zone A, three clubs). The zones are those
 * of season_arg_stages.c. The matches are ties of the league's stages, so a match of the round-robin that is level after
 * extra time goes to penalties and has a winner. */
#include "win.h"
#include "season.h"
#include "season_arg_cal.h"
#include "season_arg_po.h"
#include "season_change.h"
#include "season_po_shapes.h"
#include "season_sizes.h"
#include "season_sizes_arg.h"

#include <stdio.h>
#include <string.h>

#define COMP_YEAR 0x40u
#define COMP_TABLE 0xb1u
#define COMP_CLUBS 0x3eu
#define STAGE_COUNT 0x2cu
#define STAGE_LAST 0x30u
#define CLUB_NAME 4u
#define CODE_PLAYOFF 160            /* as the third place match of 2014 (season_arg_po.c) */
#define DAYS_ONE 5                  /* the draw tomorrow, the match in 3 days, the next draw after it */
#define MAX_CLUBS 64

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

int season_arg_trans_spec(uint32_t second)
{
    return season_arg_cal_on() && season_changing_rules() && readable(second) && season_arg_cal_transition(second) &&
           !strcmp(season_change_file(second), "arg_second") && !season_sizes_kept(second) &&
           season_arg_reducido_marked(second);
}

/* The result of the tie between two clubs among the stages made: 1 a won, 2 b won, 0 not played. *made: 1 when the tie
 * exists. */
static int tie_of(uint32_t second, uint32_t a, uint32_t b, int *made)
{
    int last = (int32_t)rd32(g_mem, second + STAGE_LAST);
    *made = 0;
    for (int i = 0; i <= last && i < SEASON_ARG_TRANS_STAGES; i++) {
        uint32_t win = 0, lose = 0;
        if (!season_arg_tie_result(season_po_stage_at(second, i), &win, &lose)) continue;
        if ((win == a && lose == b) || (win == b && lose == a)) {
            *made = 1;
            return win == a ? 1 : 2;
        }
    }
    return 0;
}

/* The clubs of both zones, best first: in[z][cnt[z]]. Returns 0 when the edition has no zones. */
static int zones(uint32_t second, uint32_t in[2][MAX_CLUBS], int cnt[2])
{
    uint32_t t[MAX_CLUBS];
    int zone[MAX_CLUBS], n = season_po_order(second, t, MAX_CLUBS);
    cnt[0] = cnt[1] = 0;
    if (rt_unwinding || !season_arg_second_zone_map(second, t, n, zone)) return 0;
    for (int i = 0; i < n; i++) in[zone[i]][cnt[zone[i]]++] = t[i];
    return cnt[0] > SEASON_ARG_TRANS_UP && cnt[1] > SEASON_ARG_TRANS_UP;
}

/* One zone: the level group of the line. Puts its clubs in their order by the ties played. Returns 1 with the pair of the
 * next tie, or 0 when the line is decided. */
static int zone_line(uint32_t second, uint32_t *club, int n, uint32_t *a, uint32_t *b)
{
    int points[MAX_CLUBS], from = 0, wins[MAX_CLUBS] = {0}, order[MAX_CLUBS], x, y, made, next = 0;
    for (int i = 0; i < n; i++) points[i] = season_po_points(second, club[i]);
    int m = season_arg_trans_level(points, n, SEASON_ARG_TRANS_UP, &from);
    if (!m) return 0;
    for (int k = 0; season_arg_trans_pair(m, k, &x, &y); k++) {
        int r = tie_of(second, club[from + x], club[from + y], &made);
        if (!made) {
            if (!next) *a = club[from + x], *b = club[from + y];
            next = 1;
            continue;
        }
        wins[r == 1 ? x : y]++;
    }
    if (next) return 1;
    uint32_t old[MAX_CLUBS];
    season_arg_trans_order(wins, m, order);
    memcpy(old, club + from, sizeof(uint32_t) * (size_t)m);
    for (int i = 0; i < m; i++) club[from + i] = old[order[i]];
    return 0;
}

void season_arg_trans_advance(uint32_t second)
{
    uint32_t in[2][MAX_CLUBS];
    int cnt[2], drawn = 0, left = season_po_days_to_change(second);
    if (!zones(second, in, cnt)) {
        if (!rt_unwinding) {
            fprintf(stderr, "recomp: arg play-offs: arg_second transition: no zones\n");
            wr32(g_mem, second + STAGE_COUNT, rd32(g_mem, second + STAGE_LAST) + 1u);
        }
        return;
    }
    for (int z = 0; z < 2; z++) {
        uint32_t a = 0, b = 0;
        int at = (int32_t)rd32(g_mem, second + STAGE_LAST) + 1;
        if (!zone_line(second, in[z], cnt[z], &a, &b)) continue;
        if ((left >= 0 && left < DAYS_ONE) || at >= SEASON_ARG_TRANS_STAGES) {
            fprintf(stderr, "recomp: arg play-offs: arg_second transition: no room for a tie-break match, the table decides\n");
            continue;
        }
        if (season_arg_tie(second, at, a, b, 1, CODE_PLAYOFF, SEASON_ARG_LEVEL_EXTRA, 1, SEASON_ARG_NAME_SUD)) {
            fprintf(stderr, "recomp: arg play-offs: arg_second %d: zone %c, the fifth place: %.40s v %.40s\n",
                    (int16_t)rd16(g_mem, second + COMP_YEAR), 'A' + z, win_str(a + CLUB_NAME), win_str(b + CLUB_NAME));
            drawn = 1;
        }
        if (rt_unwinding) return;
    }
    if (drawn) return;
    wr32(g_mem, second + STAGE_COUNT, rd32(g_mem, second + STAGE_LAST) + 1u);
    for (int z = 0; z < 2; z++)
        for (int i = 0; i < SEASON_ARG_TRANS_UP && !rt_unwinding; i++) season_arg_second_go_up(second, in[z][i]);
}

int season_arg_trans_step_order(uint32_t second, uint32_t *club, int n)
{
    uint32_t in[2][MAX_CLUBS], out[MAX_CLUBS], a, b;
    int cnt[2], k = 0;
    if (n < 1 || n > MAX_CLUBS || !season_arg_trans_spec(second)) return 0;
    if (!zones(second, in, cnt) || rt_unwinding) return 1;
    for (int z = 0; z < 2; z++) zone_line(second, in[z], cnt[z], &a, &b);
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < n; i++) {
            int up = 0;
            for (int z = 0; z < 2; z++)
                for (int j = 0; j < SEASON_ARG_TRANS_UP; j++) up |= in[z][j] == club[i];
            if (up == !pass) out[k++] = club[i];
        }
    memcpy(club, out, sizeof(uint32_t) * (size_t)n);
    return 1;
}
