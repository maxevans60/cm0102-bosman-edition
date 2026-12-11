/* The Danish 2nd Divisions in their real groups (0.7.4 slice 15b, issue 176, items S09 and P36). The forms and their
 * sources: season_den_second_plan.h.
 *
 * The original. DenSecond (vtable 0x969798) is a plain league of 16 clubs: create_table 0x554a40 takes the clubs of the
 * division [0x9cf5b4] (count 16 at 0x554a52, the rows at 0x554a4b), set_up_rules 0x554b60 writes 2 meetings (0x554b6a),
 * 3 up (0x554bab), 4 down (0x554bbd), the 1st Division above (0x554be1) and no division below (0x554be4), create_schedule
 * 0x554170 makes 30 dates (0x554197..0x5541b4). Its advance_stage +0x28 is the empty 0x5a8f60, its result handler +0x44
 * 0x686940, its final places +0xa4 0x68aa30. start_new_season 0x554c00 deletes the stages up to +0x30 (0x554c46..0x554c5c).
 * Nothing tests a group.
 *
 * Here. The class is a grown class of the size engine (tools/recomp/league_sizes.py), so the division holds the clubs of
 * its row (28, 32 or 24) and the chain moves them. All its clubs stay in the one table of the object, as the two
 * subgroups of a Segunda B group do (season_subgroups.c, which gives the addresses of the fixture list, the sort and the
 * end of the table):
 * - The groups. A new game takes the real groups of the season's list (season_den_groups_table.c). Any other season
 *   shares the clubs by the longitude of their city (club +0x69 the stadium, stadium +0x38 the city: as the compare
 *   0x53fd40 at 0x53fd76..0x53fd98 reads the latitude, city +0x23; the longitude is the double behind it, +0x2b: city.dat
 *   gives Copenhagen 55.667 and 12.583), from the west, as the real groups were regional (inference for the line).
 * - The fixtures are a fixed list (+0xea): the groups at the start of the season, the second stage once each club has
 *   played its group (the list once more, on the dates that the groups left).
 * - The table order (+0xa3) keeps the clubs of a group together, then those of a section of the second stage.
 * - The second stage of 2015/16 to 2017/18 carries only the results between clubs of the same new group: the rows' home
 *   and away figures are made again from the results of the group (League::add_result 0x685d30 gives each row its figures
 *   in 0x685f60: home +0x1f played, +0x20 won, +0x21 drawn, +0x22 lost, +0x23 goals for, +0x25 against, +0x27 points, the
 *   away figures from +0x2d; the goals of the match +0x43 and +0x44, or +0x47 and +0x48 when +0x47 is not -1,
 *   0x68601d..0x686042). Each club keeps them in its row (below).
 * - The state is in the save: each row's position array (row +9, +0xa7 bytes, init_table_row 0x687570). Its last byte
 *   holds 0x60 + the group, then 0x70 + 4 x the section + the group (0x78: no second stage, the group is the end).
 *   The 44 bytes before it hold the goals, with a carried second stage, of the matches against each club of the group: home goals for and against, away
 *   goals for and against, the clubs of the group in the order of their ids. The sort writes only index played - 1
 *   (0x682b0f), so +0xa7 is the matches played and those bytes.
 * - The places. League::update_positions_and_status 0x684cd0 reads +0xa7 as every club's matches (0x684f44), so with more
 *   bytes than matches it never settles a row and sets no status. The statuses are written here: at the last match and at
 *   the final places (before the chain 0x689c20 moves the clubs), with the best and worst place of each row (+0x39 and
 *   +0x3a) for the size step, which sends down the lowest by them. The places +0xbe, +0xc1 hold the row's counts. The
 *   season closes the day after (check_complete gets its target once the statuses stand).
 * - The ties (P36) are Cup_Stages of two clubs in the object's stage array, two legs, as season_den_playoffs.c: the
 *   promotion tie in slot 0, the relegation tie behind it. The season closes when they end.
 *
 * A second team may not go up (season_den_second.c), so the best placed club that may takes the place and the tie, as
 * en.wikipedia.org 2006-07 says ("Second squad teams were not eligible for promotion or allowed to play in the promotion
 * game").
 *
 * The season change: season_den_second.c sends the clubs of status 3 to A Lower Division, and the size step
 * (season_sizes.c) fills the division to its next row from there (A Lower Division is the nation's lower division,
 * season_sizes_nir.c). In the original refresh_second_division_clubs 0x553cb0 always takes 4 clubs.
 *
 * Only with changing rules and the league sizes on. RECOMP_DEN_GROUPS=off (tests) plays the class's one table of 16. */
#include "win.h"
#include "season_english.h"
#include "../rt_host.h"
#include "season.h"
#include "season_change.h"
#include "season_den_groups.h"
#include "season_den_second_plan.h"
#include "season_names.h"
#include "season_playoffs.h"
#include "season_po_shapes.h"
#include "season_rules.h"
#include "season_second_teams.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_template.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FILE_SECOND "den_second"
#define VT_SECOND 0x00969798u
#define KEY_DENMARK 0x9cf2c0u
#define KEY_LOWER 0x9cf764u
#define TODAY 0x00ae2c90u               /* s16 day of the year, s16 year */
#define SORTED_LEAGUE 0x00b679fcu       /* the league that the table sort sorts (0x68281e) */
#define F_CREATE_FIXTURES 0x006835c0u
#define F_SORT_TABLE 0x006827d0u
#define F_NEW 0x00944cf1u

