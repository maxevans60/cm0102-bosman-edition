/* The Belgian second division's own play-offs by season (0.7.4 slice 13, items P62 to P64 and X05, X10, X14, X16). The
 * rules by season are in season_bel_plan.c (season_bel_second_form), the shapes in season_po_shapes.h.
 *
 * The original. BelSecond (vtable 0x9679f4) makes its three period stages in add_result 0x420110 (create_period_stage
 * 0x4204d0) and its play-off group in advance_stage 0x4201a0 when +0x30 reaches 3 (0x42021c), four stages in all (+0x2c 4
 * at 0x41f0a5). League::update_for_date 0x6847c0 closes the season when +0x30 is +0x2c - 1 and the table and every stage up
 * to it are complete (0x6849aa..0x6849e3), and calls advance_stage (vtable +0x28) before that.
 *
 * Here, in a season with stages of its own: the stage count is the class's periods (3) and those stages, set in the rules
 * step of the edition with a stage array of that size (a load makes an array of +0x2c slots, 0x688e53; start_new_season
 * 0x41ff50 deletes the stages 0 to +0x30 at 0x41ff94..0x41ffac). rt_league_last_stage takes the periods that the row does
 * not play off the count. The wrap of advance_stage (season_bel_playoffs.c) gives each day to season_bel_second_advance.
 * A save of an older build holds the class's count 4, so it plays its season on as it began.
 *
 * The results. BelSecond's handler of a stage result 0x420790 (vtable +0x44), its match news 0x4209c0 (+0x48) and its
 * stage match handler 0x420d40 (+0x68) know the play-off group by its number 3 only. A result of a stage of this file
 * gives the winner of the deciding tie status 0 as 0x420886 does (with the staff record 0x869480, 0x420877..0x42087b), and
 * nothing else; the other two take the base functions 0x48c6d0 and 0x48e380, as BelFirst's vtable 0x967940 has them.
 *
 * The moves. Before the promotion chain 0x41ee80 season_bel_second_settle gives the rows the statuses that the stages
 * decided: 0 up and 3 down are the rows that 0x689c80 moves (0x689d26, 0x689d47..0x689d4e). */
#include "win.h"
#include "season_bel_plan.h"
#include "season_bel_playoffs.h"
#include "season_bel_second.h"
#include "season_change.h"
#include "season_po_shapes.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_split.h"
#include "season_template.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define GAME_DATE 0xae2c90u             /* s16 day of the year, +2 s16 year */
#define F_NEW 0x00944cf1u               /* operator new, cdecl (size) */
#define F_LEAGUE_STAGE 0x0068b100u      /* League_Stage::League_Stage, thiscall, 22 arguments */
#define F_PROMOTED_RECORD 0x00869480u   /* Staff_Records, thiscall (club, record, value), as 0x420877..0x42087b */
#define STAFF_RECORDS 0x00dd7f00u
#define PROMOTED_PLAYOFF 0x32u

#define COMP_RECORD 4u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_LAST 0x30u
#define COMP_MEETINGS 0x3cu
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define STAGE_TYPE 0x43u                /* 1 Cup_Stage, 2 League_Stage */
#define COMP_DATES 0xa9u
#define CUP_ROUNDS 0xa3u
#define CUP_LIST 0xa7u                  /* Cup_Stage: entries of 6 bytes, +0 the club, +4 the seed byte */
#define COMP_TABLE 0xb1u
#define COMP_TEMPLATE 0xbau
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define ROW_SIZE 0x3bu
#define ROW_PLAYED 0x11u
#define ROW_POINTS 0x19u
#define ROW_STATUS 0x37u
#define CLUB_NAME 4u
#define CLUB_DIVISION 0x57u
#define DATE_SIZE 0x41u
#define ROUND_SIZE 0x68u
#define ROUND_HOME 0xbu                 /* home rule: 8 gives the first match to the side with the higher seed byte */
#define HOME_BY_SEED 8                  /* (Cup::set_home_teams_for_round 0x51e870: 0x51e9c7, 0x51ea35..0x51ea3d) */

