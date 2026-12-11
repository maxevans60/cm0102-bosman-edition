/* New divisions (season_divisions.h). Evidence: docs/research/2026-10-20-new-divisions.md. */
#include "win.h"
#include "season_english.h"
#include "../rt_host.h"
#include "season.h"
#include "season_change.h"
#include "season_clubs.h"
#include "season_comps.h"
#include "season_cro_gre_places.h"
#include "season_divisions.h"
#include "season_divisions_ita.h"
#include "season_esp_second.h"
#include "season_names.h"
#include "season_playoffs.h"
#include "season_por_third.h"
#include "season_por_third_plan.h"
#include "season_rules.h"
#include "season_sizes.h"
#include "season_spa_groups.h"
#include "season_spa_playoffs.h"
#include "season_subgroups.h"
#include "season_gre_po.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLUBS 0x00ae23b4u           /* the club table (0x245 bytes a club), clubs then national teams */
#define CLUB_COUNT 0x00ae235cu
#define NATION_COUNT 0x00ae2350u    /* the last 2 x nations rows are national teams */
#define CLUB_SIZE 0x245u
#define CLUB_NATION 0x53u           /* nation pointer */
#define CLUB_DIVISION 0x57u         /* club_comp pointer */
#define CLUB_REPUTATION 0x80u       /* s16 */
#define CLUB_GROUP 0x60u            /* club_comp pointer: the German regional group (GerRegional::create_table 0x5dd8d5) */
#define COMPS 0x00ae23d0u           /* the club_comp table, 0x6b bytes a record (record id x 0x6b, 0x5dbb93..0x5dbba6) */
#define COMP_SIZE 0x6bu
#define NATIONS 0x00ae23a8u         /* the nation table, 0x122 bytes a nation */
#define NATION_SIZE 0x122u
#define NATION_SELECTED 0x11cu      /* bit 0x04: the extra division (create_german_comps 0x8343f0 at 0x8344d5) */
#define EXTRA_DIVISION 0x04u
#define COMP_OBJECTS 0x00adadfcu    /* the competition object of each record id */
#define COMP_SLOTS 0x00adadf8u

#define KEY_GERMANY 0x009cf314u     /* the nation id of Germany (0x5db9c5) */
#define KEY_GER_FIRST 0x009cf54cu
#define KEY_GER_SECOND 0x009cf550u
#define KEY_GER_NORTH 0x009cf55cu   /* German Regional Division North: a group tag at club +0x60 */
#define KEY_GER_REGIONAL 0x009cf564u
#define KEY_LOWER 0x009cf764u       /* A Lower Division */

#define OBJ_RECORD 4u
#define OBJ_OWNER 8u                /* the object that takes the predicted positions (0x5de25f) */
#define OBJ_STAGES 0xcu
#define OBJ_STAGE_COUNT 0x2cu       /* s32: the stages of the league */
#define OBJ_STAGE_NOW 0x30u         /* s32, -1 with no stage */
#define OBJ_COMPLETE 0x4cu          /* 1 when the season is complete (League::update_for_date 0x684a9e) */
#define OBJ_CLUBS 0x3eu
#define OBJ_YEAR 0x40u
#define OBJ_MATCHES 0xa7u
#define OBJ_TABLE 0xb1u
#define OBJ_BELOW 0x20u             /* record id of the division below, -1 for none (GerSecond 0x5df441..0x5df457) */
#define ROW_SIZE 0x3bu
#define ROW_STATUS 0x37u            /* 3: relegated (0x5dba7b) */
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define DATE_SIZE 0x41u             /* a date of the template: +0 s16 day of the year, +2 s16 year (0x68a1a5..0x68a1b7) */

#define MIN_CLUBS 8
#define MAX_LIGA3 24                /* the most clubs of the 3. Liga object (its table is sized from +0x3e, 0x5dd80f) */
#define POOL_MAX 200                /* the pool of new clubs of the lowest tier (cmp di, 0xc8 at 0x5dba17) */

/* Functions of the original (tools/recomp/callbacks.py). */
#define F_MALLOC 0x00944e46u        /* cdecl (size) */
#define GER_REGIONAL_VTABLE 0x0096b250u
#define F_FREE 0x009452cau          /* cdecl (block) */
#define F_PROMOTE 0x00689c80u       /* league_promote_and_relegate, stdcall (upper, lower, expire, pairwise, up, down) */
#define F_MOVE 0x006830b0u          /* League::move_club_to_division, thiscall (club, record, 1), ret 0xc */
#define F_RELEGATE 0x006831a0u      /* League::relegate_club_to_division, thiscall (club, record, 1), ret 0xc */
#define F_PICK 0x004afbd0u          /* sort a club list for the new clubs of a tier, cdecl (list, count, need) */
#define F_SENIOR 0x00540a50u        /* the senior side of a club, cdecl (club, &flag, 1) */
#define F_QSORT 0x00945333u         /* qsort, cdecl (base, count, width, compare) */
#define F_BY_POSITION 0x004b07d0u   /* the compare of GerRegional's predicted positions (0x5de239) */
#define F_SET_POSITION 0x004a2540u  /* set a predicted position, thiscall (club, position), ret 8 */
#define F_BY_LATITUDE 0x0053fd40u   /* the compare of the Spanish and Portuguese group deals (push at 0x85067f, 0x7d02c5) */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int divisions_on(void)
{
    static int off = -1;
    if (off < 0) off = getenv("RECOMP_NEW_DIVISIONS") && !strcmp(getenv("RECOMP_NEW_DIVISIONS"), "off");
    return !off && season_game_changes();
}

int season_divisions_on(void) { return divisions_on(); }

static int logging(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_DIVISION_LOG") && *getenv("RECOMP_DIVISION_LOG");
    return on;
}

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

static uint32_t game_malloc(uint32_t size)
{
    uint32_t a[1] = {size};
    uint32_t p = call_cdecl(F_MALLOC, 1, a);
    if (rt_unwinding || !readable(p)) return 0;
    memset(g_mem + p, 0, size);
    return p;
}

static void game_free(uint32_t p)
{
    uint32_t a[1] = {p};
    if (p) call_cdecl(F_FREE, 1, a);
}

/* The record of a key id, or 0. */
static uint32_t record_of(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key);
    uint32_t comps = rd32(g_mem, COMPS);
    if (id < 0 || !readable(comps)) return 0;
    return comps + (uint32_t)id * COMP_SIZE;
}

/* The object of a key id (g_comp_object_table [0xadadfc] at its record id, below [0xadadf8]), or 0. */
static uint32_t object_of(uint32_t key)
{
    int32_t id = (int32_t)rd32(g_mem, key), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    uint32_t table = rd32(g_mem, COMP_OBJECTS);
    if (id < 0 || id >= slots || !readable(table)) return 0;
    uint32_t o = rd32(g_mem, table + 4u * (uint32_t)id);
    return readable(o) ? o : 0;
}

/* The rows of a file in a season; after the last season of the file the last rows stay, with no end year (the
 * after-table rule, Q248). */
static const SeasonRule *row_in(const char *file, int season, int n)
{
    int s = season_rules_last_season(season, file);
    return s ? season_rules_find(s, file, n) : NULL;
}

/* 1 when the rules of a row give play-off places (a text, not a code such as none or n/a). */
static int has_playoff(const SeasonRule *r)
{
    const char *p = r ? r->playoffs : NULL;
    return p && *p && strcmp(p, "none") && strcmp(p, "na") && strcmp(p, "n/a") && strcmp(p, "unknown") &&
           strcmp(p, "not_held");
}

/* The season of the rules of an object: the start season at a new game and with changing rules off (Q232),
 * else the edition it holds (+0x40). */
static int season_of(uint32_t obj)
{
    if (!season_changing_rules() || season_change_is_creating()) return season_start_year();
    return (int16_t)rd16(g_mem, obj + OBJ_YEAR);
}

/* The season that a top league starts after its season change code (GerFirst::start_new_season 0x5db4a0 adds
 * 1 to +0x40 at 0x5db52a, after the exchange and the split). */
static int next_season_of(uint32_t top)
{
    if (!season_changing_rules()) return season_start_year();
    return (int16_t)rd16(g_mem, top + OBJ_YEAR) + 1;
}

/* The clubs whose division is a record. */
static int clubs_in(uint32_t rec)
{
    uint32_t table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT), n = 0;
    if (!rec || !readable(table)) return 0;
    for (int i = 0; i < count; i++) n += rd32(g_mem, table + (uint32_t)i * CLUB_SIZE + CLUB_DIVISION) == rec;
    return n;
}


/* ---- Germany: the 3. Liga in the GerRegional object (20a) ---- */

/* The 3. Liga row of a season: the ger_regional rows of the season are one row (the two Regionalliga rows of
 * 2001/02 to 2007/08 are two, docs/research/rules-0.6.0/ger.tsv). */
static const SeasonRule *liga3_row(int season)
{
    const SeasonRule *r = row_in("ger_regional", season, 0);
    if (!r || row_in("ger_regional", season, 1)) return NULL;
    return r->clubs >= MIN_CLUBS && r->clubs <= MAX_LIGA3 ? r : NULL;
}

/* 1 when a nation (key id of its nation id) has the extra division flag. */
static int nation_flag(uint32_t key)
{
    uint32_t nations = rd32(g_mem, NATIONS);
    int32_t id = (int32_t)rd32(g_mem, key);
    if (!readable(nations) || id < 0) return 0;
    return (g_mem[nations + (uint32_t)id * NATION_SIZE + NATION_SELECTED] & EXTRA_DIVISION) != 0;
}

static int ger_flag(void) { return nation_flag(KEY_GERMANY); }

/* 1 when a GerRegional object holds the 3. Liga in the season of its rules. */
static int liga3_object(uint32_t obj)
{
    return divisions_on() && readable(obj) && liga3_row(season_of(obj)) != NULL;
}

/* 1 when a GerRegional object has no South group: no stage (+0x30 -1), or its stage is the 3. Liga's tie with the 2.
 * Bundesliga (season_playoffs.c, 0.7.4 slice 8), a Cup_Stage (type 1 at +0x43, Cup_Stage::Cup_Stage 0x522e87). The
 * South group is a League_Stage (type 2, League_Stage::League_Stage 0x68b236). */
#define STAGE_TYPE 0x43u
#define STAGE_CUP 1
static int no_stage(uint32_t obj)
{
    if ((int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) < 0) return 1;
    uint32_t stages = rd32(g_mem, obj + OBJ_STAGES), st = readable(stages) ? rd32(g_mem, stages) : 0;
    return readable(st) && g_mem[st + STAGE_TYPE] == STAGE_CUP;
}

/* The 3. Liga's club count: the clubs that its division holds (the club moves of a new game give the row's
 * count; later the game's results decide, Q247), within 8 and 24. create_schedule runs before create_table
 * (set_up_rules 0x5dd9f0 calls vtable +0x3c at 0x5dda7d), so both take it from the division. */
static int liga3_count(uint32_t obj)
{
    int n = clubs_in(rd32(g_mem, obj + OBJ_RECORD));
    return n < MIN_CLUBS ? 0 : n > MAX_LIGA3 ? MAX_LIGA3 : n;
}

uint32_t rt_ger_regional_clubs(uint32_t obj, uint32_t original)
{
    if (!liga3_object(obj)) return original;
    int n = liga3_count(obj);
    if (!n) return original;
    if (logging())
        fprintf(stderr, "recomp: new divisions: 3. Liga %d: %d clubs (class %u)\n", season_of(obj), n, original);
    wr16(g_mem, obj + OBJ_MATCHES, 0xffffu);       /* as create_table at 0x5dd815 */
    return (uint32_t)n;
}

/* GerRegional::create_schedule 0x5dcef0 (thiscall: stage, &count, &code, &flag; ret 0x10): a template of 34
 * dates (D at 0x5dcf12; the writes of 0x68a160 fill dates 0 to 33 only). A 3. Liga of n clubs plays 2 (n - 1)
 * rounds (meetings 2 at 0x5dda00), 38 for 20. The new template takes the 34 dates and puts each extra round
 * on the Wednesday after a Saturday of the template whose next date is at least a week later, spread over the
 * season. The template is in the game's heap; the old one is freed. */
void o_005dcef0(void);
RT_WRAP(005dcef0, ger_regional_schedule)
{
    uint32_t self = cpu.ecx, count_at = rt_arg(1);
    int stage = (int8_t)(rt_arg(0) & 0xff);
    o_005dcef0();
    if (rt_unwinding || stage != -1 || !liga3_object(self)) return;
    uint32_t old = cpu.eax;
    int have = (int16_t)rd16(g_mem, count_at), n = liga3_count(self);
    int rounds = 2 * (n + (n & 1) - 1);
    if (!readable(old) || !readable(count_at) || have <= 0 || rounds <= have) return;
    uint32_t tmpl = game_malloc((uint32_t)rounds * DATE_SIZE);
    if (!tmpl) return;
    int extra = rounds - have, k = 0, done = 0;
    for (int i = 0; i < have; i++) {
        memcpy(g_mem + tmpl + (uint32_t)k * DATE_SIZE, g_mem + old + (uint32_t)i * DATE_SIZE, DATE_SIZE);
        k++;
        /* An extra round after date i when i is at or past the next even spread point. */
        if (done < extra && i + 1 < have && i >= (done + 1) * have / (extra + 1)) {
            uint32_t a = old + (uint32_t)i * DATE_SIZE, b = a + DATE_SIZE;
            int day = (int16_t)rd16(g_mem, a), year = (int16_t)rd16(g_mem, a + 2);
            int next = (int16_t)rd16(g_mem, b), next_year = (int16_t)rd16(g_mem, b + 2);
            if (year == next_year && next - day >= 7 && day + 4 < 365) {
                memcpy(g_mem + tmpl + (uint32_t)k * DATE_SIZE, g_mem + a, DATE_SIZE);
                wr16(g_mem, tmpl + (uint32_t)k * DATE_SIZE, (uint16_t)(day + 4));
                k++;
                done++;
            }
        }
    }
    if (done < extra) {                 /* not enough room: keep the original template */
        game_free(tmpl);
        return;
    }
    game_free(old);
    wr16(g_mem, count_at, (uint16_t)k);
    cpu.eax = tmpl;
    if (logging()) fprintf(stderr, "recomp: new divisions: 3. Liga: %d dates for %d clubs\n", k, n);
}

/* The 3. Liga's places of its row. The play-off of the 3rd against the 16th of the 2. Bundesliga (0.7.4 slice 8, item
 * P04) is the tie of season_playoffs.c, with changing rules on: 1 play-off place (+0xbf) and the stage count 1. Without
 * the tie (changing rules off, or no 2. Bundesliga linked above) its place goes up directly (the nearest form of slice
 * 19), and the 2. Bundesliga takes the same count down (season_divisions_rules), so the pairs of 0x689c80 stay even.
 * GerRegional's set_up_rules is not one of season_sizes.c's wraps, so the places are set here: from the wrap below at
 * each season start, and from the 2. Bundesliga's rules (season_divisions_rules) at a new game, when the object table
 * holds both divisions. A season of the 3. Liga with no tie has no stage: the count goes back to 0, as the South wrap
 * below sets it, or League::update_for_date 0x6847c0 would wait for a stage that never comes (0x6849d1..0x6849da). */
