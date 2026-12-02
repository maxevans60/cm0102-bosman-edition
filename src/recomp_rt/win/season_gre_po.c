/* The Greek play-offs and play-outs (0.7.4 slice 14, issues 156 and 175; items P27, P50 to P52, S07 and S08). The real
 * forms, the start points and the sources: docs/research/2026-12-02-greece-croatia.md.
 *
 * The game. GrePrm (vtable 0x96b568) and GreSecond (vtable 0x96b61c) are plain leagues: advance_stage +0x28 is the
 * empty function 0x5a8f60 and the result handler +0x44 the base League's 0x686940 (both read from the vtables). Their
 * start_new_season (0x5eaf50 at 0x5eafa1..0x5eafc3, 0x5ebe90 at 0x5ebecc..0x5ebef1) free the stage array +0xc, set
 * the stage count +0x2c 0 and the last stage +0x30 -1, then call set_up_rules, where season_gre_po_rules gives a season
 * with a form its stage count. The second group of the second tier is a second GreSecond object (season_divisions.c);
 * the joint stages of the two groups sit in the National B Division's object, which is the North (row 0).
 *
 * How. League::update_for_date 0x6847c0 calls advance_stage on each day that the table and every stage up to +0x30 are
 * complete while +0x30 < +0x2c - 1 (0x6849aa..0x6849e3). Each call builds the next phase with the builders of slice 4
 * (season_po_shapes.h), waits for another table, or settles: the settle writes the statuses of the tables (0 up, 3
 * down, 0xff the rest; the chain league_promote_and_relegate 0x689c80 moves the rows of status 0 and 5 up and 3 down),
 * and takes the count down so that the season closes.
 *
 * The European group keeps its stage to the season change: League::record_final_positions 0x68aa30 stores each club's
 * place in club +0x5f (0x68aa6d), which the European places read (season_europe_po.c), and
 * season_gre_po_final_places gives the four clubs the places 2 to 5 in the order of the group. How many places
 * Greece has stays the access list's.
 *
 * Time. The entry's update day is day 170. The tables end on about day 119, so a group of 4 (6 weekly rounds) ends
 * before it. The second stages of 2013/14 (14 rounds and a tie) and 2014/15 (10 rounds) do not: the groups' dates
 * before season_gre_po_cut take the rounds (season_sizes_schedule plans midweek dates and an earlier start), as the real
 * seasons played their second stage from March or April. The entry waits for a form as for a play-off
 * (season_playoffs_hold, at most its WAIT_DAYS).
 *
 * Save and load. The stages, +0x2c, +0x30 and the places are in the League save 0x6891c0 and load 0x687b10, the start
 * points in the stages' rows. The form is read from the row. A load of an earlier build's game in such a season has
 * another +0x2c and plays the places of that build.
 *
 * Only a season game with changing rules on. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_comps.h"
#include "season_divisions.h"
#include "season_gre_po.h"
#include "season_gre_po_plan.h"
#include "season_league.h"
#include "season_names.h"
#include "season_playoffs.h"
#include "season_po_plan.h"
#include "season_po_shapes.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_split.h"
#include "season_template.h"

#include <stdio.h>
#include <string.h>

#define VT_GRE_PRM 0x0096b568u
#define VT_GRE_SECOND 0x0096b61cu
#define KEY_FIRST 0x009cf86cu           /* the record id of the National A Division (season_gre_second.c) */
#define KEY_SECOND 0x009cf870u          /* the record id of the National B Division (0x5ebd54) */
#define ENTRY_UPDATE 0x00b64285u        /* s16: the update day of the Greek entry (18: 0xb63d60 + 18 x 0x48 + 0x15) */

#define COMP_RECORD 4u
#define COMP_STAGES 0xcu
#define COMP_ABOVE 0x1cu                /* s32: the competition id of the league above */
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_LAST 0x30u
#define COMP_CLUBS 0x3eu                /* s16 */
#define COMP_YEAR 0x40u                 /* s16 */
#define COMP_TABLE 0xb1u
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define COMP_SLOTS 0x00adadf8u
#define COMP_OBJECTS 0x00adadfcu
#define GAME_DATE 0x00ae2c90u           /* s16 day of the year (0 = 1 January), +2 s16 year */
#define CLUB_DIVISION 0x57u
#define CLUB_LAST_PLACE 0x5fu
#define ROW_SIZE 0x3bu
#define ROW_STATUS 0x37u
#define ST_UP 0
#define ST_DOWN 3
#define ST_CHAMPION 5
#define ST_NONE 0xff                    /* what the chain leaves on a moved row (0x689df4) */

