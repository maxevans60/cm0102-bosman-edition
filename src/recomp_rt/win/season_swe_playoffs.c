/* The play-offs of Superettan and the Swedish third tier (0.7.4 slice 16, issue 183; items P39, P40 and P74).
 *
 * Real life, read on 2 December 2026:
 * - P39 (rows den-swe-189 to -322, seasons 2005/06 and from 2007/08): the 13th and the 14th of Superettan play the two
 *   Division 1 (Ettan) runners-up over two legs, the Division 1 club at home first (en.wikipedia "2016 Superettan" to
 *   "2022 Superettan", section play-offs: "with the teams from Superettan finishing at home"; the matches of 2012, 2016
 *   and 2018 to 2025 were read). The pairs are by season: season_swe_po_group13
 *   (season_swe_groups_plan.c).
 * - P74 (2015/16 and from 2017/18): the 11th (the 13th from the groups of 16) of each group plays a club of Division 2
 *   over two legs, the Division 1 club at home second (en.wikipedia "2016 Division 1 (Swedish football)", "2018 ...",
 *   "2019 ...", "2025 Ettan"; sv.wikipedia "Ettan i fotboll for herrar 2022" to "2024"; the matches were read). In 2020 the
 *   13ths of the two groups met, Sodra's at home first (Lund v Karlslund), and two Division 2 runners-up met outside the
 *   game (en.wikipedia "2020 Ettan"; sv.wikipedia "Division 2 i fotboll for herrar 2020", Ettan 2021). In 2021 the
 *   federation cancelled it and the 13ths stayed (svenskfotboll.se, "Hostens kvalspel samt upp- och nedflyttning",
 *   October 2021). No such play-off in 2017 (sv.wikipedia
 *   "Division 1 i fotboll for herrar 2017": the tier grew to 2 x 16). The two opponents come from a first round of the
 *   six Division 2 runners-up in two groups of 3 (sv.wikipedia "Division 1 i fotboll for herrar 2016", Kvalomgang 1).
 *   The game has no Division 2 table, so it has no runners-up (L5 for that first round): the opponents are Lower
 *   Division clubs picked by strength with the class's own shuffle (0x4afbd0), as the class picks the clubs of its
 *   relegation play-off (create_relegation_play_off_stage 0x892bb0 at 0x892d11).
 * - P40 (rows den-swe-308 to -321, from the real 2026): the 3rd and the 4th of Superettan play over two legs, the 4th
 *   at home first, and the winner meets the Allsvenskan 14th over two legs (the rules rows; en.wikipedia "2026
 *   Superettan": "the third and fourth-placed teams entered a play-off"). The Superettan club is at home first in the
 *   tie with the 14th (en.wikipedia "2021 Allsvenskan" to "2025 Allsvenskan", the play-off matches).
 * - Level ties: away goals ("2018 Superettan", "2019 Superettan"), none in 2025 ("2025 Superettan": Orebro v Hammarby
 *   0-1 and 2-1, on penalties); extra time and penalties. The seasons are rows of tools/seasons/tie_rules.tsv.
 *
 * The original. SweFirst has one stage (+0x2c 1, 0x88e64d): SweFirst::advance_stage 0x88f310
 * waits for the Premier Division (0x88f3a3..0x88f3a8), brings its statuses up to date (vtable +0x94, 0x88f3ba) and
 * calls create_play_off_stage 0x88f3e0 at stage 0: the first row of status 1 (0x88f482..0x88f4a5) and the Premier
 * row of status 2. update_staff_records_for_status 0x88f600 gives the results of stage 0 their statuses (0x88f6b3..).
 * SweSecond: season_swe_groups.c has the two groups; advance_stage 0x8925d0 (vtable +0x28) makes the class's play-offs
 * only when +0x30 reaches 5 (0x892650); update_staff_records_for_status 0x892ee0 (vtable +0x44) handles stages 5 and 6.
 *
 * Here, in a season game with changing rules on:
 * - An edition of two groups has, after the stage of Sodra, one Cup_Stage for each tie (season_po_shapes.h: two clubs,
 *   two legs, the first club of the list at home first). +0x2c is 1 + the ties, so it is never the class's 7.
 *   Superettan's places (+0xc0 2, +0xc1 2) are set with the groups' table, which is made after Superettan's rules and
 *   only when the extra division plays. The ties are built once both tables are complete. Which tie a stage is follows
 *   from its clubs: a tie with a Superettan club decides a place of Superettan, another a place of the group.
 * - From the real 2026 Superettan has 2 play-off places and 2 stages: the 3rd and 4th, then the class's tie. The results
 *   of stage 1 go to the class's code as stage 0.
 * The base game, and a save of 0.7.3 until its next season change, have the class's stage counts, so nothing here acts. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_league.h"
#include "season_po_shapes.h"
#include "season_rules.h"
#include "season_second_teams.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_swe_groups_plan.h"
#include "season_swe_playoffs.h"

#include <stdio.h>
#include <string.h>

#define VT_SECOND 0x009702a0u
#define KEY_SWEDEN 0x9cf4a8u
#define KEY_PREMIER 0x9cf5ecu
#define KEY_FIRST 0x9cf5f0u
#define KEY_SECOND 0x9cf7c8u
#define KEY_LOWER 0x9cf6acu
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATION_COUNT 0xae2350u
#define COMP_RECORD 4u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_NOW 0x30u
#define STAGE_TYPE 0x43u            /* 1 Cup_Stage, 2 League_Stage */
#define COMP_YEAR 0x40u
#define CUP_LIST 0xa7u              /* Cup_Stage: entries of 6 bytes, +0 the club */
#define CUP_CLUBS 0x3eu
#define UP_PLAYOFF 0xbfu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define STATUS_WON 0xfe             /* the class's mark of a club that keeps its place (0x88f749, 0x8930ba) */
#define STATUS_PLAYOFF_DOWN 2
#define F_SHUFFLE 0x004afbd0u       /* cdecl (clubs, s16 n, s16 k): by strength, then swaps within the first 3k */
#define F_BASE_NEWS 0x0048c6d0u     /* the base of vtable +0x48, the same 10 arguments */
#define F_PROMOTED 0x00869480u      /* thiscall on [HISTORY] (club, record, weight), 0x892fd3 */
#define F_RELEGATED 0x0086a1c0u     /* thiscall on [HISTORY] (club, record), 0x8930da */
#define HISTORY 0xdd7f00u
#define TWO_LEG_DAYS 8              /* season_po_knockout_days(2, 0, 2): the second leg on day 8 */
#define SPARE_DAYS 7
#define PAST_DAYS 300
#define TIE_MAX_PICKS 2

