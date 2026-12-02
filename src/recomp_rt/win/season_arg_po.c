/* The play-offs of the Argentine leagues of 0.7.4 slice 20 (season_arg_po.h; issues 158 and 181).
 *
 * The Primera's stages sit after the zone tables (season_arg_stages.c): League::update_for_date 0x6847c0 calls
 * advance_stage 0x5a8f60 each day while +0x30 is below +0x2c - 1 and the table and every stage made are complete
 * (0x6849aa..0x6849e3), so each step draws its ties at the next slots and the last one sets +0x2c to the stages made.
 * Each tie is a Cup_Stage of its own (season_arg_tie), so the next round can pair its clubs by their table places.
 *
 * The second division's halves (rows 2002 to 2006) are one table of two meetings with its dates in order (rule flag
 * 0x40, 0x68a081), so the first n' - 1 dates hold each pair once: the Apertura. Each result goes to a table of its
 * half too (season_po_table_make, as the K League's stages, season_kor_stages.c), and the ties come after them in the
 * array of the Reducido (season_arg_reducido_advance).
 * Everything acts only in season games with the sizes and the changing rules on. */
#include "win.h"
#include "season.h"
#include "season_arg_po.h"
#include "season_change.h"
#include "season_league.h"
#include "season_po_shapes.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_sizes_arg.h"
#include "season_sizes_arg_second.h"
#include "season_rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLUBS 0x00ae23b4u
#define CLUB_SIZE 0x245u
#define GAME_DATE 0x00ae2c90u           /* s16 day of the year */
#define CLUB_NAME 4u
#define CLUB_DIVISION 0x57u
#define CLUB_LAST_PLACE 0x5fu           /* s8, written by League::record_final_positions 0x68aa30 at 0x68aa6d */
#define COMP_RECORDS 0x00ae23d0u        /* the competition records, 0x6b bytes each (0x4c643f..0x4c6455) */
#define COMP_RECORD_SIZE 0x6bu
#define KEY_LIBERTADORES 0x009cf63cu    /* 0x4c6430 */
#define F_LATEST_PLACED 0x004afd80u     /* comp_util_get_latest_placed_club, cdecl (record, place) (0x4c6458) */
#define HISTORY 0x00ae23d4u             /* the rows of the competition histories, 0x1a bytes (0x4afce8, 0x4afd0e): +4 the
                                         * record, +8 s16 the year, +0xa the winner, +0xe the second (0x4afd54..0x4afd71) */
#define HISTORY_COUNT 0x00ae237cu       /* 0x4afce0 */
#define HISTORY_ROW 0x1au
#define ENTRY_COUNT 35
#define COMP_RECORD 4u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_LAST 0x30u
#define COMP_STAGE_NAME 0x3au
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_TYPE 0x43u                 /* 1 Cup_Stage, 2 League_Stage */
#define COMP_TABLE 0xb1u
#define MATCH_STAGE 0x42u
#define MATCH_DATE_INDEX 0x34u          /* s16: the template date of the match (League::create_fixtures 0x68372d) */
#define F_CHAMPIONS_RECORD 0x00868c50u   /* Staff_Records::add_league_champions_record, thiscall (club, record) */
#define STAFF_RECORDS 0x00dd7f00u
#define VT_ARG_SECOND 0x009673d8u       /* ArgSecond's vtable (0x406e5e) */
#define FIRST_ZONE 2                    /* stages[0] the Clausura, [1] the aggregate table (season_arg_stages.c) */
#define TABLE_MAX 64
#define CODE_SF 130
#define CODE_FINAL 150
#define CODE_PLAYOFF 160
#define DAYS_ONE 5                      /* the draw tomorrow, the match in 3 days, the next draw after it */
#define DAYS_TWO 9

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_cdecl(uint32_t fn, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static const char *name_of(uint32_t club) { return readable(club) ? win_str(club + CLUB_NAME) : "?"; }

static int year_of(uint32_t obj) { return (int16_t)rd16(g_mem, obj + COMP_YEAR); }

static int last_of(uint32_t obj) { return (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST); }

static int count_of(uint32_t obj) { return (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT); }

/* No stage comes after those made. */
static void close_stages(uint32_t obj, const char *why)
{
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)(last_of(obj) + 1));
    if (why) fprintf(stderr, "recomp: arg play-offs: %s %d: %s\n", season_change_file(obj), year_of(obj), why);
}

/* A play-off of the edition's form is not played: the form note goes, so the format-row check fails on the season. */
static void not_played(uint32_t obj, const char *why)
{
    const char *file = season_change_file(obj);
    season_shape_form(obj, season_sizes_row_season(obj, file), NULL);
    close_stages(obj, why);
}

static int on(void) { return season_sizes_on() && season_changing_rules() && season_rules_count(); }

/* A complete tie of a stage name, the k-th one (the stage in *stage): its winner and loser. 0 when there is none, -1
 * when it is not complete. */