static void liga3_places(uint32_t self)
{
    const SeasonRule *r = liga3_row(season_of(self));
    if (!r) return;
    g_mem[self + UP_PLAYOFF] = 0;
    g_mem[self + DOWN_PLAYOFF] = 0;
    int tie = season_playoffs_tie_rules(self);
    if (rt_unwinding) return;
    if (r->up >= 0) g_mem[self + UP] = (uint8_t)(r->up + (tie ? 0 : has_playoff(r)));
    if (r->down >= 0) g_mem[self + DOWN] = (uint8_t)r->down;
    if (!tie && (int32_t)rd32(g_mem, self + OBJ_STAGE_COUNT) == 1 && no_stage(self)) {
        uint32_t stages = rd32(g_mem, self + OBJ_STAGES);
        if (readable(stages)) wr32(g_mem, stages, 0);
        wr32(g_mem, self + OBJ_STAGE_NOW, 0xffffffffu);
        wr32(g_mem, self + OBJ_STAGE_COUNT, 0);
    }
}

/* GerRegional::set_up_rules 0x5dd9f0 (thiscall): the places of the 3. Liga row (liga3_places). */
void o_005dd9f0(void);
RT_WRAP(005dd9f0, ger_regional_rules)
{
    uint32_t self = cpu.ecx;
    o_005dd9f0();
    if (rt_unwinding || !liga3_object(self)) return;
    liga3_places(self);
}


/* GerRegional's South group (create_south_stage 0x5ddc50, thiscall (slot), ret 4): no group in the 3. Liga. The
 * stage slot is cleared, +0x30 stays -1 and +0x2c is 0, so the save, the load and the destructor (0x5dce80) see no
 * stage and the season ends as a league's with no stages. In a season of the tie with the 2. Bundesliga (0.7.4 slice
 * 8) the set_up_rules that follows sets +0x2c to 1 again (liga3_places), and the tie's Cup_Stage takes the slot when
 * the table is complete (+0x30 0). */
void o_005ddc50(void);
RT_WRAP(005ddc50, ger_regional_south)
{
    uint32_t self = cpu.ecx;
    if (!liga3_object(self)) {
        o_005ddc50();
        return;
    }
    uint32_t stages = rd32(g_mem, self + OBJ_STAGES);
    if (readable(stages)) wr32(g_mem, stages, 0);
    wr32(g_mem, self + OBJ_STAGE_NOW, 0xffffffffu);
    /* No stage at all: the stage count +0x2c (1 from the constructor, 0x5dcc3d) goes to 0. With 1,
     * League::update_for_date 0x6847c0 took -1 < 0 as a stage to come (0x6849d1..0x6849da), called the empty
     * advance_stage and skipped the season's end: the history (Club_History::record_comp_season 0x442e80 at
     * 0x6849fa), the honours (vtable +0x30 at 0x684a8f) and the complete flag +0x4c (0x684a9e). */
    wr32(g_mem, self + OBJ_STAGE_COUNT, 0);
    rt_ret_stdcall(0, 1);
}

/* After League::load 0x687b10 of a GerRegional object (vtable 0x96b250, set at 0x5dcc17 before the load call at
 * 0x5dcc25) that holds the 3. Liga: a save of a season with no tie keeps +0x2c 0 (a season of the tie keeps 1, and
 * the load makes its array and its Cup_Stage, type 1), so the load makes no stage array (0x688e49) and +0xc
 * stays 0, where a new game has the constructor's one slot (0x5dcc44) cleared above. GerFirst's season start
 * reads that slot with no test (0x5dbf7f..0x5dbf82, called at 0x5db4c1). A cleared slot again (load sweep). */
void season_divisions_loaded(uint32_t obj)
{
    if (!readable(obj) || rd32(g_mem, obj) != GER_REGIONAL_VTABLE || !liga3_object(obj)) return;
    if (readable(rd32(g_mem, obj + OBJ_STAGES))) return;
    uint32_t slot = game_malloc(4);
    if (slot) wr32(g_mem, obj + OBJ_STAGES, slot);
}

/* The clubs of a table (+0x3e rows of 0x3b bytes at +0xb1, the club at +0). */
static uint32_t row_club(uint32_t league, int i)
{
    return rd32(g_mem, rd32(g_mem, league + OBJ_TABLE) + (uint32_t)i * ROW_SIZE);
}

/* GerRegional::set_predicted_positions 0x5de130 (thiscall): the original sorts North and the South stage
 * (0x5de1f3..0x5de27b) and gives positions 1, 3, 5, ... to each. The 3. Liga sorts its one table and gives
 * 1, 2, 3, ... */
void o_005de130(void);
RT_WRAP(005de130, ger_regional_positions)
{
    uint32_t self = cpu.ecx;
    if (!liga3_object(self) || !no_stage(self)) {
        o_005de130();
        return;
    }
    uint32_t owner = rd32(g_mem, self + OBJ_OWNER);
    int n = (int16_t)rd16(g_mem, self + OBJ_CLUBS);
    uint32_t list = readable(owner) && n > 0 ? game_malloc(4u * (uint32_t)n) : 0;
    if (list) {
        for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, row_club(self, i));
        uint32_t q[4] = {list, (uint32_t)n, 4u, F_BY_POSITION};
        call_cdecl(F_QSORT, 4, q);
        for (int i = 0; i < n && !rt_unwinding; i++) {
            uint32_t a[2] = {rd32(g_mem, list + 4u * (uint32_t)i), (uint32_t)(i + 1)};
            call_this(F_SET_POSITION, owner, 2, a);
        }
        game_free(list);
    }
    rt_ret_cdecl(0);
}

/* GerRegional::get_club_array 0x5ddff0 (thiscall: &array, &count; ret 8): 36 slots for North and South
 * (0x5de005..0x5de018). The 3. Liga gives its own clubs. */
void o_005ddff0(void);
RT_WRAP(005ddff0, ger_regional_clubs)
{
    uint32_t self = cpu.ecx, array_at = rt_arg(0), count_at = rt_arg(1);
    if (!liga3_object(self) || !no_stage(self)) {
        o_005ddff0();
        return;
    }
    int n = (int16_t)rd16(g_mem, self + OBJ_CLUBS);
    uint32_t list = n > 0 ? game_malloc(4u * (uint32_t)n) : 0;
    for (int i = 0; list && i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, row_club(self, i));
    wr32(g_mem, array_at, list);
    wr16(g_mem, count_at, (uint16_t)(list ? n : 0));
    rt_ret_stdcall(list, 2);
}

static void vcall(uint32_t obj, uint32_t slot)
{
    if (readable(obj)) call_this(rd32(g_mem, rd32(g_mem, obj) + slot), obj, 0, NULL);
}

/* GerFirst::process_promotion_relegation_chain 0x5db6c0 (thiscall (arg), ret 4): the original moves the 2.
 * Bundesliga's clubs to North at 0x5db76f and to the South stage at 0x5db79c, which it reads with no test. With
 * the 3. Liga (no stage) the chain is the same less the South stage. */
void o_005db6c0(void);
RT_WRAP(005db6c0, ger_chain)
{
    uint32_t self = cpu.ecx, reg = object_of(KEY_GER_REGIONAL);
    if (!divisions_on() || !reg || !no_stage(reg) || !liga3_object(reg)) {
        o_005db6c0();
        return;
    }
    uint32_t first = object_of(KEY_GER_FIRST), second = object_of(KEY_GER_SECOND);
    vcall(first, 0xa4);
    vcall(second, 0xa4);
    uint32_t a[6] = {first, second, 1, 1, 0xffffffffu, 0xffffffffu};
    if (first && second && !rt_unwinding) call_this(F_PROMOTE, self, 6, a);
    vcall(reg, 0xa4);
    uint32_t b[6] = {second, reg, 1, 1, 0xffffffffu, 0xffffffffu};
    if (second && !rt_unwinding) call_this(F_PROMOTE, self, 6, b);
    rt_ret_stdcall(0, 1);
}

/* 1 when a club belongs to the pool of new clubs of the lowest German tier, as 0x5db9bc..0x5dba13: a German club
 * with no division or in A Lower Division whose senior side (0x540a50) is not in German Regional or A Lower
 * Division, or has none. */
static int pool_club(uint32_t club, uint32_t flag_at, int32_t germany, int32_t lower, int32_t regional)
{
    uint32_t nation = rd32(g_mem, club + CLUB_NATION), div = rd32(g_mem, club + CLUB_DIVISION);
    if (!readable(nation) || (int32_t)rd32(g_mem, nation) != germany) return 0;
    if (div && (int32_t)rd32(g_mem, div) != lower) return 0;
    wr32(g_mem, flag_at, 0);
    uint32_t a[3] = {club, flag_at, 1};
    uint32_t senior = call_cdecl(F_SENIOR, 3, a);
    if (rt_unwinding || !senior || rd32(g_mem, flag_at)) return 1;
    uint32_t sdiv = rd32(g_mem, senior + CLUB_DIVISION);
    if (!sdiv) return 0;
    int32_t id = (int32_t)rd32(g_mem, sdiv);
    return id != regional && id != lower;
}

/* GerFirst's exchange of the lowest tier, ger_first_exchange_regional_lower_division_clubs 0x5db980 (thiscall,
 * ret): the relegated rows of North and South go to A Lower Division (0x5dba9e) and as many clubs come from the
 * pool (0x5dbb6f, 0x5dbbae). In a season of the 3. Liga the division ends at the count of its row: the relegated
 * rows of each table leave, then (the change from two groups, 2007/08 to 2008/09) the clubs below the row's count
 * leave by table position, North and South in turn, the clubs of the 2. Bundesliga first; then the pool fills it
 * to the count. Leavers go to A Lower Division as in the original (the German Cup takes its lower clubs from
 * there, 0x5d94c6). */
void o_005db980(void);
RT_WRAP(005db980, ger_exchange)
{
    uint32_t self = cpu.ecx, reg = object_of(KEY_GER_REGIONAL);
    const SeasonRule *r = divisions_on() && reg ? liga3_row(next_season_of(self)) : NULL;
    if (!r) {
        o_005db980();
        return;
    }
    int32_t germany = (int32_t)rd32(g_mem, KEY_GERMANY), lower = (int32_t)rd32(g_mem, KEY_LOWER);
    int32_t regional = (int32_t)rd32(g_mem, KEY_GER_REGIONAL);
    uint32_t lower_rec = record_of(KEY_LOWER), reg_rec = record_of(KEY_GER_REGIONAL);
    uint32_t table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT);
    if (!lower_rec || !reg_rec || !readable(table) || count <= 0) {
        rt_ret_cdecl(0);
        return;
    }
    /* The pool, before any club leaves (as the original). */
    uint32_t pool = game_malloc(4u * POOL_MAX + 4u), flag_at = pool + 4u * POOL_MAX;
    int npool = 0;
    for (int i = 0; pool && i < count && npool < POOL_MAX && !rt_unwinding; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE;
        if (pool_club(club, flag_at, germany, lower, regional)) wr32(g_mem, pool + 4u * (uint32_t)npool++, club);
    }
    /* The tables: North, and the South stage while it exists (the change from two groups). */
    uint32_t tables[2] = {reg, 0};
    uint32_t stages = rd32(g_mem, reg + OBJ_STAGES);
    if (!no_stage(reg) && readable(stages) && readable(rd32(g_mem, stages))) tables[1] = rd32(g_mem, stages);
    int out = 0, cut = 0, in = 0;
    for (int t = 0; t < 2; t++) {
        uint32_t lg = tables[t];
        int n = lg ? (int16_t)rd16(g_mem, lg + OBJ_CLUBS) : 0;
        for (int i = 0; i < n && !rt_unwinding; i++) {
            uint32_t row = rd32(g_mem, lg + OBJ_TABLE) + (uint32_t)i * ROW_SIZE, club = rd32(g_mem, row);
            if (g_mem[row + ROW_STATUS] != 3 || rd32(g_mem, club + CLUB_DIVISION) != reg_rec) continue;
            uint32_t a[3] = {club, lower_rec, 1};
            call_this(F_RELEGATE, self, 3, a);
            wr32(g_mem, club + CLUB_GROUP, 0);
            out++;
        }
    }
    /* Too many: the clubs of the tables below the count leave, by position, North and South in turn. */
    int now = clubs_in(reg_rec), want = r->clubs;
    int most = (tables[0] ? (int16_t)rd16(g_mem, tables[0] + OBJ_CLUBS) : 0);
    if (tables[1] && (int16_t)rd16(g_mem, tables[1] + OBJ_CLUBS) > most) most = (int16_t)rd16(g_mem, tables[1] + OBJ_CLUBS);
    if (now > want) {
        /* Count the kept clubs from the top: those that are not in a table (the 2. Bundesliga's) first. */
        int place = now;
        for (int t = 0; t < 2; t++) {
            uint32_t lg = tables[t];
            int n = lg ? (int16_t)rd16(g_mem, lg + OBJ_CLUBS) : 0;
            for (int i = 0; i < n; i++)
                if (rd32(g_mem, row_club(lg, i) + CLUB_DIVISION) == reg_rec) place--;
        }
        /* place: the clubs of the division in no table. Walk the positions down, North then South. */
        for (int i = 0; i < most && !rt_unwinding; i++)
            for (int t = 0; t < 2; t++) {
                uint32_t lg = tables[t];
                if (!lg || i >= (int16_t)rd16(g_mem, lg + OBJ_CLUBS)) continue;
                uint32_t club = row_club(lg, i);
                if (rd32(g_mem, club + CLUB_DIVISION) != reg_rec) continue;
                if (place < want) {
                    place++;
                    continue;
                }
                uint32_t a[3] = {club, lower_rec, 1};
                call_this(F_RELEGATE, self, 3, a);
                wr32(g_mem, club + CLUB_GROUP, 0);
                cut++;
            }
    }
    now = clubs_in(reg_rec);
    int need = want - now;
    if (need > npool) {
        fprintf(stderr, "recomp: new divisions: 3. Liga: %d new clubs needed, the pool holds %d\n", need, npool);
        need = npool;
    }
    if (need > 0 && !rt_unwinding) {
        uint32_t a[3] = {pool, (uint32_t)npool, (uint32_t)need};
        call_cdecl(F_PICK, 3, a);
        for (int i = 0; i < npool && in < need && !rt_unwinding; i++) {
            uint32_t m[3] = {rd32(g_mem, pool + 4u * (uint32_t)i), reg_rec, 1};
            call_this(F_MOVE, self, 3, m);
            in++;
        }
    }
    game_free(pool);
    /* The season that ends (+0x4c set by League::update_for_date at 0x684a9e when it ended with its history),
     * for tests/seasons/new_divisions_check.py; -1 for the change from two groups (the Regionalliga's season). */
    int complete = liga3_row((int16_t)rd16(g_mem, reg + OBJ_YEAR)) ? g_mem[reg + OBJ_COMPLETE] : -1;
    fprintf(stderr, "recomp: new divisions: 3. Liga %d: %d relegated, %d cut, %d new clubs from %d, %d clubs; season "
                    "%d complete %d, stages %d and %d\n", next_season_of(self), out, cut, in, npool, clubs_in(reg_rec),
            (int16_t)rd16(g_mem, reg + OBJ_YEAR), complete, (int32_t)rd32(g_mem, reg + OBJ_STAGE_COUNT),
            (int32_t)rd32(g_mem, reg + OBJ_STAGE_NOW));
    rt_ret_cdecl(0);
}

/* ger_first_split_regional_north_south 0x5dbbd0 (thiscall, ret): the original splits German Regional into 18
 * North and 18 South clubs by latitude and stops at ger_first.cpp 1049 (0x5dbcd4) with fewer than 36. In a season
 * of the 3. Liga every club of the division takes the North tag, the group of the one table
 * (GerRegional::create_table takes the North clubs, 0x5dd8dc..0x5dd8f1). */