#define OBJ_RECORD 4u
#define OBJ_STAGES 0xcu
#define OBJ_STAGE_COUNT 0x2cu
#define OBJ_STAGE_NOW 0x30u
#define OBJ_MEETINGS 0x3cu
#define OBJ_CLUBS 0x3eu
#define OBJ_CLOSED 0x4cu                /* set when the season closes (0x684a9e) */
#define OBJ_YEAR 0x40u
#define OBJ_STAGE 0x44u
#define VT_HANDLER 0x40u
#define OBJ_ORDER 0xa3u
#define OBJ_MATCHES 0xa7u
#define OBJ_DATES 0xa9u
#define OBJ_TABLE 0xb1u
#define OBJ_TEMPLATE 0xbau
#define OBJ_UP 0xbeu
#define OBJ_UP_PLAYOFF 0xbfu
#define OBJ_DOWN_PLAYOFF 0xc0u
#define OBJ_DOWN 0xc1u
#define OBJ_WIN 0xc2u                   /* s8 the points of a win, +0xc3 of a draw (0x554b7f, 0x554b85) */
#define OBJ_DRAW 0xc3u
#define OBJ_FIXED 0xeau
#define ROW_SIZE 0x3bu
#define ROW_POSITIONS 9u
#define ROW_PLAYED 0x11u
#define ROW_FOR 0x15u
#define ROW_AGAINST 0x17u
#define ROW_POINTS 0x19u
#define ROW_HOME 0x1fu                  /* a side's figures: s8 played, won, drawn, lost, s16 for, against, points */
#define ROW_AWAY 0x2du
#define ROW_STATUS 0x37u
#define ROW_BEST 0x39u
#define ROW_WORST 0x3au
#define CLUB_STADIUM 0x69u
#define STADIUM_CITY 0x38u
#define CITY_LONGITUDE 0x2bu
#define MATCH_HOME 0x1cu
#define MATCH_AWAY 0x20u
#define MATCH_STAGE 0x42u
#define MATCH_GOALS 0x43u
#define MATCH_GOALS_LATE 0x47u
#define FIX_HOME_ID 0xcu
#define FIX_AWAY_ID 0x10u
#define FIXED_SIZE 0x10u
#define DATE_SIZE 0x41u
#define DATE_TYPE 0xbu                  /* 3: a TV day (0x683e7a) */
#define MARK1 0x60
#define MARK2 0x70                      /* + 4 x section + group */
#define MARK_END 0x78
#define KEPT 44                         /* the bytes of the results of the group: 11 clubs, 4 each (3 groups of 32) */
#define KEPT_CLUBS 11
#define TABLE_MAX DEN2_CLUBS_MAX
#define CLUB_LAST_PLACE 0x5fu           /* s8 (0x68aa6d) */
#define DATE_TIME 4u
#define DATE_SLOT 5u
#define TIME_MIDWEEK 2                  /* as season_sizes.c */
#define CLUBS_TABLE 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATION_COUNT 0xae2350u
#define TIES 2

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

int season_den2_sized(void)
{
    static int off = -1;
    if (off < 0) off = st_env_is("RECOMP_DEN_GROUPS", "off");
    return !off && season_sizes_on() && season_game_changes() && season_changing_rules() && season_rules_count();
}

static int is_second(uint32_t obj) { return readable(obj) && rd32(g_mem, obj) == VT_SECOND; }

static int year_of(uint32_t obj) { return (int16_t)rd16(g_mem, obj + OBJ_YEAR); }

static int season_of(uint32_t obj) { return season_sizes_row_season(obj, FILE_SECOND); }

/* The plan of the object's edition when the division plays groups. */
static int plan_of(uint32_t obj, Den2Plan *p)
{
    return season_den2_sized() && is_second(obj) && season_den2_plan(season_of(obj), p);
}

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t row_at(uint32_t obj, int i) { return rd32(g_mem, obj + OBJ_TABLE) + (uint32_t)i * ROW_SIZE; }

static int rows_of(uint32_t obj)
{
    int n = (int16_t)rd16(g_mem, obj + OBJ_CLUBS);
    return readable(rd32(g_mem, obj + OBJ_TABLE)) && n >= 2 && n <= TABLE_MAX ? n : 0;
}

static const char *club_name(uint32_t club) { return readable(club) ? win_str(club + ST_CLUB_NAME) : "?"; }

/* ---- The groups of a set of clubs ---- */

static double longitude(uint32_t club)
{
    uint32_t stadium = rd32(g_mem, club + CLUB_STADIUM), city = readable(stadium) ? rd32(g_mem, stadium + STADIUM_CITY) : 0;
    double v = 0;
    if (readable(city)) memcpy(&v, g_mem + city + CITY_LONGITUDE, sizeof v);
    return v;
}

/* The group of each club, from 0. The same clubs always get the same groups (create_schedule, the table). */
static void deal(const Den2Plan *p, int season, const uint32_t *club, int n, int *group)
{
    int tagged = 0, size[DEN2_GROUPS_MAX] = {0};
    for (int i = 0; i < n; i++) {
        group[i] = season == season_start_year() ? season_den2_real_group(season, season_english_field(club[i], ST_CLUB_NAME)) : -1;
        if (group[i] >= p->groups || (group[i] >= 0 && size[group[i]] >= p->size)) group[i] = -1;
        if (group[i] >= 0) size[group[i]]++, tagged++;
    }
    int order[TABLE_MAX];
    for (int i = 0; i < n; i++) {
        int j = i;
        for (; j > 0; j--) {
            uint32_t a = club[order[j - 1]], b = club[i];
            double x = longitude(a), y = longitude(b);
            if (x < y || (x == y && rd32(g_mem, a) < rd32(g_mem, b))) break;
            order[j] = order[j - 1];
        }
        order[j] = i;
    }
    if (!tagged) {
        for (int k = 0; k < n; k++) group[order[k]] = k * p->groups / n;
        return;
    }
    for (int k = 0; k < n; k++) {           /* a club outside the list: the smallest group */
        int i = order[k], least = 0;
        if (group[i] >= 0) continue;
        for (int g = 1; g < p->groups; g++)
            if (size[g] < size[least]) least = g;
        group[i] = least;
        size[least]++;
    }
}

static void sizes_of(const int *group, int n, int *size)
{
    memset(size, 0, sizeof *size * DEN2_GROUPS_MAX);
    for (int i = 0; i < n; i++) size[group[i]]++;
}

static int first_rounds(const Den2Plan *p, const int *size)
{
    int most = 0;
    for (int g = 0; g < p->groups; g++) {
        int r = size[g] > 1 ? 2 * (size[g] + (size[g] & 1) - 1) : 0;
        if (r > most) most = r;
    }
    return most;
}

/* The bytes of a row's positions: every match played, the results of the group (always there: 0x684cd0 takes the bytes
 * for matches, so no row can settle while KEPT more matches seem to be left), the state. */
static int positions(int rounds) { return rounds + KEPT + 2; }