int season_swe_barred(uint32_t club, uint32_t div);

static int stage_count(uint32_t obj) { return (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT); }
static int stage_now(uint32_t obj) { return (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW); }

static int two_groups(uint32_t obj)
{
    return st_readable(obj) && rd32(g_mem, obj) == VT_SECOND && stage_count(obj) >= 1 &&
           stage_count(obj) <= 1 + SWE_PO_MAX_TIES;
}

static uint32_t virt(uint32_t obj, uint32_t slot, int n, const uint32_t *a)
{
    return st_call_this(rd32(g_mem, rd32(g_mem, obj) + slot), obj, n, a);
}

/* The table of a league is complete (vtable +0x10 with 0 and 1, as 0x88f39c). */
static int done(uint32_t league)
{
    uint32_t a[2] = {0, 1};
    return st_readable(league) && (virt(league, 0x10, 2, a) & 0xff) && !rt_unwinding;
}

/* Days to the season change with a week to spare for a match that the game moves (fixture_season_end.c keeps the moves
 * before the update day). The days count to the next year's change once the update day is past: no room then. */
static int has_room(uint32_t league, int days)
{
    int left = season_po_days_to_change(league);
    return left < 0 || (left > days + SPARE_DAYS && left < PAST_DAYS);
}

/* A new stage array of n empty slots. The old one stays in the heap, as in season_europe_po_rules. */
static int new_slots(uint32_t obj, int n)
{
    uint32_t arr = season_sizes_game_malloc(4u * (uint32_t)n);
    if (!arr || rt_unwinding) return 0;
    memset(g_mem + arr, 0, 4u * (size_t)n);
    wr32(g_mem, obj + COMP_STAGES, arr);
    return 1;
}

/* ---- The third tier ---- */

/* The ties of an edition's row (season_swe_groups_playoffs). */
static int tie_count(int up, int down) { return (up ? 2 : 0) + (down == SWE_PO_EACH_OTHER ? 1 : down ? 2 : 0); }

