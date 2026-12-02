/* The play-off group and the stage final (0.7.4 slice 4). See season_po_shapes.h. */
#include "win.h"
#include "season_change.h"
#include "season_po_plan.h"
#include "season_po_shapes.h"
#include "season_playoffs.h"
#include "season_arg_cal.h"
#include "season_sizes.h"
#include "season_template.h"

#include <stdio.h>
#include <string.h>

#define F_NEW 0x00944cf1u               /* operator new, cdecl (size) */
#define F_LEAGUE_STAGE 0x0068b100u      /* League_Stage::League_Stage, thiscall, 22 arguments */
#define F_CUP_STAGE 0x00522e00u         /* Cup_Stage::Cup_Stage, thiscall, 15 arguments */
#define F_SET_UP_ROUND 0x0051c800u      /* Cup::set_up_round, thiscall (round) */
#define F_ADD_RESULT 0x00685d30u        /* League::add_result, thiscall (match, update_stats) */
#define F_SORT_TABLE 0x006827d0u        /* League::sort_table, thiscall (rows or 0) */

#define GAME_DATE 0x00ae2c90u           /* s16 day of the year (0 = 1 January), +2 s16 year */
#define ENTRIES 0x00b63d60u             /* the league table entries, 35 x 0x48 */
#define ENTRY_SIZE 0x48u
#define ENTRY_COUNT 35
#define ENTRY_UPDATE_DAY 0x15u
#define COMPS_MAX 256

#define COMP_RECORD 4u
#define COMP_STAGES 0xcu
#define COMP_STAGE_LAST 0x30u           /* s32: the last stage made, -1 for none */
#define COMP_CLUBS 0x3eu                /* s16 */
#define COMP_YEAR 0x40u                 /* s16 */
#define STAGE_TYPE 0x43u                /* 1 Cup_Stage, 2 League_Stage */
#define COMP_DATES 0xa9u                /* s16: the dates of the template */
#define COMP_TABLE 0xb1u
#define CUP_ENTRIES 0xa7u               /* Cup_Stage: entries of 6 bytes, +0 the club, +4 the seed, +5 the result */
#define CUP_COMPLETE 0xb1u              /* Cup::check_complete 0x521e00 */
#define COMP_TEMPLATE 0xbau             /* the date template: records of 0x41 bytes */
#define ROW_SIZE 0x3bu
#define ROW_POSITION 4u                 /* the place of the row in a stage's table */
#define ROW_POINTS 0x19u                /* s16: points of the overall table (comparator 0x683466) */
#define ROW_HOME_POINTS 0x27u           /* s16: points of the home table; League::add_result writes +0x19 = +0x35 + +0x27
                                         * after each result (0x6864a9..0x6864b1) */
#define MATCH_STAGE 0x42u               /* s8: the stage of a match, 0xff the league */
#define CLUB_DIVISION 0x57u
#define CLUB_LAST_PLACE 0x5fu           /* s8: stored by 0x68aa30 at 0x68aa6d */
#define DATE_SIZE 0x41u
#define ROUND_SIZE 0x68u
#define TABLE_MAX 64