#define ST_TITLE 5
#define ST_UP 0
#define ST_PLAYOFF 1
#define ST_DOWN_PLAYOFF 2
#define ST_DOWN 3
#define ST_NONE 0xff

#define CLASS_PERIODS 3                 /* BelSecond's period stages */
#define CLASS_STAGES 4                  /* 0x41f0a5 */
#define MAX_ROWS 64
#define GROUP_CLUBS 4
#define GROUP_ROUNDS 6
#define NAME_PLAYOFF 0xa0

uint32_t rt_bel_playoff_stage(uint32_t obj, uint32_t original);    /* season_sizes_periods.c */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static void say(uint32_t second, const char *fmt, ...)
{
    va_list ap;
    fprintf(stderr, "recomp: bel playoffs: %d: day %d: ", (int16_t)rd16(g_mem, second + COMP_YEAR),
            (int16_t)rd16(g_mem, GAME_DATE));
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}

static const char *name_of(uint32_t club) { return readable(club) ? win_str(club + CLUB_NAME) : "?"; }

static int rows_of(uint32_t league)
{
    int n = readable(league) ? (int16_t)rd16(g_mem, league + COMP_CLUBS) : 0;
    return n > 0 && n <= MAX_ROWS && readable(rd32(g_mem, league + COMP_TABLE)) ? n : 0;
}

static uint32_t row_at(uint32_t league, int i) { return rd32(g_mem, league + COMP_TABLE) + (uint32_t)i * ROW_SIZE; }
static uint32_t club_at(uint32_t league, int i) { return rd32(g_mem, row_at(league, i)); }
static uint8_t *status_at(uint32_t league, int i) { return &g_mem[row_at(league, i) + ROW_STATUS]; }

static int season_of(uint32_t second) { return season_sizes_row_season(second, "bel_second"); }

static int base_of(uint32_t second) { return (int)rt_bel_playoff_stage(second, CLASS_PERIODS); }

/* 1 and the form of a second division whose stages this file made or makes: its count is the one of the rules step. */
static int own_form(uint32_t second, SeasonBelSecond *f)
{
    SeasonBelSecond x;
    if (!season_bel_po_on() || !readable(second) || second != season_bel_second_league()) return 0;
    if (!season_bel_second_form(season_of(second), &x)) return 0;
    if (f) *f = x;
    int count = (int32_t)rd32(g_mem, second + COMP_STAGE_COUNT);
    /* The class's group at the first stage after the periods: a season that an older build began. Only the play-out group
     * of First Division B (four clubs, the class's final has two) can stand there. */
    uint32_t s = season_po_stage_at(second, base_of(second));
    int group = s && g_mem[s + STAGE_TYPE] == 2;
    if (x.kind != SEASON_BEL_FINAL) return !group && count == CLASS_PERIODS + x.stages;
    /* A winner of both periods goes up with no final, so that season has one stage less (build_final), as has one whose
     * play-out group was not made. */
    int clubs = group ? (int16_t)rd16(g_mem, s + COMP_CLUBS) : 0;
    if (group && clubs != x.playout) return 0;
    return count == CLASS_PERIODS + x.stages || (count == CLASS_PERIODS + x.stages - 1 && (s || !x.playout));
}

int season_bel_second_stage(uint32_t second, int stage)
{
    SeasonBelSecond f;
    return own_form(second, &f) && stage >= base_of(second);
}

/* ---- The rules step ---- */

static void set_place(uint32_t obj, uint32_t at, int v)
{
    if (v != SEASON_BEL_KEEP) g_mem[obj + at] = (uint8_t)v;
}

void season_bel_top_rules(uint32_t first, int season)
{
    SeasonBelSecond f;
    if (season < 0) return;
    season_bel_second_form(season, &f);
    set_place(first, DOWN_PLAYOFF, f.top_down_po);
    set_place(first, DOWN, f.top_down);
}