void season_swe_po_table(uint32_t second, int season, const char *text)
{
    int up, down;
    char form[SWE_PO_TEXT];
    season_swe_groups_playoffs(text, &up, &down);
    int ties = tie_count(up, down);
    season_shape_form(second, season, season_swe_po_text(season, text, form) ? form : NULL);
    if (!new_slots(second, 1 + SWE_PO_MAX_TIES)) return;
    wr32(g_mem, second + COMP_STAGE_COUNT, (uint32_t)(1 + ties));
    g_mem[second + UP_PLAYOFF] = (uint8_t)up;
    g_mem[second + DOWN_PLAYOFF] = (uint8_t)(down != 0);
    uint32_t first = st_league_of(KEY_FIRST);
    if (up && st_readable(first)) {
        g_mem[first + DOWN_PLAYOFF] = 2;
        g_mem[first + DOWN] = 2;
    }
}

/* The clubs of a Cup_Stage of two. 0 when it is none. */
static int tie_clubs(uint32_t stage, uint32_t club[2])
{
    if (!st_readable(stage) || g_mem[stage + STAGE_TYPE] != 1 || (int16_t)rd16(g_mem, stage + CUP_CLUBS) != 2) return 0;
    uint32_t e = rd32(g_mem, stage + CUP_LIST);
    if (!st_readable(e)) return 0;
    club[0] = rd32(g_mem, e);
    club[1] = rd32(g_mem, e + 6u);
    return st_readable(club[0]) && st_readable(club[1]);
}

/* The row of a club in a league, 0 for none. */
static uint32_t row_of(uint32_t league, uint32_t club)
{
    int n, i = season_po_row_of(league, club);
    uint32_t t = st_table_of(league, &n);
    return i >= 0 && t ? t + (uint32_t)i * ST_ROW_SIZE : 0;
}

/* The statuses of a decided tie. */
static void set_statuses(uint32_t second, uint32_t sodra, uint32_t win, uint32_t lose)
{
    uint32_t first = st_league_of(KEY_FIRST), groups[2] = {second, sodra};
    uint32_t up_row = row_of(first, win), down_row = row_of(first, lose);
    for (int g = 0; g < 2; g++) {
        uint32_t w = row_of(groups[g], win), l = row_of(groups[g], lose);
        if (w) g_mem[w + ST_ROW_STATUS] = down_row ? ST_UP : STATUS_WON;
        if (l) g_mem[l + ST_ROW_STATUS] = up_row ? STATUS_WON : ST_DOWN;
    }
    if (up_row) g_mem[up_row + ST_ROW_STATUS] = STATUS_WON;
    if (down_row) g_mem[down_row + ST_ROW_STATUS] = ST_DOWN;
}

void season_swe_po_apply(uint32_t second, uint32_t sodra)
{
    for (int s = 1; s <= stage_now(second) && s <= SWE_PO_MAX_TIES; s++) {
        uint32_t w, l;
        if (season_po_knockout_winners(season_po_stage_at(second, s), &w, &l)) set_statuses(second, sodra, w, l);
    }
}

int season_swe_po_winners(uint32_t second, uint32_t *club, int max)
{
    int n = 0;
    for (int s = 1; two_groups(second) && s <= stage_now(second) && s <= SWE_PO_MAX_TIES; s++) {
        uint32_t w, l;
        if (!season_po_knockout_winners(season_po_stage_at(second, s), &w, &l)) continue;
        if (n < max && rd32(g_mem, w + ST_CLUB_DIVISION) == st_comp_of(KEY_LOWER) && !row_of(second, w) &&
            !row_of(season_po_stage_at(second, 0), w))
            club[n++] = w;
    }
    return n;
}

/* The club of the k-th row (from 0) of a status in table order, 0 for none. */
static uint32_t of_status(uint32_t league, int status, int k)
{
    int n;
    uint32_t t = st_table_of(league, &n);
    for (int i = 0; i < n; i++)
        if (g_mem[t + (uint32_t)i * ST_ROW_SIZE + ST_ROW_STATUS] == status && k-- == 0)
            return rd32(g_mem, t + (uint32_t)i * ST_ROW_SIZE);
    return 0;
}