static int tie_named(uint32_t obj, int from, int name, int k, uint32_t *win, uint32_t *lose)
{
    int last = last_of(obj);
    for (int i = from; i <= last; i++) {
        uint32_t s = season_po_stage_at(obj, i);
        if (!s || g_mem[s + COMP_TYPE] != 1 || (int16_t)rd16(g_mem, s + COMP_STAGE_NAME) != name || k--) continue;
        return season_po_knockout_winners(s, win, lose) ? 1 : -1;
    }
    return 0;
}

static int ties_named(uint32_t obj, int from, int name)
{
    uint32_t w, l;
    int n = 0;
    while (tie_named(obj, from, name, n, &w, &l)) n++;
    return n;
}

/* ---- The Primera: tie-break matches (P68) ---- */

int season_arg_po_slots(uint32_t prm)
{
    if (!on()) return 0;
    int row = season_sizes_row_season(prm, "arg_prm");
    return row < 0 ? 0 : season_arg_tiebreak_slots(row);
}

int season_arg_po_tiebreak_result(uint32_t prm, int k, uint32_t *win, uint32_t *lose)
{
    return tie_named(prm, FIRST_ZONE, SEASON_ARG_NAME_TIEBREAK, k, win, lose) == 1;
}

/* The tie-break matches of the edition among the clubs of a list (complete or not). */
static int met_among(uint32_t prm, const uint32_t *club, int m)
{
    uint32_t w, l;
    int n = 0;
    for (int k = 0; season_arg_po_tiebreak_result(prm, k, &w, &l); k++) {
        int in = 0;
        for (int i = 0; i < m; i++) in += (club[i] == w) + (club[i] == l);
        n += in == 2;
    }
    return n;
}

static uint32_t club_at(int32_t id) { return rd32(g_mem, CLUBS) + (uint32_t)id * CLUB_SIZE; }

static int tiebreak_draw(uint32_t prm, uint32_t a, uint32_t b, const char *what)
{
    int at = last_of(prm) + 1;
    if (!season_arg_tie(prm, at, a, b, 1, CODE_PLAYOFF, SEASON_ARG_LEVEL_EXTRA, 1, SEASON_ARG_NAME_TIEBREAK) || rt_unwinding)
        return 0;
    fprintf(stderr, "recomp: arg play-offs: arg_prm %d: tie-break match, level on the %s: %.40s v %.40s (stage %d, day "
                    "%d)\n", year_of(prm), what, name_of(a), name_of(b), at, (int16_t)rd16(g_mem, GAME_DATE));
    return 1;
}

/* The level clubs at a line (best place first, `down` of them below it): the next match of season_arg_tiebreak_next. */
static int tiebreak_line(uint32_t prm, const uint32_t *club, int above, int down, int need, const char *what)
{
    int m = above + down, i = season_arg_tiebreak_next(above, down, met_among(prm, club, m));
    if (above < 1 || down < 1 || i < 0) return 0;
    if (count_of(prm) - (last_of(prm) + 1) <= need) {       /* more level clubs than slots, or a save of an earlier build */
        fprintf(stderr, "recomp: arg play-offs: arg_prm %d: no stage for a tie-break match on the %s\n", year_of(prm), what);
        return 0;
    }
    return tiebreak_draw(prm, club[i], club[i + 1], what);
}

/* Clubs level at a line of the averages (the last that goes down, or plays the promoción, and the next) or level on
 * points at the annual table's relegation place: matches at a neutral ground, extra time and penalties. */