#define TABLE_MAX 64
#define SLOTS 4                         /* the most stages of a form and one */
#define ENTRY_COMPS 256
#define MARGIN 2

extern const SeasonCompDef season_div_gre_group;    /* season_divisions.c: the second group of the second tier */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int on(void) { return season_game_changes() && season_changing_rules() && season_sizes_on() && season_rules_count(); }

static int year_of(uint32_t obj) { return (int16_t)rd16(g_mem, obj + COMP_YEAR); }
static const char *name(uint32_t club) { return readable(club) ? win_str(club + 4) : "?"; }

/* gre_prm or gre_second for a Greek league, NULL for another object. */
static const char *file_of(uint32_t obj)
{
    uint32_t vt = readable(obj) ? rd32(g_mem, obj) : 0;
    return vt == VT_GRE_PRM ? "gre_prm" : vt == VT_GRE_SECOND ? "gre_second" : NULL;
}

static int is_group(uint32_t obj)
{
    uint32_t rec = rd32(g_mem, obj + COMP_RECORD);
    return rd32(g_mem, obj) == VT_GRE_SECOND && readable(rec) && rd32(g_mem, rec) != rd32(g_mem, KEY_SECOND);
}

static GrePoForm form_in(const char *file, int season)
{
    const SeasonRule *r = season >= 0 ? season_rules_row_of(file, season) : NULL;
    GrePoForm f = r ? season_gre_po_form(file, season, r->playoffs_text) : GRE_PO_NONE;
    /* The joint forms need the second group. */
    if ((f == GRE_PO_2013 || f == GRE_PO_2014 || f == GRE_PO_2021) && !season_divisions_on()) return GRE_PO_NONE;
    return f;
}

/* The form of a Greek league's season, NULL file for another object. */
static GrePoForm form_of(uint32_t obj)
{
    const char *file = on() ? file_of(obj) : NULL;
    return file ? form_in(file, season_sizes_row_season(obj, file)) : GRE_PO_NONE;
}

/* The form whose stages sit in this object: the group's object has none. */
static GrePoForm host_form(uint32_t obj)
{
    GrePoForm f = form_of(obj);
    return f != GRE_PO_NONE && is_group(obj) ? GRE_PO_NONE : f;
}

int season_gre_po_live(uint32_t obj)
{
    int c = season_gre_po_count(host_form(obj));
    return c && (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) == c && readable(rd32(g_mem, obj + COMP_STAGES));
}

int season_gre_po_unfinished(int e, int year, const char **file)
{
    uint32_t buf[ENTRY_COMPS];
    if (!on()) return 0;
    int n = season_change_entry_comps(e, buf, ENTRY_COMPS), seen = 0;
    for (int i = 0; i < n && !rt_unwinding; i++) {
        if (host_form(buf[i]) == GRE_PO_NONE || year_of(buf[i]) >= year) continue;
        if (season_gre_po_live(buf[i])) {
            *file = file_of(buf[i]);
            return 2;
        }
        seen = 1;
    }
    return seen;
}

/* ---- The rules step ---- */

static void note_form(uint32_t obj, int season, GrePoForm f)
{
    switch (f) {
    case GRE_PO_EUROPE: season_shape_europe(obj, season, 4); break;
    case GRE_PO_2009:
        season_shape_group(obj, season, 4);
        season_shape_playout(obj, season, 4);
        break;
    case GRE_PO_2013: season_shape_ladder(obj, season, 4); break;
    case GRE_PO_2014:
        season_shape_ladder(obj, season, 3);
        season_shape_playout(obj, season, 6);
        break;
    case GRE_PO_2021:
        season_shape_ladder(obj, season, 1);
        season_shape_title(obj, season, 2);
        break;
    default: return;
    }
    char text[GRE_PO_TEXT];
    if (season_gre_po_text(f, season, text)) season_shape_form(obj, season, text);
}