/* The clubs of the division (create_table 0x554ae4..0x554b0f takes them in the order of the club table). */
static int division_clubs(uint32_t obj, uint32_t *club)
{
    uint32_t table = rd32(g_mem, CLUBS_TABLE), rec = rd32(g_mem, obj + OBJ_RECORD);
    int count = (int)rd32(g_mem, CLUB_COUNT), n = 0;
    if (!readable(table) || !readable(rec)) return 0;
    for (int i = 0; i < count && n < TABLE_MAX; i++) {
        uint32_t c = table + (uint32_t)i * ST_CLUB_SIZE;
        if (rd32(g_mem, c + ST_CLUB_DIVISION) == rec) club[n++] = c;
    }
    return n;
}

int season_den2_dates(uint32_t obj, const char *file, int *matches)
{
    Den2Plan p;
    uint32_t club[TABLE_MAX];
    int group[TABLE_MAX], size[DEN2_GROUPS_MAX];
    if (!file || strcmp(file, FILE_SECOND) || !plan_of(obj, &p)) return 0;
    int n = division_clubs(obj, club);
    if (n < 2 * p.groups) return 0;
    deal(&p, season_of(obj), club, n, group);
    sizes_of(group, n, size);
    int rounds = first_rounds(&p, size) + season_den2_second_rounds(&p, size);
    *matches = positions(rounds);
    return rounds;
}

/* ---- The state ---- */

typedef struct {
    uint32_t obj;
    int year, n;
    int made1, made2;       /* the rows are marked: the groups, the second stage */
    int ended;              /* made2 with no second stage (no dates for it) */
    int applied;            /* the statuses of the finished table stand (not in the save: the day's update gives it) */
    uint32_t club[TABLE_MAX];
    int group[TABLE_MAX], section[TABLE_MAX];
} State;

static State cache[2];
static int cache_next;

void season_den2_reset(void)
{
    memset(cache, 0, sizeof cache);
    cache_next = 0;
}

static int mark_of(uint32_t obj, uint32_t row)
{
    int len = (int16_t)rd16(g_mem, obj + OBJ_MATCHES);
    uint32_t at = rd32(g_mem, row + ROW_POSITIONS);
    return len >= 1 && readable(at) ? g_mem[at + (uint32_t)(len - 1)] : -1;
}

/* Fills s from the rows: they tell everything, so a load gives the same state. */
static int fill(uint32_t obj, State *s)
{
    memset(s, 0, sizeof *s);
    int n = rows_of(obj), one = 0, two = 0, end = 0;
    for (int i = 0; i < n; i++) {
        uint32_t row = row_at(obj, i);
        int m = mark_of(obj, row);
        s->club[i] = rd32(g_mem, row);
        if (!readable(s->club[i])) return 0;
        if (m >= MARK1 && m < MARK1 + DEN2_GROUPS_MAX) s->group[i] = m - MARK1, one++;
        else if (m >= MARK2 && m < MARK2 + 8) s->group[i] = (m - MARK2) & 3, s->section[i] = (m - MARK2) >> 2, two++;
        else if (m >= MARK_END && m < MARK_END + DEN2_GROUPS_MAX) s->group[i] = m - MARK_END, end++;
        else return 0;
        if (s->group[i] >= DEN2_GROUPS_MAX) return 0;
    }
    s->made1 = n > 0 && (one == n || two == n || end == n);
    s->made2 = n > 0 && (two == n || end == n);
    s->ended = n > 0 && end == n;
    s->obj = obj;
    s->n = n;
    s->year = year_of(obj);
    return s->made1;
}

static State *cached(uint32_t obj)
{
    for (int k = 0; k < 2; k++)
        if (obj && cache[k].obj == obj && cache[k].year == year_of(obj) && cache[k].n == (int16_t)rd16(g_mem, obj + OBJ_CLUBS))
            return &cache[k];
    return NULL;
}

/* The state of the object in a season of groups that this file made, or NULL. */
static State *state_of(uint32_t obj, Den2Plan *p, int fresh)
{
    if (!plan_of(obj, p)) return NULL;
    State *s = cached(obj);
    if (s && !fresh) return s;
    if (!s) {
        s = &cache[cache_next];
        cache_next = (cache_next + 1) % 2;
    }
    if (!fill(obj, s)) {
        s->obj = 0;
        return NULL;
    }
    return s;
}

static int index_of(const State *s, uint32_t club)
{
    for (int i = 0; i < s->n; i++)
        if (s->club[i] == club) return i;
    return -1;
}

static int target(const Den2Plan *p, const State *s, int i)
{
    return season_den2_matches(p, s->group, s->made2 && !s->ended ? s->section : NULL, s->n, i);
}

/* 1 when each club has played its matches of the groups (and of the second stage once it is made). */
static int all_played(uint32_t obj, const Den2Plan *p, const State *s)
{
    for (int i = 0; i < s->n; i++) {
        uint32_t row = row_at(obj, i);
        int k = index_of(s, rd32(g_mem, row));
        if (k < 0 || (int8_t)g_mem[row + ROW_PLAYED] < target(p, s, k)) return 0;
    }
    return 1;
}

static int finished(uint32_t obj, const Den2Plan *p, const State *s)
{
    return (!p->stage || s->made2) && all_played(obj, p, s);
}

int season_den2_live(uint32_t obj)
{
    Den2Plan p;
    return is_second(obj) && state_of(obj, &p, 0) != NULL;
}

/* ---- The table order ---- */

/* The group of a row, or its section once the second stage is made. */
static int order_key(int mark)
{
    if (mark >= MARK1 && mark < MARK1 + DEN2_GROUPS_MAX) return mark - MARK1;
    if (mark >= MARK2 && mark < MARK2 + 8) return (mark - MARK2) >> 2;
    if (mark >= MARK_END && mark < MARK_END + DEN2_GROUPS_MAX) return mark - MARK_END;
    return -1;
}

static void order_fn_body(void)
{
    uint32_t a = rt_arg(0), b = rt_arg(1);
    uint32_t obj = rd32(g_mem, SORTED_LEAGUE);      /* the league or a display copy of it (0x682380), which has the rows' arrays */
    int x = readable(obj) && readable(a) ? order_key(mark_of(obj, a)) : -1;
    int y = readable(obj) && readable(b) ? order_key(mark_of(obj, b)) : -1;
    rt_ret_cdecl((uint32_t)(x >= 0 && y >= 0 ? x - y : 0));
}

static uint32_t order_addr;

static uint32_t order_fn(void)
{
    if (!order_addr) order_addr = rt_host_fn("den_groups_order", order_fn_body);
    return order_addr;
}