int season_arg_po_tiebreak(uint32_t prm, int need, int days)
{
    int avg_rule, tab_rule, row = season_sizes_row_season(prm, "arg_prm"), made = 0, avg, tab, season;
    if (!on() || row < 0 || !season_arg_tiebreak_slots(row)) return 0;
    season_arg_tiebreak_of(row, &avg_rule, &tab_rule);
    season_arg_prm_down(prm, &avg, &tab, &season);
    int left = season_po_days_to_change(prm);
    if (left >= 0 && left < DAYS_ONE + days) return 0;
    static int32_t id[TABLE_MAX];
    static float a[TABLE_MAX];
    uint32_t club[TABLE_MAX];
    int n = season_arg_avg_order(prm, id, a, TABLE_MAX);      /* the worst first */
    if (rt_unwinding) return 1;
    int line[2] = {avg, row <= SEASON_ARG_PROMO_LAST ? avg + 2 : -1};
    for (int k = 0; avg_rule && k < 2; k++) {
        int l = line[k], lo, hi, m = 0;
        if (l < 1 || l >= n || a[l - 1] != a[l]) continue;
        for (lo = l - 1; lo > 0 && a[lo - 1] == a[l]; lo--) {}
        for (hi = l; hi + 1 < n && a[hi + 1] == a[l]; hi++) {}
        for (int i = hi; i >= lo; i--) club[m++] = club_at(id[i]);
        made += tiebreak_line(prm, club, hi - l + 1, l - lo, need, "averages");
        if (rt_unwinding) return 1;
    }
    uint32_t annual = season_po_stage_at(prm, 1), t[TABLE_MAX], w, x;
    int m = tab_rule && tab && annual ? season_po_order(annual, t, TABLE_MAX) : 0, k = 0;
    if (rt_unwinding) return 1;
    for (int i = 0; i < m; i++) {
        int out = 0;
        for (int j = 0; j < avg && j < n; j++) out |= t[i] == club_at(id[j]);
        if (!out) club[k++] = t[i];
    }
    /* The clubs level with the last one, then the places as the matches played so far left them. */
    int first = k - 1;
    while (first > 0 && season_po_points(annual, club[first - 1]) == season_po_points(annual, club[k - 1])) first--;
    for (int j = 0; k && season_arg_po_tiebreak_result(prm, j, &w, &x); j++)
        for (int i = first; i + 1 < k; i++)
            if (club[i] == x && club[i + 1] == w) {
                club[i] = w;
                club[i + 1] = x;
            }
    if (k > 1 && first < k - 1) made += tiebreak_line(prm, club + first, k - 1 - first, 1, need, "annual table");
    return rt_unwinding ? 1 : made > 0;
}

/* ---- The Primera: the Superfinal (P67, rows 2012 and 2013) ---- */

int season_arg_po_superfinal_result(uint32_t prm, uint32_t *win, uint32_t *lose)
{
    return tie_named(prm, FIRST_ZONE, SEASON_ARG_NAME_CHAMPIONSHIP, 0, win, lose) == 1;
}

/* The winners of the Torneo Inicial and the Torneo Final, one match at a neutral ground (extra time and penalties: the
 * two matches of real life ended after 90 minutes, and the sources state no other rule; lead decision). A club that won
 * both is the season's champion with no match. */
void season_arg_po_superfinal(uint32_t prm)
{
    uint32_t a[TABLE_MAX], c[TABLE_MAX];
    if (ties_named(prm, FIRST_ZONE, SEASON_ARG_NAME_CHAMPIONSHIP)) {
        close_stages(prm, NULL);
        return;
    }
    int na = season_po_order(prm, a, TABLE_MAX), nc = rt_unwinding ? 0 : season_po_order(season_po_stage_at(prm, 0), c, TABLE_MAX);
    if (rt_unwinding) return;
    int left = season_po_days_to_change(prm);
    if (!na || !nc || a[0] == c[0] || (left >= 0 && left < DAYS_ONE)) {
        if (na && nc && a[0] == c[0]) close_stages(prm, "no Superfinal: one club won both tournaments");
        else not_played(prm, !na || !nc ? "no Superfinal: no winners" : "no Superfinal: no days");
        return;
    }
    int at = last_of(prm) + 1;
    if (!season_arg_tie(prm, at, a[0], c[0], 1, CODE_FINAL, SEASON_ARG_LEVEL_EXTRA, 1, SEASON_ARG_NAME_CHAMPIONSHIP)) {
        if (!rt_unwinding) not_played(prm, "the Superfinal was not made");
        return;
    }
    if (rt_unwinding) return;
    close_stages(prm, NULL);
    fprintf(stderr, "recomp: arg play-offs: arg_prm %d: Superfinal %.40s (Inicial) v %.40s (Final), stage %d, day %d\n",
            year_of(prm), name_of(a[0]), name_of(c[0]), at, (int16_t)rd16(g_mem, GAME_DATE));
}

/* ---- The Primera: the Liguillas (P33, row 2014) ---- */

/* The record of the Copa Argentina (the new cup of slice 26, its file new_arg_cup), or 0 while the game has none. */
static uint32_t cup_record(void)
{
    uint32_t buf[64];
    for (int e = 0; e < ENTRY_COUNT; e++) {
        int n = season_change_entry_comps(e, buf, 64);
        for (int i = 0; i < n; i++)
            if (!strcmp(season_change_file(buf[i]), "new_arg_cup")) return rd32(g_mem, buf[i] + COMP_RECORD);
    }
    return 0;
}

/* The club with the Copa Argentina's place in the Libertadores: the winner of this season, or its finalist when the
 * winner is the league's champion or runner-up (2015: Boca Juniors won both, Rosario Central took the place; es.wikipedia
 * Clasificados a la Copa Libertadores 2016). */