/* Two Lower Division clubs, as 0x892bb0 picks (nation Sweden, the division of the Lower Division, 0x4afbd0). */
static int picks(uint32_t out[TIE_MAX_PICKS])
{
    uint32_t table = rd32(g_mem, CLUBS), lower = st_comp_of(KEY_LOWER);
    int count = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT), n = 0, got = 0;
    if (!st_readable(table) || !st_readable(lower) || count <= 0) return 0;
    uint32_t list = season_sizes_game_malloc(4u * (uint32_t)count);
    if (!list || rt_unwinding) return 0;
    for (int i = 0; i < count && n < 0x7fff; i++) {
        uint32_t c = table + (uint32_t)i * ST_CLUB_SIZE;
        if (rd32(g_mem, c + ST_CLUB_DIVISION) != lower || !st_nation_is(c, KEY_SWEDEN) ||
            season_swe_barred(c, st_comp_of(KEY_SECOND)))
            continue;
        wr32(g_mem, list + 4u * (uint32_t)n++, c);
    }
    if (n >= TIE_MAX_PICKS) {
        uint32_t a[3] = {list, (uint32_t)n, TIE_MAX_PICKS};
        Cpu saved = cpu;
        rt_callback(F_SHUFFLE, 3, a);
        if (rt_unwinding) return 0;
        cpu = saved;
        for (; got < TIE_MAX_PICKS; got++) out[got] = rd32(g_mem, list + 4u * (uint32_t)got);
    }
    season_sizes_game_free(list);
    return got;
}

static void end_stages(uint32_t obj, const char *why)
{
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)(stage_now(obj) + 1));
    if (why)
        fprintf(stderr, "recomp: swe play-offs: edition %d: %s\n", (int16_t)rd16(g_mem, obj + COMP_YEAR), why);
}

static int tie(uint32_t obj, int index, uint32_t home, uint32_t away)
{
    uint32_t club[2] = {home, away};
    if (!st_readable(home) || !st_readable(away)) return 0;
    if (!season_po_knockout_make(obj, index, club, 2, 2, 2, SEASON_PO_NAME_PLAYOFF) || rt_unwinding) return 0;
    fprintf(stderr, "recomp: swe play-offs: edition %d stage %d: %.51s v %.51s\n", (int16_t)rd16(g_mem, obj + COMP_YEAR),
            index, win_str(home + ST_CLUB_NAME), win_str(away + ST_CLUB_NAME));
    return 1;
}

/* SweSecond::advance_stage (thiscall, no arguments) in an edition of two groups. */
void o_008925d0(void);
RT_WRAP(008925d0, swe_po_second_advance)
{
    uint32_t self = cpu.ecx;
    if (!two_groups(self)) {
        o_008925d0();
        return;
    }
    uint32_t first = st_league_of(KEY_FIRST), sodra = season_po_stage_at(self, 0);
    const SeasonRule *r = season_league_edition_row("swe_second", (int16_t)rd16(g_mem, self + COMP_YEAR));
    int up, down, at = 1, all = 0;
    season_swe_groups_playoffs(r ? r->playoffs_text : NULL, &up, &down);
    /* The places that the edition was made with (a save of an older build can have none). */
    if (!g_mem[self + UP_PLAYOFF]) up = 0;
    if (!g_mem[self + DOWN_PLAYOFF]) down = SWE_PO_NO_DOWN;
    if (stage_now(self) != 0 || !sodra) {
        end_stages(self, "the play-offs are not made (stages)");
    } else if (!has_room(self, TWO_LEG_DAYS)) {
        end_stages(self, "no time for the play-offs before the season change");
    } else if (!up || done(first)) {            /* else the next day again: Superettan still plays */
        uint32_t groups[2] = {self, sodra};
        if (up && !rt_unwinding) virt(first, 0x94, 0, NULL);       /* its statuses, as 0x88f3ba for the Premier */
        int g13 = r ? season_swe_po_group13(r->season) : 0;     /* the group of the 13th's opponent */
        for (int k = 0; up && k < 2 && !rt_unwinding; k++)
            if (tie(self, at, of_status(groups[k ? !g13 : g13], ST_PLAYOFF, 0), of_status(first, STATUS_PLAYOFF_DOWN, k)))
                at++;
        uint32_t lower[TIE_MAX_PICKS];
        int n = down == SWE_PO_LOWER && !rt_unwinding ? picks(lower) : 0;
        if (down == SWE_PO_EACH_OTHER && !rt_unwinding &&
            tie(self, at, of_status(sodra, STATUS_PLAYOFF_DOWN, 0), of_status(self, STATUS_PLAYOFF_DOWN, 0)))
            at++;
        for (int g = 0; g < n && !rt_unwinding; g++)
            if (tie(self, at, lower[g], of_status(groups[g], STATUS_PLAYOFF_DOWN, 0))) at++;
        all = at - 1 == tie_count(up, down);
        if (!rt_unwinding) end_stages(self, all ? NULL : "a tie was not made");
    } else {
        all = 1;                                /* not yet */
    }
    /* The format-row check sees the ties that are not played. */
    if (!all && r && !rt_unwinding) season_shape_form(self, r->season, NULL);
    if (!rt_unwinding) rt_ret_stdcall(0, 0);
}