void o_005dbbd0(void);
RT_WRAP(005dbbd0, ger_split)
{
    uint32_t self = cpu.ecx, reg = object_of(KEY_GER_REGIONAL);
    if (!divisions_on() || !reg || !liga3_row(next_season_of(self))) {
        o_005dbbd0();
        return;
    }
    uint32_t reg_rec = record_of(KEY_GER_REGIONAL), north = record_of(KEY_GER_NORTH), table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT);
    for (int i = 0; reg_rec && north && readable(table) && i < count; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE;
        if (rd32(g_mem, club + CLUB_DIVISION) == reg_rec) wr32(g_mem, club + CLUB_GROUP, north);
    }
    rt_ret_cdecl(0);
}

/* ---- Spain and Portugal: Primera Federación and Liga 3 in the Segunda B objects (20c, Q291) ---- */

/* One tier 3 object of groups: its own table is group 1, League_Stage objects in its stage slots (+0xc) are the
 * others. The original builds 4 groups of 20 in Spain (SpaSecondB: stages 0 to 2, 0x857210 called for 0, 1, 2 at
 * 0x85614c and 0x85712a) and 3 zones of 20 in Portugal (PorSecondB: stages 0 and 1, 0x7d2870 at 0x7d1b2c and
 * 0x7d284a). From 2021/22 both have 2 groups: group 1 and stage 0. */
typedef struct {
    const char *file;           /* the rules table file */
    uint32_t key;               /* the parent record (the object's record) */
    uint32_t top_key, second_key;
    uint32_t groups[2];         /* the group records of group 1 and stage 0 (club +0x60) */
    uint32_t ended[2];          /* the group records that end: their clubs go to no division (Q290) */
    const char *group_names[2], *ended_names[2];
    uint32_t nation_key;
    uint32_t out_key;           /* the division of relegated clubs (0x8503e4: A Lower Division; 0x7d010f: Third) */
    uint32_t pool_key;          /* a second pool division besides A Lower Division (0 for none) */
    int min_clubs, max_clubs;   /* the new form: a row with this many clubs in all */
} GroupTier;

static const GroupTier SPAIN = {
    "spa_second_b", 0x009cf7b8u, 0x009cf624u, 0x009cf628u,
    {0x009cf62cu, 0x009cf630u}, {0x009cf634u, 0x009cf638u},
    {"Spanish Second Division B1", "Spanish Second Division B2"},
    {"Spanish Second Division B3", "Spanish Second Division B4"},
    0x009cf488u, KEY_LOWER, 0, 32, 48,
};
static const GroupTier PORTUGAL = {
    "por_second_b", 0x009cf7c0u, 0x009cf60cu, 0x009cf610u,
    {0x009cf614u, 0x009cf618u}, {0x009cf61cu, 0},
    {"Portuguese Second Division B North", "Portuguese Second Division B Central"},
    {"Portuguese Second Division B South", NULL},
    0x009cf434u, 0x009cf620u, 0x009cf620u, 16, 30,
};

/* The row of the new form in a season, or NULL (Spain 2020/21 plays the five groups of 0.7.4 S14, season_spa_groups.c,
 * season_subgroups.c and season_spa_playoffs.c). */
static const SeasonRule *group_row(const GroupTier *g, int season)
{
    const SeasonRule *r = row_in(g->file, season, 0);
    return r && r->clubs >= g->min_clubs && r->clubs <= g->max_clubs && !(r->clubs & 1) ? r : NULL;
}

static const GroupTier *group_tier(uint32_t obj)
{
    if (!readable(obj)) return NULL;
    const char *f = season_change_file(obj);
    return !strcmp(f, SPAIN.file) ? &SPAIN : !strcmp(f, PORTUGAL.file) ? &PORTUGAL : NULL;
}

/* The clubs a group plays with in the season of an object (each group half of the row). */
static int group_size(const GroupTier *g, int season)
{
    const SeasonRule *r = group_row(g, season);
    return r ? r->clubs / 2 : 0;
}

/* The places of a group. Spain: the winner of each group goes up and the 2 play-off places go to the two
 * runners-up (Q521); 5 down in each group. Portugal: the winners of the two promotion series go up, so one a
 * series (Q521); the row's down count shared by the two series. */
static void group_places(const GroupTier *g, const SeasonRule *r, int *up, int *down, int *playoff)
{
    *playoff = 0;
    if (g == &SPAIN) {
        int po;
        *up = r->up >= 0 ? (r->up + (has_playoff(r) ? 2 : 0)) / 2 : 1;
        *down = r->down >= 0 ? r->down : 0;
        /* 0.7.4 slice 11 (P21): the winner up and the 2nd to 5th to the play-off of season_spa_playoffs.c. */
        if (season_spa_po_group_places(r->season, up, &po)) *playoff = po;
    } else {
        *up = r->up >= 0 ? r->up / 2 : 1;
        *down = r->down >= 0 ? r->down / 2 : 2;
    }
}

static int group_new_form(uint32_t obj)
{
    const GroupTier *g = group_tier(obj);
    return divisions_on() && g && group_row(g, season_of(obj)) != NULL;
}

int season_divisions_group_form(uint32_t obj) { return group_new_form(obj); }

int season_divisions_por_tier(int season)
{
    if (!divisions_on() || !nation_flag(PORTUGAL.nation_key)) return 0;
    return group_row(&PORTUGAL, season) ? 2 : 1;
}

/* ---- Portugal's real series (0.7.4 slice 12c, audit C finding 15, L28) ----
 *
 * From 2002/03 to 2020/21 the real third tier had 3 to 8 series of other sizes than the class's three zones of 20
 * (58 clubs in 4 series in 2005/06, 80 in 8 in 2013/14, 96 in 8 in 2020/21: the clubs text of the rows). With changing
 * rules on, the object plays them: its own table is series A (the northernmost), stage slot k series k + 1. The season
 * change brings the tier to the row's clubs (group_refill); create_table 0x7d2400 is wrapped to deal them, sorted by the
 * compare of the class's own deal (0x53fd40: PorPrm 0x7d0210 gives the first 20 of its order to South, 0x7d02e9). The
 * class builds slots 0 and 1; the wrap of its builder 0x7d2870 builds the others with the same code: the clubs of one
 * series alone hold the group tag (+0x60) that the builder looks for (0x7d2951..0x7d2957). */
#define SERIES_MAX 8
#define STAGE_GROUP_A 0x41f     /* the stage names "Group A" to "Group H" (season_uefa.c, 0x4dabd3) */

static int series_of(int season, int *sizes)
{
    const char *off = getenv("RECOMP_POR_SERIES");
    if ((off && !strcmp(off, "off")) || !divisions_on() || !season_changing_rules() || !nation_flag(PORTUGAL.nation_key))
        return 0;
    const SeasonRule *r = row_in(PORTUGAL.file, season, 0);
    return r ? season_por_third_series(r->clubs_text, sizes) : 0;
}

int season_divisions_por_series(int season, int *sizes) { return series_of(season, sizes); }

/* 1 when the object plays fewer series than the row's n (L28: series without clubs are left out; no second stage, so +0x30
 * stays at the last series). The class's zones and an earlier build's games have 20 clubs in the own table and slot 0. One
 * series: +0x2c 0 (por_group_build), so an object in its constructor (the class's count) is not one. */
static int series_fewer(uint32_t obj, int n)
{
    int now = (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW), m = now + 2, own = (int16_t)rd16(g_mem, obj + OBJ_CLUBS);
    uint32_t arr = rd32(g_mem, obj + OBJ_STAGES);
    if (m < 1 || m >= n || own < 2 || own > 20) return 0;
    if (m == 1) return own < 20 && !rd32(g_mem, obj + OBJ_STAGE_COUNT);
    if (!readable(arr) || !rt_is_block(arr) || rt_block_size(arr) < 4u * (uint32_t)(m - 1)) return 0;
    for (int i = 0; i < m - 1; i++) {
        uint32_t s = rd32(g_mem, arr + 4u * (uint32_t)i);
        if (!readable(s) || !season_spa_po_is_group(s)) return 0;
        int k = (int16_t)rd16(g_mem, s + OBJ_CLUBS);
        if (k < 2 || k > 20 || (!i && own == 20 && k == 20)) return 0;
    }
    return 1;
}

int season_divisions_por_layout(uint32_t obj)
{
    int sizes[SERIES_MAX];
    if (!readable(obj) || group_tier(obj) != &PORTUGAL) return 0;
    int n = series_of(season_of(obj), sizes);
    uint32_t arr = rd32(g_mem, obj + OBJ_STAGES);
    if (n && series_fewer(obj, n)) return (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) + 2;
    /* At most the row's sizes: a series can lack clubs (L28). The class's zones of 20 are over every row's size. */
    if (!n || (int16_t)rd16(g_mem, obj + OBJ_CLUBS) > sizes[0] || !readable(arr) || !rt_is_block(arr) ||
        rt_block_size(arr) < 4u * (uint32_t)(n - 1) || (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW) < n - 2)
        return 0;
    for (int i = 0; i < n - 1; i++) {
        uint32_t s = rd32(g_mem, arr + 4u * (uint32_t)i);
        if (!readable(s) || (int16_t)rd16(g_mem, s + OBJ_CLUBS) > sizes[i + 1]) return 0;
    }
    return n;
}

static int group_pool_club(const GroupTier *g, uint32_t club, uint32_t flag_at);

static int series_slot = -1;        /* the slot that the builder makes now */

/* The clubs of the tier in the order of the deal, north to south. Returns the count (list a game block of 96 clubs). */
static int series_clubs(uint32_t rec, uint32_t list)
{
    uint32_t table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT), n = 0;
    for (int i = 0; i < count && n < 128; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE;
        if (rd32(g_mem, club + CLUB_DIVISION) == rec) wr32(g_mem, list + 4u * (uint32_t)n++, club);
    }
    uint32_t q[4] = {list, (uint32_t)n, 4u, F_BY_LATITUDE};
    if (n > 1) call_cdecl(F_QSORT, 4, q);
    for (int i = 0; i < n / 2 && !rt_unwinding; i++) {
        uint32_t a = list + 4u * (uint32_t)i, b = list + 4u * (uint32_t)(n - 1 - i), x = rd32(g_mem, a);
        wr32(g_mem, a, rd32(g_mem, b));
        wr32(g_mem, b, x);
    }
    return n;
}

/* The clubs of the tier in the order of the series (series A first), made by series_table for the builder of the same
 * season: create_table 0x7d2400 and the builder 0x7d2870 run in one constructor or start_new_season (0x7d19dc and
 * 0x7d1b25, 0x7d275c and 0x7d2844). */
static uint32_t series_list[128];

/* The sizes that series_table gave the season it built last: the row's, or fewer where the database lacks real clubs
 * (L28, at a new game) or the whole pool is too small. */
static int built_season = -1, built_n, built[SERIES_MAX];

int season_divisions_por_built(uint32_t obj, int *sizes)
{
    int n = group_tier(obj) == &PORTUGAL ? series_of(season_of(obj), sizes) : 0;
    if (!n || built_season != season_of(obj) || !built_n) return n;
    memcpy(sizes, built, sizeof built);
    return built_n;
}

int season_divisions_real_least(const char *division, int season)
{
    int sizes[SERIES_MAX];
    if (!season_changing_rules() || strncmp(division, "Portuguese Second Division B ", 29)) return -1;
    if (series_of(season, sizes)) return 0;
    if (!divisions_on() || !nation_flag(PORTUGAL.nation_key) || !group_row(&PORTUGAL, season)) return -1;
    for (int k = 0; k < 2; k++)
        if (!strcmp(division, PORTUGAL.group_names[k])) return 0;
    return -1;
}

void season_divisions_real_total(int season, int total)
{
    int sizes[SERIES_MAX], least = series_of(season, sizes) ? 2 : 4;
    uint32_t table = rd32(g_mem, NATIONS), nation = table + rd32(g_mem, PORTUGAL.nation_key) * NATION_SIZE;
    if (total >= least || !readable(table) || !nation_flag(PORTUGAL.nation_key)) return;
    g_mem[nation + NATION_SELECTED] &= (uint8_t)~EXTRA_DIVISION;
    wr32(g_mem, 0x00ae2d00u, rd32(g_mem, 0x00ae2d00u) - 1);      /* LEAGUES_TO_LOAD, as the box of the screen, 0x81e139 */
    fprintf(stderr, "recomp: new divisions: por_second_b %d: %d real clubs in this database, the extra division is not played\n",
            season, total);
}

/* 1 when a club of the table is one of the real clubs of a season of Portugal's third tier: the same record name, the name
 * of its list at the new game, or the same plain name. */
static int series_real(uint32_t club, int k)
{
    const char *name = season_english_field(club, 4u), *real = season_por_series_clubs[k].name, *list = season_clubs_list_name(name);
    return !strcmp(name, real) || (list && !strcmp(list, real));
}

static int real_club_of(uint32_t club, int season)
{
    for (int k = 0; k < season_por_series_club_count; k++)
        if (season_por_series_clubs[k].season == season &&
            (!strcmp(season_english_field(club, 4u), season_por_series_clubs[k].name) ||
             season_clubs_same_plain(season_english_field(club, 4u), season_por_series_clubs[k].name)))
            return 1;       /* names alone: the new game's list names are not saved */
    return 0;
}

/* The real clubs of the season in a pool come first (best reputation first); returns their count, at most `need`. */
static int real_first(uint32_t pool, int npool, int need, int season)
{
    int real = 0;
    for (int i = 0; i < npool; i++) {
        uint32_t c = rd32(g_mem, pool + 4u * (uint32_t)i);
        if (!real_club_of(c, season)) continue;
        int at = real++;
        wr32(g_mem, pool + 4u * (uint32_t)i, rd32(g_mem, pool + 4u * (uint32_t)at));
        for (; at > 0; at--) {
            uint32_t b = rd32(g_mem, pool + 4u * (uint32_t)(at - 1));
            if ((int16_t)rd16(g_mem, b + CLUB_REPUTATION) >= (int16_t)rd16(g_mem, c + CLUB_REPUTATION)) break;
            wr32(g_mem, pool + 4u * (uint32_t)at, b);
        }
        wr32(g_mem, pool + 4u * (uint32_t)at, c);
    }
    return real < need ? real : need;
}

/* The order of the clubs. In a new game the real series: the zones that the database holds (three zones with the season's
 * lists), or the series of the season's club list (season_por_series_table.c); the open places and every later season by
 * the deal (north to south). */
static void series_order(uint32_t list, int have, int n, const int *sizes, const uint32_t *zone, int first, int season)
{
    int at[SERIES_MAX], left[SERIES_MAX], of[128], from = 0;
    memset(built, 0, sizeof built);
    for (int s = 0; s < n; s++) left[s] = sizes[s];
    for (int i = 0; i < have; i++) {
        uint32_t c = rd32(g_mem, list + 4u * (uint32_t)i);
        of[i] = -1;
        for (int z = 0; first && n == 3 && z < 3; z++)
            if (rd32(g_mem, c + CLUB_GROUP) == zone[z]) of[i] = z;
        for (int k = 0; first && n > 3 && k < season_por_series_club_count; k++)
            if (season_por_series_clubs[k].season == season && season_por_series_clubs[k].series < n && series_real(c, k))
                of[i] = season_por_series_clubs[k].series;
        if (of[i] >= 0 && !left[of[i]]) of[i] = -1;
        if (of[i] >= 0) left[of[i]]--;
    }
    int dealt = 0;
    for (int i = 0, s = 0; i < have; i++) {
        if (of[i] >= 0) continue;
        while (s < n && !left[s]) s++;
        if (s == n) break;
        of[i] = s, left[s]--, dealt++;
    }
    built_season = season, built_n = n = season_por_third_few(n, of, have);
    for (int i = 0; i < have; i++)
        if (of[i] >= 0) built[of[i]]++;
    for (int s = 0; s < n; s++) at[s] = from, from += built[s];
    for (int i = 0; i < 128; i++) series_list[i] = 0;
    for (int i = 0; i < have; i++)
        if (of[i] >= 0) series_list[at[of[i]]++] = rd32(g_mem, list + 4u * (uint32_t)i);
    if (first)
        fprintf(stderr, "recomp: new divisions: por_second_b %d: %d clubs in their real series, %d dealt\n", season,
                have - dealt, dealt);
}