/* A phase that is not played: the form piece goes, so the format-row check fails. */
static void drop_note(uint32_t obj)
{
    uint32_t other = season_comps_object(&season_div_gre_group);
    season_shape_form(obj, season_sizes_row_season(obj, file_of(obj)), NULL);
    if (file_of(obj)[4] == 's' && readable(other)) season_shape_form(other, season_sizes_row_season(other, "gre_second"), NULL);
}

/* S07: the play-off of the 5th to 8th for the last European place is a section of the split (season_split.c), which
 * takes half of their points. The note only when the engine plays that split. */
static void note_split_europe(uint32_t obj)
{
    if (rd32(g_mem, obj) != VT_GRE_PRM) return;
    int season = season_sizes_row_season(obj, "gre_prm");
    const SeasonRule *r = season >= 0 ? season_rules_row_of("gre_prm", season) : NULL;
    SeasonSplit sp;
    int n = season_sizes_count(obj);
    if (!r || !r->playoffs_text || !strstr(r->playoffs_text, "5th-8th: Europe play-offs") ||
        !season_split_of(obj, "gre_prm", n, season_league_meetings("gre_prm", season), &sp))
        return;
    if (sp.parts == 3 && sp.size[0] == 4 && sp.size[1] == 4 && sp.halve[1] && !sp.halve[0] && !sp.halve[2])
        season_shape_europe(obj, season, 4);
}

int season_gre_po_rules(uint32_t obj)
{
    const char *file = on() ? file_of(obj) : NULL;
    if (!file) return 0;
    GrePoForm f = form_of(obj);
    int season = season_sizes_row_season(obj, file), c = season_gre_po_count(f);
    if (f == GRE_PO_NONE) {
        note_split_europe(obj);
        return 0;
    }
    note_form(obj, season, f);
    if (is_group(obj)) return 1;
    /* A new array each edition: the class freed the last one, and the one of a second call (the pass at the end of a
     * new game) has the room. Never when a stage is there. */
    if ((int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) >= 0) return 1;
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    if (!readable(arr) || (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) != c) {
        arr = season_sizes_game_malloc(4u * SLOTS);
        if (!arr) return 1;
        memset(g_mem + arr, 0, 4u * SLOTS);
        wr32(g_mem, obj + COMP_STAGES, arr);
    }
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)c);
    if (f == GRE_PO_2009) {
        const SeasonRule *r = season_rules_row_of(file, season);
        g_mem[obj + UP] = (uint8_t)(r->up > 0 ? r->up : 2);
        g_mem[obj + UP_PLAYOFF] = 4;
        g_mem[obj + DOWN_PLAYOFF] = 4;
    }
    fprintf(stderr, "recomp: gre po: %s %d (edition %d): form %d, stage count %d\n", file, season, year_of(obj), (int)f, c);
    return 1;
}

void season_gre_po_places(uint32_t obj)
{
    const char *file = on() ? file_of(obj) : NULL;
    if (!file) return;
    int season = season_sizes_row_season(obj, file), prm = rd32(g_mem, obj) == VT_GRE_PRM;
    GrePoForm f = form_in("gre_second", season);
    if (f != GRE_PO_2013 && f != GRE_PO_2014 && f != GRE_PO_2021) return;
    if (prm) {
        /* The row's direct places; the settle sends the loser of the tie down beside them. The place of the tie: the
         * 16th of 2013/14, the 13th of 2021/22. */
        const SeasonRule *r = season_rules_row_of(file, season);
        if (r && r->down >= 0) g_mem[obj + DOWN] = (uint8_t)r->down;
        g_mem[obj + DOWN_PLAYOFF] = (uint8_t)(f != GRE_PO_2014);
        return;
    }
    /* No place of a group goes up by itself; the champion keeps status 5 until the settle. */
    g_mem[obj + UP] = 0;
    g_mem[obj + UP_PLAYOFF] = (uint8_t)(f == GRE_PO_2013 ? 4 : f == GRE_PO_2014 ? 3 : 1);
    g_mem[obj + DOWN_PLAYOFF] = (uint8_t)(f == GRE_PO_2014 ? 6 : 0);
}

/* ---- Tables ---- */