#define CODE_SF 130
#define CODE_FINAL 150
#define VENUE_HOME 0
#define LEG_GAP SEASON_PO_LEG_GAP
#define GROUP_FIRST 2                   /* the first group round at least this many days after today */
#define WEEK 7

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t call_cdecl(uint32_t fn, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static int row_count(uint32_t league)
{
    int n = readable(league) ? (int16_t)rd16(g_mem, league + COMP_CLUBS) : 0;
    return readable(league) && readable(rd32(g_mem, league + COMP_TABLE)) && n > 0 && n <= TABLE_MAX ? n : 0;
}

static uint32_t row_at(uint32_t league, int i) { return rd32(g_mem, league + COMP_TABLE) + (uint32_t)i * ROW_SIZE; }

int season_po_row_of(uint32_t league, uint32_t club)
{
    int n = row_count(league);
    for (int i = 0; club && i < n; i++)
        if (rd32(g_mem, row_at(league, i)) == club) return i;
    return -1;
}

int season_po_points(uint32_t league, uint32_t club)
{
    int at = season_po_row_of(league, club);
    return at < 0 ? 0 : (int16_t)rd16(g_mem, row_at(league, at) + ROW_POINTS);
}

uint32_t season_po_stage_at(uint32_t league, int index)
{
    if (!readable(league)) return 0;
    uint32_t stages = rd32(g_mem, league + COMP_STAGES);
    if (!readable(stages) || index < 0 || index > (int32_t)rd32(g_mem, league + COMP_STAGE_LAST)) return 0;
    uint32_t s = rd32(g_mem, stages + 4u * (uint32_t)index);
    return readable(s) ? s : 0;
}

int season_po_stage_done(uint32_t stage)
{
    if (!readable(stage)) return 0;
    uint32_t a[2] = {0, 1};
    uint32_t r = call_this(rd32(g_mem, rd32(g_mem, stage) + 0x10), stage, 2, a);
    return !rt_unwinding && (r & 0xff);
}

int season_po_days_to_change(uint32_t league)
{
    uint32_t buf[COMPS_MAX];
    for (int e = 0; e < ENTRY_COUNT; e++) {
        int n = season_change_entry_comps(e, buf, COMPS_MAX);
        for (int i = 0; i < n; i++) {
            if (buf[i] != league) continue;
            int upd = (int16_t)rd16(g_mem, ENTRIES + (uint32_t)e * ENTRY_SIZE + ENTRY_UPDATE_DAY);
            int today = (int16_t)rd16(g_mem, GAME_DATE), y = (int16_t)rd16(g_mem, GAME_DATE + 2);
            upd = season_arg_cal_change_day(league, upd);      /* 0.7.4 slice 22b */
            if (upd < 0) return -1;
            int left = upd - today;
            if (left < 0) left += season_template_year_days(y);
            return left;
        }
    }
    return -1;
}

/* ---- The play-off group ---- */

/* The date template of a group: `rounds` copies of the league's last date record, weekly from the first day at least
 * GROUP_FIRST days away with that record's weekday. The records hold their day of the year (+0) and the year offset
 * from the stage's year (+2), as league_round_set_date 0x68a160 writes them. */
static uint32_t group_dates(uint32_t league, int rounds, int venue, int *days)
{
    uint32_t old = rd32(g_mem, league + COMP_TEMPLATE);
    int have = (int16_t)rd16(g_mem, league + COMP_DATES), base = (int16_t)rd16(g_mem, league + COMP_YEAR);
    if (!readable(old) || have < 1 || have > SEASON_TEMPLATE_MAX || rounds < 1) return 0;
    uint32_t last = old + (uint32_t)(have - 1) * DATE_SIZE;
    int ly = base + (int16_t)rd16(g_mem, last + 2), ld = (int16_t)rd16(g_mem, last);
    if (ld < 0 || ld >= season_template_year_days(ly)) return 0;
    int want = season_template_weekday(ly, ld);
    int today = (int16_t)rd16(g_mem, GAME_DATE), ty = (int16_t)rd16(g_mem, GAME_DATE + 2);
    /* Days from 1 January of the stage's year (base). */
    int now = season_template_day(base, ty - base, today), first = now + GROUP_FIRST;
    for (int k = 0; k < WEEK; k++) {
        int y, d;
        season_template_split(base, first, &y, &d);
        if (season_template_weekday(base + y, d) == want) break;
        first++;
    }
    uint32_t tmpl = season_sizes_game_malloc((uint32_t)rounds * DATE_SIZE);
    if (!tmpl) return 0;
    for (int r = 0; r < rounds; r++) {
        uint32_t t = tmpl + (uint32_t)r * DATE_SIZE;
        int y, d;
        memcpy(g_mem + t, g_mem + last, DATE_SIZE);
        season_template_split(base, first + WEEK * r, &y, &d);
        wr16(g_mem, t, (uint16_t)d);
        wr16(g_mem, t + 2, (uint16_t)y);
        /* The venue flags of the round (+0x3d): League::create_fixtures 0x6835c0 passes them to
         * Stadium::set_fixture_venue 0x85c260 for each fixture (0x6839e7..0x6839f3). A group at the clubs' grounds
         * keeps the flags of the league's last date (copied above, as before 0.7.4 slice 12b); a neutral group gets 4
         * (0x85c389: outside England to 0x85c5a7, then the nation's stadium at 0x85c727 or a free venue of the
         * nation from Stadium::find_available_venue 0x85c800 at 0x85c76b). */
        if (venue != SEASON_PO_VENUE_HOME) wr32(g_mem, t + 0x3d, (uint32_t)venue);
    }
    *days = first + WEEK * (rounds - 1) - now;
    return tmpl;
}

uint32_t season_po_group_make(uint32_t league, int index, const uint32_t *club, int n, const int *start, int *days)
{
    return season_po_group_make_at(league, index, club, n, start, 2, SEASON_PO_VENUE_HOME, days);
}

uint32_t season_po_group_make_at(uint32_t league, int index, const uint32_t *club, int n, const int *start,
                                 int meetings, int venue, int *days)
{
    int rounds = season_po_group_rounds(n, meetings);
    *days = -1;
    if (!readable(league) || n < 2 || n > SEASON_PO_GROUP_MAX || !rounds || meetings < 1 || meetings > 2) return 0;
    uint32_t tmpl = group_dates(league, rounds, venue, days);
    uint32_t list = tmpl ? season_sizes_game_malloc(4u * (uint32_t)n) : 0, places = list ? season_sizes_game_malloc(4) : 0;
    uint32_t sz[1] = {0xee};
    uint32_t stage = places ? call_cdecl(F_NEW, 1, sz) : 0;
    if (rt_unwinding) return 0;
    if (readable(stage)) {
        for (int k = 0; k < n; k++) wr32(g_mem, list + 4u * (uint32_t)k, club[k]);
        g_mem[places] = 1;          /* one place at the top of the group, as 0x420259 */
        /* As BelSecond::create_playoff_group 0x4203d4..0x420414: the meetings (two there; one meeting: the rounds of a
         * single round robin in order, league_next_schedule_round 0x68a030 with fewer than 2 meetings), the template
         * and its rounds, the parent's points and tie-break codes (+0xc2..+0xc5), the play-off name, flags 0x22, the
         * matches -1 (League::check_complete counts (n - 1) x meetings, 0x689b1d..0x689b36). */
        uint32_t a[22] = {league, (uint32_t)n, list, (uint32_t)meetings, rd32(g_mem, league + COMP_RECORD), tmpl, (uint32_t)rounds,
                          g_mem[league + 0xc2u], g_mem[league + 0xc3u], g_mem[league + 0xc4u], league + 0xc5u, places,
                          (uint32_t)(int16_t)rd16(g_mem, league + COMP_YEAR), (uint32_t)index, SEASON_PO_NAME_PLAYOFF,
                          0x14, 1, 0, 0x22, 0xffffffffu, 0, 2};
        stage = call_this(F_LEAGUE_STAGE, stage, 22, a);
    }
    season_sizes_game_free(tmpl);
    season_sizes_game_free(places);
    season_sizes_game_free(list);
    if (rt_unwinding || !readable(stage)) return 0;
    /* The start points go into the home table's points too: League::add_result makes the overall points the sum of
     * the home and away points after each result (0x6864a9..0x6864b1), so points in +0x19 alone are lost at the first
     * match. */
    for (int k = 0; start && k < n; k++) {
        int at = season_po_row_of(stage, club[k]);
        if (at < 0 || !start[k]) continue;
        uint32_t row = row_at(stage, at);
        wr16(g_mem, row + ROW_HOME_POINTS, (uint16_t)((int16_t)rd16(g_mem, row + ROW_HOME_POINTS) + start[k]));
        wr16(g_mem, row + ROW_POINTS, (uint16_t)((int16_t)rd16(g_mem, row + ROW_POINTS) + start[k]));
    }
    uint32_t z[1] = {0};
    call_this(F_SORT_TABLE, stage, 1, z);
    if (rt_unwinding) return 0;
    wr32(g_mem, rd32(g_mem, league + COMP_STAGES) + 4u * (uint32_t)index, stage);
    wr32(g_mem, league + COMP_STAGE_LAST, (uint32_t)index);      /* only now: the save reads stages[0..+0x30] */
    return stage;
}

int season_po_order(uint32_t stage, uint32_t *club, int max)
{
    int n = row_count(stage);
    if (!n || n > max) return 0;
    uint32_t z[1] = {0};
    call_this(F_SORT_TABLE, stage, 1, z);
    if (rt_unwinding) return 0;
    int pos[TABLE_MAX];
    for (int i = 0; i < n; i++) {
        uint32_t c = rd32(g_mem, row_at(stage, i));
        int v = g_mem[row_at(stage, i) + ROW_POSITION], j = i;
        for (; j > 0 && pos[j - 1] > v; j--) club[j] = club[j - 1], pos[j] = pos[j - 1];
        club[j] = c;
        pos[j] = v;
    }
    return n;
}

/* ---- The stage table ---- */

uint32_t season_po_table_make(uint32_t league, int index, int name, int matches)
{
    int n = row_count(league);
    uint32_t list = n ? season_sizes_game_malloc(4u * (uint32_t)n) : 0, places = list ? season_sizes_game_malloc(4) : 0;
    if (!places) {
        season_sizes_game_free(list);
        return 0;
    }
    for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, rd32(g_mem, row_at(league, i)));
    g_mem[places] = 1;
    uint32_t sz[1] = {0xee};
    uint32_t stage = call_cdecl(F_NEW, 1, sz);
    if (!rt_unwinding && readable(stage)) {
        /* As JapJ1::create_half_season_stage 0x663d2e..0x663d77: no dates, the parent's points and tie-break codes,
         * one place at the top ({1, 0, 0, 0}, 0x663c3f..0x663c56; its codes reach the parent's handler, where the
         * caller drops them), flags 8 (no champion status: bit 0x1 of the rule flags, 0x684dc0). */
        uint32_t a[22] = {league, (uint32_t)n, list, 1, rd32(g_mem, league + COMP_RECORD), 0, 0, g_mem[league + 0xc2u],
                          g_mem[league + 0xc3u], g_mem[league + 0xc4u], league + 0xc5u, places,
                          (uint32_t)(int16_t)rd16(g_mem, league + COMP_YEAR), (uint32_t)index, (uint32_t)name, 0, 1, 0,
                          8, (uint32_t)matches, 0, 2};
        stage = call_this(F_LEAGUE_STAGE, stage, 22, a);
    }
    season_sizes_game_free(places);
    season_sizes_game_free(list);
    if (rt_unwinding || !readable(stage)) return 0;
    wr32(g_mem, rd32(g_mem, league + COMP_STAGES) + 4u * (uint32_t)index, stage);
    wr32(g_mem, league + COMP_STAGE_LAST, (uint32_t)index);
    return stage;
}