static uint32_t cup_club(uint32_t prm, const uint32_t *t)
{
    uint32_t rec = cup_record(), rows = rd32(g_mem, HISTORY), best = 0;
    int32_t count = (int32_t)rd32(g_mem, HISTORY_COUNT);
    int from = year_of(prm), year = -1;
    for (int32_t i = 0; rec && readable(rows) && i < count; i++) {
        uint32_t r = rows + (uint32_t)i * HISTORY_ROW;
        int y = (int16_t)rd16(g_mem, r + 8);
        if (rd32(g_mem, r + 4) == rec && y >= from && y > year) best = r, year = y;
    }
    if (!best) return 0;
    uint32_t w = rd32(g_mem, best + 0xau), l = rd32(g_mem, best + 0xeu);
    return w == t[0] || w == t[1] ? l : w;
}

/* The clubs of the Liguillas in table order: after the champion and the runner-up, without the holder of the Copa
 * Libertadores, the club with the Copa Argentina's place and the clubs that go down (RSSSF arg2015a). Returns the count (16 when all are there). */
static int liguilla_list(uint32_t prm, const uint32_t *t, int n, uint32_t *list)
{
    uint32_t cup = cup_club(prm, t);
    uint32_t down[8], key = rd32(g_mem, KEY_LIBERTADORES), recs = rd32(g_mem, COMP_RECORDS);
    uint32_t a[2] = {recs + key * COMP_RECORD_SIZE, 0};
    uint32_t holder = (int32_t)key >= 0 && readable(recs) ? call_cdecl(F_LATEST_PLACED, 2, a) : 0;
    int nd = rt_unwinding ? 0 : season_arg_relegated(prm, down, 8), k = 0;
    if (rt_unwinding) return 0;
    for (int i = 2; i < n && k < SEASON_ARG_LIG_CLUBS; i++) {
        int out = t[i] == holder || t[i] == cup;
        for (int j = 0; j < nd; j++) out |= t[i] == down[j];
        if (!out) list[k++] = t[i];
    }
    return k;
}

static int list_index(const uint32_t *list, int n, uint32_t club)
{
    for (int i = 0; i < n; i++)
        if (list[i] == club) return i;
    return -1;
}

/* The first round: one match at the better club. The second: the Pre-Libertadores final and the four Pre-Sudamericana
 * finals, two legs with the second at the better club. Level: extra time and penalties (no tie of 2015 ended level and
 * the sources state no rule; lead decision). */
void season_arg_po_liguilla(uint32_t prm)
{
    uint32_t t[TABLE_MAX], list[SEASON_ARG_LIG_CLUBS], w, l;
    int n = season_po_order(prm, t, TABLE_MAX), k = rt_unwinding ? 0 : liguilla_list(prm, t, n, list);
    if (rt_unwinding) return;
    int lib = ties_named(prm, FIRST_ZONE, SEASON_ARG_NAME_LIB), left = season_po_days_to_change(prm);
    if (k < SEASON_ARG_LIG_CLUBS || (!lib && left >= 0 && left < DAYS_ONE + DAYS_TWO) ||
        count_of(prm) - (last_of(prm) + 1) < (lib ? 5 : SEASON_ARG_LIG_STAGES)) {
        if (lib >= 3) close_stages(prm, NULL);
        else not_played(prm, "the Liguillas are not played");
        return;
    }
    int first = last_of(prm) + 1;
    if (!lib) {
        int tie[SEASON_ARG_LIG_FIRST][2];
        season_arg_liguilla_first(tie);
        for (int i = 0; i < SEASON_ARG_LIG_FIRST; i++) {
            uint32_t b = list[tie[i][0]], c = list[tie[i][1]];
            if (!season_arg_tie(prm, first + i, b, c, 1, CODE_SF, SEASON_ARG_LEVEL_EXTRA, 0,
                                i < 2 ? SEASON_ARG_NAME_LIB : SEASON_ARG_NAME_SUD)) {
                if (!rt_unwinding) not_played(prm, "a Liguilla tie was not made");
                return;
            }
            if (rt_unwinding) return;
            fprintf(stderr, "recomp: arg play-offs: arg_prm %d: Liguilla %s: %.40s (%d) v %.40s (%d), stage %d, day %d\n",
                    year_of(prm), i < 2 ? "Pre-Libertadores" : "Pre-Sudamericana", name_of(b), list_index(t, n, b) + 1,
                    name_of(c), list_index(t, n, c) + 1, first + i, (int16_t)rd16(g_mem, GAME_DATE));
        }
        return;
    }
    int in[8], got = 0, tie[4][2];
    uint32_t fin[2] = {0, 0};
    for (int i = 0; i < 2; i++) {
        if (tie_named(prm, FIRST_ZONE, SEASON_ARG_NAME_LIB, i, &w, &l) != 1) break;
        fin[i] = w;
        in[got++] = list_index(list, k, l);
    }
    for (int i = 0; i < 6 && got < 8; i++)
        if (tie_named(prm, FIRST_ZONE, SEASON_ARG_NAME_SUD, i, &w, &l) == 1) in[got++] = list_index(list, k, w);
    int ok = got == 8 && fin[1];
    for (int i = 0; i < got; i++) ok &= in[i] >= 0;
    if (!ok) {
        not_played(prm, "a Liguilla tie has no result");
        return;
    }
    season_arg_liguilla_second(in, tie);
    int swap = list_index(list, k, fin[1]) < list_index(list, k, fin[0]);
    for (int i = 0; i < 5; i++) {
        uint32_t b = i ? list[tie[i - 1][0]] : fin[swap], c = i ? list[tie[i - 1][1]] : fin[!swap];
        if (!season_arg_tie(prm, first + i, b, c, 2, CODE_FINAL, SEASON_ARG_LEVEL_EXTRA, 0,
                            i ? SEASON_ARG_NAME_SUD : SEASON_ARG_NAME_LIB)) {
            if (!rt_unwinding) not_played(prm, "a Liguilla final was not made");
            return;
        }
        if (rt_unwinding) return;
        fprintf(stderr, "recomp: arg play-offs: arg_prm %d: Liguilla %s final: %.40s (%d) v %.40s (%d), stage %d, day %d\n",
                year_of(prm), i ? "Pre-Sudamericana" : "Pre-Libertadores", name_of(b), list_index(t, n, b) + 1,
                name_of(c), list_index(t, n, c) + 1, first + i, (int16_t)rd16(g_mem, GAME_DATE));
    }
    close_stages(prm, NULL);
}