/* Before create_table: the tier gets the row's clubs and the tags of the first three series (the others South). In the
 * first season the zones' clubs join the tier (PorSecondB::create_table 0x7d243e..0x7d2462 does it in 2001): with a
 * club list of the season (make_clubs.py puts every series in the North division) the other two zones leave. */
static void series_table(uint32_t self, int n, const int *sizes)
{
    uint32_t rec = record_of(PORTUGAL.key), out_rec = record_of(PORTUGAL.out_key), table = rd32(g_mem, CLUBS);
    uint32_t zone[3] = {record_of(PORTUGAL.groups[0]), record_of(PORTUGAL.groups[1]), record_of(PORTUGAL.ended[0])};
    int count = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT), want = 0, in_zone[3] = {0, 0, 0};
    for (int i = 0; i < n; i++) want += sizes[i];
    uint32_t list = game_malloc(4u * 128u + 4u * POOL_MAX + 4u), pool = list + 4u * 128u, flag_at = pool + 4u * POOL_MAX;
    if (!rec || !out_rec || !list || !zone[0] || !zone[1] || !zone[2]) return;
    for (int i = 0; i < count; i++)
        for (int z = 0; z < 3; z++)
            in_zone[z] += rd32(g_mem, table + (uint32_t)i * CLUB_SIZE + CLUB_DIVISION) == zone[z];
    int first = in_zone[0] + in_zone[1] + in_zone[2] > 0, lists = first && season_clubs_real_lists();
    int listed = lists && n > 3;
    for (int i = 0; i < count && in_zone[0] + in_zone[1] + in_zone[2]; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE, div = rd32(g_mem, club + CLUB_DIVISION);
        for (int z = 0; z < 3; z++)
            if (div == zone[z]) {
                wr32(g_mem, club + CLUB_DIVISION, listed && z ? out_rec : rec);
                wr32(g_mem, club + CLUB_GROUP, zone[z]);        /* as 0x7d245a */
            }
    }
    season_esp_second_moves();      /* the names of group_pool_club's reserve side rule */
    int have = series_clubs(rec, list), in = 0, cut = 0, target[SERIES_MAX];
    memcpy(target, sizes, sizeof target);
    /* L28: a new game with the season's list plays with the real clubs that the database holds, and takes none from the pool. */
    if (lists) want = have < want ? have : want;
    if (have < want && !rt_unwinding) {
        int npool = 0;
        for (int i = 0; i < count && npool < POOL_MAX && !rt_unwinding; i++) {
            uint32_t club = table + (uint32_t)i * CLUB_SIZE;
            if (group_pool_club(&PORTUGAL, club, flag_at)) wr32(g_mem, pool + 4u * (uint32_t)npool++, club);
        }
        int need = want - have < npool ? want - have : npool;
        int known = real_first(pool, npool, need, season_of(self));
        uint32_t a[3] = {pool + 4u * (uint32_t)known, (uint32_t)(npool - known), (uint32_t)(need - known)};
        if (need > known) call_cdecl(F_PICK, 3, a);
        for (int i = 0; i < need && !rt_unwinding; i++, in++)
            wr32(g_mem, rd32(g_mem, pool + 4u * (uint32_t)i) + CLUB_DIVISION, rec);
    }
    for (int i = have - 1; i >= 0 && have - cut > want; i--, cut++)
        wr32(g_mem, rd32(g_mem, list + 4u * (uint32_t)i) + CLUB_DIVISION, out_rec);
    have = series_clubs(rec, list);
    if (rt_unwinding) return;
    if (!lists && have < want) season_por_third_short(n, target, have);     /* the whole pool is too small */
    series_order(list, have, n, target, zone, first, season_of(self));
    int at = 0, all = 0;
    for (int s = 0; s < n; s++) all += sizes[s];
    for (int s = 0; s < built_n; s++)
        for (int i = 0; i < built[s]; i++, at++)
            if (series_list[at]) wr32(g_mem, series_list[at] + CLUB_GROUP, zone[s < 3 ? s : 2]);
    game_free(list);
    fprintf(stderr, "recomp: new divisions: por_second_b %d: %d series, %d clubs (row %d, %d from the pool, %d left%s);",
            season_of(self), built_n, have, all, in, cut, lists ? ", the season's club list" : "");
    for (int s = 0; s < built_n; s++) fprintf(stderr, " %d", built[s]);
    fprintf(stderr, "\n");
}

/* The builder of one slot (the class's 0x7d2870): only the clubs of series slot + 1 hold the tag it looks for. */
static void series_build(uint32_t self, int slot, int n, const int *sizes, void (*original)(void))
{
    uint32_t rec = record_of(PORTUGAL.key), key = record_of(slot ? PORTUGAL.ended[0] : PORTUGAL.groups[1]);
    uint32_t saved[128], list = game_malloc(4u * 128u);
    int have = list ? series_clubs(rec, list) : 0, from = 0;
    for (int s = 0; s <= slot; s++) from += sizes[s];
    if (rt_unwinding) return;
    for (int i = 0; i < have; i++) {
        uint32_t c = rd32(g_mem, list + 4u * (uint32_t)i);
        saved[i] = rd32(g_mem, c + CLUB_GROUP);
        int mine = 0;
        for (int k = from; k < from + sizes[slot + 1]; k++) mine |= series_list[k] == c;
        wr32(g_mem, c + CLUB_GROUP, mine ? key : 0);
    }
    /* The array of the class has 2 slots (8 bytes at 0x7d1985). */
    uint32_t arr = rd32(g_mem, self + OBJ_STAGES);
    if (readable(arr) && rt_is_block(arr) && rt_block_size(arr) < 4u * (uint32_t)(n - 1)) {
        uint32_t old = rt_block_size(arr), grown = game_malloc(4u * (uint32_t)(n - 1));
        if (grown) {
            memset(g_mem + grown, 0, 4u * (size_t)(n - 1));
            memcpy(g_mem + grown, g_mem + arr, old);
            wr32(g_mem, self + OBJ_STAGES, grown);
            game_free(arr);
        }
    }
    wr32(g_mem, self + OBJ_STAGE_COUNT, (uint32_t)(n - 1));
    /* start_new_season deletes the stages and keeps their pointers (0x7d26f6): an unbuilt slot stays empty. */
    arr = rd32(g_mem, self + OBJ_STAGES);
    if (readable(arr)) wr32(g_mem, arr + 4u * (uint32_t)slot, 0);
    series_slot = slot;
    original();
    series_slot = -1;
    if (rt_unwinding) return;
    for (int i = 0; i < have; i++) wr32(g_mem, rd32(g_mem, list + 4u * (uint32_t)i) + CLUB_GROUP, saved[i]);
    game_free(list);
    const SeasonRule *r = row_in(PORTUGAL.file, season_of(self), 0);
    int down[SERIES_MAX];
    int row_sizes[SERIES_MAX], rows = series_of(season_of(self), row_sizes);     /* the text names the row's series */
    season_por_third_series_down(r ? r->down_text : NULL, rows, down);
    arr = rd32(g_mem, self + OBJ_STAGES);
    uint32_t stage = readable(arr) ? rd32(g_mem, arr + 4u * (uint32_t)slot) : 0;
    if (readable(stage)) g_mem[stage + DOWN] = (uint8_t)season_por_third_down_cap(sizes[slot + 1], down[slot + 1]);
    /* set_up_rules 0x7d2610 runs before create_table (0x7d19a1, 0x7d19dc), so the own table's places come here too. */
    if (!slot) g_mem[self + DOWN] = (uint8_t)season_por_third_down_cap(sizes[0], down[0]);
}

/* The clubs of Liga 3's series z: half of the row, or fewer when the new game's list has clubs that the database lacks
 * (L28; 2021/22 Série B): the clubs that the class takes, with the group's tag (0x7d2951..0x7d2957), or in the group's
 * division before create_table merges it (0x7d243e..0x7d2462). */
static int liga3_clubs(int season, int z)
{
    int n = group_size(&PORTUGAL, season), k = 0;
    uint32_t rec = record_of(PORTUGAL.key), zone = record_of(PORTUGAL.groups[z]), table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT);
    if (!season_changing_rules() || !rec || !zone || !readable(table)) return n;
    for (int i = 0; i < count; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE, div = rd32(g_mem, club + CLUB_DIVISION);
        k += div == zone || (div == rec && rd32(g_mem, club + CLUB_GROUP) == zone);
    }
    return k >= 2 && k < n ? k : n;
}

/* Liga 3 at a new game: a series of fewer than two clubs (a database of another season) takes clubs of the other one (at
 * least 4 real clubs: season_divisions_real_total). */
static void liga3_even(uint32_t self)
{
    uint32_t zone[2] = {record_of(PORTUGAL.groups[0]), record_of(PORTUGAL.groups[1])}, table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT), n[2] = {0, 0};
    if (!season_changing_rules() || !group_new_form(self) || !zone[0] || !zone[1]) return;
    for (int i = 0; i < count; i++)
        for (int z = 0; z < 2; z++) n[z] += rd32(g_mem, table + (uint32_t)i * CLUB_SIZE + CLUB_DIVISION) == zone[z];
    int few = n[0] < 2 ? 0 : 1;
    if (n[0] + n[1] < 4) return;
    for (int i = 0; i < count && n[few] < 2; i++) {
        uint32_t at = table + (uint32_t)i * CLUB_SIZE + CLUB_DIVISION;
        if (rd32(g_mem, at) == zone[1 - few]) wr32(g_mem, at, zone[few]), n[few]++;
    }
}

/* Portugal's group sizes: PorSecondB::create_table 0x7d2400 stores 20 at 0x7d2412, and the zone builder
 * 0x7d2870 wants exactly 20 (cmp bp, 0x14 at 0x7d2965 and 0x7d29ff; League_Stage of push 0x14 at 0x7d2ab2). The
 * class does not reset +0xa7 (no store in 0x7d1920..0x7d2e40), so the new count resets it here. */
uint32_t rt_por_group_clubs(uint32_t obj, uint32_t original)
{
    int sizes[SERIES_MAX];
    if (season_divisions_por_built(obj, sizes)) {
        wr16(g_mem, obj + OBJ_MATCHES, 0xffffu);
        return (uint32_t)sizes[0];
    }
    if (!group_new_form(obj)) return original;
    int n = liga3_clubs(season_of(obj), 0);
    if (n < 2 || n > 20) return original;
    if ((uint32_t)n != rd16(g_mem, obj + OBJ_CLUBS)) wr16(g_mem, obj + OBJ_MATCHES, 0xffffu);
    return (uint32_t)n;
}

uint32_t rt_por_stage_clubs(uint32_t obj, uint32_t original)
{
    int sizes[SERIES_MAX];
    if (series_slot >= 0 && season_divisions_por_built(obj, sizes) > series_slot + 1) return (uint32_t)sizes[series_slot + 1];
    if (!group_new_form(obj)) return original;
    int n = liga3_clubs(season_of(obj), 1);
    return n >= 2 && n <= 20 ? (uint32_t)n : original;
}

/* The group builders (SpaSecondB 0x857210, PorSecondB 0x7d2870; thiscall (slot), ret 4): in the new form only
 * slot 0 is built. The other slots are cleared (start_new_season deletes the stages but keeps the pointers,
 * 0x856fd6, 0x7d26f6), and the stage count +0x2c becomes 1, so League::update_for_date 0x6847c0 calls no
 * advance_stage (it calls it while +0x30 is below +0x2c - 1, 0x6849d1..0x6849e3): no promotion play-off stage
 * (Spain's 0x857570 reads the four groups). The stage takes the places of a group. */
static void group_build(void (*original)(void), uint32_t class_bytes)
{
    uint32_t self = cpu.ecx;
    int slot = (int8_t)(rt_arg(0) & 0xff);
    if (!group_new_form(self)) {
        /* A season of the class's form after a load of a season in the new form: League::load gave the array
         * the saved count of slots (1), and the class's builder fills its own count (SpaSecondB 9 slots, push
         * 0x24 at 0x855fa5; PorSecondB 2, push 8 at 0x7d1985). The array grows to the class's size first (load
         * sweep). A new game and the base game have the constructor's array, so nothing changes there. */
        uint32_t stages = rd32(g_mem, self + OBJ_STAGES);
        if (divisions_on() && readable(stages) && rt_is_block(stages) && rt_block_size(stages) < class_bytes) {
            uint32_t old_bytes = rt_block_size(stages), grown = game_malloc(class_bytes);
            if (rt_unwinding) return;
            if (grown) {
                memcpy(g_mem + grown, g_mem + stages, old_bytes);
                wr32(g_mem, self + OBJ_STAGES, grown);
                game_free(stages);
                if (rt_unwinding) return;
            }
        }
        season_subgroups_owner_hint(self);      /* 0.7.4 S14: a new game's group stages know their league */
        if (season_spa_groups_build(self, slot)) {      /* 0.7.4 S14: the five groups */
            season_subgroups_owner_hint(0);
            if (!rt_unwinding) rt_ret_stdcall(0, 1);
            return;
        }
        original();
        season_subgroups_owner_hint(0);
        if (!rt_unwinding) season_spa_po_rules(self, slot);     /* 0.7.4 S14: no place moves by itself */
        return;
    }
    uint32_t stages = rd32(g_mem, self + OBJ_STAGES);
    if (slot >= 1) {
        /* After a load the array has only the saved count of slots (League::load 0x688e3a..0x688e5b: 1 in the
         * new form), so a slot past the block is not written (load sweep). */
        uint32_t room = readable(stages) && rt_is_block(stages) ? rt_block_size(stages) / 4u
                                                                 : rd32(g_mem, self + 0x2cu);
        if (readable(stages) && (uint32_t)slot < room) wr32(g_mem, stages + 4u * (uint32_t)slot, 0);
        rt_ret_stdcall(0, 1);
        return;
    }
    original();
    if (rt_unwinding) return;
    /* 1, the group stage; with Spain's play-off (0.7.4 slice 11, P21) its stages too, so that League::update_for_date
     * calls advance_stage once both groups are complete (0x6849d1..0x6849e0). */
    wr32(g_mem, self + 0x2cu, (uint32_t)season_spa_po_stage_count(self, season_of(self)));
    const GroupTier *g = group_tier(self);
    const SeasonRule *r = group_row(g, season_of(self));
    uint32_t stage = readable(stages) ? rd32(g_mem, stages) : 0;
    if (r && readable(stage)) {
        int up, down, playoff;
        group_places(g, r, &up, &down, &playoff);
        g_mem[stage + UP] = (uint8_t)up;
        g_mem[stage + UP_PLAYOFF] = (uint8_t)playoff;
        g_mem[stage + DOWN_PLAYOFF] = 0;
        if (g == &PORTUGAL && season_changing_rules()) {        /* a short series (L28) */
            g_mem[self + DOWN] = (uint8_t)season_por_third_down_cap((int16_t)rd16(g_mem, self + OBJ_CLUBS), down);
            down = season_por_third_down_cap((int16_t)rd16(g_mem, stage + OBJ_CLUBS), down);
        }
        g_mem[stage + DOWN] = (uint8_t)down;
    }
}