static uint32_t row_at(uint32_t table, int i) { return rd32(g_mem, table + COMP_TABLE) + (uint32_t)i * ROW_SIZE; }

/* The clubs of a table in place order with their points; `promote`: the clubs that may not go up stand behind the
 * others (season_playoffs_barred: the B sides). */
static int order(uint32_t table, uint32_t *club, int *points, int promote)
{
    uint32_t c[TABLE_MAX];
    int n = season_po_order(table, c, TABLE_MAX), k = 0;
    for (int pass = 0; pass < 2 && !rt_unwinding; pass++)
        for (int i = 0; i < n && !rt_unwinding; i++) {
            if ((promote && season_playoffs_barred(table, c[i]) != 0) != pass) continue;
            club[k] = c[i];
            points[k] = season_po_points(table, c[i]);
            k++;
        }
    return rt_unwinding ? 0 : k;
}

static uint32_t league_above(uint32_t obj)
{
    int32_t id = (int32_t)rd32(g_mem, obj + COMP_ABOVE), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    if (id < 0 || id >= slots || !readable(table)) return 0;
    uint32_t o = rd32(g_mem, table + 4u * (uint32_t)id);
    return readable(o) && rd32(g_mem, o) == VT_GRE_PRM && year_of(o) == year_of(obj) ? o : 0;
}

/* The second group of this edition, or 0. */
static uint32_t group_of(uint32_t obj)
{
    uint32_t o = season_comps_object(&season_div_gre_group);
    return readable(o) && year_of(o) == year_of(obj) ? o : 0;
}

/* ---- Time ---- */

static int left_days(uint32_t obj)
{
    int upd = season_playoffs_update_day(obj), wait = season_playoffs_wait_days();
    if (upd < 0) return -1;
    int today = (int16_t)rd16(g_mem, GAME_DATE), year = (int16_t)rd16(g_mem, GAME_DATE + 2), left = upd - today;
    if (left < -wait) left += season_template_year_days(year);
    return left + wait;
}

static int fits(uint32_t obj, int days)
{
    int l = left_days(obj);
    return days >= 0 && l >= 0 && days + MARGIN <= l;
}

static int tie_days(int legs) { return season_po_knockout_days(2, 1, legs) + 1; }

int season_gre_po_cut(uint32_t obj, const char *file, int base)
{
    if (!on() || !file || strcmp(file, "gre_second") || file_of(obj) == NULL) return 0;
    int need = season_gre_po_need_days(form_of(obj));
    if (!need) return 0;
    /* The entry's own update day: while the entry changes its season late, the field holds that day
     * (season_playoffs_hold). The group that gre_swap makes now is in no entry yet, so the Super League is asked; a new
     * game has no entries yet and takes the field. */
    uint32_t objects = rd32(g_mem, COMP_OBJECTS);
    int32_t id = (int32_t)rd32(g_mem, KEY_FIRST);
    uint32_t prm = readable(objects) && id >= 0 && id < (int32_t)rd32(g_mem, COMP_SLOTS) ? rd32(g_mem, objects + 4u * (uint32_t)id) : 0;
    int upd = readable(prm) ? season_playoffs_update_day(prm) : -1;
    if (upd <= 0) upd = (int16_t)rd16(g_mem, ENTRY_UPDATE);
    if (upd <= 0 || upd > 365) return 0;
    int day = season_template_day(base, 1, upd) - need - MARGIN;
    fprintf(stderr, "recomp: gre po: %s %d: the rounds of the groups end before day %d from 1 January (%d days for the "
                    "second stage)\n", file, base, day, need);
    return day;
}

/* ---- The builders ---- */

static uint32_t group(uint32_t obj, int index, const uint32_t *club, int n, const int *start, const char *what)
{
    int days = -1;
    for (int i = 0; i < n; i++)
        if (!readable(club[i])) return 0;
    uint32_t s = season_po_group_make(obj, index, club, n, start, &days);
    if (!s || rt_unwinding) return 0;
    fprintf(stderr, "recomp: gre po: %s %d: %s of %d drawn in slot %d on day %d, %d days:", file_of(obj), year_of(obj),
            what, n, index, (int16_t)rd16(g_mem, GAME_DATE), days);
    for (int i = 0; i < n; i++) fprintf(stderr, "%s %.40s +%d", i ? "," : "", name(club[i]), start[i]);
    fprintf(stderr, "\n");
    return s;
}