/* ---- The Primera: the continental places ---- */

/* The clubs of `head` take the first places in order; the others follow in the order of `rest`. */
static void places(uint32_t league, const uint32_t *head, int nh, const uint32_t *rest, int nr)
{
    uint32_t rec = rd32(g_mem, league + COMP_RECORD);
    int place = 1;
    for (int i = 0; i < nh; i++)
        if (readable(head[i]) && rd32(g_mem, head[i] + CLUB_DIVISION) == rec) g_mem[head[i] + CLUB_LAST_PLACE] = (uint8_t)place++;
    for (int i = 0; i < nr; i++) {
        int in_head = 0;
        for (int j = 0; j < nh; j++) in_head |= head[j] == rest[i];
        if (!in_head && readable(rest[i]) && rd32(g_mem, rest[i] + CLUB_DIVISION) == rec)
            g_mem[rest[i] + CLUB_LAST_PLACE] = (uint8_t)place++;
    }
    fprintf(stderr, "recomp: arg play-offs: arg_prm %d: the continental places begin with", year_of(league));
    for (int i = 0; i < nh; i++) fprintf(stderr, " %.40s,", name_of(head[i]));
    fprintf(stderr, " then the table\n");
}

/* Conmebol_Seeding::collect 0x4c6280 reads club +0x5f (0x4c63ba), which League::record_final_positions 0x68aa30 writes
 * from the league object's rows: in a season of halves the Apertura's table. Here the seasons whose play-offs give the
 * places:
 * - 2012/13 and 2013/14: the Superfinal's winner (Argentina 1 of the Copa Sudamericana), then the winner of the other
 *   tournament (each tournament's champion had a place in the Libertadores: Vélez and Newell's in 2014, San Lorenzo in 2014
 *   and River Plate in 2015), then the aggregate table;
 * - 2016 (row 2015): the final's winner and loser, the winner and the loser of the runners-up match, then the table;
 * - 2015 (row 2014): the champion and the runner-up, the Pre-Libertadores winner, its finalist, then the four
 *   Pre-Sudamericana winners in table order, then the table. The Copa Argentina's club comes after the runner-up (Argentina
 *   4 of 2016). */
void season_arg_po_final_places(uint32_t league)
{
    if (!readable(league) || !on() || strcmp(season_change_file(league), "arg_prm")) return;
    int row = season_sizes_row_season(league, "arg_prm"), kind = season_arg_stage_kind(league, NULL);
    uint32_t t[TABLE_MAX], head[16], w, l;
    int nh = 0;
    if (kind != SEASON_ARG_KO_SUPER && kind != SEASON_ARG_KO_LIGUILLA && !(kind == SEASON_ARG_KO_FINAL && row == 2015)) return;
    Cpu saved = cpu;
    uint32_t annual = kind == SEASON_ARG_KO_LIGUILLA ? league : season_po_stage_at(league, 1);
    int n = annual ? season_po_order(annual, t, TABLE_MAX) : 0;
    if (rt_unwinding || !n) return;
    if (kind == SEASON_ARG_KO_SUPER) {
        if (season_arg_po_superfinal_result(league, &w, &l)) {
            head[nh++] = w;
            head[nh++] = l;
        } else {            /* one club won both tournaments: it is the champion (no match) */
            uint32_t a[TABLE_MAX];
            if (season_po_order(league, a, TABLE_MAX) && !rt_unwinding) head[nh++] = a[0];
            if (rt_unwinding) return;
        }
    } else if (kind == SEASON_ARG_KO_FINAL) {
        int last = last_of(league);
        for (int i = FIRST_ZONE; i <= last && nh < 4; i++) {
            uint32_t s = season_po_stage_at(league, i);
            if (s && g_mem[s + COMP_TYPE] == 1 && season_po_knockout_winners(s, &w, &l)) {
                head[nh++] = w;
                head[nh++] = l;
            }
        }
    } else {
        uint32_t sud[4];
        int ns = 0;
        head[nh++] = t[0];
        if (n > 1) head[nh++] = t[1];
        uint32_t cup = cup_club(league, t);
        if (readable(cup)) head[nh++] = cup;
        if (tie_named(league, FIRST_ZONE, SEASON_ARG_NAME_LIB, 2, &w, &l) == 1) {
            head[nh++] = w;
            head[nh++] = l;
        }
        for (int k = 6; k < 10; k++)
            if (tie_named(league, FIRST_ZONE, SEASON_ARG_NAME_SUD, k, &w, &l) == 1) sud[ns++] = w;
        for (int i = 2; i < n; i++)
            for (int k = 0; k < ns; k++)
                if (sud[k] == t[i]) head[nh++] = t[i];
    }
    if (nh) places(league, head, nh, t, n);
    cpu = saved;
}