void o_00857210(void);
RT_WRAP(00857210, spa_group_build) { group_build(o_00857210, 0x24u); }
/* Fewer series than the row's: the places that go up by the class (+0xbe, 1 a series) make the row's count where no second
 * stage settles them (the own table takes the rest; season_por_third.c settles the others). */
static void series_up(uint32_t self, int n)
{
    int row_sizes[SERIES_MAX];
    const SeasonRule *r = row_in(PORTUGAL.file, season_of(self), 0);
    if (!r || n >= series_of(season_of(self), row_sizes) || r->up < n || r->up - (n - 1) > (int16_t)rd16(g_mem, self + OBJ_CLUBS))
        return;
    g_mem[self + UP] = (uint8_t)(r->up - (n - 1));
}

void o_007d2870(void);
/* 0.7.4 slice 12: after the last zone or group of a season (slot 1), the stage count of Portugal's second stage. */
RT_WRAP(007d2870, por_group_build)
{
    uint32_t self = cpu.ecx;
    int slot = (int8_t)(rt_arg(0) & 0xff);
    int sizes[SERIES_MAX], n = season_divisions_por_built(self, sizes);
    if (n) {
        if (slot < n - 1) {
            series_build(self, slot, n, sizes, o_007d2870);
        } else {                        /* fewer series than the class's three: the slot stays empty, as Liga 3's slot 1 */
            uint32_t arr = rd32(g_mem, self + OBJ_STAGES);
            uint32_t room = readable(arr) && rt_is_block(arr) ? rt_block_size(arr) / 4u : 0;
            if ((uint32_t)slot < room) wr32(g_mem, arr + 4u * (uint32_t)slot, 0);
            wr32(g_mem, self + OBJ_STAGE_COUNT, (uint32_t)(n - 1));
            rt_ret_stdcall(0, 1);
        }
        if (slot == 1 && !rt_unwinding) series_up(self, n);
        for (int s = 2; slot == 1 && s < n - 1 && !rt_unwinding; s++) {
            uint32_t a[1] = {(uint32_t)s};
            call_this(0x007d2870u, self, 1, a);
        }
        if (!rt_unwinding && slot == 1 && n > 1) season_por_third_setup(self);
        return;
    }
    group_build(o_007d2870, 8u);
    if (!rt_unwinding && slot == 1) season_por_third_setup(self);
}

/* The club moves of a new game in a season of the new form (season_clubs.c): a club of a group division of the tier
 * that no list keeps goes to the division of the original's relegated clubs (out_key: Portugal's Third Division,
 * 0x7d010f; Spain's A Lower Division, 0x8503e4), as the season change sends the clubs that leave the tier (the
 * exchange below, 0x8503e4 and 0x7d010f). Before (O260 A24), the club moves left them with no division: a 2021/22
 * start with Liga 3 had 23 more Portuguese clubs with no division, and the Portuguese Cup (PorCup::collect_entrants
 * 0x7ce220, 164 entrants at 0x7ce234; its second pass takes the Third Division [0x9cf620] and the Portuguese clubs
 * of A Lower Division [0x9cf764], 0x7ce381..0x7ce3a2) stopped at por_cup.cpp 74. 0 else (no division). */
uint32_t season_divisions_leaver_division(uint32_t db_division, int season)
{
    if (!divisions_on() || !db_division) return 0;
    const GroupTier *tiers[2] = {&SPAIN, &PORTUGAL};
    for (int t = 0; t < 2; t++) {
        const GroupTier *g = tiers[t];
        if (!group_row(g, season) || !nation_flag(g->nation_key)) continue;
        for (int k = 0; k < 2; k++)
            if (g->groups[k] && db_division == record_of(g->groups[k])) return record_of(g->out_key);
    }
    /* Portugal's real series: the clubs that a season's list leaves out of the three zones, as series_table sends them. */
    int sizes[SERIES_MAX];
    if (series_of(season, sizes) && (db_division == record_of(PORTUGAL.groups[0]) ||
        db_division == record_of(PORTUGAL.groups[1]) || db_division == record_of(PORTUGAL.ended[0])))
        return record_of(PORTUGAL.out_key);
    return 0;
}

/* The Portuguese Cup's lower clubs (PorCup::collect_entrants 0x7ce220, second pass 0x7ce378..0x7ce3ed): the Third
 * Division and Portuguese clubs of A Lower Division. The club moves now send the clubs that leave Liga 3 to the Third
 * Division (season_divisions_leaver_division), so this is a safety net only: in a game whose Liga 3 object plays
 * the new form the cup also takes Portuguese clubs with no division (Q528), and each such club is logged. The test
 * switch RECOMP_BOX_FIXES=off turns the net off. Else the original's jump. */
uint32_t rt_por_cup_none(uint32_t club)
{
    const char *off = getenv("RECOMP_BOX_FIXES");
    if (off && !strcmp(off, "off")) return 0;
    if (!divisions_on() || !nation_flag(PORTUGAL.nation_key)) return 0;
    /* The season of the cup's draw: the start season with changing rules off (Q232) or at a new game (the cup is
     * made before [0xadadfc] is filled, so the Liga 3 object is not found there); else the game date's season
     * (s16 day of the year and year at 0xae2c90: January to June belong to the season before). */
    int season = season_start_year();
    if (season_changing_rules() && !season_change_is_creating()) {
        int day = (int16_t)rd16(g_mem, 0x00ae2c90u), year = (int16_t)rd16(g_mem, 0x00ae2c92u);
        season = day < 181 ? year - 1 : year;
    }
    /* Clubs only: the last 2 x nations rows of the club table are national teams (0x53b900; the German Cup stops
     * there too, 0x5d9569..0x5d957c), and the original's null-division jump kept them out. */
    uint32_t table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT);
    if (club < table || (club - table) / CLUB_SIZE >= (uint32_t)(count > 0 ? count : 0)) return 0;
    uint32_t nation = rd32(g_mem, club + CLUB_NATION);
    int take = group_row(&PORTUGAL, season) && readable(nation) &&
               (int32_t)rd32(g_mem, nation) == (int32_t)rd32(g_mem, PORTUGAL.nation_key);
    if (take)
        fprintf(stderr, "recomp: new divisions: Portuguese Cup %d takes %.40s with no division (safety net)\n", season,
                win_str(club + 4));
    return (uint32_t)take;
}

/* The set_up_rules of the two classes (SpaSecondB 0x856ef0: +0xbe 0, +0xbf 4, +0xc0 1, +0xc1 4 at
 * 0x856f2d..0x856f40; PorSecondB 0x7d2610: +0xbe 1, +0xc1 4 at 0x7d264e..0x7d2660): the places of a group. */
static void group_rules(void (*original)(void))
{
    uint32_t self = cpu.ecx;
    original();
    int sizes[SERIES_MAX], downs[SERIES_MAX];
    int series = rt_unwinding ? 0 : season_divisions_por_built(self, sizes);
    if (series) {
        const SeasonRule *r = row_in(PORTUGAL.file, season_of(self), 0);
        int row_sizes[SERIES_MAX];
        season_por_third_series_down(r ? r->down_text : NULL, series_of(season_of(self), row_sizes), downs);
        g_mem[self + DOWN] = (uint8_t)season_por_third_down_cap(sizes[0], downs[0]);
        return;
    }
    if (!rt_unwinding) season_spa_po_rules(self, -1);           /* 0.7.4 S14: no place moves by itself */
    if (rt_unwinding || !group_new_form(self)) return;
    const GroupTier *g = group_tier(self);
    int up, down, playoff;
    group_places(g, group_row(g, season_of(self)), &up, &down, &playoff);
    g_mem[self + UP] = (uint8_t)up;
    g_mem[self + UP_PLAYOFF] = (uint8_t)playoff;
    g_mem[self + DOWN_PLAYOFF] = 0;
    g_mem[self + DOWN] = (uint8_t)down;
}

void o_00856ef0(void);
RT_WRAP(00856ef0, spa_group_rules) { group_rules(o_00856ef0); }
void o_007d2610(void);
RT_WRAP(007d2610, por_group_rules) { group_rules(o_007d2610); }

/* The tier 3 object of a nation and 1 when it plays the new form in the season that starts after a top
 * league's season change (SpaFirst::start_new_season 0x84feb0 calls the chain, 0x850300 and 0x850530 before
 * +0x40 + 1 at 0x84ff3a; PorPrm 0x7cf9e0 the same at 0x7cfa0c..0x7cfa2d). */
static uint32_t group_next(const GroupTier *g, uint32_t top, const SeasonRule **row)
{
    uint32_t obj = object_of(g->key);
    *row = divisions_on() && obj ? group_row(g, next_season_of(top)) : NULL;
    int sizes[SERIES_MAX];
    if (!*row && obj && g == &PORTUGAL && series_of(next_season_of(top), sizes))
        *row = row_in(g->file, next_season_of(top), 0);
    return *row ? obj : 0;
}

/* The chains (SpaFirst 0x850700, PorPrm 0x7cfbf0; thiscall (arg), ret 4) read every stage slot with no test
 * (0x850836, 0x850864; 0x7cfd0a). With one group stage: the same calls less the other slots. */
static void group_chain(const GroupTier *g, void (*original)(void))
{
    uint32_t self = cpu.ecx, obj = object_of(g->key);
    int series = g == &PORTUGAL && obj ? season_divisions_por_layout(obj) : 0;
    if (series) {       /* the calls of the class for its two slots (0x7cfcc4..0x7cfd1a), for each series */
        uint32_t up = object_of(g->second_key), first = object_of(g->top_key), arr = rd32(g_mem, obj + OBJ_STAGES);
        vcall(first, 0xa4);
        vcall(up, 0xa4);
        uint32_t a[6] = {first, up, 1, 1, 0xffffffffu, 0xffffffffu};
        if (first && up && !rt_unwinding) call_this(F_PROMOTE, self, 6, a);
        vcall(obj, 0xa4);
        for (int i = 0; i < series - 1 && !rt_unwinding; i++) vcall(rd32(g_mem, arr + 4u * (uint32_t)i), 0xa4);
        for (int i = -1; up && i < series - 1 && !rt_unwinding; i++) {
            uint32_t b[6] = {up, i < 0 ? obj : rd32(g_mem, arr + 4u * (uint32_t)i), 1, 1, 0xffffffffu, 0xffffffffu};
            call_this(F_PROMOTE, self, 6, b);
        }
        rt_ret_stdcall(0, 1);
        return;
    }
    /* More stage slots: Spain's promotion play-off stages (0.7.4 slice 11), Portugal's second stage (0.7.4 slice 12).
     * The chain reads slot 0 alone. */
    int32_t count = obj ? (int32_t)rd32(g_mem, obj + 0x2cu) : 0;
    int count_ok = count == 1 || (g == &SPAIN && count > 1) || (g == &PORTUGAL && season_por_third_live(obj));
    if (!divisions_on() || !obj || !count_ok || !group_new_form(obj)) {
        /* 0.7.4 S14: the fifth group too, as the original's calls for the others (0x8507c2, 0x85084b..0x850874). */
        uint32_t five = g == &SPAIN && obj ? season_spa_groups_stage(obj) : 0, second = object_of(g->second_key);
        original();
        if (!five || !second || rt_unwinding) return;
        vcall(five, 0xa4);
        uint32_t f[6] = {second, five, 1, 1, 0xffffffffu, 0xffffffffu};
        if (!rt_unwinding) call_this(F_PROMOTE, self, 6, f);
        return;
    }
    uint32_t top = object_of(g->top_key), second = object_of(g->second_key);
    uint32_t stages = rd32(g_mem, obj + OBJ_STAGES), stage = readable(stages) ? rd32(g_mem, stages) : 0;
    vcall(top, 0xa4);
    vcall(second, 0xa4);
    uint32_t a[6] = {top, second, 1, 1, 0xffffffffu, 0xffffffffu};
    if (top && second && !rt_unwinding) call_this(F_PROMOTE, self, 6, a);
    vcall(obj, 0xa4);
    if (readable(stage)) vcall(stage, 0xa4);
    uint32_t b[6] = {second, obj, 1, 1, 0xffffffffu, 0xffffffffu};
    if (second && !rt_unwinding) call_this(F_PROMOTE, self, 6, b);
    uint32_t c[6] = {second, stage, 1, 1, 0xffffffffu, 0xffffffffu};
    if (second && readable(stage) && !rt_unwinding) call_this(F_PROMOTE, self, 6, c);
    rt_ret_stdcall(0, 1);
}

void o_00850700(void);
RT_WRAP(00850700, spa_chain) { group_chain(&SPAIN, o_00850700); }
void o_007cfbf0(void);
RT_WRAP(007cfbf0, por_chain) { group_chain(&PORTUGAL, o_007cfbf0); }

/* The tables of a tier 3 object: its own and each group stage that exists (0 to +0x30). A Cup_Stage of a play-off
 * (the relegation play-off, Spain's promotion play-off of 0.7.4 slice 11) has no table. */
static int tier_tables(uint32_t obj, uint32_t *out, int max)
{
    int n = 0;
    out[n++] = obj;
    uint32_t stages = rd32(g_mem, obj + OBJ_STAGES);
    int last = (int32_t)rd32(g_mem, obj + OBJ_STAGE_NOW);
    for (int i = 0; readable(stages) && i <= last && i < 8 && n < max; i++) {
        uint32_t st = rd32(g_mem, stages + 4u * (uint32_t)i);
        if (season_spa_po_is_group(st)) out[n++] = st;
    }
    return n;
}

/* Rule of a pool: 1 when a club of the nation is in one of the pool divisions or in none (Q523), and is not a
 * reserve side whose senior side plays in the tier (as 0x8504c9..0x8504ec). */
static int group_pool_club(const GroupTier *g, uint32_t club, uint32_t flag_at)
{
    uint32_t nation = rd32(g_mem, club + CLUB_NATION), div = rd32(g_mem, club + CLUB_DIVISION);
    if (!readable(nation) || (int32_t)rd32(g_mem, nation) != (int32_t)rd32(g_mem, g->nation_key)) return 0;
    if (div) {
        int32_t id = (int32_t)rd32(g_mem, div);
        if (id != (int32_t)rd32(g_mem, KEY_LOWER) && !(g->pool_key && id == (int32_t)rd32(g_mem, g->pool_key))) return 0;
    }
    if (g == &PORTUGAL && season_esp_second_barred(club)) return 0;     /* items 121, 122 */
    wr32(g_mem, flag_at, 0);
    uint32_t a[3] = {club, flag_at, 1};
    uint32_t senior = call_cdecl(F_SENIOR, 3, a);
    if (rt_unwinding || !senior || rd32(g_mem, flag_at)) return 1;
    uint32_t sdiv = rd32(g_mem, senior + CLUB_DIVISION);
    return !sdiv || (int32_t)rd32(g_mem, sdiv) != (int32_t)rd32(g_mem, g->key);
}

/* The tier's object and 1 when the season after a top league's season change is that of the five groups (S14). */
static uint32_t s14_next(const GroupTier *g, uint32_t top)
{
    uint32_t obj = g == &SPAIN && divisions_on() ? object_of(g->key) : 0;
    return obj && season_spa_po_s14(next_season_of(top)) ? obj : 0;
}