/* The class's stage (5 the promotion play-off, 6 the relegation play-off) whose news fits a club of a tie: 5 for a group
 * club of a tie with Superettan; 6 for the club that defends its place; 0 for a Lower Division club. */
static int news_stage(uint32_t self, int stage, uint32_t club)
{
    uint32_t pair[2], first = st_league_of(KEY_FIRST);
    if (stage < 1 || !tie_clubs(season_po_stage_at(self, stage), pair) || (pair[0] != club && pair[1] != club)) return -1;
    if (row_of(first, club)) return 6;
    if (row_of(first, pair[0] == club ? pair[1] : pair[0])) return 5;
    return row_of(self, club) || row_of(season_po_stage_at(self, 0), club) ? 6 : 0;
}

/* SweSecond::build_fate_news_text (club index, fate, stage, ...; ret 0x28): the class's words of stage 5 and 6. */
void o_00893160(void);
RT_WRAP(00893160, swe_po_second_news)
{
    uint32_t self = cpu.ecx, table = rd32(g_mem, CLUBS);
    int stage = (int8_t)(rt_arg(2) & 0xff), index = (int)rt_arg(0);
    if (two_groups(self) && stage >= 1 && index >= 0 && index < (int)rd32(g_mem, CLUB_COUNT)) {
        int as = news_stage(self, stage, table + (uint32_t)index * ST_CLUB_SIZE);
        if (as > 0) wr32(g_mem, cpu.esp + 4 + 4 * 2, (uint32_t)as);
    }
    o_00893160();
}

/* SweSecond::set_club_progress (club, stage, three codes; ret 0x14): a tie changes no club's progress in this division
 * (the class reads a stage below 5 as a group, 0x8935f5). */
void o_008935e0(void);
RT_WRAP(008935e0, swe_po_second_progress)
{
    int stage = (int8_t)(rt_arg(1) & 0xff);
    if (two_groups(cpu.ecx) && stage >= 1) rt_ret_stdcall(0, 5);
    else o_008935e0();
}

/* SweSecond::update_staff_records_for_status (thiscall: club, code, stage and 3 more; ret 0x18). */
void o_00892ee0(void);
RT_WRAP(00892ee0, swe_po_second_result)
{
    uint32_t self = cpu.ecx, club = rt_arg(0);
    int code = (int)(rt_arg(1) & 0xff), stage = (int8_t)(rt_arg(2) & 0xff);
    uint32_t pair[2], first = st_league_of(KEY_FIRST);
    if (!two_groups(self) || stage < 1 || !tie_clubs(season_po_stage_at(self, stage), pair) ||
        (pair[0] != club && pair[1] != club)) {
        o_00892ee0();
        return;
    }
    if (code == 1 || code == 2) {
        uint32_t other = pair[0] == club ? pair[1] : pair[0], history = rd32(g_mem, HISTORY);
        set_statuses(self, season_po_stage_at(self, 0), code == 1 ? club : other, code == 1 ? other : club);
        int in_first = row_of(first, club) != 0, with_first = in_first || row_of(first, other) != 0;
        uint32_t record = rd32(g_mem, self + COMP_RECORD);
        int club_above = with_first ? in_first : rd32(g_mem, club + ST_CLUB_DIVISION) == record;
        if (st_readable(history) && code == 1 && !club_above) {
            uint32_t a[3] = {club, with_first ? record : st_comp_of(KEY_LOWER), 0x64};
            st_call_this(F_PROMOTED, history, 3, a);
        } else if (st_readable(history) && code == 2 && club_above) {
            uint32_t a[2] = {club, with_first ? rd32(g_mem, first + COMP_RECORD) : record};
            st_call_this(F_RELEGATED, history, 2, a);
        }
    }
    /* 0: the news of the tie (0x6866ef); -1 none: another code, or a Lower Division club (as 0x8930a3). */
    int news = (code == 1 || code == 2) && news_stage(self, stage, club) > 0;
    if (!rt_unwinding) rt_ret_stdcall(news ? 0 : 0xffffffffu, 6);
}

/* ---- Superettan from the real 2026 ---- */