int season_den2_sort_order(uint32_t obj)
{
    return order_addr && readable(obj) && rd32(g_mem, obj + OBJ_ORDER) == order_addr;
}

static void set_order(uint32_t obj)
{
    Den2Plan p;
    if (state_of(obj, &p, 1)) wr32(g_mem, obj + OBJ_ORDER, order_fn());
    else if (season_den2_sort_order(obj)) wr32(g_mem, obj + OBJ_ORDER, 0);
}

void season_den2_loaded(uint32_t obj)
{
    if (is_second(obj)) set_order(obj);
}

uint32_t season_den2_played_target(uint32_t obj, uint32_t original)
{
    Den2Plan p;
    if (!is_second(obj)) return original;
    const State *s = state_of(obj, &p, 0);
    /* Only once the statuses stand: the season's close and its news read them (0x6849f3..0x684a9e). */
    return s && s->applied && finished(obj, &p, s) ? 0 : original;
}

static void sort_table(uint32_t obj)
{
    uint32_t z[1] = {0};
    call_this(F_SORT_TABLE, obj, 1, z);
}

/* ---- The fixtures ---- */

static int list_on;

int season_den2_drop_fixture(uint32_t fixture)
{
    return list_on && readable(fixture) && rd32(g_mem, fixture + FIX_HOME_ID) == rd32(g_mem, fixture + FIX_AWAY_ID);
}

void season_den2_fixtures_end(void) { list_on = 0; }

/* The fixed list of `dates` days: round r of the plan on day from + r; an entry of one club twice is no match. */
static uint32_t make_list(uint32_t obj, const State *s, const Den2Rounds *r, int from, int dates)
{
    int per = s->n / 2;
    uint32_t sz[1] = {4u + FIXED_SIZE * (uint32_t)(dates * per)};
    Cpu saved = cpu;
    uint32_t block = rt_callback(F_NEW, 1, sz);
    if (rt_unwinding) return 0;
    cpu = saved;
    if (!readable(block)) return 0;
    memset(g_mem + block, 0, sz[0]);
    wr32(g_mem, block, (uint32_t)(dates * per));
    uint32_t list = block + 4, bye = rd32(g_mem, s->club[0]);
    for (int k = 0; k < dates * per; k++) {
        uint32_t e = list + FIXED_SIZE * (uint32_t)k;
        wr16(g_mem, e + 2, rd16(g_mem, obj + OBJ_YEAR));
        wr32(g_mem, e + 8, bye);
        wr32(g_mem, e + 0xc, bye);
    }
    for (int d = 0; d < r->rounds && from + d < dates; d++)
        for (int k = 0; k < r->count[d] && k < per; k++) {
            uint32_t e = list + FIXED_SIZE * (uint32_t)((from + d) * per + k);
            wr32(g_mem, e + 8, rd32(g_mem, s->club[r->home[d][k]]));
            wr32(g_mem, e + 0xc, rd32(g_mem, s->club[r->away[d][k]]));
        }
    return list;
}

static Den2Rounds plan_rounds;

/* No groups this edition (no room for the dates, or no memory): the class's one table, with no ties and the matches of its
 * round robin (never more than the rows' position arrays hold), so that the season closes. */
static uint32_t one_table(uint32_t obj, int n)
{
    int all = (n - 1) * (int16_t)rd16(g_mem, obj + OBJ_MEETINGS), len = (int16_t)rd16(g_mem, obj + OBJ_MATCHES);
    if (all > 0 && all < len) wr16(g_mem, obj + OBJ_MATCHES, (uint16_t)all);
    if ((int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) < 0) wr32(g_mem, obj + OBJ_STAGE_COUNT, 0);
    return 0;
}

uint32_t season_den2_fixtures(uint32_t obj)
{
    Den2Plan p;
    if (!is_second(obj)) return 0;
    if (!plan_of(obj, &p)) {
        if (season_den2_sort_order(obj)) wr32(g_mem, obj + OBJ_ORDER, 0);
        return 0;
    }
    int n = rows_of(obj), season = season_of(obj), size[DEN2_GROUPS_MAX];
    int dates = (int16_t)rd16(g_mem, obj + OBJ_DATES), len = (int16_t)rd16(g_mem, obj + OBJ_MATCHES);
    State *s = cached(obj);
    if (!s) {
        s = &cache[cache_next];
        cache_next = (cache_next + 1) % 2;
    }
    memset(s, 0, sizeof *s);
    if (n < 2 * p.groups) return one_table(obj, n);
    for (int i = 0; i < n; i++) {
        s->club[i] = rd32(g_mem, row_at(obj, i));
        if (!readable(s->club[i])) return one_table(obj, n);
    }
    deal(&p, season, s->club, n, s->group);
    sizes_of(s->group, n, size);
    int r1 = first_rounds(&p, size), r2 = season_den2_second_rounds(&p, size);
    if (r1 + r2 > dates || len < positions(r1 + r2) || season_den2_first(&p, s->group, n, &plan_rounds) != r1) {
        fprintf(stderr, "recomp: den groups: %d: %d dates for %d and %d rounds, %d bytes: one table of %d clubs\n", season,
                dates, r1, r2, len, n);
        return one_table(obj, n);
    }
    s->n = n;
    uint32_t list = make_list(obj, s, &plan_rounds, 0, dates);
    if (rt_unwinding) return 0;
    if (!list) return one_table(obj, n);
    for (int i = 0; i < n; i++) {
        uint32_t at = rd32(g_mem, row_at(obj, i) + ROW_POSITIONS);
        if (!readable(at)) continue;        /* the row has no state: fill finds it and the groups are not live */
        if (p.stage == DEN2_CARRY_MUTUAL) memset(g_mem + at + (uint32_t)(len - 1 - KEPT), 0xff, KEPT);
        g_mem[at + (uint32_t)(len - 1)] = (uint8_t)(MARK1 + s->group[i]);
    }
    s->made1 = 1;
    s->obj = obj;
    s->year = year_of(obj);
    wr32(g_mem, obj + OBJ_ORDER, order_fn());
    list_on = 1;
    fprintf(stderr, "recomp: den groups: %d: %d groups of", season, p.groups);
    for (int g = 0; g < p.groups; g++) fprintf(stderr, " %d", size[g]);
    fprintf(stderr, " clubs (row %d), %d rounds and %d, %d dates\n", p.size, r1, r2, dates);
    return list;
}