void season_po_table_add(uint32_t league, uint32_t match, int index)
{
    uint32_t s = season_po_stage_at(league, index);
    if (!s || !readable(match)) return;
    uint8_t at = g_mem[match + MATCH_STAGE];
    g_mem[match + MATCH_STAGE] = (uint8_t)index;
    uint32_t a[2] = {match, 0};
    call_this(F_ADD_RESULT, league, 2, a);
    g_mem[match + MATCH_STAGE] = at;
    if (rt_unwinding) return;
    uint32_t z[1] = {0};
    call_this(F_SORT_TABLE, s, 1, z);
}

/* ---- The knockout ---- */

uint32_t season_po_knockout_make(uint32_t league, int index, const uint32_t *club, int n, int semi_legs,
                                 int final_legs, int name)
{
    return season_po_knockout_make_at(league, index, club, n, semi_legs, final_legs, name, VENUE_HOME);
}

uint32_t season_po_knockout_make_at(uint32_t league, int index, const uint32_t *club, int n, int semi_legs,
                                    int final_legs, int name, int final_venue)
{
    return season_po_knockout_make_level(league, index, club, n, semi_legs, final_legs, name, final_venue,
                                         SEASON_PO_LEVEL_PENALTIES);
}

#define COMP_OBJECTS 0x00adadfcu        /* the competition objects by record id, [0xadadf8] of them */
#define COMP_SLOTS 0x00adadf8u
#define FLAG_HOME_THROUGH 0x800u
#define CUP_ROUNDS 0xa3u
#define CUP_ROUND_COUNT 0x3cu