static uint32_t tie(uint32_t obj, int index, uint32_t home, uint32_t away, int legs, int venue, const char *what)
{
    if (!readable(home) || !readable(away)) return 0;
    uint32_t club[2] = {home, away};
    uint32_t s = season_po_knockout_make_at(obj, index, club, 2, 1, legs, SEASON_PO_NAME_PLAYOFF, venue);
    if (!s || rt_unwinding) return 0;
    fprintf(stderr, "recomp: gre po: %s %d: %s drawn in slot %d on day %d: %.40s v %.40s, %d leg%s%s\n", file_of(obj),
            year_of(obj), what, index, (int16_t)rd16(g_mem, GAME_DATE), name(home), name(away), legs, legs == 2 ? "s" : "",
            venue == SEASON_PO_VENUE_NEUTRAL ? " at a neutral ground" : "");
    return s;
}

/* The clubs of a complete group in slot index in place order (0 when it is not). */
static int ordered(uint32_t obj, int index, uint32_t *club)
{
    uint32_t s = season_po_stage_at(obj, index);
    return s && season_po_stage_done(s) ? season_po_order(s, club, TABLE_MAX) : 0;
}

static int winners(uint32_t obj, int index, uint32_t *win, uint32_t *lose)
{
    return season_po_knockout_winners(season_po_stage_at(obj, index), win, lose);
}

/* The club at a place (from 1) of the Super League's table. */
static uint32_t upper_club(uint32_t up, int place)
{
    uint32_t club[TABLE_MAX];
    int n = season_po_order(up, club, TABLE_MAX);
    return !rt_unwinding && place >= 1 && place <= n ? club[place - 1] : 0;
}

/* The clubs of group g of a plan from one table, with their start points. */
static int table_group(uint32_t obj, const GrePoPlan *plan, int g, uint32_t *club, int *start)
{
    uint32_t c[TABLE_MAX];
    int first = plan->group[g].first - 1, clubs = plan->group[g].clubs;
    int p[TABLE_MAX], n = order(obj, c, p, plan->group[g].up > 0);
    if (clubs > SEASON_PO_GROUP_MAX || first + clubs > n) return 0;
    memcpy(club, c + first, (size_t)clubs * sizeof *c);
    season_po_group_start(p + first, clubs, plan->group[g].divisor, start);
    return 1;
}