/* ---- The second division: the halves (P66, rows 2002 to 2006) ---- */

int season_arg_halves_spec(uint32_t second, int *reducido)
{
    if (!on() || !readable(second) || rd32(g_mem, second) != VT_ARG_SECOND || !season_arg_second_one_table(second) ||
        season_sizes_kept(second))
        return 0;
    return season_arg_halves_of(season_sizes_row_season(second, "arg_second"), reducido) &&
           season_arg_second_meetings(second, 1) == 2;
}

int season_arg_halves_live(uint32_t second)
{
    uint32_t s = readable(second) && rd32(g_mem, second) == VT_ARG_SECOND && last_of(second) >= 0 && count_of(second) > 0 ?
                 season_po_stage_at(second, 0) : 0;
    return s && g_mem[s + COMP_TYPE] == 2 && (int16_t)rd16(g_mem, s + COMP_STAGE_NAME) == SEASON_PO_NAME_FIRST;
}

/* The table of each half at its first result: the dates are in order, so the first n' - 1 of them are the Apertura. */
void season_arg_halves_result(uint32_t league, uint32_t match)
{
    int red;
    if (!readable(league) || rd32(g_mem, league) != VT_ARG_SECOND || !readable(match) || g_mem[match + MATCH_STAGE] != 0xff ||
        !season_arg_halves_spec(league, &red) || count_of(league) != season_arg_halves_stages(red))
        return;
    int n = (int16_t)rd16(g_mem, league + COMP_CLUBS), rounds = n + (n & 1) - 1;
    int half = (int16_t)rd16(g_mem, match + MATCH_DATE_INDEX) >= rounds ? 1 : 0;
    Cpu saved = cpu;
    for (int i = last_of(league) + 1; i <= half && !rt_unwinding; i++) {
        if (!season_po_table_make(league, i, i ? SEASON_PO_NAME_SECOND : SEASON_PO_NAME_FIRST, n - 1)) {
            if (!rt_unwinding) fprintf(stderr, "recomp: arg play-offs: arg_second %d: the table of half %d was not made\n",
                                       year_of(league), i + 1);
            break;
        }
        fprintf(stderr, "recomp: arg play-offs: arg_second %d: the %s begins on day %d (%d clubs)\n", year_of(league),
                i ? "Clausura" : "Apertura", (int16_t)rd16(g_mem, GAME_DATE), n);
    }
    if (!rt_unwinding) season_po_table_add(league, match, half);
    if (!rt_unwinding) cpu = saved;
}

static int halves_picked(uint32_t second, int red, uint32_t *t, int *n, SeasonArgHalves *h)
{
    uint32_t a[TABLE_MAX], c[TABLE_MAX];
    *n = season_po_order(second, t, TABLE_MAX);
    int na = rt_unwinding ? 0 : season_po_order(season_po_stage_at(second, 0), a, TABLE_MAX);
    int nc = rt_unwinding ? 0 : season_po_order(season_po_stage_at(second, 1), c, TABLE_MAX);
    if (rt_unwinding || !na || !nc) return 0;
    return season_arg_halves_pick(*n, list_index(t, *n, a[0]), list_index(t, *n, c[0]), red, h);
}

static int halves_tie(uint32_t second, uint32_t better, uint32_t worse, int level, int code, int name, const char *what)
{
    int at = last_of(second) + 1;
    if (!season_arg_tie(second, at, better, worse, 2, code, level, 0, name) || rt_unwinding) return 0;
    fprintf(stderr, "recomp: arg play-offs: arg_second %d: %s: %.40s v %.40s, second leg at the first (stage %d, day %d)\n",
            year_of(second), what, name_of(better), name_of(worse), at, (int16_t)rd16(g_mem, GAME_DATE));
    return 1;
}