/* ---- The results that the second stage carries ---- */

/* The place of the results against club j in the rows of its group: the clubs of the group by their ids. */
static int ordinal(const State *s, int j)
{
    int o = 0;
    for (int i = 0; i < s->n; i++) o += s->group[i] == s->group[j] && rd32(g_mem, s->club[i]) < rd32(g_mem, s->club[j]);
    return o < KEPT_CLUBS ? o : -1;
}

static uint32_t kept_at(uint32_t obj, uint32_t club, int o)
{
    int r = season_po_row_of(obj, club), len = (int16_t)rd16(g_mem, obj + OBJ_MATCHES);
    uint32_t at = r >= 0 && o >= 0 ? rd32(g_mem, row_at(obj, r) + ROW_POSITIONS) : 0;
    return readable(at) && len > KEPT ? at + (uint32_t)(len - 1 - KEPT + 4 * o) : 0;
}

void season_den2_result(uint32_t obj, uint32_t match)
{
    Den2Plan p;
    if (!is_second(obj) || !readable(match) || g_mem[match + MATCH_STAGE] != 0xff) return;
    const State *s = state_of(obj, &p, 0);
    if (!s || p.stage != DEN2_CARRY_MUTUAL || s->made2) return;
    int h = index_of(s, rd32(g_mem, match + MATCH_HOME)), a = index_of(s, rd32(g_mem, match + MATCH_AWAY));
    if (h < 0 || a < 0 || s->group[h] != s->group[a]) return;
    uint32_t goals = match + (g_mem[match + MATCH_GOALS_LATE] != 0xff ? MATCH_GOALS_LATE : MATCH_GOALS);
    uint32_t x = kept_at(obj, s->club[h], ordinal(s, a)), y = kept_at(obj, s->club[a], ordinal(s, h));
    if (!x || !y) return;
    g_mem[x] = g_mem[goals], g_mem[x + 1] = g_mem[goals + 1];           /* at home: for, against */
    g_mem[y + 2] = g_mem[goals + 1], g_mem[y + 3] = g_mem[goals];       /* away */
}

static void add_side(uint32_t side, int gf, int ga, int win, int draw)
{
    int pts = gf > ga ? win : gf == ga ? draw : 0;
    g_mem[side]++;
    g_mem[side + (gf > ga ? 1u : gf == ga ? 2u : 3u)]++;
    wr16(g_mem, side + 4, (uint16_t)(rd16(g_mem, side + 4) + gf));
    wr16(g_mem, side + 6, (uint16_t)(rd16(g_mem, side + 6) + ga));
    wr16(g_mem, side + 8, (uint16_t)(rd16(g_mem, side + 8) + pts));
}

/* The rows of the second stage: the results against the clubs of the same group and section only. The overall figures
 * are the sums of the home and away figures, as each result makes them (0x6864a9..0x6864b1 for the points). */
static void carry(uint32_t obj, const State *s, const int *section)
{
    int win = (int8_t)g_mem[obj + OBJ_WIN], draw = (int8_t)g_mem[obj + OBJ_DRAW];
    for (int i = 0; i < s->n; i++) {
        int r = season_po_row_of(obj, s->club[i]);
        if (r < 0) continue;
        uint32_t row = row_at(obj, r);
        memset(g_mem + row + ROW_HOME, 0, 10);
        memset(g_mem + row + ROW_AWAY, 0, 10);
        for (int j = 0; j < s->n; j++) {
            if (j == i || s->group[j] != s->group[i] || section[j] != section[i]) continue;
            uint32_t k = kept_at(obj, s->club[i], ordinal(s, j));
            if (!k) continue;
            if (g_mem[k] != 0xff) add_side(row + ROW_HOME, g_mem[k], g_mem[k + 1], win, draw);
            if (g_mem[k + 2] != 0xff) add_side(row + ROW_AWAY, g_mem[k + 2], g_mem[k + 3], win, draw);
        }
        for (uint32_t b = 0; b < 4; b++)
            g_mem[row + ROW_PLAYED + b] = (uint8_t)(g_mem[row + ROW_HOME + b] + g_mem[row + ROW_AWAY + b]);
        for (uint32_t b = 4; b < 10; b += 2)
            wr16(g_mem, row + ROW_PLAYED + b,
                 (uint16_t)(rd16(g_mem, row + ROW_HOME + b) + rd16(g_mem, row + ROW_AWAY + b)));
    }
}

/* ---- The second stage ---- */

/* The days of the dates from r1 on, from 1 January of the edition's year, in order and all after today. The second stages
 * were played in the spring (en.wikipedia.org 2015-16 "in spring", da.wikipedia.org "Efter jul"; the tables of the groups
 * of 2018/19 end on 13 April): a first date in the edition's own year, when the others are in the next (the class's round
 * 15 is 8 November, 0x5544b8, and round 16 in the next year, 0x5544f6), goes 3 days after the first spring date, so
 * between it and the next. A date of today or earlier (a match of the groups was put back) goes 3 days after the one before it, also over
 * the year's end. */
static void spring_dates(uint32_t copy, int r1, int dates, int year, int season)
{
    int day[SEASON_TEMPLATE_MAX], moved = 0, n = dates - r1;
    int today = season_template_day(year, (int16_t)rd16(g_mem, TODAY + 2u) - year, (int16_t)rd16(g_mem, TODAY));
    uint32_t rec = copy + (uint32_t)r1 * DATE_SIZE;
    uint8_t keep[DATE_SIZE];
    if (n < 1 || n > SEASON_TEMPLATE_MAX) return;
    for (int k = 0; k < n; k++)
        day[k] = season_template_day(year, (int16_t)rd16(g_mem, rec + (uint32_t)k * DATE_SIZE + 2),
                                     (int16_t)rd16(g_mem, rec + (uint32_t)k * DATE_SIZE));
    int new_year = season_template_year_days(year);
    if (n > 2 && day[0] < new_year && day[1] >= new_year) {
        memcpy(keep, g_mem + rec, DATE_SIZE);
        day[0] = day[1];
        memcpy(g_mem + rec, g_mem + rec + DATE_SIZE, DATE_SIZE);
        day[1] = day[0] + 3 < day[2] ? day[0] + 3 : day[0] + 1;
        memcpy(g_mem + rec + DATE_SIZE, keep, DATE_SIZE);
        uint32_t e = rec + DATE_SIZE;
        g_mem[e + DATE_TIME] = TIME_MIDWEEK;        /* slot 0 as the original's midweek rounds (season_sizes.c) */
        wr32(g_mem, e + DATE_SLOT, 0);
        g_mem[e + 9] = g_mem[e + 0xa] = g_mem[e + 0xb] = 0xff;
    }
    for (int k = 0, after = today; k < n; k++) {
        if (day[k] <= after) day[k] = after + (after == today ? 1 : 3), moved++;
        after = day[k];
    }
    for (int k = 0; k < n; k++) {
        int y, d;
        season_template_split(year, day[k], &y, &d);
        wr16(g_mem, rec + (uint32_t)k * DATE_SIZE, (uint16_t)d);
        wr16(g_mem, rec + (uint32_t)k * DATE_SIZE + 2, (uint16_t)y);
    }
    if (moved) fprintf(stderr, "recomp: den groups: %d: %d dates of the second stage move on\n", season, moved);
}