/* Builds phase k. 1 built, 0 waits (the next day again), -1 not played. */
static int build(uint32_t obj, const GrePoPlan *plan, int k)
{
    uint32_t c[TABLE_MAX], d[TABLE_MAX], club[SEASON_PO_GROUP_MAX];
    int p[TABLE_MAX], q[TABLE_MAX], start[SEASON_PO_GROUP_MAX];
    for (int g = 0; g < plan->groups; g++) {
        static const char *const what[GRE_PO_GROUPS] = {"play-off group", "play-out group"};
        if (!fits(obj, season_gre_po_group_days(plan->group[g].clubs)) || !table_group(obj, plan, g, club, start) ||
            !group(obj, g, club, plan->group[g].clubs, start, what[g]))
            return -1;
    }
    if (plan->groups) return 1;
    uint32_t south = group_of(obj);
    if (!south) return -1;
    if (k == 0) {
        int days = plan->joint ? season_gre_po_group_days(2 * plan->joint) : tie_days(plan->title_legs);
        if (plan->rel_clubs > 2 * plan->joint) days = season_gre_po_group_days(plan->rel_clubs);
        if (plan->tie_place >= 0) days += tie_days(plan->tie_legs);
        if (!fits(obj, days)) return -1;
        if (!season_playoffs_table_done(south)) return 0;
        int n = order(obj, c, p, 1), m = order(south, d, q, 1), need = plan->rel_clubs ? plan->rel_first + plan->rel_clubs - 1 : plan->joint;
        if (n < need || m < need || n < 1 || m < 1) return -1;
        if (plan->title_legs)
            return tie(obj, 0, c[0], d[0], plan->title_legs, SEASON_PO_VENUE_HOME, "title play-off") ? 1 : -1;
        int sa[SEASON_PO_GROUP_MAX], sb[SEASON_PO_GROUP_MAX];
        season_gre_po_promotion_start(p, plan->joint, sa);
        season_gre_po_promotion_start(q, plan->joint, sb);
        for (int i = 0; i < plan->joint; i++) {
            club[i] = c[i], start[i] = sa[i];
            club[plan->joint + i] = d[i], start[plan->joint + i] = sb[i];
        }
        if (!group(obj, 0, club, 2 * plan->joint, start, "promotion play-off round")) return -1;
        uint32_t t[2] = {obj, south};
        for (int g = 0; plan->rel_clubs && g < 2; g++) {
            if (order(t[g], c, p, 0) < need) return -1;
            season_gre_po_relegation_start(p + plan->rel_first - 1, plan->rel_clubs, start);
            if (!group(obj, 1 + g, c + plan->rel_first - 1, plan->rel_clubs, start,
                       g ? "relegation play-off group South" : "relegation play-off group North"))
                return -1;
        }
        return 1;
    }
    /* The tie with the Super League's club. */
    uint32_t up = league_above(obj), lower = 0, win = 0;
    if (plan->tie_place > 0) {
        if (ordered(obj, 0, c) >= plan->tie_place) lower = c[plan->tie_place - 1];
    } else {
        winners(obj, 0, &win, &lower);
    }
    if (!up || !lower || !fits(obj, tie_days(plan->tie_legs))) return -1;
    if (!season_playoffs_table_done(up)) return 0;
    return tie(obj, 1, lower, upper_club(up, plan->upper_place), plan->tie_legs,
               plan->tie_neutral ? SEASON_PO_VENUE_NEUTRAL : SEASON_PO_VENUE_HOME, "tie with the Super League") ? 1 : -1;
}

/* ---- The settle ---- */

static int in_list(const uint32_t *l, int n, uint32_t c)
{
    for (int i = 0; i < n; i++)
        if (l[i] == c) return 1;
    return 0;
}

static void settle(uint32_t obj, GrePoForm f, const GrePoPlan *plan)
{
    uint32_t up[8], down[16], c[TABLE_MAX], win = 0, lose = 0, upper_down = 0;
    int nup = 0, ndown = 0, decided = 0, made = (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) + 1, n;
    int planned = plan->stages;
    if (made < planned) drop_note(obj);
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES), upper = league_above(obj);
    if (f == GRE_PO_EUROPE) {
        /* The stage stays for season_gre_po_final_places. */
        wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)made);
        fprintf(stderr, "recomp: gre po: gre_prm %d: the European play-off group %s\n", year_of(obj),
                made ? "is complete" : "is not played");
        return;
    }
    for (int g = 0; g < plan->groups; g++) {
        n = made > g ? ordered(obj, g, c) : 0;
        if (n == plan->group[g].clubs) {
            for (int i = 0; i < plan->group[g].up; i++) up[nup++] = c[i];
            for (int i = 0; i < plan->group[g].down; i++) down[ndown++] = c[n - 1 - i];
        } else if (plan->group[g].up) {
            /* Not played: the first place of the group goes up, as the Super League sends that many down. */
            int p[TABLE_MAX];
            if (order(obj, c, p, 1) >= plan->group[g].first) up[nup++] = c[plan->group[g].first - 1];
        }
    }
    if (plan->title_legs && made > 0 && winners(obj, 0, &win, &lose)) up[nup++] = win, decided = 1;
    if (plan->joint && made > 0 && ordered(obj, 0, c) == 2 * plan->joint) {
        for (int i = 0; i < plan->joint_up; i++) up[nup++] = c[i];
        decided = 1;
    }
    if (decided && plan->tie_place >= 0 && made > 1) {
        uint32_t lower = plan->tie_place > 0 ? c[plan->tie_place - 1] : lose;
        if (winners(obj, 1, &win, &lose) && win == lower) up[nup++] = win, upper_down = lose;
    }
    for (int g = 0; decided && plan->rel_clubs && g < 2; g++)
        if (made > 1 + g && (n = ordered(obj, 1 + g, c)) == plan->rel_clubs)
            for (int i = 0; i < plan->rel_down; i++) down[ndown++] = c[n - 1 - i];
    if (rt_unwinding) return;
    uint32_t t[2] = {obj, f == GRE_PO_2009 ? 0 : group_of(obj)};
    for (int k = 0; k < 2; k++) {
        n = t[k] ? (int16_t)rd16(g_mem, t[k] + COMP_CLUBS) : 0;
        for (int i = 0; i < n && i < TABLE_MAX; i++) {
            uint32_t row = row_at(t[k], i), club = rd32(g_mem, row);
            int st = g_mem[row + ROW_STATUS];
            if (decided && (st == ST_UP || st == ST_CHAMPION)) st = ST_NONE;
            if (in_list(up, nup, club)) st = ST_UP;
            if (in_list(down, ndown, club)) st = ST_DOWN;
            g_mem[row + ROW_STATUS] = (uint8_t)st;
        }
    }
    int at = upper && upper_down ? season_po_row_of(upper, upper_down) : -1;
    if (at >= 0) g_mem[row_at(upper, at) + ROW_STATUS] = ST_DOWN;
    fprintf(stderr, "recomp: gre po: gre_second %d: settled, %d of %d stages:", year_of(obj), made, planned);
    for (int i = 0; i < nup; i++) fprintf(stderr, " %.40s up,", name(up[i]));
    for (int i = 0; i < ndown; i++) fprintf(stderr, " %.40s down,", name(down[i]));
    if (upper_down) fprintf(stderr, " %.40s down from the Super League,", name(upper_down));
    fprintf(stderr, " champions %s\n", decided ? "by the play-off" : "of the tables keep their status");
    /* The stages leave the array (as season_por_third.c settle), so the season closes with the table. */
    for (int i = 0; readable(arr) && i < SLOTS; i++) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    wr32(g_mem, obj + COMP_STAGE_COUNT, 0);
    wr32(g_mem, obj + COMP_STAGE_LAST, 0xffffffffu);
}