/* No play-offs: the first two clubs of the overall table go up, unless a tie that sends its winner up is drawn. */
static void halves_none(uint32_t second, const uint32_t *t, int n, const char *why)
{
    for (int i = 0; i < 2 && i < n && last_of(second) < 2; i++) {
        season_arg_second_go_up(second, t[i]);
        if (rt_unwinding) return;
    }
    not_played(second, why);
}

void season_arg_halves_advance(uint32_t second)
{
    int red, n, left = season_po_days_to_change(second);
    uint32_t t[TABLE_MAX], w = 0, l = 0;
    SeasonArgHalves h;
    if (!season_arg_halves_spec(second, &red)) {
        close_stages(second, "loaded with the sizes or the changing rules off; no more play-offs");
        return;
    }
    if (last_of(second) < 1 || !halves_picked(second, red, t, &n, &h)) {
        if (rt_unwinding) return;
        n = season_po_order(second, t, TABLE_MAX);
        if (!rt_unwinding) halves_none(second, t, n, "no tables of the halves; the first two of the table go up");
        return;
    }
    int finals = ties_named(second, 2, SEASON_ARG_NAME_CHAMPIONSHIP), seconds = ties_named(second, 2, SEASON_ARG_NAME_SUD);
    int reds = ties_named(second, 2, SEASON_ARG_NAME_REDUCIDO), ok = 1;
    if (last_of(second) == 1) {
        /* The first day: the final and the Reducido's first round, or with one club first in both halves the second
         * final. The Primera's promoción follows (season_arg_stages.c promo_advance). */
        if (left >= 0 && left < (h.twice && red < 4 ? DAYS_TWO : 2 * DAYS_TWO)) {
            halves_none(second, t, n, "no days for the play-offs; the first two of the table go up");
            return;
        }
        if (h.twice) {
            ok = halves_tie(second, t[h.second], t[h.second_b], SEASON_ARG_LEVEL_EXTRA, CODE_PLAYOFF, SEASON_ARG_NAME_SUD,
                            "second final");
        } else {
            ok = halves_tie(second, t[h.final[0]], t[h.final[1]], SEASON_ARG_LEVEL_EXTRA, CODE_FINAL,
                            SEASON_ARG_NAME_CHAMPIONSHIP, "final of the Apertura and Clausura winners");
        }
        for (int k = 0; ok && !rt_unwinding && k < red / 2; k++)
            ok = halves_tie(second, t[h.red[k]], t[h.red[red - 1 - k]], SEASON_ARG_LEVEL_BETTER, red == 2 ? CODE_FINAL : CODE_SF,
                            SEASON_ARG_NAME_REDUCIDO, "Reducido");
        if (rt_unwinding) return;
        if (h.twice && last_of(second) >= 2) {
            season_arg_second_go_up(second, t[h.final[0]]);
            if (!rt_unwinding) season_arg_halves_champion(second, t[h.final[0]]);
            if (rt_unwinding) return;
            fprintf(stderr, "recomp: arg play-offs: arg_second %d: %.40s won the Apertura and the Clausura and goes up\n",
                    year_of(second), name_of(t[h.final[0]]));
        }
        if (!ok) halves_none(second, t, n, "a tie was not made");
        return;
    }
    if (finals && !seconds) {
        if (tie_named(second, 2, SEASON_ARG_NAME_CHAMPIONSHIP, 0, &w, &l) != 1) return;
        int loser = list_index(t, n, l), best = h.second;
        ok = loser >= 0 && halves_tie(second, t[loser < best ? loser : best], t[loser < best ? best : loser],
                                      SEASON_ARG_LEVEL_EXTRA, CODE_PLAYOFF, SEASON_ARG_NAME_SUD, "second final");
        if (rt_unwinding) return;
    }
    if (ok && red == 4 && reds == 2) {
        uint32_t w2 = 0, l2 = 0;
        if (tie_named(second, 2, SEASON_ARG_NAME_REDUCIDO, 0, &w, &l) != 1 ||
            tie_named(second, 2, SEASON_ARG_NAME_REDUCIDO, 1, &w2, &l2) != 1)
            return;
        int x = list_index(t, n, w), y = list_index(t, n, w2);
        ok = x >= 0 && y >= 0 && halves_tie(second, t[x < y ? x : y], t[x < y ? y : x], SEASON_ARG_LEVEL_BETTER, CODE_FINAL,
                                            SEASON_ARG_NAME_REDUCIDO, "Reducido final");
        if (rt_unwinding) return;
    }
    if (!ok) {
        not_played(second, "a tie was not made");
        return;
    }
    /* Every tie of the season is drawn (with one club first in both halves there is no first final). */
    if (ties_named(second, 2, SEASON_ARG_NAME_SUD) && ties_named(second, 2, SEASON_ARG_NAME_REDUCIDO) == (red ? red - 1 : 0))
        close_stages(second, NULL);
}