static int first_marked(uint32_t obj)
{
    const char *f = st_readable(obj) ? season_change_file(obj) : NULL;
    return f && !strcmp(f, "swe_first") && stage_count(obj) == 2;
}

void season_swe_po_rules(uint32_t obj)
{
    const char *f = st_readable(obj) ? season_change_file(obj) : NULL;
    if (!f || strcmp(f, "swe_first") || !season_sizes_on() || stage_now(obj) != -1) return;
    int year = season_change_is_creating() ? season_start_year() : (int16_t)rd16(g_mem, obj + COMP_YEAR);
    const SeasonRule *r = season_changing_rules() ? season_league_edition_row("swe_first", year) : NULL;
    if (r && r->playoffs_text && strstr(r->playoffs_text, "3rd and 4th play off over two legs")) {
        if (!new_slots(obj, 2)) return;
        wr32(g_mem, obj + COMP_STAGE_COUNT, 2);
        g_mem[obj + UP_PLAYOFF] = 2;
    } else if (stage_count(obj) == 2) {
        wr32(g_mem, obj + COMP_STAGE_COUNT, 1);
    }
}

/* SweFirst::advance_stage (thiscall, no arguments). */
void o_0088f310(void);
RT_WRAP(0088f310, swe_po_first_advance)
{
    uint32_t self = cpu.ecx;
    if (!first_marked(self)) {
        o_0088f310();
        return;
    }
    uint32_t prm = st_league_of(KEY_PREMIER);
    if (stage_now(self) < 0) {
        uint32_t third = of_status(self, ST_PLAYOFF, 0), fourth = of_status(self, ST_PLAYOFF, 1);
        if (!has_room(self, 2 * TWO_LEG_DAYS + 1)) {
            /* Only the tie with the Premier club: the class takes the first row of status 1, the 3rd. */
            wr32(g_mem, self + COMP_STAGE_COUNT, 1);
            fprintf(stderr, "recomp: swe play-offs: edition %d: no time for the 3rd v the 4th\n",
                    (int16_t)rd16(g_mem, self + COMP_YEAR));
            cpu.ecx = self;
            o_0088f310();
            return;
        }
        if (!tie(self, 0, fourth, third) && !rt_unwinding) {
            /* The class's tie of the 3rd in its place. */
            wr32(g_mem, self + COMP_STAGE_COUNT, 1);
            cpu.ecx = self;
            o_0088f310();
            return;
        }
    } else if (done(prm)) {                 /* else the next day again, as 0x88f3a8 */
        uint32_t w, l;
        virt(prm, 0x94, 0, NULL);
        if (!rt_unwinding && (!has_room(self, TWO_LEG_DAYS) || !season_po_knockout_winners(season_po_stage_at(self, 0), &w, &l) ||
                              !tie(self, 1, w, of_status(prm, STATUS_PLAYOFF_DOWN, 0))) &&
            !rt_unwinding)
            end_stages(self, "the tie with the Allsvenskan 14th was not made");
    }
    if (!rt_unwinding) rt_ret_stdcall(0, 0);
}

/* The stage of a result of a marked Superettan: 0 the 3rd v the 4th, 1 the tie with the Premier club (the argument
 * becomes the class's stage 0), -1 the table or another object. */
static int first_stage(uint32_t self, uint32_t arg)
{
    int stage = (int8_t)(rt_arg((int)arg) & 0xff);
    if (!first_marked(self) || stage < 0) return -1;
    if (stage == 0) return 0;
    wr32(g_mem, cpu.esp + 4 + 4 * arg, 0);
    return 1;
}

/* SweFirst::update_staff_records_for_status (club, code, stage, ...; ret 0x18). */
void o_0088f600(void);
RT_WRAP(0088f600, swe_po_first_result)
{
    if (first_stage(cpu.ecx, 2) != 0) {
        o_0088f600();
        return;
    }
    rt_ret_stdcall(0xffffffffu, 6);
}

/* SweFirst::build_fate_news_text (club, fate, stage, ...; ret 0x28). vtable +0x48, so ecx is the league. */
void o_0088f7f0(void);
RT_WRAP(0088f7f0, swe_po_first_news)
{
    if (first_stage(cpu.ecx, 2) == 0) rt_jump(F_BASE_NEWS);
    else o_0088f7f0();
}

/* SweFirst::set_club_progress (club, stage, three codes; ret 0x14). */
void o_0088fa10(void);
RT_WRAP(0088fa10, swe_po_first_progress)
{
    first_stage(cpu.ecx, 1);
    o_0088fa10();
}