/* The fixtures of the second stage on the last dates of a copy of the round table, as season_subgroups.c fixtures2. 1 when
 * the list was played. */
static int second_fixtures(uint32_t obj, const State *s, const Den2Rounds *r, int r1, int season)
{
    int dates = (int16_t)rd16(g_mem, obj + OBJ_DATES), year = year_of(obj);
    uint32_t tmpl = rd32(g_mem, obj + OBJ_TEMPLATE);
    if (!readable(tmpl) || r1 + r->rounds > dates) return 0;
    uint32_t copy = season_sizes_game_malloc((uint32_t)dates * DATE_SIZE);
    if (!copy) return 0;
    memcpy(g_mem + copy, g_mem + tmpl, (size_t)dates * DATE_SIZE);
    for (int d = 0; d < r1; d++)        /* no TV moves on the days of the groups (0x683e73..0x683ea6) */
        if (g_mem[copy + (uint32_t)d * DATE_SIZE + DATE_TYPE] == 3) g_mem[copy + (uint32_t)d * DATE_SIZE + DATE_TYPE] = 0;
    spring_dates(copy, r1, dates, year, season);
    uint32_t list = make_list(obj, s, r, r1, dates);
    if (rt_unwinding) return 0;
    if (!list) {
        season_sizes_game_free(copy);
        return 0;
    }
    wr32(g_mem, obj + OBJ_TEMPLATE, copy);
    wr32(g_mem, obj + OBJ_FIXED, list);
    list_on = 1;
    call_this(F_CREATE_FIXTURES, obj, 0, NULL);
    list_on = 0;
    wr32(g_mem, obj + OBJ_TEMPLATE, tmpl);
    if (rt_unwinding) return 0;
    season_sizes_game_free(copy);
    return rd32(g_mem, obj + OBJ_FIXED) != list;
}

static void make_second(uint32_t obj, const Den2Plan *p, State *s)
{
    int season = season_of(obj), place[DEN2_GROUPS_MAX] = {0}, section[TABLE_MAX], size[DEN2_GROUPS_MAX];
    uint32_t club[TABLE_MAX];
    sizes_of(s->group, s->n, size);
    if (season_po_order(obj, club, TABLE_MAX) != s->n || rt_unwinding) return;
    for (int k = 0; k < s->n; k++) {
        int i = index_of(s, club[k]);
        if (i < 0) return;
        section[i] = season_den2_section(p, place[s->group[i]]++);
    }
    int r1 = first_rounds(p, size), made;
    State now = *s;
    made = season_den2_second(p, s->group, section, s->n, &plan_rounds) > 0 &&
           second_fixtures(obj, &now, &plan_rounds, r1, season);
    if (rt_unwinding) return;
    if (made && p->stage == DEN2_CARRY_MUTUAL) carry(obj, s, section);
    int len = (int16_t)rd16(g_mem, obj + OBJ_MATCHES), count[2] = {0, 0};
    for (int i = 0; i < s->n; i++) {
        int r = season_po_row_of(obj, s->club[i]);
        uint32_t at = r >= 0 ? rd32(g_mem, row_at(obj, r) + ROW_POSITIONS) : 0;
        count[section[i]]++;
        if (readable(at))
            g_mem[at + (uint32_t)(len - 1)] = (uint8_t)(made ? MARK2 + 4 * section[i] + s->group[i] : MARK_END + s->group[i]);
    }
    Den2Plan q;
    if (!state_of(obj, &q, 1)) return;
    sort_table(obj);
    fprintf(stderr, "recomp: den groups: %d: second stage %s, %d and %d clubs, %d rounds, day %d of %d\n", season,
            made ? "made" : "FAULT: not made, the groups end the season", count[0], count[1], plan_rounds.rounds,
            (int16_t)rd16(g_mem, TODAY), (int16_t)rd16(g_mem, TODAY + 2u));
}

/* ---- The places and the ties ---- */

typedef struct {
    int n[DEN2_GROUPS_MAX];             /* the clubs of each group (of each section after the second stage) */
    uint32_t club[DEN2_GROUPS_MAX][TABLE_MAX];
    int west;                           /* the group of the west */
} Order;

/* The clubs in the order of their places. */
static int order_of(uint32_t obj, const State *s, Order *o)
{
    uint32_t club[TABLE_MAX];
    double at[DEN2_GROUPS_MAX] = {0};
    memset(o, 0, sizeof *o);
    if (season_po_order(obj, club, TABLE_MAX) != s->n || rt_unwinding) return 0;
    for (int k = 0; k < s->n; k++) {
        int i = index_of(s, club[k]);
        if (i < 0) return 0;
        int g = s->made2 && !s->ended ? s->section[i] : s->group[i];
        o->club[g][o->n[g]++] = club[k];
        at[g] += longitude(club[k]);
    }
    for (int g = 0; g < 2; g++)
        if (o->n[g]) at[g] /= o->n[g];
    o->west = at[1] < at[0];
    return 1;
}

/* The club of a group that takes promotion place k (from 0): the second teams that may not go up are left out. */
static uint32_t eligible(const Order *o, int g, int k, int season)
{
    for (int i = 0; i < o->n[g]; i++)
        if (!season_den_barred_first(o->club[g][i], season + 1) && k-- == 0) return o->club[g][i];
    return 0;
}