int season_po_tie_result(uint32_t f)
{
    if (cpu.eax != 4 || !readable(f)) return 0;
    uint32_t rec = rd32(g_mem, f + 0x14), objects = rd32(g_mem, COMP_OBJECTS);
    if (!readable(rec) || !readable(objects)) return 0;
    int32_t id = (int32_t)rd32(g_mem, rec), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t league = id >= 0 && id < slots ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
    /* Only a league of the size engine (a season game): no class round has 0x800 in +0x11 with nothing in +0x0f. */
    if (!season_sizes_on() || !readable(league)) return 0;
    uint32_t stage = season_po_stage_at(league, (int8_t)g_mem[f + MATCH_STAGE]);
    if (!stage || g_mem[stage + STAGE_TYPE] != 1) return 0;
    int round = (int16_t)rd16(g_mem, f + 0x34), nr = (int16_t)rd16(g_mem, stage + CUP_ROUND_COUNT);
    uint32_t rt = rd32(g_mem, stage + CUP_ROUNDS);
    if (round < 0 || round >= nr || nr > 2 || !readable(rt)) return 0;
    rt += (uint32_t)round * ROUND_SIZE;
    if (g_mem[rt + 0x21] != 2 || rd16(g_mem, rt + 0x11) != FLAG_HOME_THROUGH || rd16(g_mem, rt + 0x0f)) return 0;
    g_mem[f + 0x3d] = 8;
    cpu.eax = 1;
    fprintf(stderr, "recomp: po shapes: %d: level on away goals, the home side of the second leg goes through\n",
            (int16_t)rd16(g_mem, league + COMP_YEAR));
    return 1;
}