void season_bel_second_rules(uint32_t second)
{
    SeasonBelSecond f;
    int season = season_of(second);
    if (!season_bel_po_on() || season < 0) return;
    int own = season_bel_second_form(season, &f), count = own ? CLASS_PERIODS + f.stages : CLASS_STAGES;
    /* Before the first stage of the edition only: a later call keeps the stages that the season has. */
    if ((int32_t)rd32(g_mem, second + COMP_STAGE_LAST) < 0) {
        /* A new array each edition: the constructor's has four slots (0x41f0a5), one that a load made has the +0x2c of
         * the save (0x688e4b), so the count does not tell the room. Both are of malloc 0x944e46. */
        uint32_t old = rd32(g_mem, second + COMP_STAGES);
        uint32_t arr = season_sizes_game_malloc(4u * (uint32_t)(count > CLASS_STAGES ? count : CLASS_STAGES));
        if (!arr) return;
        wr32(g_mem, second + COMP_STAGES, arr);
        if (readable(old)) season_sizes_game_free(old);
        for (int i = 0; i < count; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
        wr32(g_mem, second + COMP_STAGE_COUNT, (uint32_t)count);
    }
    set_place(second, UP, f.up);
    set_place(second, DOWN_PLAYOFF, f.down_po);
    set_place(second, DOWN, f.down);
    if (f.first) g_mem[second + UP_PLAYOFF] = (uint8_t)f.clubs;
    if (f.clubs) season_shape_ladder(second, season, f.clubs);
    if (f.playout) season_shape_playout(second, season, f.playout);
    if (f.europe) season_shape_europe(second, season, f.europe);
    season_shape_form(second, season, f.form);
}

/* ---- Builders ---- */

/* A tie of two legs: club a at home in the first. The winner is the one with more goals, then (a row of tie_rules.tsv)
 * away goals, extra time and penalties. */
static int tie(uint32_t second, int index, uint32_t a, uint32_t b, const char *what)
{
    uint32_t club[2] = {a, b};
    if (!readable(a) || !readable(b)) return 0;
    if (!season_po_knockout_make(second, index, club, 2, 1, 2, SEASON_PO_NAME_PLAYOFF)) return 0;
    say(second, "%s: %.40s v %.40s, two legs\n", what, name_of(a), name_of(b));
    return 1;
}

static void no_more(uint32_t second, const char *why)
{
    /* The count as rt_league_last_stage reads it: the periods of the row are taken off again. */
    int last = (int32_t)rd32(g_mem, second + COMP_STAGE_LAST);
    wr32(g_mem, second + COMP_STAGE_COUNT, (uint32_t)(last + 1 + CLASS_PERIODS - base_of(second)));
    season_shape_form(second, season_of(second), NULL);
    say(second, "fault: no more stages of the second division: %s\n", why);
}

/* The clubs of a play-off from place `first`: no U23 side (season_bel_barred), so the next club takes its place. */
static int playoff_rows(uint32_t second, int first, int want, int *rows)
{
    int n = rows_of(second), have = 0;
    for (int i = first - 1; i < n && have < want; i++)
        if (*status_at(second, i) != ST_TITLE && *status_at(second, i) != ST_UP &&
            !season_bel_barred(club_at(second, i), season_bel_top_record()))
            rows[have++] = i;
    return have;
}

/* The winner of a period: the first club of its stage table. */
static uint32_t period_winner(uint32_t second, int period)
{
    uint32_t order[MAX_ROWS], s = season_po_stage_at(second, period);
    return s && season_po_order(s, order, MAX_ROWS) > 0 ? order[0] : 0;
}

static void give_up_status(uint32_t second, uint32_t club)
{
    int at = season_po_row_of(second, club);
    if (at < 0 || *status_at(second, at) == ST_UP) return;
    *status_at(second, at) = ST_UP;
    uint32_t a[3] = {club, rd32(g_mem, second + COMP_RECORD), PROMOTED_PLAYOFF};
    Cpu saved = cpu;
    cpu.ecx = rd32(g_mem, STAFF_RECORDS);
    rt_callback(F_PROMOTED_RECORD, 3, a);
    if (!rt_unwinding) cpu = saved;
}

/* The stage of the final of First Division B, or 0 when one club won both periods (then the play-out group is there). */
static uint32_t final_stage(uint32_t second)
{
    uint32_t s = season_po_stage_at(second, base_of(second));
    return s && g_mem[s + STAGE_TYPE] == 1 ? s : 0;
}

/* The club that goes up from First Division B, 0 while it is not known. second_place: the other finalist. */
static uint32_t promoted_club(uint32_t second, uint32_t *other)
{
    uint32_t s = final_stage(second), win = 0, lose = 0;
    *other = 0;
    if (s) {
        if (!season_po_knockout_winners(s, &win, &lose)) return 0;
        *other = lose;
        return win;
    }
    /* Not before both periods are over: the leader of both is no winner yet. */
    if (!season_po_stage_done(season_po_stage_at(second, 0)) || !season_po_stage_done(season_po_stage_at(second, 1))) return 0;
    uint32_t a = period_winner(second, 0), b = period_winner(second, 1);
    if (rt_unwinding || a != b) return 0;
    return a;
}

uint32_t season_bel_second_final_winner(uint32_t second)
{
    SeasonBelSecond f;
    uint32_t other;
    if (!own_form(second, &f) || f.kind != SEASON_BEL_FINAL) return 0;
    return promoted_club(second, &other);
}

/* 1 once the final of First Division B is decided (Play-off II takes its clubs then, and does not wait for the
 * play-out group of the last four). */
int season_bel_second_final_done(uint32_t second)
{
    return season_bel_second_final_winner(second) != 0;
}

/* First Division B: the final of the period winners, the lower one of the aggregate table at home first. */
static int build_final(uint32_t second, int index)
{
    uint32_t a = period_winner(second, 0), b = period_winner(second, 1);
    if (rt_unwinding) return 0;
    if (!readable(a) || !readable(b)) {
        no_more(second, "no period winners");
        return 0;
    }
    if (a == b) {
        SeasonBelSecond f;
        season_bel_second_form(season_of(second), &f);
        wr32(g_mem, second + COMP_STAGE_COUNT, (uint32_t)(CLASS_PERIODS + f.stages - 1));
        give_up_status(second, a);
        say(second, "%.40s won both periods and goes up with no final\n", name_of(a));
        return 0;
    }
    int a_low = season_po_row_of(second, a) > season_po_row_of(second, b);
    if (!tie(second, index, a_low ? a : b, a_low ? b : a, "final of the period winners") && !rt_unwinding)
        no_more(second, "the final was not made");
    return 1;
}

/* The last four of the aggregate table less the promoted club: a double round robin with half their points. */
static void build_playout(uint32_t second, int index, const SeasonBelSecond *f)
{
    uint32_t other, up = promoted_club(second, &other), club[8];
    int n = rows_of(second), start[8], k = 0, rows[8], days;
    if (rt_unwinding || !up) return;
    for (int i = n - 1; i >= 0 && k < f->playout; i--)
        if (club_at(second, i) != up) rows[k++] = i;
    if (k != f->playout) {
        no_more(second, "the relegation play-off does not fill");
        return;
    }
    for (int i = 0; i < n; i++)
        if (*status_at(second, i) == ST_DOWN_PLAYOFF || *status_at(second, i) == ST_DOWN) *status_at(second, i) = ST_NONE;
    for (int j = 0; j < k; j++) {
        int row = rows[k - 1 - j], pts = (int16_t)rd16(g_mem, row_at(second, row) + ROW_POINTS);
        club[j] = club_at(second, row);
        start[j] = (pts + 1) / 2;
        *status_at(second, row) = ST_DOWN_PLAYOFF;
    }
    if (!season_po_group_make(second, index, club, k, start, &days)) {
        if (!rt_unwinding) no_more(second, "the relegation play-off was not made");
        return;
    }
    say(second, "relegation play-off:");
    for (int j = 0; j < k; j++) fprintf(stderr, "%s%.40s (%d points)", j ? ", " : " ", name_of(club[j]), start[j]);
    fprintf(stderr, ", %d days\n", days);
}

/* The top-flight club of the tie, or 0 while the top flight's table and the section of that place are not complete. */
static uint32_t top_club(const SeasonBelSecond *f)
{
    uint32_t first = season_bel_top_league();
    int n = rows_of(first), meet = first ? season_split_meetings(first) : 0;
    SeasonSplit sp;
    if (!n) return 0;
    int split = season_split_of(first, "bel_first", n, meet, &sp);
    if (split && meet == (int16_t)rd16(g_mem, first + COMP_MEETINGS)) return 0;    /* before the split */
    /* A season whose table does not split (a count that the row does not hold): the complete table gives the place. */
    if (!split) return season_bel_top_table_done() ? club_at(first, n - f->top_from_end) : 0;
    int last = sp.parts - 1, want = sp.after + sp.matches[last];
    for (int i = n - sp.size[last]; i < n; i++)
        if ((int8_t)g_mem[row_at(first, i) + ROW_PLAYED] < want) return 0;
    return club_at(first, n - f->top_from_end);
}

/* Semi-finals 3rd v 6th and 4th v 5th and the final, two legs each, the better placed club at home in the second. */
static void build_ladder(uint32_t second, int index, const SeasonBelSecond *f)
{
    int rows[4], have = playoff_rows(second, f->first, f->clubs, rows);
    if (have != 4) {
        no_more(second, "the promotion play-off does not fill");
        return;
    }
    uint32_t club[4] = {club_at(second, rows[3]), club_at(second, rows[0]), club_at(second, rows[2]), club_at(second, rows[1])};
    uint32_t s = season_po_knockout_make(second, index, club, 4, 2, 2, SEASON_PO_NAME_PLAYOFF);
    if (!s) {
        if (!rt_unwinding) no_more(second, "the promotion play-off was not made");
        return;
    }
    /* The final: the home rule 8 of its round reads the seed bytes of the list, here the places, so the side with the
     * higher byte (the lower place) is at home first. The semi-finals are made already, in the list's order. */
    uint32_t list = rd32(g_mem, s + CUP_LIST), rounds = rd32(g_mem, s + CUP_ROUNDS);
    for (int i = 0; i < 4 && readable(list); i++) {
        int at = season_po_row_of(second, rd32(g_mem, list + 6u * (uint32_t)i));
        if (at >= 0) g_mem[list + 6u * (uint32_t)i + 4] = (uint8_t)(at + 1);
    }
    if (readable(rounds)) wr16(g_mem, rounds + ROUND_SIZE + ROUND_HOME, HOME_BY_SEED);
    for (int t = 0; t < 2; t++)
        say(second, "promotion play-off semi-final: %.40s (place %d) v %.40s (place %d), two legs\n", name_of(club[2 * t]),
            rows[t ? 2 : 3] + 1, name_of(club[2 * t + 1]), rows[t ? 1 : 0] + 1);
}

static void build_top_tie(uint32_t second, int index, const SeasonBelSecond *f)
{
    uint32_t top = top_club(f), low = 0, lose = 0;
    if (!top) return;                           /* the next day again (League::update_for_date 0x6849e3) */
    if (f->kind == SEASON_BEL_LADDER) {
        if (!season_po_knockout_winners(season_po_stage_at(second, index - 1), &low, &lose)) {
            no_more(second, "the promotion play-off has no winner");
            return;
        }
    } else {
        int row;
        if (playoff_rows(second, f->first, 1, &row) == 1) low = club_at(second, row);
    }
    if (!tie(second, index, low, top, "tie with the First Division") && !rt_unwinding) no_more(second, "the tie was not made");
}

/* 2008/09: the group of the two winners and the top flight's 15th and 16th, 6 rounds in 19 days (24 May to 11 June 2009). */
static uint32_t round_dates(uint32_t second)
{
    static const int gap[GROUP_ROUNDS] = {4, 8, 11, 15, 18, 22};
    uint32_t old = rd32(g_mem, second + COMP_TEMPLATE);
    int have = (int16_t)rd16(g_mem, second + COMP_DATES), base = (int16_t)rd16(g_mem, second + COMP_YEAR);
    uint32_t t = readable(old) && have > 0 ? season_sizes_game_malloc(GROUP_ROUNDS * DATE_SIZE) : 0;
    int now = season_template_day(base, (int16_t)rd16(g_mem, GAME_DATE + 2) - base, (int16_t)rd16(g_mem, GAME_DATE));
    for (int r = 0; t && r < GROUP_ROUNDS; r++) {
        uint32_t to = t + (uint32_t)r * DATE_SIZE;
        int y, d;
        memcpy(g_mem + to, g_mem + old + (uint32_t)(have - 1) * DATE_SIZE, DATE_SIZE);
        season_template_split(base, now + gap[r], &y, &d);
        wr16(g_mem, to, (uint16_t)d);
        wr16(g_mem, to + 2, (uint16_t)y);
    }
    return t;
}

static void build_group(uint32_t second, int index)
{
    uint32_t club[GROUP_CLUBS] = {0}, lose, other;
    if (!season_po_knockout_winners(season_po_stage_at(second, index - 2), &club[0], &lose) ||
        !season_po_knockout_winners(season_po_stage_at(second, index - 1), &club[1], &lose)) {
        no_more(second, "the qualifying ties have no winners");
        return;
    }
    if (!season_bel_top_table_done() || rt_unwinding) return;
    if (season_bel_po_top_clubs(&club[2], &other) != 2) {
        no_more(second, "no First Division clubs for the final round");
        return;
    }
    uint32_t dates = round_dates(second), list = season_sizes_game_malloc(16), place = season_sizes_game_malloc(4);
    uint32_t size = 0xee, stage = 0;
    if (dates && list && place) {
        Cpu saved = cpu;
        stage = rt_callback(F_NEW, 1, &size);
        if (rt_unwinding) return;
        cpu = saved;
    }
    if (readable(stage)) {
        for (int k = 0; k < GROUP_CLUBS; k++) wr32(g_mem, list + 4u * (uint32_t)k, club[k]);
        g_mem[place] = 1;
        /* As BelSecond::create_playoff_group 0x4203d4..0x420414. */
        uint32_t a[22] = {second, GROUP_CLUBS, list, 2, rd32(g_mem, second + COMP_RECORD), dates, GROUP_ROUNDS,
                          g_mem[second + 0xc2u], g_mem[second + 0xc3u], g_mem[second + 0xc4u], second + 0xc5u, place,
                          (uint32_t)(int16_t)rd16(g_mem, second + COMP_YEAR), (uint32_t)index, NAME_PLAYOFF, 0x14, 1, 0,
                          0x22, 0xffffffffu, 0, 2};
        Cpu saved = cpu;
        cpu.ecx = stage;
        stage = rt_callback(F_LEAGUE_STAGE, 22, a);
        if (rt_unwinding) return;
        cpu = saved;
    }
    season_sizes_game_free(dates);
    season_sizes_game_free(list);
    season_sizes_game_free(place);
    if (!readable(stage)) {
        no_more(second, "the final round was not made");
        return;
    }
    wr32(g_mem, rd32(g_mem, second + COMP_STAGES) + 4u * (uint32_t)index, stage);
    wr32(g_mem, second + COMP_STAGE_LAST, (uint32_t)index);      /* only now: the save reads stages[0..+0x30] */
    for (int k = 2; k < 4; k++) say(second, "%.40s of the First Division plays the final round\n", name_of(club[k]));
    say(second, "final round: %.40s, %.40s, %.40s, %.40s\n", name_of(club[0]), name_of(club[1]), name_of(club[2]),
        name_of(club[3]));
}

int season_bel_second_advance(uint32_t second)
{
    SeasonBelSecond f;
    if (!own_form(second, &f)) return 0;
    int last = (int32_t)rd32(g_mem, second + COMP_STAGE_LAST), base = base_of(second), index = last + 1;
    if (index < base) return 0;                 /* a period stage: the class */
    for (int i = base; i <= last; i++)
        if (!season_po_stage_done(season_po_stage_at(second, i))) return 1;
    switch (f.kind) {
    case SEASON_BEL_QUALIFY:
        if (index == base) {
            int rows[4];
            if (playoff_rows(second, f.first, f.clubs, rows) != 4) {
                no_more(second, "the qualifying ties do not fill");
                break;
            }
            if (!tie(second, index, club_at(second, rows[2]), club_at(second, rows[0]), "qualifying tie") ||
                !tie(second, index + 1, club_at(second, rows[3]), club_at(second, rows[1]), "qualifying tie")) {
                if (!rt_unwinding) no_more(second, "a qualifying tie was not made");
            }
        } else if (index == base + 2) {
            build_group(second, index);
        }
        break;
    case SEASON_BEL_FINAL:
        /* With no final (one club won both periods) the play-out group follows at once. */
        if (index == base && (build_final(second, index) || rt_unwinding)) break;
        if (f.playout) build_playout(second, index, &f);
        break;
    case SEASON_BEL_TIE:
        build_top_tie(second, index, &f);
        break;
    case SEASON_BEL_LADDER:
        if (index == base) build_ladder(second, index, &f);
        else build_top_tie(second, index, &f);
        break;
    }
    return 1;
}

/* ---- The results ---- */

/* 1 when a stage of the kind decides a place in the top flight for the second division. */
static int deciding(const SeasonBelSecond *f, int k)
{
    return f->kind == SEASON_BEL_FINAL ? k == 0
         : f->kind == SEASON_BEL_TIE   ? k == 0
         : f->kind == SEASON_BEL_LADDER ? k == f->stages - 1 : 0;
}

/* BelSecond +0x44 (club, code, stage, &status, fixture, arg), thiscall, ret 0x18. */
void o_00420790(void);
RT_WRAP(00420790, bel_second_result)
{
    uint32_t self = cpu.ecx, club = rd32(g_mem, cpu.esp + 4);
    int code = (int8_t)g_mem[cpu.esp + 8], stage = (int8_t)g_mem[cpu.esp + 0xc];
    SeasonBelSecond f;
    if (stage < 0 || !season_bel_second_stage(self, stage)) {
        o_00420790();
        return;
    }
    own_form(self, &f);
    uint32_t s = season_po_stage_at(self, stage);
    if (code == 1 && s && g_mem[s + STAGE_TYPE] == 1 && deciding(&f, stage - base_of(self)) && readable(club) &&
        rd32(g_mem, club + CLUB_DIVISION) == rd32(g_mem, self + COMP_RECORD)) {
        give_up_status(self, club);
        if (rt_unwinding) return;
    }
    rt_ret_stdcall(0, 6);
}

/* BelSecond +0x48, the news of a match (thiscall, 10 arguments, stage the third). */
void o_004209c0(void);
RT_WRAP(004209c0, bel_second_match_news)
{
    int stage = (int8_t)g_mem[cpu.esp + 0xc];
    if (stage >= 0 && season_bel_second_stage(cpu.ecx, stage)) rt_jump(0x0048c6d0u);
    else o_004209c0();
}

/* ---- The season change ---- */

static void set_row(uint32_t league, uint32_t club, uint8_t status)
{
    int at = season_po_row_of(league, club);
    if (at >= 0) *status_at(league, at) = status;
}

static void settle_final(uint32_t second, const SeasonBelSecond *f)
{
    uint32_t other, up = promoted_club(second, &other);
    if (rt_unwinding) return;
    if (!up) {
        say(second, "fault: First Division B has no winner of its final\n");
        return;
    }
    for (int i = 0; i < rows_of(second); i++)
        if (*status_at(second, i) == ST_TITLE && club_at(second, i) != up) *status_at(second, i) = ST_NONE;
    set_row(second, up, ST_UP);
    say(second, "%.40s goes up as the winner of the final\n", name_of(up));
    if (!f->playout) {
        /* 2019/20: both finalists went up; with no final the best placed other club does. */
        for (int i = 0; !other && i < rows_of(second); i++)
            if (club_at(second, i) != up) other = club_at(second, i);
        set_row(second, other, ST_UP);
        say(second, "%.40s goes up too\n", name_of(other));
        return;
    }
    uint32_t group = season_po_stage_at(second, base_of(second) + (final_stage(second) ? 1 : 0)), order[MAX_ROWS];
    int n = group ? season_po_order(group, order, MAX_ROWS) : 0, pts[MAX_ROWS], half[MAX_ROWS];
    if (rt_unwinding) return;
    for (int i = 0; i < n; i++) {
        int at = season_po_row_of(second, order[i]);
        pts[i] = season_po_points(group, order[i]);
        half[i] = at >= 0 && ((int16_t)rd16(g_mem, row_at(second, at) + ROW_POINTS) & 1);
        set_row(second, order[i], ST_NONE);
    }
    int last = season_bel_playout_last(pts, half, n);
    if (last < 0) {
        say(second, "fault: the relegation play-off has no table\n");
        return;
    }
    set_row(second, order[last], ST_DOWN);
    say(second, "%.40s goes down from the relegation play-off\n", name_of(order[last]));
}

void season_bel_second_settle(uint32_t second, uint32_t first)
{
    SeasonBelSecond f;
    if (!own_form(second, &f)) return;
    int base = base_of(second);
    if (f.kind == SEASON_BEL_FINAL) {
        settle_final(second, &f);
        return;
    }
    if (f.kind == SEASON_BEL_QUALIFY) {
        uint32_t order[MAX_ROWS], s = season_po_stage_at(second, base + 2);
        if (s && season_po_order(s, order, MAX_ROWS) > 0) set_row(second, order[0], ST_UP);
        return;                                 /* the First Division clubs: season_bel_po_settle */
    }
    uint32_t win = 0, lose = 0;
    if (!season_po_knockout_winners(season_po_stage_at(second, base + f.stages - 1), &win, &lose)) {
        say(second, "fault: the play-off has no winner\n");
        return;
    }
    if (!f.top_from_end) {
        set_row(second, win, ST_UP);
        say(second, "%.40s goes up from the promotion play-off\n", name_of(win));
        return;
    }
    int up = rd32(g_mem, win + CLUB_DIVISION) == rd32(g_mem, second + COMP_RECORD);
    uint32_t low = up ? win : lose, top = up ? lose : win;
    set_row(second, low, up ? ST_UP : ST_NONE);
    set_row(first, top, up ? ST_DOWN : ST_NONE);
    season_bel_po_decided(top, up);
    say(second, "the tie with the First Division is won by %.40s (%s)\n", name_of(win),
        up ? "it goes up" : "it stays up");
}

int season_bel_second_holds(uint32_t second) { return own_form(second, NULL); }

int season_bel_second_qualify_group(uint32_t second)
{
    SeasonBelSecond f;
    return own_form(second, &f) && f.kind == SEASON_BEL_QUALIFY ? base_of(second) + 2 : -1;
}