static uint32_t stage_at(uint32_t obj, int slot)
{
    if (slot > (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW)) return 0;
    uint32_t s = season_po_stage_at(obj, slot);
    return readable(s) ? s : 0;
}

/* The clubs of a tie (the first at home first), from the places. */
static int tie_clubs(const Den2Plan *p, const Order *o, int season, int relegation, uint32_t *club)
{
    for (int k = 0; k < 2; k++) {
        int side = relegation ? p->releg_first : p->promo_first;
        if (k) side = !side;
        int g = side == DEN2_WEST ? o->west : !o->west;
        if (relegation) {
            int i = o->n[g] - 1 - (p->size - p->releg_place);       /* the place from the bottom: a group can lack clubs */
            club[k] = i >= 0 ? o->club[g][i] : 0;
        } else {
            club[k] = eligible(o, g, p->promo_place - 1, season);
        }
    }
    return readable(club[0]) && readable(club[1]);
}

static int ties_of(const Den2Plan *p) { return (p->promo_place > 0) + (p->releg_place > 0); }

/* The statuses that the rows get, by the club's index in the state. */
typedef struct { const State *s; int want[TABLE_MAX]; } Wanted;

static void put_status(Wanted *w, uint32_t club, int status)
{
    int i = index_of(w->s, club);
    if (i >= 0) w->want[i] = status;
}

/* The statuses of a finished table: 5 for a group's winner and 0 for the other clubs that go up, 3 down, 0xff the rest
 * (a second team's 0xfc stays: season_den_second.c). forced: a tie that did not end goes by the points. A new status
 * goes to the league's handler (vtable +0x40: the club, the status, the stage +0x44, 0, 0), as 0x684cd0 calls it when it
 * settles a row (0x68514d..0x685159, 0x6851a9..0x6851b5, 0x685261..0x68526d, 0x68529d). */
static void apply(uint32_t obj, const Den2Plan *p, const State *s, const Order *o, int forced)
{
    Wanted w;
    int season = season_of(obj), groups = p->stage ? 1 : p->groups;
    int stage_end = p->stage && s->ended;       /* no second stage was made: the groups' places, shared */
    w.s = s;
    for (int i = 0; i < s->n; i++) w.want[i] = ST_NONE;
    if (stage_end) {
        int up = p->up, down = p->down;
        for (int k = 0; up > 0 && k < p->size; k++)
            for (int g = 0; g < p->groups && up > 0; g++, up--) {
                uint32_t c = eligible(o, g, k, season);
                if (c) put_status(&w, c, c == o->club[g][0] ? ST_TITLE : ST_UP);
            }
        for (int k = 0; down > 0 && k < p->size; k++)
            for (int g = 0; g < p->groups && down > 0; g++, down--)
                if (o->n[g] > k) put_status(&w, o->club[g][o->n[g] - 1 - k], ST_DOWN);
    } else {
        for (int g = 0; g < groups; g++) {
            int low = p->stage ? 1 : g;
            for (int k = 0; k < p->up; k++) {
                uint32_t c = eligible(o, g, k, season);
                if (c) put_status(&w, c, c == o->club[g][0] ? ST_TITLE : ST_UP);
            }
            for (int k = 0; k < p->down && k < o->n[low]; k++)
                put_status(&w, o->club[low][o->n[low] - 1 - k], ST_DOWN);
        }
    }
    for (int t = 0, slot = 0; t < TIES; t++) {
        if (!(t ? p->releg_place : p->promo_place)) continue;
        uint32_t stage = stage_at(obj, slot++), win = 0, lose = 0, club[2];
        if (!stage || !season_po_knockout_winners(stage, &win, &lose)) {
            if (!forced || !tie_clubs(p, o, season, t, club)) continue;
            int first = season_po_points(obj, club[0]) >= season_po_points(obj, club[1]);
            win = club[!first], lose = club[first];
        }
        if (t) put_status(&w, lose, ST_DOWN);
        else put_status(&w, win, ST_UP);
    }
    for (int i = 0; i < s->n && !rt_unwinding; i++) {
        int r = season_po_row_of(obj, s->club[i]);
        if (r < 0) continue;
        uint32_t row = row_at(obj, r);
        int now = g_mem[row + ROW_STATUS], want = w.want[i];
        if (now == want || (now == ST_BARRED && want == ST_NONE)) continue;
        g_mem[row + ROW_STATUS] = (uint8_t)want;
        if (forced || want == ST_NONE) continue;
        uint32_t a[5] = {s->club[i], (uint32_t)want, g_mem[obj + OBJ_STAGE], 0, 0};
        call_this(rd32(g_mem, rd32(g_mem, obj) + VT_HANDLER), obj, 5, a);
    }
}

/* One place of the season: the row's best and worst place (the size step, season_den_second.c) and the club's last place,
 * which 0x68aa30 gave by the row (+0x5f, 0x68aa66..0x68aa6d). */
static void put_place(uint32_t obj, uint32_t club, int place)
{
    int r = season_po_row_of(obj, club);
    if (r < 0) return;
    g_mem[row_at(obj, r) + ROW_BEST] = g_mem[row_at(obj, r) + ROW_WORST] = (uint8_t)place;
    if (rd32(g_mem, club + ST_CLUB_DIVISION) == rd32(g_mem, obj + OBJ_RECORD)) g_mem[club + CLUB_LAST_PLACE] = (uint8_t)place;
}

/* The same place of every group stands together, the promotion group above the relegation group. */
static void put_places(uint32_t obj, const Order *o, int sections)
{
    int place = 0;
    for (int g = 0; sections && g < 2; g++)
        for (int k = 0; k < o->n[g]; k++) put_place(obj, o->club[g][k], ++place);
    for (int k = 0; !sections && k < TABLE_MAX; k++)
        for (int g = 0; g < DEN2_GROUPS_MAX; g++)
            if (k < o->n[g]) put_place(obj, o->club[g][k], ++place);
}

int season_den2_row_of_place(uint32_t league, int n, int i)
{
    if (!season_den2_live(league)) return i;
    for (int r = 0; r < n; r++)
        if (g_mem[row_at(league, r) + ROW_BEST] == i + 1 && g_mem[row_at(league, r) + ROW_WORST] == i + 1) return r;
    return i;
}