/* 0.7.4 S14: the clubs of the Segunda B 2020/21. Real life: 102 clubs, the 80 of 2019/20 less the 4 that went up, the 4
 * that came down from the Segunda and 22 from the Tercera; the RFEF annulled the relegations of 2019/20 (row spa-148).
 * So the rows of status 3 stay, but for a reserve side whose club above comes down into the tier; after a season of the
 * five groups (changing rules off, every season is 2020/21) they leave as in the other seasons. The size: 102 less the
 * real clubs that the club table lacks by name (L27). The new clubs: the real clubs of 2020/21 that play in no higher
 * division, the best reputation first, then the pool of the other seasons. 1 when done. */
static int s14_refill(const GroupTier *g, uint32_t self)
{
    uint32_t obj = s14_next(g, self), rec = record_of(g->key), out_rec = record_of(g->out_key);
    uint32_t table = rd32(g_mem, CLUBS), second = record_of(g->second_key), top = record_of(g->top_key);
    int count = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT);
    if (!obj || !rec || !out_rec || !readable(table)) return 0;
    uint32_t pool = game_malloc(4u * POOL_MAX + 4u), flag_at = pool + 4u * POOL_MAX;
    if (!pool) return 0;
    int again = season_spa_groups_stage(obj) != 0, npool = 0, nreal = 0, out = 0, stay = 0, in = 0, in_real = 0;
    uint32_t real[SPA_GROUPS_REAL];
    for (int i = 0; i < count && !rt_unwinding; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE, div = rd32(g_mem, club + CLUB_DIVISION);
        if (div != rec && div != second && div != top && nreal < SPA_GROUPS_REAL && season_spa_groups_real_of(club) >= 0) {
            real[nreal++] = club;
            continue;
        }
        if (npool < POOL_MAX && group_pool_club(g, club, flag_at)) wr32(g_mem, pool + 4u * (uint32_t)npool++, club);
    }
    uint32_t tables[8];
    int nt = tier_tables(obj, tables, 8);
    for (int t = 0; t < nt; t++) {
        int n = (int16_t)rd16(g_mem, tables[t] + OBJ_CLUBS);
        for (int i = 0; i < n && !rt_unwinding; i++) {
            uint32_t row = rd32(g_mem, tables[t] + OBJ_TABLE) + (uint32_t)i * ROW_SIZE, club = rd32(g_mem, row);
            if (g_mem[row + ROW_STATUS] != 3 || rd32(g_mem, club + CLUB_DIVISION) != rec) continue;
            if (!again && !season_esp_barred(club, rec, NULL)) {
                stay++;
                continue;
            }
            uint32_t a[3] = {club, out_rec, 1};
            call_this(F_RELEGATE, self, 3, a);
            wr32(g_mem, club + CLUB_GROUP, 0);
            out++;
        }
    }
    int present = season_spa_groups_present(), need = present - clubs_in(rec);
    for (int k = 0; k < nreal && in < need && !rt_unwinding; k++) {
        int best = -1;
        for (int i = 0; i < nreal; i++)
            if (real[i] && (best < 0 || (int16_t)rd16(g_mem, real[i] + CLUB_REPUTATION) >
                                            (int16_t)rd16(g_mem, real[best] + CLUB_REPUTATION)))
                best = i;
        uint32_t m[3] = {real[best], rec, 1};
        real[best] = 0;
        if (season_esp_barred(m[0], rec, NULL) || rt_unwinding) continue;
        call_this(F_MOVE, self, 3, m);
        in++;
        in_real++;
    }
    if (in < need && npool > 0 && !rt_unwinding) {
        int want = need - in < npool ? need - in : npool;
        uint32_t a[3] = {pool, (uint32_t)npool, (uint32_t)want};
        call_cdecl(F_PICK, 3, a);
        for (int i = 0; i < want && !rt_unwinding; i++) {
            uint32_t m[3] = {rd32(g_mem, pool + 4u * (uint32_t)i), rec, 1};
            call_this(F_MOVE, self, 3, m);
            in++;
        }
    }
    if (rt_unwinding) return 1;
    game_free(pool);
    fprintf(stderr, "recomp: new divisions: %s %d: five groups: %d relegated, %d relegations annulled, %d new clubs (%d of "
                    "the real season), %d of the %d real clubs in the database, %d clubs\n", g->file, next_season_of(self),
            out, stay, in, in_real, present, SPA_GROUPS_REAL, clubs_in(rec));
    rt_ret_cdecl(0);
    return 1;
}

/* The new clubs of the tier (Spain 0x850300, Portugal 0x7cff70; thiscall, ret): the relegated rows of each table
 * leave to the division of the original (0x8503e4, 0x7d010f) with no group (+0x60 = 0); at the change from more
 * groups the clubs below the row's count leave too, by table position, the groups in turn; then the pool fills the
 * tier to the row's count (0x4afbd0, 0x6830b0, as the original). */
static void group_refill(const GroupTier *g, void (*original)(void))
{
    uint32_t self = cpu.ecx;
    const SeasonRule *r;
    uint32_t obj = group_next(g, self, &r);
    if (!obj && s14_refill(g, self)) return;
    if (!obj) {
        season_esp_second_pool(g->nation_key, 0);      /* items 121, 122: no B side into its club's tier */
        original();
        season_esp_second_pool(g->nation_key, 1);
        return;
    }
    uint32_t rec = record_of(g->key), out_rec = record_of(g->out_key), table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, NATION_COUNT);
    uint32_t pool = game_malloc(4u * POOL_MAX + 4u), flag_at = pool + 4u * POOL_MAX;
    if (!rec || !out_rec || !readable(table) || !pool) {
        game_free(pool);
        rt_ret_cdecl(0);
        return;
    }
    if (g == &PORTUGAL) season_esp_second_moves();
    int npool = 0;
    for (int i = 0; i < count && npool < POOL_MAX && !rt_unwinding; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE;
        if (group_pool_club(g, club, flag_at)) wr32(g_mem, pool + 4u * (uint32_t)npool++, club);
    }
    uint32_t tables[8];
    int nt = tier_tables(obj, tables, 8), out = 0, cut = 0, in = 0, most = 0;
    for (int t = 0; t < nt; t++) {
        int n = (int16_t)rd16(g_mem, tables[t] + OBJ_CLUBS);
        if (n > most) most = n;
        for (int i = 0; i < n && !rt_unwinding; i++) {
            uint32_t row = rd32(g_mem, tables[t] + OBJ_TABLE) + (uint32_t)i * ROW_SIZE, club = rd32(g_mem, row);
            if (g_mem[row + ROW_STATUS] != 3 || rd32(g_mem, club + CLUB_DIVISION) != rec) continue;
            uint32_t a[3] = {club, out_rec, 1};
            call_this(F_RELEGATE, self, 3, a);
            wr32(g_mem, club + CLUB_GROUP, 0);
            out++;
        }
    }
    int want = r->clubs, now = clubs_in(rec);
    if (now > want) {
        int place = now;            /* the clubs of the tier in no table (relegated from above) come first */
        for (int t = 0; t < nt; t++)
            for (int i = 0; i < (int16_t)rd16(g_mem, tables[t] + OBJ_CLUBS); i++)
                if (rd32(g_mem, row_club(tables[t], i) + CLUB_DIVISION) == rec) place--;
        for (int i = 0; i < most && !rt_unwinding; i++)
            for (int t = 0; t < nt; t++) {
                if (i >= (int16_t)rd16(g_mem, tables[t] + OBJ_CLUBS)) continue;
                uint32_t club = row_club(tables[t], i);
                if (rd32(g_mem, club + CLUB_DIVISION) != rec) continue;
                if (place < want) {
                    place++;
                    continue;
                }
                uint32_t a[3] = {club, out_rec, 1};
                call_this(F_RELEGATE, self, 3, a);
                wr32(g_mem, club + CLUB_GROUP, 0);
                cut++;
            }
    }
    int need = want - clubs_in(rec), series[SERIES_MAX], real = 0;
    if (need > npool) need = npool;
    if (need > 0 && !rt_unwinding) {
        /* Portugal's real series: the real clubs of the next season that the pool holds come first. */
        if (g == &PORTUGAL && series_of(next_season_of(self), series))
            real = real_first(pool, npool, need, next_season_of(self));
        uint32_t a[3] = {pool + 4u * (uint32_t)real, (uint32_t)(npool - real), (uint32_t)(need - real)};
        if (need > real) call_cdecl(F_PICK, 3, a);
        for (int i = 0; i < need && !rt_unwinding; i++) {
            uint32_t m[3] = {rd32(g_mem, pool + 4u * (uint32_t)i), rec, 1};
            call_this(F_MOVE, self, 3, m);
            in++;
        }
    }
    game_free(pool);
    fprintf(stderr, "recomp: new divisions: %s %d: %d relegated, %d cut, %d new clubs from %d (%d real), %d clubs\n",
            g->file, next_season_of(self), out, cut, in, npool, real, clubs_in(rec));
    rt_ret_cdecl(0);
}

/* The first-season merge of the group divisions into the tier (SpaSecondB::load_group_clubs 0x856cd0 at
 * 0x856d0e..0x856d3a for B1 to B4; PorSecondB::create_table 0x7d2400 at 0x7d243e..0x7d2462 for the three zones):
 * in the new form the groups that end are left out, so their clubs stay in their database division, unplayed, as
 * without the flag (Q527). Their keys hold an id that no record has while the original runs. */
static void group_merge(const GroupTier *g, void (*original)(void))
{
    uint32_t self = cpu.ecx, saved[2] = {0, 0};
    if (g == &SPAIN && divisions_on() && season_spa_groups_load(self)) {       /* 0.7.4 S14: the five groups */
        if (!rt_unwinding) rt_ret_cdecl(1);
        return;
    }
    cpu.ecx = self;
    int on = group_new_form(self);
    for (int k = 0; on && k < 2; k++)
        if (g->ended[k]) {
            saved[k] = rd32(g_mem, g->ended[k]);
            wr32(g_mem, g->ended[k], 0x7fffffffu);
        }
    original();
    for (int k = 0; on && k < 2; k++)
        if (g->ended[k]) wr32(g_mem, g->ended[k], saved[k]);
}

void o_00856cd0(void);
RT_WRAP(00856cd0, spa_group_merge) { group_merge(&SPAIN, o_00856cd0); }
void o_007d2400(void);
RT_WRAP(007d2400, por_group_merge)
{
    uint32_t self = cpu.ecx;
    int sizes[SERIES_MAX], n = series_of(season_of(self), sizes);
    if (n) {
        Cpu at = cpu;
        series_table(self, n, sizes);
        if (rt_unwinding) return;
        cpu = at;
        o_007d2400();
        return;
    }
    liga3_even(self);
    group_merge(&PORTUGAL, o_007d2400);
}

void o_00850300(void);
RT_WRAP(00850300, spa_refill) { group_refill(&SPAIN, o_00850300); }
void o_007cff70(void);
RT_WRAP(007cff70, por_refill) { group_refill(&PORTUGAL, o_007cff70); }

/* The group deal (Spain 0x850530 wants exactly 80 clubs, box line 0x3f7; Portugal 0x7d0210 deals up to 60): the
 * clubs of the tier sorted by the original's compare 0x53fd40 (the city's latitude, inference; Portugal gives the
 * first 20 to South, 0x7d02e9), the first half to the southern group (Spain B2, Portugal Central), the rest to the
 * northern (B1, North), as the real Group 1 and Série A are the northern ones. */
static void group_deal(const GroupTier *g, void (*original)(void))
{
    uint32_t self = cpu.ecx;
    const SeasonRule *r;
    uint32_t obj = group_next(g, self, &r);
    if (!obj && s14_next(g, self)) {            /* 0.7.4 S14: the five groups */
        season_spa_groups_deal();
        if (!rt_unwinding) rt_ret_cdecl(0);
        return;
    }
    if (!obj) {
        original();
        return;
    }
    (void)obj;
    int sizes[SERIES_MAX];
    if (g == &PORTUGAL && series_of(next_season_of(self), sizes)) {     /* create_table deals (series_table) */
        rt_ret_cdecl(0);
        return;
    }
    uint32_t rec = record_of(g->key), north = record_of(g->groups[0]), south = record_of(g->groups[1]);
    uint32_t table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT), n = 0;
    uint32_t list = rec && north && south ? game_malloc(4u * 64u) : 0;
    for (int i = 0; list && i < count && n < 64; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE;
        if (rd32(g_mem, club + CLUB_DIVISION) == rec) wr32(g_mem, list + 4u * (uint32_t)n++, club);
    }
    if (list && n > 0) {
        uint32_t q[4] = {list, (uint32_t)n, 4u, F_BY_LATITUDE};
        call_cdecl(F_QSORT, 4, q);
        for (int i = 0; i < n && !rt_unwinding; i++)
            wr32(g_mem, rd32(g_mem, list + 4u * (uint32_t)i) + CLUB_GROUP, i < n / 2 ? south : north);
    }
    game_free(list);
    if (n != r->clubs)
        fprintf(stderr, "recomp: new divisions: %s %d: %d clubs dealt, the row has %d\n", g->file,
                next_season_of(self), n, r->clubs);
    rt_ret_cdecl(0);
}

void o_00850530(void);
RT_WRAP(00850530, spa_deal) { group_deal(&SPAIN, o_00850530); }
void o_007d0210(void);
RT_WRAP(007d0210, por_deal) { group_deal(&PORTUGAL, o_007d0210); }

/* The places of the division above a new tier 3 (season_sizes_rules): as many down as the tier sends up. */
static void group_above_rules(uint32_t obj, const GroupTier *g)
{
    if ((int32_t)rd32(g_mem, obj + OBJ_BELOW) != (int32_t)rd32(g_mem, g->key)) return;
    const SeasonRule *r = group_row(g, season_of(obj));
    if (!r) return;
    int up, down, playoff;
    group_places(g, r, &up, &down, &playoff);
    g_mem[obj + DOWN] = (uint8_t)(2 * up + (playoff ? 2 : 0));     /* P21: the two play-off winners too */
    g_mem[obj + DOWN_PLAYOFF] = 0;
    /* 0.7.4 slice 12: Liga Portugal 2's 16th plays Liga 3's play-off winner (its play-off place). The tie's code writes
     * the row's direct places (+0xc1); in every row from 2021/22 they equal the clubs that Liga 3 sends up directly. */
    if (g == &PORTUGAL) {
        season_por_third_upper_rules(obj);
        if ((int8_t)g_mem[obj + DOWN] != 2 * up)
            fprintf(stderr, "recomp: new divisions: %s: %d direct places down, %d up from the tier below\n",
                    season_change_file(obj), (int8_t)g_mem[obj + DOWN], 2 * up);
    }
}

/* PorPrm 0x7d0320 (the reserve sides at the season change) looks for a club in the table of its group tag and stops with
 * a box when it is not there (0x7d0688, line 0x3f7): with more than three series the tag South stands for the others too,
 * so the row (League::find 0x68ab70, thiscall (club, 0)) is looked for in every series. */
static int series_swap;
void season_divisions_por_swap(int begin)       /* around 0x7d0320 (its wrap is in season_esp_second.c) */
{
    uint32_t obj = begin ? object_of(PORTUGAL.key) : 0;
    series_swap = obj && season_divisions_por_layout(obj) > 3;
}

void o_0068ab70(void);
RT_WRAP(0068ab70, por_series_row)
{
    if (!series_swap) {
        o_0068ab70();
        return;
    }
    uint32_t self = cpu.ecx, club = rt_arg(0), obj = object_of(PORTUGAL.key), arr = rd32(g_mem, obj + OBJ_STAGES);
    int n = season_divisions_por_layout(obj), in_tier = self == obj;
    for (int i = 0; i < n - 1; i++) in_tier |= self == rd32(g_mem, arr + 4u * (uint32_t)i);
    for (int i = -1; in_tier && i < n - 1; i++) {
        uint32_t lg = i < 0 ? obj : rd32(g_mem, arr + 4u * (uint32_t)i);
        for (int k = 0; k < (int16_t)rd16(g_mem, lg + OBJ_CLUBS); k++)
            if (row_club(lg, k) == club) {
                rt_ret_stdcall(rd32(g_mem, lg + OBJ_TABLE) + (uint32_t)k * ROW_SIZE, 2);
                return;
            }
    }
    o_0068ab70();
}