uint32_t season_po_knockout_make_level(uint32_t league, int index, const uint32_t *club, int n, int semi_legs,
                                       int final_legs, int name, int final_venue, int level)
{
    if (!readable(league) || (n != 2 && n != 4)) return 0;
    int rounds = n == 4 ? 2 : 1;
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, league + COMP_YEAR);
    uint32_t table = season_sizes_game_malloc(ROUND_SIZE * (uint32_t)rounds);
    if (!table) return 0;
    memset(g_mem + table, 0, ROUND_SIZE * (size_t)rounds);
    for (int r = 0; r < rounds; r++) {
        uint32_t t = table + ROUND_SIZE * (uint32_t)r;
        int last = r == rounds - 1, teams = n >> r, legs = last ? final_legs : semi_legs;
        wr16(g_mem, t + 7, (uint16_t)(last ? CODE_FINAL : CODE_SF));
        wr16(g_mem, t + 9, (uint16_t)r);
        wr16(g_mem, t + 0xb, 0);                    /* no home rule: the tree order (0x51e8b2) */
        /* The fixed bracket (0x200). One match: extra time and penalties on the day (3). Two legs: both in the
         * second leg (+0xf 3, OR'd in after the first leg, 0x51a6b3); SEASON_PO_LEVEL_AWAY_OFF adds the bit 0x4 there (no
         * away goals, read at 0x51f751). */
        int home = legs != 2 && level == SEASON_PO_LEVEL_HOME, away = legs == 2 && level == SEASON_PO_LEVEL_AWAY_HOST;
        wr16(g_mem, t + 0xd, (uint16_t)(0x200 | (legs == 2 ? 0 : home ? FLAG_HOME_THROUGH : 3)));
        wr16(g_mem, t + 0xf, (uint16_t)(legs == 2 && !away ? (level == SEASON_PO_LEVEL_AWAY_OFF ? 7 : 3) : 0));
        if (away) wr16(g_mem, t + 0x11, FLAG_HOME_THROUGH);
        g_mem[t + 0x17] = 6;
        wr16(g_mem, t + 0x18, (uint16_t)teams);
        wr16(g_mem, t + 0x1a, (uint16_t)(teams / 2));
        wr16(g_mem, t + 0x1c, (uint16_t)(r == 0 ? n : 0));
        wr16(g_mem, t + 0x1e, 0);
        g_mem[t + 0x21] = (uint8_t)(legs == 2 ? 2 : 1);
        g_mem[t + 0x22] = legs == 2 ? LEG_GAP : 0;
        /* The draw tomorrow, the matches on day 4; the final drawn the day after the semi-finals' last match, its
         * first match 3 days later (season_po_plan.c; second leg LEG_GAP days later). Before 0.7.4 slice 12b the final
         * was drawn on day 5 and played on day 8 also after two-leg semi-finals, whose second leg is on day 8. The
         * venue of the round (+0x13, passed to Stadium::set_fixture_venue 0x85c260 at 0x51ceb9..0x51cec9): the
         * final's may be neutral (4, as EngFirst's final 0x572b49..0x572b5b). */
        int draw, play;
        season_po_knockout_round_days(n, semi_legs, final_legs, r, &draw, &play);
        season_playoffs_round_dates(table, r, draw, play, 1, (uint32_t)(last ? final_venue : VENUE_HOME), year);
        if (rt_unwinding) return 0;
    }
    uint32_t list = season_sizes_game_malloc(4u * (uint32_t)n), seeds = season_sizes_game_malloc((uint32_t)n);
    uint32_t sz[1] = {0xb2};
    uint32_t stage = list && seeds ? call_cdecl(F_NEW, 1, sz) : 0;
    if (!rt_unwinding && readable(stage)) {
        for (int i = 0; i < n; i++) {
            wr32(g_mem, list + 4u * (uint32_t)i, club[i]);
            g_mem[seeds + (uint32_t)i] = (uint8_t)(i + 1);
        }
        /* As season_arg_stages.c make_cup: tree mode 1, the play-off flags 0x14. */
        uint32_t a[15] = {league, (uint32_t)n, list, (uint32_t)rounds, rd32(g_mem, league + COMP_RECORD), table, year,
                          (uint32_t)index, 1, (uint32_t)name, 0x14, 1, 0, 0, seeds};
        call_this(F_CUP_STAGE, stage, 15, a);
    }
    season_sizes_game_free(list);
    season_sizes_game_free(seeds);
    season_sizes_game_free(table);
    if (rt_unwinding || !readable(stage)) return 0;
    wr32(g_mem, rd32(g_mem, league + COMP_STAGES) + 4u * (uint32_t)index, stage);
    uint32_t r0[1] = {0};
    call_this(F_SET_UP_ROUND, stage, 1, r0);
    if (rt_unwinding) return 0;
    wr32(g_mem, league + COMP_STAGE_LAST, (uint32_t)index);   /* only now: the save reads stages[0..+0x30] */
    return stage;
}