int season_gre_po_advance(uint32_t obj)
{
    GrePoPlan plan;
    if (!season_gre_po_live(obj)) return 0;
    GrePoForm f = host_form(obj);
    if (!season_gre_po_plan(f, season_sizes_row_season(obj, file_of(obj)), &plan)) return 0;
    int now = (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST);
    int k = now < 0 ? 0 : now == 0 && plan.tie_place >= 0 ? 1 : -1;
    int r = k < 0 ? -1 : build(obj, &plan, k);
    if (rt_unwinding) return 1;
    if (k >= 0 && r < 0)
        fprintf(stderr, "recomp: gre po: %s %d: phase %d not played (%d days to the end of the wait)\n", file_of(obj),
                year_of(obj), k + 1, left_days(obj));
    /* A phase built in part plays to its end: the next call settles. */
    if (r < 0 && (k < 0 || (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) == now)) settle(obj, f, &plan);
    return 1;
}

int season_gre_po_result(uint32_t obj, int stage)
{
    return stage >= 0 && stage != 0xff && host_form(obj) != GRE_PO_NONE &&
           stage <= (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST);
}

void season_gre_po_final_places(uint32_t obj)
{
    uint32_t c[TABLE_MAX];
    if (host_form(obj) != GRE_PO_EUROPE || (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) != 0) return;
    GrePoPlan plan;
    if (!season_gre_po_plan(GRE_PO_EUROPE, season_sizes_row_season(obj, "gre_prm"), &plan)) return;
    int n = ordered(obj, 0, c);
    uint32_t rec = rd32(g_mem, obj + COMP_RECORD);
    if (rt_unwinding || n != plan.group[0].clubs) return;
    for (int i = 0; i < n; i++)             /* only a club of the division still, as the original (0x68aa58) */
        if (rd32(g_mem, c[i] + CLUB_DIVISION) == rec) g_mem[c[i] + CLUB_LAST_PLACE] = (uint8_t)(plan.group[0].first + i);
    fprintf(stderr, "recomp: gre po: gre_prm %d: places 2 to 5 for Europe: %.40s, %.40s, %.40s, %.40s\n", year_of(obj),
            name(c[0]), name(c[1]), name(c[2]), name(c[3]));
}