/* ---- Greece: the second group of the second tier (20d) ---- */

/* The second group of the Greek second tier (2013/14, 2014/15, 2021/22 to 2025/26) is a second GreSecond object
 * (constructor 0x5eb2b0, 0xee bytes, ruling body 0x20 at 0x5eb301) with a new record, made by slice 26's module
 * in the Greek entry 18 (create_greek_comps 0x8347c0 is stored at 0xb64278: entry 18 of 0xb63d60, 0x48 bytes an
 * entry). create_greek_comps has no extra division flag (0x834965..0x834b02), so the group is made whenever the
 * table holds it (Q363). Its rows take comp_file gre_second (Q520), so it is the second gre_second object of the
 * rules report and the names table. */
#define KEY_GRE_FIRST 0x009cf86cu
#define KEY_GRE_SECOND 0x009cf870u
#define KEY_GRE_LOWER 0x009cf874u       /* Greek Lower Division: the pool of 0x5eb120 */
#define GRE_GROUP_COMP "league group 2"
#define GRE_GROUP_MAX 14                /* GreSecond's table: malloc(0x33a) at 0x5ebcbb, 14 rows */
#define GRE_GROUP_GROWN 21              /* the table with the sizes on (0.7.2 slice 11, league_sizes.py GROWN) */
#define F_NEW 0x00944cf1u               /* operator new, cdecl (size) */
#define F_GRE_SECOND 0x005eb2b0u        /* GreSecond::GreSecond, thiscall (year, record), ret 8 */

static uint32_t gre_make(const SeasonCompDef *d, uint32_t rec, int year, int loading);
const SeasonCompDef season_div_gre_group = {GRE_GROUP_COMP, "gre_second", SEASON_DIV_GRE_RECORD, 18, gre_make,
                                            "Greek National B Division", "Second Division Group 2", -1};

/* The group's object, or 0: the gre_second object whose record is not the National B record. */
static uint32_t gre_group(void)
{
    uint32_t o = season_comps_object(&season_div_gre_group);
    return readable(o) ? o : 0;
}

static int gre_held(int season) { return season_comps_held(GRE_GROUP_COMP, season) == 1; }

/* The group's club count in a season: its row (the second gre_second row of the season), at most the rows of
 * its table: 14, or 21 with the sizes on (the 17 of 2021/22). */
static int gre_count(int season)
{
    const SeasonRule *r = season_rules_find(season, "gre_second", 1);
    int n = r && r->clubs >= MIN_CLUBS ? r->clubs : 0;
    int most = season_sizes_on() ? GRE_GROUP_GROWN : GRE_GROUP_MAX;
    return n > most ? most : n;
}

static const uint32_t *gre_gone;        /* the clubs that went down in this change and that gre_fill leaves (gre_swap) */
static int gre_ngone;

static int gre_just_down(uint32_t club)
{
    for (int i = 0; i < gre_ngone; i++)
        if (gre_gone[i] == club) return 1;
    return 0;
}

/* Fills a record from the Greek Lower Division up to n clubs, as 0x5eb120 takes its new clubs: the clubs of the
 * Lower Division sorted by 0x4afbd0 (0x5eb1d7..0x5eb20f), the first ones moved (0x6830b0 at 0x5eb23e). */
static int gre_fill(uint32_t rec, int n)
{
    uint32_t lower = record_of(KEY_GRE_LOWER), table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT), need = n - clubs_in(rec), npool = 0, in = 0;
    if (need <= 0 || !lower || !readable(table)) return 0;
    uint32_t pool = game_malloc(4u * POOL_MAX);
    for (int i = 0; pool && i < count && npool < POOL_MAX; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE;
        if (rd32(g_mem, club + CLUB_DIVISION) == lower && !gre_just_down(club)) wr32(g_mem, pool + 4u * (uint32_t)npool++, club);
    }
    if (need > npool) need = npool;
    if (need > 0 && !rt_unwinding) {
        uint32_t a[3] = {pool, (uint32_t)npool, (uint32_t)need};
        call_cdecl(F_PICK, 3, a);
        for (int i = 0; i < need && !rt_unwinding; i++) {
            uint32_t m[3] = {rd32(g_mem, pool + 4u * (uint32_t)i), rec, 1};
            call_this(F_MOVE, 0, 3, m);         /* 0x6830b0 reads no this (0x6830b0: mov ecx, [0xdd7ef0]) */
            in++;
        }
    }
    game_free(pool);
    return in;
}

/* The module's make: a GreSecond object with the group's record. A new object (not a load) needs its clubs in
 * the record first, because the constructor calls create_table at once (0x5eb35e) and fails with fewer than its
 * count: the club moves of a new game put the list there, and a group that starts later in a game takes clubs
 * from the Lower Division. */
/* 0.7.4 slice 14 (item S08): the two groups are regional, North (the National B Division) and South (the group). At a
 * season change into a season of two groups the clubs of both are dealt by the latitude of their city (0x53fd40), as
 * the original deals the Croatian second tier (0x515190) and the Spanish and Portuguese groups (0x850530, 0x7d0210):
 * the first by latitude go to the South, as many as it has. Real: "based on geographical criteria" (en.wikipedia.org
 * 2013-14 and 2014-15 Football League (Greece)). The clubs, with the size step done, are those of both records; each
 * keeps its tier, so the store is the division alone (as 0x5152be). A new game takes the real clubs of each group
 * (the club lists). */
static int gre_deal_now;                /* 1 while the group starts its season: gre_rules deals after its size step */
static int gre_waits;                   /* the season of a group that gre_make left to gre_swap, or 0 */
static int gre_making;                  /* 1 while gre_swap makes that group */

int season_divisions_gre_waits(const SeasonCompDef *d) { return d == &season_div_gre_group && gre_waits; }

static void gre_deal(uint32_t south)
{
    uint32_t north = record_of(KEY_GRE_SECOND), table = rd32(g_mem, CLUBS);
    int count = (int)rd32(g_mem, CLUB_COUNT), n = 0, ns = clubs_in(south);
    uint32_t list = readable(north) && readable(south) && readable(table) ? game_malloc(4u * POOL_MAX) : 0;
    for (int i = 0; list && i < count && n < POOL_MAX; i++) {
        uint32_t club = table + (uint32_t)i * CLUB_SIZE, d = rd32(g_mem, club + CLUB_DIVISION);
        if (d == north || d == south) wr32(g_mem, list + 4u * (uint32_t)n++, club);
    }
    if (list && n > ns) {
        uint32_t q[4] = {list, (uint32_t)n, 4u, F_BY_LATITUDE};
        call_cdecl(F_QSORT, 4, q);
        for (int i = 0; i < n && !rt_unwinding; i++)
            wr32(g_mem, rd32(g_mem, list + 4u * (uint32_t)i) + CLUB_DIVISION, i < ns ? south : north);
        if (!rt_unwinding)
            fprintf(stderr, "recomp: new divisions: Greek second tier: %d clubs dealt by latitude, %d to the North and %d "
                            "to the South\n", n, n - ns, ns);
    }
    game_free(list);
}

static uint32_t gre_make(const SeasonCompDef *d, uint32_t rec, int year, int loading)
{
    (void)d;
    if (!loading) {
        /* At a season change the entry hook comes before GrePrm's start, so before the clubs of the new season are
         * known, and the constructor makes the table at once: the group waits for gre_swap. */
        uint32_t prm = object_of(KEY_GRE_FIRST);
        if (season_changing_rules() && !season_change_is_creating() && readable(prm) && !gre_making &&
            (int16_t)rd16(g_mem, prm + OBJ_YEAR) == year - 1) {
            gre_waits = year;
            return 0;
        }
        gre_waits = 0;
        int n = gre_count(year), got = gre_fill(rec, n);
        if (gre_making && !rt_unwinding) gre_deal(rec);
        fprintf(stderr, "recomp: new divisions: Greek second group %d: %d clubs (%d from the Lower Division)\n", year,
                clubs_in(rec), got);
        if (clubs_in(rec) < MIN_CLUBS) return 0;
    }
    uint32_t size[1] = {0xee};
    uint32_t obj = call_cdecl(F_NEW, 1, size);
    if (rt_unwinding || !readable(obj)) return 0;
    uint32_t args[2] = {(uint32_t)year, rec};
    call_this(F_GRE_SECOND, obj, 2, args);
    return rt_unwinding ? 0 : obj;
}

/* GreSecond::create_table 0x5ebcb0 (thiscall, ret) takes the clubs of the key id [0x9cf870] (0x5ebd54..0x5ebd64),
 * not of its own record. For the group's object the key holds the group's record id while the original runs. */
void o_005ebcb0(void);
RT_WRAP(005ebcb0, gre_second_table)
{
    uint32_t self = cpu.ecx, rec = rd32(g_mem, self + OBJ_RECORD), key = rd32(g_mem, KEY_GRE_SECOND);
    if (!divisions_on() || !readable(rec) || rec == record_of(KEY_GRE_SECOND)) {
        o_005ebcb0();
        return;
    }
    wr32(g_mem, KEY_GRE_SECOND, rd32(g_mem, rec));
    o_005ebcb0();
    wr32(g_mem, KEY_GRE_SECOND, key);
}

/* The places of the group (after GreSecond::set_up_rules 0x5ebde0, through season_sizes_rules), and of the
 * National A Division above while the group plays: its relegation places are the promotions of both groups, so
 * the pairs of 0x689c80 stay even (0x689df4 and 0x689dff mark a moved pair, so the second call moves the rest). The
 * joint play-offs of 2013/14, 2014/15 and 2021/22 (0.7.4 slice 14) write their own places after this
 * (season_gre_po_places). */
/* A group's promotions in a season with two groups: its own row's up, at least 1 (with changing rules off the joint
 * play-offs are not played and the group winner goes up, Q521). Row 0 of gre_second is the National B Division, row 1
 * the group (Q520). */
static int gre_up(int season, int row)
{
    const SeasonRule *r = season_rules_find(season, "gre_second", row);
    return r && r->up >= 1 ? r->up : 1;
}

static void gre_rules(uint32_t obj)
{
    uint32_t group = gre_group();
    if (!group) return;
    int s = season_of(obj);
    if (obj == group) {
        if (gre_deal_now) {
            gre_deal_now = 0;
            gre_deal(rd32(g_mem, group + OBJ_RECORD));
            if (rt_unwinding) return;
        }
        const SeasonRule *r = season_rules_find(s, "gre_second", 1);
        if (!r) return;
        g_mem[obj + UP] = (uint8_t)gre_up(s, 1);
        g_mem[obj + UP_PLAYOFF] = 0;
        g_mem[obj + DOWN_PLAYOFF] = 0;
        if (r->down >= 0) g_mem[obj + DOWN] = (uint8_t)r->down;
    } else if (!strcmp(season_change_file(obj), "gre_second") && gre_held(s)) {
        /* The National B Division in a season with the group: the two groups of one tier promote by one rule
         * (review 2). Its relegation places come from its row (season_sizes_cro_rules, item 282). The original's
         * exchange 0x5eb120 brings 2 clubs back from the Lower Division (0x5eb219), and the size step closes the gap. */
        g_mem[obj + UP] = (uint8_t)gre_up(s, 0);
        g_mem[obj + UP_PLAYOFF] = 0;
    } else if (!strcmp(season_change_file(obj), "gre_prm") && gre_held(s)) {
        /* Both groups' promotions, from their rows (at a new game GrePrm's rules run before the groups' own). */
        /* Item 282: a row that sends more clubs down shrinks the division (2014/15: 4 down, 18 clubs to 16). */
        const SeasonRule *top = season_changing_rules() ? season_rules_find(s, "gre_prm", 0) : NULL;
        g_mem[obj + DOWN] = (uint8_t)season_gre_prm_down(gre_up(s, 0) + gre_up(s, 1), top ? top->down : -1);
        g_mem[obj + DOWN_PLAYOFF] = 0;
    }
}

/* gre_prm_swap_second_and_third_division_clubs 0x5eb120 (thiscall, ret), after the chain of GrePrm 0x689c20 with
 * the National B Division (0x5eaf62, 0x5eaf6a): the group's exchange with the National A Division (as the chain does
 * at 0x689c60), its new clubs from the Lower Division up to the next row's count, the original for the National B
 * Division, then the group's relegated rows to the Lower Division (as 0x5eb25d..0x5eb28a; all its clubs when the next
 * season has no group, Q522) and its season start. */