uint32_t season_po_knockout_make_rules(uint32_t league, int index, const uint32_t *club, int n, int semi_legs,
                                       int final_legs, int name, int final_venue, int away_off)
{
    return season_po_knockout_make_level(league, index, club, n, semi_legs, final_legs, name, final_venue,
                                         away_off ? SEASON_PO_LEVEL_AWAY_OFF : SEASON_PO_LEVEL_PENALTIES);
}

int season_po_knockout_winners(uint32_t stage, uint32_t *win, uint32_t *second)
{
    *win = *second = 0;
    if (!readable(stage) || g_mem[stage + STAGE_TYPE] != 1 || !g_mem[stage + CUP_COMPLETE]) return 0;
    uint32_t e = rd32(g_mem, stage + CUP_ENTRIES);
    int n = (int16_t)rd16(g_mem, stage + COMP_CLUBS);
    for (int i = 0; readable(e) && i < n && i < TABLE_MAX; i++) {
        uint8_t res = g_mem[e + 6u * (uint32_t)i + 5];
        if (res == 1) *win = rd32(g_mem, e + 6u * (uint32_t)i);
        if (res == 2) *second = rd32(g_mem, e + 6u * (uint32_t)i);
    }
    return readable(*win) && readable(*second);
}

/* ---- Honours and places ---- */

int season_po_rows_swap(uint32_t league, uint32_t win, uint32_t second, uint32_t *saved, int max)
{
    int n = row_count(league);
    if (n < 2 || n > max || !readable(win) || !readable(second)) return 0;
    for (int i = 0; i < n; i++) saved[i] = rd32(g_mem, row_at(league, i));
    for (int k = 0; k < 2; k++) {
        uint32_t want = k ? second : win;
        for (int i = k; i < n; i++)
            if (rd32(g_mem, row_at(league, i)) == want) {
                uint32_t there = rd32(g_mem, row_at(league, k));
                wr32(g_mem, row_at(league, k), want);
                wr32(g_mem, row_at(league, i), there);
                break;
            }
    }
    return n;
}

void season_po_rows_restore(uint32_t league, const uint32_t *saved, int n)
{
    if (row_count(league) != n) return;
    for (int i = 0; i < n; i++) wr32(g_mem, row_at(league, i), saved[i]);
}

void season_po_final_places(uint32_t league, uint32_t win, uint32_t second)
{
    int n = row_count(league);
    uint32_t club[TABLE_MAX], rec = rd32(g_mem, league + COMP_RECORD);
    int k = 0;
    if (!readable(win) || !readable(second)) return;
    club[k++] = win;
    club[k++] = second;
    /* The rows are in table order (0x68aa30 gives row i the place i + 1). */
    for (int i = 0; i < n; i++) {
        uint32_t c = rd32(g_mem, row_at(league, i));
        if (c != win && c != second && readable(c) && rd32(g_mem, c + CLUB_DIVISION) == rec) club[k++] = c;
    }
    for (int i = 0; i < k; i++)
        if (rd32(g_mem, club[i] + CLUB_DIVISION) == rec) g_mem[club[i] + CLUB_LAST_PLACE] = (uint8_t)(i + 1);
}