void season_den2_update(uint32_t obj)
{
    Den2Plan p;
    if (!is_second(obj)) return;
    State *s = state_of(obj, &p, 0);
    if (!s) return;
    if (rd32(g_mem, obj + OBJ_ORDER) != order_fn()) wr32(g_mem, obj + OBJ_ORDER, order_fn());
    for (int i = 0; i < s->n; i++)
        if (index_of(s, rd32(g_mem, row_at(obj, i))) < 0) {     /* a table that changed (a load) */
            state_of(obj, &p, 1);
            return;
        }
    if (p.stage && !s->made2) {
        if (all_played(obj, &p, s)) make_second(obj, &p, s);
        return;
    }
    if (!finished(obj, &p, s) || (s->applied && rd32(g_mem, obj + OBJ_CLOSED))) return;
    Order o;
    if (!order_of(obj, s, &o)) return;
    int season = season_of(obj), slot = (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) + 1, made = 0;
    for (int t = 0; t < TIES && !rt_unwinding; t++) {
        uint32_t club[2];
        if (!(t ? p.releg_place : p.promo_place)) continue;
        if (made++ < slot) continue;            /* made on an earlier day (or before a load) */
        if (!tie_clubs(&p, &o, season, t, club) ||
            !season_po_knockout_make(obj, made - 1, club, 2, 2, 2, SEASON_PO_NAME_PLAYOFF)) {
            if (rt_unwinding) return;
            /* No club for a tie: the season ends without it (the slots behind it would move, so no other tie is made). */
            wr32(g_mem, obj + OBJ_STAGE_COUNT, rd32(g_mem, obj + OBJ_STAGE_NOW) + 1u);
            fprintf(stderr, "recomp: den groups: %d: tie %d not made\n", season, t);
            break;
        }
        fprintf(stderr, "recomp: den groups: %d: %s tie: %.40s at home first, %.40s, day %d of %d\n", season,
                t ? "relegation" : "promotion", club_name(club[0]), club_name(club[1]), (int16_t)rd16(g_mem, TODAY),
                (int16_t)rd16(g_mem, TODAY + 2u));
    }
    if (rt_unwinding) return;
    apply(obj, &p, s, &o, 0);
    s->applied = 1;
}

void season_den2_final_places(uint32_t obj)
{
    Den2Plan p;
    if (!is_second(obj)) return;
    State *s = state_of(obj, &p, 0);
    Order o;
    if (!s || !finished(obj, &p, s) || !order_of(obj, s, &o)) return;
    int late = 0, slot = 0;
    for (int t = 0; t < TIES; t++) {
        uint32_t win, lose, stage;
        if (!(t ? p.releg_place : p.promo_place)) continue;
        stage = stage_at(obj, slot++);
        late |= !stage || !season_po_knockout_winners(stage, &win, &lose);
    }
    apply(obj, &p, s, &o, late);
    put_places(obj, &o, s->made2 && !s->ended);
}

/* ---- The rules of an edition ---- */

void season_den2_rules(uint32_t obj)
{
    Den2Plan p;
    if (!is_second(obj) || !season_den2_sized()) return;
    int season = season_of(obj);
    const SeasonRule *r = season >= 0 ? season_rules_row_of(FILE_SECOND, season) : NULL;
    int groups = plan_of(obj, &p);
    if (groups) {
        g_mem[obj + OBJ_UP] = (uint8_t)season_den2_up(&p);
        g_mem[obj + OBJ_DOWN] = (uint8_t)season_den2_down(&p);
        g_mem[obj + OBJ_UP_PLAYOFF] = g_mem[obj + OBJ_DOWN_PLAYOFF] = 0;
    } else if (r && r->down >= 0 && r->down <= 30) {
        g_mem[obj + OBJ_DOWN] = (uint8_t)r->down;     /* no size division below, so sizes_rules keeps the class's 4 */
    }
    /* set_up_rules in the middle of a season (the new_game pass of season_sizes.c): the stages of this edition stay. */
    if ((int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) >= 0 && rows_of(obj))
        for (int i = 0; i < rows_of(obj); i++)
            if ((int8_t)g_mem[row_at(obj, i) + ROW_PLAYED] > 0) return;
    if (!groups || !ties_of(&p)) {
        if ((int32_t)rd32(g_mem, obj + OBJ_STAGE_COUNT) > 0) {
            wr32(g_mem, obj + OBJ_STAGE_COUNT, 0);
            wr32(g_mem, obj + OBJ_STAGE_NOW, 0xffffffffu);
        }
    } else {
        /* A new array each edition: a load sizes it from the saved count (0x688e4b). */
        uint32_t arr = season_sizes_game_malloc(4u * TIES);
        if (!arr) return;
        memset(g_mem + arr, 0, 4u * TIES);
        wr32(g_mem, obj + OBJ_STAGES, arr);
        wr32(g_mem, obj + OBJ_STAGE_COUNT, (uint32_t)ties_of(&p));
        wr32(g_mem, obj + OBJ_STAGE_NOW, 0xffffffffu);
    }
    if (!groups) return;
    char form[40];
    season_shape_structure(obj, season, "groups");
    if (p.promo_place) season_shape_ladder(obj, season, 2);
    if (p.releg_place) season_shape_playout(obj, season, 2);
    if (ties_of(&p)) season_shape_form(obj, season, season_den2_text(&p, form, sizeof form));
}

int season_den2_holds(uint32_t obj)
{
    Den2Plan p;
    if (!is_second(obj)) return 0;
    const State *s = state_of(obj, &p, 0);
    return s && ties_of(&p) && finished(obj, &p, s);
}

int season_den2_unfinished(uint32_t obj)
{
    Den2Plan p;
    if (!season_den2_holds(obj) || !plan_of(obj, &p)) return 0;
    int made = (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) + 1, count = (int32_t)rd32(g_mem, obj + OBJ_STAGE_COUNT);
    if (made < count) return 1;
    for (int slot = 0; slot < made; slot++) {
        uint32_t win, lose, stage = stage_at(obj, slot);
        if (stage && !season_po_knockout_winners(stage, &win, &lose)) return 1;
    }
    return 0;
}

int season_den2_just_down(uint32_t club, uint32_t division)
{
    return season_den2_sized() && division == st_comp_of(KEY_LOWER) && st_nation_is(club, KEY_DENMARK);
}