void o_005eb120(void);
RT_WRAP(005eb120, gre_swap)
{
    uint32_t self = cpu.ecx, group = divisions_on() ? gre_group() : 0;
    if (!group || rt_unwinding) {
        /* Both groups' clubs: the original's exchange, then the size step to the rows of the new season (it would run at
         * GrePrm's free_table, 0x5eaf72, right after this), then the group with its clubs dealt (gre_make). */
        int season = gre_waits && gre_waits == next_season_of(self) ? gre_waits : 0;
        uint32_t second = object_of(KEY_GRE_SECOND), gone[32];
        int ngone = 0, rows = season && readable(second) ? (int16_t)rd16(g_mem, second + OBJ_CLUBS) : 0;
        for (int i = 0; i < rows && ngone < 32; i++) {
            uint32_t row = rd32(g_mem, second + OBJ_TABLE) + (uint32_t)i * ROW_SIZE;
            if (g_mem[row + ROW_STATUS] == 3) gone[ngone++] = rd32(g_mem, row);
        }
        o_005eb120();
        if (season && divisions_on() && !rt_unwinding) {
            /* The safe clubs over the row of the one table (21 clubs of 2012/13 to 14 and 14) go to the group, not down,
             * the worst placed first. A club that has just gone down does not come back (as the existing group's fill,
             * which runs before the leavers go). */
            const SeasonRule *r = season_rules_find(season, "gre_second", 0);
            uint32_t north = record_of(KEY_GRE_SECOND), south = season_comps_record(SEASON_DIV_GRE_RECORD);
            for (int i = rows - 1; r && north && south && i >= 0; i--) {
                uint32_t club = rd32(g_mem, rd32(g_mem, second + OBJ_TABLE) + (uint32_t)i * ROW_SIZE);
                if (clubs_in(north) <= r->clubs || clubs_in(south) >= gre_count(season)) break;
                if (rd32(g_mem, club + CLUB_DIVISION) == north) wr32(g_mem, club + CLUB_DIVISION, south);
            }
            season_sizes_step_now(self);
            gre_gone = gone;
            gre_ngone = ngone;
            gre_making = 1;
            if (!rt_unwinding && !season_comps_make_late(&season_div_gre_group, season) && !rt_unwinding)
                fprintf(stderr, "recomp: new divisions: Greek second group %d: not made\n", season);
            gre_waits = 0;
            gre_making = 0;
            gre_ngone = 0;
        }
        return;
    }
    int now = (int16_t)rd16(g_mem, self + OBJ_YEAR), next = next_season_of(self), held = gre_held(next);
    uint32_t rec = rd32(g_mem, group + OBJ_RECORD), lower = record_of(KEY_GRE_LOWER);
    int played = gre_held(season_changing_rules() ? now : season_start_year()), out = 0, leaving = 0, in = 0;
    if (played && lower) {
        uint32_t a[6] = {self, group, 1, 1, 0xffffffffu, 0xffffffffu};
        call_this(F_PROMOTE, self, 6, a);
    }
    /* The group's relegated rows (status 3 of its table, still in its record). */
    int n = played ? (int16_t)rd16(g_mem, group + OBJ_CLUBS) : 0;
    for (int i = 0; i < n; i++) {
        uint32_t row = rd32(g_mem, group + OBJ_TABLE) + (uint32_t)i * ROW_SIZE;
        leaving += g_mem[row + ROW_STATUS] == 3 && rd32(g_mem, rd32(g_mem, row) + CLUB_DIVISION) == rec;
    }
    /* The new clubs first, while the leavers are still in the group, so neither the group's pool nor the original's
     * pool for the National B Division (0x5eb1d7..0x5eb20f) can take a club that has just gone down (as the German
     * and Iberian exchanges build their pools before any club leaves). */
    if (held && !rt_unwinding) in = gre_fill(rec, gre_count(next) + leaving);
    o_005eb120();
    if (rt_unwinding) return;
    if (lower && held) {
        for (int i = 0; i < n && !rt_unwinding; i++) {
            uint32_t row = rd32(g_mem, group + OBJ_TABLE) + (uint32_t)i * ROW_SIZE, club = rd32(g_mem, row);
            if (g_mem[row + ROW_STATUS] != 3 || rd32(g_mem, club + CLUB_DIVISION) != rec) continue;
            uint32_t m[3] = {club, lower, 1};
            call_this(F_RELEGATE, self, 3, m);
            out++;
        }
    } else if (lower) {                     /* no group next season: every club to the Lower Division (Q522) */
        /* 0.7.4 slice 14: with changing rules on the group's safe clubs join the one table first, the best placed
         * first, up to its row (2015/16: the Football League of 18 took the safe clubs of both groups). */
        const SeasonRule *one = season_changing_rules() ? season_rules_find(next, "gre_second", 0) : NULL;
        uint32_t north = record_of(KEY_GRE_SECOND), table = rd32(g_mem, CLUBS);
        for (int i = 0; one && north && i < n && !rt_unwinding; i++) {
            uint32_t row = rd32(g_mem, group + OBJ_TABLE) + (uint32_t)i * ROW_SIZE, club = rd32(g_mem, row);
            if (g_mem[row + ROW_STATUS] == 3 || rd32(g_mem, club + CLUB_DIVISION) != rec) continue;
            if (clubs_in(north) >= one->clubs) break;
            wr32(g_mem, club + CLUB_DIVISION, north);
            out++;
        }
        int count = (int)rd32(g_mem, CLUB_COUNT);
        for (int i = 0; readable(table) && i < count && !rt_unwinding; i++) {
            uint32_t club = table + (uint32_t)i * CLUB_SIZE;
            if (rd32(g_mem, club + CLUB_DIVISION) != rec) continue;
            uint32_t m[3] = {club, lower, 1};
            call_this(F_RELEGATE, self, 3, m);
            out++;
        }
    }
    fprintf(stderr, "recomp: new divisions: Greek second group %d: %d out, %d in, %d clubs\n", next, out, in,
            clubs_in(rec));
    /* A league with a division above is started by its top league, not by the pass (0x48ce10, season_change.h):
     * GrePrm::start_new_season 0x5eaf50 starts the National B Division at its end (0x5eb0ec..0x5eb0f7, vtable +8)
     * and does not know the group. So the group starts here, with its clubs in place; with changing rules on, the
     * before hook of the rule kind below keeps it idle in a season with no group. */
    if (rt_unwinding) return;
    /* A group that the module makes at this change (gre_make, before GrePrm's start) is already in the next season:
     * the constructor sets its year and makes its table (0x5eb35e). A second start put it one year ahead (seed 3 of
     * the 0.6.0 long games, made in 2013): it then took its class's places (2 up) where GrePrm relegated 1 to
     * it, and at the 2015 end the Greek Cup had fewer than its 44 clubs (gre_cup.cpp 802, 0x5e9c24). */
    /* The edition it starts is the year after the National B Division's finished one (now + 1), not the rules season
     * next: with changing rules off next_season_of gives the start season for every change (Q232: the start season's
     * rules), so the group of a 2021 game (October 2021 database) held 2021 for ever and the league check of gate (a)
     * run 8 found Super League 2 South at edition 2021 at the end of 2022/23. With changing rules on next is now + 1. */
    if (held) {
        /* A group behind the National B Division (a save of a game that the old rule left at 2021) takes the finished
         * year first, so its start makes the edition now + 1, as divisions_before does for a group that comes back. */
        if ((int16_t)rd16(g_mem, group + OBJ_YEAR) < now) wr16(g_mem, group + OBJ_YEAR, (uint16_t)now);
        if ((int16_t)rd16(g_mem, group + OBJ_YEAR) < now + 1) {
            gre_deal_now = season_changing_rules();
            vcall(group, 0x8);
            gre_deal_now = 0;
        }
    } else {
        /* No group next season: it stays idle with its finished season and waits with the year before its next
         * edition (2998 when none comes), as the rule kind's before hook does (review 2: its start_new_season would
         * make a table with no club). */
        int edition = season_comps_next_edition(GRE_GROUP_COMP, next);
        wr16(g_mem, group + OBJ_YEAR, (uint16_t)((edition > next ? edition : 2999) - 1));
    }
}

/* Rule kind "divisions": the group plays only in the seasons of the table. In a season with no group it is idle
 * (season_change_skip) with the year before its next edition; when it comes back, +0x40 is the year before, so its
 * start_new_season (0x5ebe90 adds 1) makes the new season's dates (the third case of season_comps.h). */
static void divisions_before(const SeasonChange *c)
{
    /* The Croatian South in a season of one group (season_sizes_cro.c). */
    if (season_sizes_cro_south_before(c->comp, c->season)) {
        season_change_skip();
        return;
    }
    uint32_t group = gre_group();
    if (!group || c->comp != group) return;
    if (!gre_held(c->season)) {
        /* Idle: its year goes to the year before its next edition (2998 when none comes), as an object that
         * waits (season_comps.h), so the rules report and the screens do not take it for this season's group. */
        int next = season_comps_next_edition(GRE_GROUP_COMP, c->season);
        wr16(g_mem, group + OBJ_YEAR, (uint16_t)((next > c->season ? next : 2999) - 1));
        season_change_skip();
        return;
    }
    if ((int16_t)rd16(g_mem, group + OBJ_YEAR) < c->season - 1) wr16(g_mem, group + OBJ_YEAR, (uint16_t)(c->season - 1));
}

const SeasonRuleKind season_kind_divisions = {"divisions", NULL, NULL, NULL, NULL, divisions_before, NULL};

void season_divisions_rules(uint32_t obj)
{
    if (!divisions_on() || !readable(obj)) return;
    /* The 2. Bundesliga with the 3. Liga below (GerSecond::set_up_rules sets +0x20 to the regional record only
     * with the extra division flag, 0x5df441..0x5df457). */
    if (!strcmp(season_change_file(obj), "ger_second") &&
        (int32_t)rd32(g_mem, obj + OBJ_BELOW) == (int32_t)rd32(g_mem, KEY_GER_REGIONAL)) {
        const SeasonRule *r = liga3_row(season_of(obj));
        /* 0.7.4 slice 8 (item P04): in a season of the tie with the 3. Liga, the direct places and the play-off place
         * of the 16th (season_playoffs.c). At a new game the 3. Liga's places come here too (liga3_places), once the
         * object table holds both divisions. Only when both hold one edition: at a season change the 3. Liga's own
         * set_up_rules sets them for its new edition. */
        uint32_t reg = object_of(KEY_GER_REGIONAL);
        if (reg && liga3_object(reg) && season_of(reg) == season_of(obj)) liga3_places(reg);
        int tie = !rt_unwinding && season_playoffs_tie_below(obj);
        if (r && r->up >= 0) {
            g_mem[obj + DOWN] = (uint8_t)(r->up + (tie ? 0 : has_playoff(r)));
            g_mem[obj + DOWN_PLAYOFF] = (uint8_t)tie;
        }
    }
    gre_rules(obj);
    if (!rt_unwinding) season_gre_po_places(obj);       /* 0.7.4 slice 14: the joint play-offs of the two groups */
    if (!strcmp(season_change_file(obj), "spa_second")) group_above_rules(obj, &SPAIN);
    if (!strcmp(season_change_file(obj), "por_second")) group_above_rules(obj, &PORTUGAL);
}

/* ---- Club moves at a new game ---- */

int season_divisions_class_size(const char *division, int season)
{
    if (!divisions_on() || !division) return -1;
    int ita = season_ita_division_size(division, season);     /* slice 20b: Italy (season_divisions_ita.c) */
    if (ita >= 0) return ita;
    /* Germany: in a season of the 3. Liga the North division takes the 3. Liga with the flag, and keeps the
     * Regionalliga pool of 18 and 18 without it (the unplayed exchange 0x5db7b0 and the split need 36). */
    int north = !strcmp(division, "German Regional Division North"), south = !strcmp(division, "German Regional Division South");
    if ((north || south) && liga3_row(season)) {
        if (!ger_flag()) return 18;
        return north ? liga3_row(season)->clubs : 0;
    }
    /* Greece: the second group takes its row's count, at most 14 (its table). */
    if (!strcmp(division, SEASON_DIV_GRE_RECORD)) return gre_held(season) ? gre_count(season) : -1;
    /* Spain and Portugal in the new form, with the flag: the two groups take half of the row each and the
     * other group divisions none. Without the flag the tier has no object and the database stays. */
    /* Portugal's real series: the season's club list is in the North division (make_clubs.py), all series in one. The
     * three zones of 2002/03 to 2004/05 and 2009/10 to 2012/13 have lists of their own. */
    int sizes[SERIES_MAX], series = series_of(season, sizes);
    if (series && !strncmp(division, "Portuguese Second Division B ", 29)) {
        int all = 0, z = !strcmp(division + 29, "North") ? 0 : !strcmp(division + 29, "Central") ? 1 : 2;
        for (int i = 0; i < series; i++) all += sizes[i];
        if (series == 3) return sizes[z];
        if (!z) return all;
    }
    if (nation_flag(SPAIN.nation_key)) {        /* 0.7.4 S14: the five groups */
        int n = season_spa_groups_class_size(division, season);
        if (n >= 0) return n;
    }
    const GroupTier *tiers[2] = {&SPAIN, &PORTUGAL};
    for (int t = 0; t < 2; t++) {
        const GroupTier *g = tiers[t];
        if (!group_row(g, season) || !nation_flag(g->nation_key)) continue;
        for (int k = 0; k < 2; k++)
            if (!strcmp(division, g->group_names[k])) return group_size(g, season);
        /* The groups that end keep their database clubs (-1), unplayed (Q527): the cups take them (PorCup
         * 0x7ce2d6..0x7ce2f0 counts the three zones; a 2021/22 start stopped at por_cup.cpp 74 when they had none). */
    }
    return -1;
}

int season_divisions_list_on(const char *division, int season)
{
    if (!division) return 1;
    if (!strcmp(division, "German Regional Division North") && liga3_row(season)) return divisions_on() && ger_flag();
    if (!strcmp(division, PORTUGAL.group_names[0])) {       /* the list of all the real series: only when they play */
        int sizes[SERIES_MAX];
        const SeasonRule *r = row_in(PORTUGAL.file, season, 0);
        if (r && season_por_third_series(r->clubs_text, sizes) > 3) return series_of(season, sizes) != 0;
    }
    if (season == 2004 && !strncmp(division, "Portuguese Second Division B ", 29)) {  /* 12d: with changing rules off, as before */
        int sizes[SERIES_MAX];
        return series_of(season, sizes) != 0;
    }
    if (season == 2020 && !strncmp(division, "Spanish Second Division B", 25))      /* 0.7.4 S14: the five groups */
        return divisions_on() && nation_flag(SPAIN.nation_key) && season_spa_groups_class_size(division, season) > 0;
    const GroupTier *tiers[2] = {&SPAIN, &PORTUGAL};
    for (int t = 0; t < 2; t++)
        for (int k = 0; k < 2; k++)
            if (!strcmp(division, tiers[t]->group_names[k]) && group_row(tiers[t], season))
                return divisions_on() && nation_flag(tiers[t]->nation_key);
    return 1;
}

int season_divisions_new_record(const char *division)
{
    if (division && divisions_on() && !strcmp(division, "Spanish Second Division B"))      /* 0.7.4 S14: group 5 */
        return nation_flag(SPAIN.nation_key) && season_spa_groups_class_size(division, season_start_year()) > 0;
    return division && !strcmp(division, SEASON_DIV_GRE_RECORD);
}

/* The counters of the Select League(s) screen (2026-10-14-start-new-game-inventory.md, 1c): the leagues to load,
 * the selected nations and the first selected nation. save_game_data 0x82e430 writes them (0x82e8ab, 0x82e8c8). */
#define LEAGUES_TO_LOAD 0x00ae2d00u
#define SELECTED_NATIONS 0x00ae2d04u
#define MAIN_NATION 0x00ae2d08u
#define SELECTED 0x02u

void season_divisions_test_extra(void)
{
    const char *want = getenv("RECOMP_TEST_EXTRA");
    static const struct { const char *name; uint32_t key; } nations[] = {
        {"germany", KEY_GERMANY}, {"italy", 0x009cf360u}, {"spain", 0x009cf488u}, {"portugal", 0x009cf434u},
        {"sweden", 0x009cf4a8u},
    };
    uint32_t table = rd32(g_mem, NATIONS);
    if (!want || !*want || !readable(table)) return;
    for (size_t i = 0; i < sizeof nations / sizeof nations[0]; i++) {
        int32_t id = (int32_t)rd32(g_mem, nations[i].key);
        if (!strstr(want, nations[i].name) || id < 0) continue;
        /* Item 226: the click on the extra division box (Select League(s), id 0x38, 0x81e139..0x81e288). A nation
         * with flag 0 first becomes a selected nation (flag 2, one more league and one more selected nation, the
         * first selected nation when there is none), then bit 0x04 goes on with one more league. A flag of 0x04
         * alone, which the screen never makes, gave a nation that create_game trims as not loaded (comp history
         * 0x539ae0 at 0x828371, clubs 0x5267c0 at 0x828395) but makes the competitions of (+0x11c not 0,
         * key_nation_create_all_comps 0x669196): PorSuper::select_teams 0x7d3260 then found no league champion
         * (comp_util_get_latest_placed_club 0x4afd80) and stopped at por_super.cpp 211, SpaSuper at 203. */
        uint32_t nation = table + (uint32_t)id * NATION_SIZE;
        uint8_t before = g_mem[nation + NATION_SELECTED];
        if (!before) {
            g_mem[nation + NATION_SELECTED] = SELECTED;
            wr32(g_mem, LEAGUES_TO_LOAD, rd32(g_mem, LEAGUES_TO_LOAD) + 1);
            wr32(g_mem, SELECTED_NATIONS, rd32(g_mem, SELECTED_NATIONS) + 1);
            if (!rd32(g_mem, MAIN_NATION)) wr32(g_mem, MAIN_NATION, nation);
        }
        if (!(before & EXTRA_DIVISION)) {
            g_mem[nation + NATION_SELECTED] |= EXTRA_DIVISION;
            wr32(g_mem, LEAGUES_TO_LOAD, rd32(g_mem, LEAGUES_TO_LOAD) + 1);
        }
        fprintf(stderr, "recomp: new divisions: test: extra division of %s on (flags %u before%s)\n",
                nations[i].name, before, before ? "" : ", the nation is selected with it");
    }
}