/* The title of the season's champion (the code 5 of the base handler, as season_kor_stages.c): the top of the table has
 * none in a season of halves (the rule flag 0x1 is off, 0x684dc0). */
void season_arg_halves_champion(uint32_t second, uint32_t club)
{
    uint32_t a[2] = {club, rd32(g_mem, second + COMP_RECORD)};
    call_this(F_CHAMPIONS_RECORD, rd32(g_mem, STAFF_RECORDS), 2, a);
}

int season_arg_halves_goes_up(uint32_t second, int stage)
{
    uint32_t s = season_po_stage_at(second, stage);
    int name = s && g_mem[s + COMP_TYPE] == 1 ? (int16_t)rd16(g_mem, s + COMP_STAGE_NAME) : 0;
    return name == SEASON_ARG_NAME_CHAMPIONSHIP || name == SEASON_ARG_NAME_SUD;
}

int season_arg_halves_up(uint32_t second, uint32_t *club, uint32_t *runner_up)
{
    uint32_t w, l, a[TABLE_MAX];
    int n = 0;
    *runner_up = 0;
    if (!season_arg_halves_live(second)) return 0;
    if (tie_named(second, 2, SEASON_ARG_NAME_CHAMPIONSHIP, 0, &w, &l) == 1) {
        club[n++] = w;
        *runner_up = l;
    } else if (!ties_named(second, 2, SEASON_ARG_NAME_CHAMPIONSHIP) && ties_named(second, 2, SEASON_ARG_NAME_SUD) &&
               season_po_order(season_po_stage_at(second, 0), a, TABLE_MAX) && !rt_unwinding) {
        club[n++] = a[0];
    }
    if (n && tie_named(second, 2, SEASON_ARG_NAME_SUD, 0, &w, &l) == 1) {
        if (!*runner_up) *runner_up = w;
        club[n++] = w;
    }
    return n;
}

int season_arg_halves_promo(uint32_t second, uint32_t *club)
{
    int red, n;
    uint32_t t[TABLE_MAX], w, l;
    SeasonArgHalves h;
    if (!season_arg_halves_spec(second, &red) || !season_arg_halves_live(second)) return -1;
    if (last_of(second) + 1 < count_of(second)) return 0;       /* a tie is still to come */
    for (int i = 2; i <= last_of(second); i++)
        if (!season_po_knockout_winners(season_po_stage_at(second, i), &w, &l)) return 0;
    if (tie_named(second, 2, SEASON_ARG_NAME_SUD, 0, &w, &l) != 1) return -1;
    club[1] = l;                                                /* the second final's loser v the 18th */
    if (red) {
        if (tie_named(second, 2, SEASON_ARG_NAME_REDUCIDO, red == 4 ? 2 : 0, &w, &l) != 1) return -1;
        club[0] = w;
        return 2;
    }
    if (!halves_picked(second, red, t, &n, &h) || rt_unwinding || h.promo < 0) return -1;
    club[0] = t[h.promo];                                       /* 2002/03: the next club v the 17th */
    return 2;
}

/* ---- The second division: the tie-break for the 3rd place (row 2013) ---- */

int season_arg_third_spec(uint32_t second)
{
    return on() && readable(second) && rd32(g_mem, second) == VT_ARG_SECOND && season_arg_second_one_table(second) &&
           !season_sizes_kept(second) && season_sizes_row_season(second, "arg_second") == 2013;
}

/* The 3rd goes up; level on points with the 4th, the two play one match at a neutral ground (11 June 2014, Huracán v
 * Independiente at La Plata). The first two go up by their places (+0xbe 2). */
void season_arg_third_advance(uint32_t second)
{
    uint32_t t[TABLE_MAX];
    int n = season_po_order(second, t, TABLE_MAX), left = season_po_days_to_change(second);
    if (rt_unwinding) return;
    if (last_of(second) >= 0 || n < 4) {
        close_stages(second, NULL);
        return;
    }
    if (season_po_points(second, t[2]) == season_po_points(second, t[3]) && (left < 0 || left >= DAYS_ONE)) {
        uint32_t s = season_arg_tie(second, 0, t[2], t[3], 1, CODE_PLAYOFF, SEASON_ARG_LEVEL_EXTRA, 1, SEASON_ARG_NAME_SUD);
        if (rt_unwinding) return;
        if (s) {
            fprintf(stderr, "recomp: arg play-offs: arg_second %d: tie-break for the 3rd place: %.40s v %.40s\n",
                    year_of(second), name_of(t[2]), name_of(t[3]));
            return;
        }
    }
    season_arg_second_go_up(second, t[2]);
    if (rt_unwinding) return;
    close_stages(second, "no tie for the 3rd place");
}

int season_arg_third_goes_up(uint32_t second, int stage) { return season_arg_third_spec(second) && stage == 0; }
