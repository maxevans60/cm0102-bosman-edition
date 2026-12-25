/* The UEFA Cup with a group stage (0.6.0 slice 22, change point U2: 2004/05 to 2008/09), season_uefa.h. */
#include "season_con_champ.h"
#include "season_bel_playoffs.h"
#include "season_kor_stages.h"
#include "season_por_third.h"
#include "season_sizes_arg.h"
#include "win.h"
#include "season.h"
#include "season_uefa.h"
#include "season_cups.h"
#include "season_cup_forms_game.h"
#include "season_uefa_league.h"
#include "season_uefa_days.h"
#include "season_playoffs.h"
#include "season_den_playoffs.h"
#include "season_europe_po.h"
#include "season_uk_po.h"
#include "season_load.h"
#include "season_gre_po.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_TABLE 0xadadfcu
#define KEY_UC 0x9cf6f0u
#define UC_VTABLE 0x00970790u
#define RULING_BODIES 0xae28f0u

#define F_LEAGUE_ROW 0x006826d0u        /* League::get_table_row, thiscall (index) */
#define F_RANDOM 0x0090cfc0u            /* utils_random, cdecl (range) */
#define F_CALLOC 0x00945501u            /* cdecl (count, size) */
#define F_MALLOC 0x00944e46u            /* cdecl (size) */
#define F_FREE 0x009452cau              /* cdecl (block) */
#define F_NEW 0x00944cf1u               /* operator new, cdecl (size) */
#define F_QSORT 0x00945333u             /* qsort, cdecl (base, count, size, compare), as 0x585435 */
#define F_SEED_ORDER 0x00586f60u        /* european_cup_compare_clubs_by_seed: European seed, then reputation */
#define F_BOOKINGS 0x007e9180u          /* RulingBody::reset_bookings_for_club, thiscall (club) */
#define F_LEAGUE_STAGE 0x0068b100u      /* League_Stage::League_Stage, thiscall, 22 arguments */
#define F_GROUP_NEWS 0x00684230u        /* League::send_group_draw_news, thiscall () */
#define F_CUP_STAGE 0x00522e00u         /* Cup_Stage::Cup_Stage, thiscall, 15 arguments */
#define F_SET_UP_ROUND 0x0051c800u      /* Cup::set_up_round, thiscall (round) */
#define F_DRAW_DATE 0x00521e60u         /* cup_set_round_draw_date, cdecl (table, round, day, month, year+, weekday, year) */
#define F_MATCH_DATE 0x00521eb0u        /* cup_set_round_match_date, cdecl (..., weekday, time, year, venue) */
#define F_GROUP_DATE 0x0068a160u        /* league_round_set_date, cdecl (table, round, day, month, year+, weekday, time, year, 0) */
#define F_GROUP_SLOT 0x0068a1c0u        /* league_round_set_match_slot, cdecl (table, round, slot, weekday, kind, option, value) */

#define ROUND_SIZE 0x68u                /* a round of a Cup round table */
#define GROUP_ROUND_SIZE 0x41u          /* a match day of a League round table (0x68a160) */
#define MAX_STAGES 13                   /* the stage array (ensure_stage_array), as the Champions League's */
#define MAX_GROUPS 12
#define MAX_GROUP_CLUBS 5
#define MAX_GROUP_DAYS 6
#define KO_CLUBS 32
#define KO_ROUNDS 5
#define KO_TIES 16
#define KO_PO_CLUBS 16                  /* slice 24: the knockout round play-offs, then a round of 16 */
#define KO_PO_ALL 24                    /* their clubs and the 8 group winners */

/* The group stage of a row: 8 groups of 5 that meet once and send three (2004/05 to 2008/09), or 12 groups of 4 that
 * meet twice and send two (the Europa League, 2009/10 on). */
typedef struct {
    int groups, clubs, meetings, through, days;
    int ko_po;                          /* slice 24 (2021/22 on): 16, the clubs of the knockout round play-offs */
    int league;                         /* slice 25 (2024/25 on): the matches of a club in the league phase, else 0 */
} UcGroups;

/* The group stage of the cup of kind ('e' the Europa League, 'k' the Conference League) in row r. */
static int uc_format(int kind, const SeasonUefa *r, UcGroups *f)
{
    if (!r) return 0;
    if (kind == 'k')
        f->groups = r->ecl_groups, f->clubs = r->ecl_group_clubs, f->meetings = r->ecl_meetings,
        f->through = r->ecl_through, f->ko_po = r->ecl_ko_po;
    else
        f->groups = r->uc_groups, f->clubs = r->uc_group_clubs, f->meetings = r->uc_meetings,
        f->through = r->uc_through, f->ko_po = r->uc_ko_po;
    /* Slice 25: the league phase, one table of 36 (1 group, 24 through) with 8 or 6 match days, then the knockout
     * phase play-offs of places 9 to 24 and a round of 16 with places 1 to 8. */
    f->league = kind == 'k' ? r->ecl_league : r->uc_league;
    if (f->league) {
        f->days = f->league;
        return f->groups == 1 && f->clubs == SEASON_LEAGUE_CLUBS && f->through == 24 && f->ko_po == KO_PO_CLUBS &&
               f->days <= SEASON_LEAGUE_MAX_DAYS;
    }
    if (f->groups < 2 || f->groups > MAX_GROUPS || f->clubs < 3 || f->clubs > MAX_GROUP_CLUBS || f->meetings < 1 ||
        f->meetings > 2)
        return 0;
    /* An odd count rests one club on each match day (League::create_fixtures 0x6835c0 adds the resting place,
     * 0x683c1b): 5 clubs meet once on 5 days, 4 clubs twice on 6 days. */
    f->days = (f->clubs % 2 ? f->clubs : f->clubs - 1) * f->meetings;
    if (f->days > MAX_GROUP_DAYS) return 0;
    /* Slice 24, the knockout round play-offs (2021/22 on): the 8 runners-up meet the 8 Champions League thirds, and
     * the 8 winners of those ties meet the 8 group winners in the round of 16. */
    if (f->ko_po) return f->groups == 8 && f->through == 2 && f->ko_po == KO_PO_CLUBS;
    /* The knockout of 32: the clubs that go through and the 8 Champions League thirds. */
    return f->groups * f->through + 8 == KO_CLUBS;
}
#define WEEKDAY_UC 3                    /* the weekday of the UEFA Cup rounds of the original (0x9026a4) */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }
static int uc_inner;                    /* 1: the wrap of the round table passes to the original */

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

/* The Europa League or (slice 24) the Conference League: the kind 'e' or 'k', 0 for any other object. */
static int is_uc(uint32_t obj) { return season_uefa_cup_kind(obj); }
static const char *uc_name(uint32_t uc) { return is_uc(uc) == 'k' ? "Conference League" : "Europa League"; }
/* A UEFA Cup with a group stage holds 3 to 13 stages (the original's has none, +0x2c = 0 at 0x902344); with a league
 * phase (slice 25) 2: the league phase and the knockout stage. */
static int groups_layout(uint32_t uc)
{
    int32_t n = is_uc(uc) ? (int32_t)rd32(g_mem, uc + 0x2c) : 0;
    return n >= 2 && n <= MAX_STAGES;
}
static int ko_slot(uint32_t uc) { return (int32_t)rd32(g_mem, uc + 0x2c) - 1; }
static uint32_t stage_at(uint32_t uc, int i) { return rd32(g_mem, rd32(g_mem, uc + 0xc) + 4u * (uint32_t)i); }

static int random_below(int n)
{
    uint32_t a[1] = {(uint32_t)n};
    int k = (int)call_cdecl(F_RANDOM, 1, a);
    return k < 0 || k >= n ? 0 : k;
}

static uint32_t row_club(uint32_t stage, int pos)
{
    uint32_t a[1] = {(uint32_t)pos};
    uint32_t row = call_this(F_LEAGUE_ROW, stage, 1, a);
    return rt_unwinding || !readable(row) ? 0 : rd32(g_mem, row);
}

static uint32_t game_malloc(uint32_t size)
{
    uint32_t a[1] = {size};
    uint32_t p = call_cdecl(F_MALLOC, 1, a);
    if (!rt_unwinding && readable(p)) memset(g_mem + p, 0, size);
    return rt_unwinding ? 0 : p;
}

static void game_free(uint32_t p)
{
    uint32_t a[1] = {p};
    if (readable(p)) call_cdecl(F_FREE, 1, a);
}

/* The stage array (13 slots, as the Champions League's, 0x583800) */
static int ensure_stage_array(uint32_t uc)
{
    if (readable(rd32(g_mem, uc + 0xc))) return 1;
    uint32_t arr = game_malloc(13 * 4);
    if (!arr) return 0;
    wr32(g_mem, uc + 0xc, arr);
    return 1;
}

/* Deletes the stages of the season that ends (as EuropeanCup::start_new_season 0x584e04..0x584e28). */
static void free_stages(uint32_t uc)
{
    uint32_t arr = rd32(g_mem, uc + 0xc);
    int32_t now = (int32_t)rd32(g_mem, uc + 0x30);
    for (int i = 0; readable(arr) && i <= now && i < 13 && !rt_unwinding; i++) {
        uint32_t st = rd32(g_mem, arr + 4u * (uint32_t)i);
        if (readable(st)) {
            uint32_t a[1] = {1};
            call_this(rd32(g_mem, rd32(g_mem, st)), st, 1, a);     /* the scalar deleting destructor */
        }
        if (!rt_unwinding) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    }
    if (!rt_unwinding) wr32(g_mem, uc + 0x30, 0xffffffffu);
}

static void set_date(uint32_t t, int r, int draw_day, int draw_month, int draw_year, int day, int month, int year_off,
                     int venue, uint32_t year)
{
    uint32_t d[7] = {t, (uint32_t)r, (uint32_t)draw_day, (uint32_t)draw_month, (uint32_t)draw_year, 4, year};
    call_cdecl(F_DRAW_DATE, 7, d);
    uint32_t m[9] = {t, (uint32_t)r, (uint32_t)day, (uint32_t)month, (uint32_t)year_off, WEEKDAY_UC, 2, year,
                     (uint32_t)venue};
    if (!rt_unwinding) call_cdecl(F_MATCH_DATE, 9, m);
}

/* The record of the original's table with round code code, or 0. */
static uint32_t record_of(uint32_t t, int rounds, int code)
{
    for (int r = 0; r < rounds; r++)
        if ((int16_t)rd16(g_mem, t + (uint32_t)r * ROUND_SIZE + 7) == code) return t + (uint32_t)r * ROUND_SIZE;
    return 0;
}

static void set_round(uint32_t rec, int index, int code, int clubs, int fresh, int first, int flags, int gap)
{
    wr16(g_mem, rec + 7, (uint16_t)code);
    wr16(g_mem, rec + 9, (uint16_t)index);
    wr16(g_mem, rec + 0xd, (uint16_t)flags);
    wr16(g_mem, rec + 0x18, (uint16_t)clubs);
    wr16(g_mem, rec + 0x1a, (uint16_t)(clubs / 2));
    wr16(g_mem, rec + 0x1c, (uint16_t)fresh);
    wr16(g_mem, rec + 0x1e, (uint16_t)first);
    if (gap) g_mem[rec + 0x22] = (uint8_t)gap;
}

/* The original's round table of stage -1 (8 or 9 rounds). */
static uint32_t original_table(uint32_t uc, int *rounds)
{
    uint32_t saved_esp = cpu.esp;
    cpu.esp -= 16;
    uint32_t out = cpu.esp;
    for (int i = 0; i < 16; i += 4) wr32(g_mem, out + (uint32_t)i, 0);
    uint32_t a[4] = {0xffffffffu, out, out + 4, out + 8};
    uc_inner = 1;
    uint32_t t = call_this(rd32(g_mem, rd32(g_mem, uc) + 0x3c), uc, 4, a);
    uc_inner = 0;
    *rounds = (int16_t)rd16(g_mem, out);
    if (rt_unwinding) return 0;
    cpu.esp = saved_esp;
    return rt_unwinding || !readable(t) ? 0 : t;
}

/* ---- Stage -1: Q1, Q2 and R1 ---- */

void o_009025c0(void);

/* Slice 23: the round table of stage -1 for the access list (season_uefa_qual.c), made from the original's qualifying
 * round record (code 0xdc). */
static uint32_t uc_access_table(uint32_t uc, int *n)
{
    int rounds = 0;
    uint32_t orig = original_table(uc, &rounds);
    uint32_t qr = orig ? record_of(orig, rounds, 0xdc) : 0;
    uint32_t t = !qr ? 0 : is_uc(uc) == 'k' ? season_uefa_ecl_qual_table(uc, qr, n) : season_uefa_uc_qual_table(uc, qr, n);
    game_free(orig);
    return rt_unwinding ? 0 : t;
}

/* A copy of the round table that the set-up made (+0xa3, +0x3c rounds), for a reader of stage -1 at any date: the
 * clubs' entry codes change in the season, so the layout is not made again. */
static uint32_t uc_saved_table(uint32_t uc, int *n)
{
    uint32_t src = rd32(g_mem, uc + 0xa3);
    int rounds = (int16_t)rd16(g_mem, uc + 0x3c);
    if (!readable(src) || rounds < 1 || rounds > 16) return 0;
    uint32_t t = game_malloc(ROUND_SIZE * (uint32_t)rounds);
    if (rt_unwinding || !t) return 0;
    memcpy(g_mem + t, g_mem + src, ROUND_SIZE * (uint32_t)rounds);
    *n = rounds;
    return t;
}

/* The access list at the set-up of a season: the qualifying rounds and a group stage of f. Returns 1 when it
 * returned the table to the caller. */
static int uc_access_round_table(uint32_t uc, const UcGroups *f, uint32_t out_rounds)
{
    int n = 0;
    uint32_t t = uc_access_table(uc, &n);
    if (rt_unwinding || !t) return 0;
    wr32(g_mem, uc + 0x2c, (uint32_t)(f->groups + 1));
    wr32(g_mem, uc + 0x30, 0xffffffffu);
    if (!ensure_stage_array(uc)) {
        wr32(g_mem, uc + 0x2c, 0);
        game_free(t);
        return 0;
    }
    /* As the original writes them (0x9025e7, 0x902601): the rounds and a name of 0 as words, the fourth a dword 0. */
    uint32_t out_name = rt_arg(2), out_fourth = rt_arg(3);
    if (readable(out_rounds)) wr16(g_mem, out_rounds, (uint16_t)n);
    if (readable(out_name)) wr16(g_mem, out_name, 0);
    if (readable(out_fourth)) wr32(g_mem, out_fourth, 0);
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, uc + 0x40);
    fprintf(stderr, "recomp: uefa: %s %u/%02u: %d qualifying rounds, %d groups of %d\n", uc_name(uc), year,
            (year + 1) % 100, n, f->groups, f->clubs);
    rt_ret_stdcall(t, 4);
    return 1;
}

/* The sizes of Q1, Q2 and R1 of row r for a UEFA Cup with count slots (see the head of the file), or 0. */
static int qual_sizes(uint32_t uc, const SeasonUefa *r, int *q1, int *q2, int *r1)
{
    int count = (int16_t)rd16(g_mem, uc + 0x3e), b2 = (int8_t)g_mem[uc + 0xb2];
    UcGroups f;
    *r1 = r ? season_uefa_uc_round(r, "R1") : 0, *q2 = r ? season_uefa_uc_round(r, "Q2") : 0;
    *q1 = 2 * (count - 8 - *r1) - *q2;
    return uc_format('e', r, &f) && f.groups == 8 && f.clubs == 5 && f.meetings == 1 &&
           season_uefa_uc_round(r, "KO") == KO_CLUBS && season_uefa_cl_round_of_16(r) && b2 == 0 && *r1 == 80 &&
           *q2 > 0 && *q2 % 2 == 0 && *q1 >= 2 && *q1 % 2 == 0 && count > 100;
}

/* The round table of Q1, Q2 and R1 (game memory, as the original's), or 0. It changes nothing else. */
static uint32_t qual_table(uint32_t uc, int q1, int q2, int r1)
{
    int rounds = 0;
    uint32_t orig = original_table(uc, &rounds);
    uint32_t qr = orig ? record_of(orig, rounds, 0xdc) : 0, first = orig ? record_of(orig, rounds, 10) : 0;
    uint32_t t = qr && first ? game_malloc(3 * ROUND_SIZE) : 0;
    if (t) {
        memcpy(g_mem + t, g_mem + qr, ROUND_SIZE);
        memcpy(g_mem + t + ROUND_SIZE, g_mem + qr, ROUND_SIZE);
        memcpy(g_mem + t + 2 * ROUND_SIZE, g_mem + first, ROUND_SIZE);
    }
    game_free(orig);
    if (!t || rt_unwinding) return 0;
    /* Codes 250 and 260 are the "First" and "Second Qualifying Phase" of the round names (0x4b4850), as the Champions
     * League's (0x583d13, 0x583d88); 10 is "First Round". */
    set_round(t, 0, 250, q1, q1, 0, 0, 0);
    set_round(t + ROUND_SIZE, 1, 260, q2, q2 - q1 / 2, q1, 0, 0);
    set_round(t + 2 * ROUND_SIZE, 2, 10, r1, r1 - q2 / 2, q1 + q2 - q1 / 2, 0x400, 0);
    /* Q1 on 13 July. */
    int year = (int16_t)rd16(g_mem, uc + 0x40);
    set_date(t, 0, 1, 6, 0, 13, 6, 0, 0, (uint32_t)year);
    if (!rt_unwinding) season_uefa_cup_qual_dates(t + ROUND_SIZE, t + 2 * ROUND_SIZE, year);
    return rt_unwinding ? 0 : t;
}

static uint32_t ko_table(uint32_t uc, int ko_po);
static uint32_t group_table(uint32_t year, int days);
static uint32_t uc_group_name(int g);

/* Item 298. */
static void pre_group_dates(int kind, const SeasonUefa *r, uint32_t t, int rounds, int year)
{
    if (rt_unwinding || kind != 'e' || !r || r->uc_groups || r->uc_league || season_uefa_uc_round(r, "QR") <= 0 ||
        !readable(t) || rounds < 2 || rounds > 16)
        return;
    uint32_t qr = record_of(t, rounds, 0xdc), first = record_of(t, rounds, 10), second = record_of(t, rounds, 20);
    if (!qr || !first || !season_uefa_cup_qual_dates(qr, first, year) || rt_unwinding) return;
    /* The second round's draw (29 September with weekday 4, 0x902858..0x90285e: 26 September 2003) comes after the
     * first round's second leg (2 October 2003 when the rule moves it a week). */
    if (second) season_uefa_cup_draw_after(first, second, year);
}

/* The return addresses of the two calls that set up a season's rounds: the constructor (call at 0x9023cd) and
 * set_up_rules 0x9030b0 (call at 0x9030ca). */
#define UC_SETUP_CONSTRUCTOR 0x009023d0u
#define UC_SETUP_RULES 0x009030cdu

/* Uefa_Cup::create_round_table, thiscall (stage, &rounds, &name, &league) ret 0x10. */
RT_WRAP(009025c0, uc_round_table)
{
    uint32_t uc = cpu.ecx;
    int stage = (int8_t)rt_arg(0);
    if (uc_inner || !is_uc(uc)) {
        o_009025c0();
        return;
    }
    uint32_t out_rounds = rt_arg(1), out_name = rt_arg(2), out_league = rt_arg(3), ret = rd32(g_mem, cpu.esp);
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, uc + 0x40);
    const SeasonUefa *r = season_uefa_row((int)year);
    UcGroups f;
    int kind = is_uc(uc), have_f = uc_format(kind, r, &f), q1, q2, r1;
    /* The seasons of the access list (slice 23: 2009/10 on; slice 22's groups of 2004/05 to 2008/09 have none). */
    int access = have_f && season_uefa_access_places(r->season, 'c', 1);
    if (stage == -1 && (ret == UC_SETUP_CONSTRUCTOR || ret == UC_SETUP_RULES)) {
        if (readable(rd32(g_mem, uc + 0xc)) && (int32_t)rd32(g_mem, uc + 0x30) >= 0) free_stages(uc);
        if (rt_unwinding) return;
        if (access && (int8_t)g_mem[uc + 0xb2] == 0 && uc_access_round_table(uc, &f, out_rounds)) return;
        if (rt_unwinding) return;
        /* Slice 24: the format of 2004/05 to 2008/09 is the Europa League's only. */
        if (kind != 'e' || !qual_sizes(uc, r, &q1, &q2, &r1)) {
            if ((int32_t)rd32(g_mem, uc + 0x2c) != 0) wr32(g_mem, uc + 0x2c, 0);
            if (r && (r->uc_groups || kind == 'k'))
                fprintf(stderr, "recomp: uefa: %s %u groups not possible here (b2 %d, %d slots)\n",
                        kind == 'k' ? "Conference League" : "UEFA Cup", year, (int8_t)g_mem[uc + 0xb2],
                        (int16_t)rd16(g_mem, uc + 0x3e));
            o_009025c0();
            if (readable(out_rounds)) pre_group_dates(kind, r, cpu.eax, (int16_t)rd16(g_mem, out_rounds), (int)year);
            return;
        }
        uint32_t t = qual_table(uc, q1, q2, r1);
        if (rt_unwinding) return;
        if (!t) {
            o_009025c0();
            return;
        }
        wr32(g_mem, uc + 0x2c, (uint32_t)(f.groups + 1));
        wr32(g_mem, uc + 0x30, 0xffffffffu);
        if (!ensure_stage_array(uc)) {
            wr32(g_mem, uc + 0x2c, 0);
            game_free(t);
            if (!rt_unwinding) o_009025c0();
            return;
        }
        if (readable(out_rounds)) wr16(g_mem, out_rounds, 3);
        if (readable(out_name)) wr16(g_mem, out_name, 0);       /* as the original (0x902601) */
        if (readable(out_league)) wr32(g_mem, out_league, 0);
        fprintf(stderr, "recomp: uefa: UEFA Cup %u/%02u with groups: Q1 %d, Q2 %d, R1 %d\n", year, (year + 1) % 100,
                q1, q2, r1);
        rt_ret_stdcall(t, 4);
        return;
    }
    if (!groups_layout(uc) || stage < -1 || stage > ko_slot(uc) || !have_f) {
        o_009025c0();
        if (stage == -1 && readable(out_rounds))       /* a reader of the season before groups: the same dates */
            pre_group_dates(kind, r, cpu.eax, (int16_t)rd16(g_mem, out_rounds), (int)year);
        return;
    }
    /* A reader: the tables of this season's format, with no change to the object. */
    uint32_t t = 0;
    int rounds = 0, name = 0, league = 0;
    if (stage == -1) {
        if (access) t = uc_saved_table(uc, &rounds);
        else if (kind == 'e' && qual_sizes(uc, r, &q1, &q2, &r1)) t = qual_table(uc, q1, q2, r1), rounds = 3;
    } else if (stage < f.groups && f.league) {
        int weekday = 0;
        const SeasonLeagueDay *days = season_uefa_league_days((char)kind, (int)year, &weekday);
        t = season_uefa_league_table(year, f.days, days, weekday), rounds = f.days, name = (int)uc_group_name(0), league = 1;
    } else if (stage < f.groups) {
        t = group_table(year, f.days), rounds = f.days, name = (int)uc_group_name(stage), league = 1;
    } else {
        t = ko_table(uc, f.ko_po ? 1 : 0), rounds = KO_ROUNDS;
    }
    if (rt_unwinding) return;
    if (!t) {
        o_009025c0();
        return;
    }
    if (readable(out_rounds)) wr16(g_mem, out_rounds, (uint16_t)rounds);
    if (readable(out_name)) wr16(g_mem, out_name, (uint16_t)name);
    if (readable(out_league)) wr32(g_mem, out_league, (uint32_t)league);
    rt_ret_stdcall(t, 4);
}

/* ---- The group stage ---- */

/* The clubs of the group draw: those that won their last round, entry byte +5 = 1, as the Champions League's
 * qualifiers (draw_phase1_groups 0x585383..0x5853a6). */
static int uc_group_entrants(uint32_t uc, uint32_t *clubs, int max)
{
    int n = 0, count = (int16_t)rd16(g_mem, uc + 0x3e);
    uint32_t entries = rd32(g_mem, uc + 0xa7);
    /* Slice 23, the access list: also every club in the slots after the rounds and before the 8 slots of the
     * Champions League thirds (the group clubs, the Champions League losers for the groups). */
    int ecl = is_uc(uc) == 'k';
    int direct = ecl ? season_uefa_ecl_direct_first(uc) : season_uefa_uc_direct_first(uc);
    if (direct >= 0 && ecl) season_uefa_ecl_fill_drops(uc);
    else if (direct >= 0) season_uefa_uc_fill_drops(uc);
    if (rt_unwinding) return 0;
    for (int i = 0; readable(entries) && i < count; i++)
        if ((g_mem[entries + 6u * (uint32_t)i + 5] == 1 || (direct >= 0 && i >= direct && i < count - 8)) &&
            readable(rd32(g_mem, entries + 6u * (uint32_t)i))) {
            if (n < max) clubs[n] = rd32(g_mem, entries + 6u * (uint32_t)i);
            n++;
        }
    return n;
}

/* The name of group g: 0x41f + g, "Group A" to "Group P" (the name table 0x4b9a44; 0x43d + g, the names of the
 * Champions League's phase 1 at 0x583ed8, read "Phase 1 Group A"). */
static uint32_t uc_group_name(int g) { return 0x41fu + (uint32_t)g; }

/* The match days of the groups: season_uefa_days.c (season_uefa_group_days). */
static uint32_t group_table(uint32_t year, int days)
{
    const SeasonLeagueDay *dates = season_uefa_group_days((int)year, days);
    uint32_t t = game_malloc((uint32_t)days * GROUP_ROUND_SIZE);
    for (int d = 0; t && d < days && !rt_unwinding; d++) {
        uint32_t a[9] = {t, (uint32_t)d, (uint32_t)dates[d].day, (uint32_t)dates[d].month,
                         (uint32_t)dates[d].year_off, WEEKDAY_UC, 2, year, 0};
        call_cdecl(F_GROUP_DATE, 9, a);
        uint32_t s[7] = {t, (uint32_t)d, 0, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0};
        if (!rt_unwinding) call_cdecl(F_GROUP_SLOT, 7, s);
    }
    return rt_unwinding ? 0 : t;
}

/* Puts the clubs (in pots of f->groups by seed) into the groups, one of each pot a group, two clubs of one nation
 * (club +0x53) in a group only when no other draw is found. */
static int draw_groups(const UcGroups *f, const uint32_t *clubs, uint32_t groups[MAX_GROUPS][MAX_GROUP_CLUBS])
{
    for (int relax = 0; relax < 2; relax++)
        for (int attempt = 0; attempt < 50; attempt++) {
            int ok = 1;
            for (int pot = 0; pot < f->clubs && ok; pot++) {
                int used[MAX_GROUPS] = {0};
                for (int k = 0; k < f->groups && ok; k++) {
                    uint32_t club = clubs[pot * f->groups + k];
                    int cand[MAX_GROUPS], n = 0;
                    for (int g = 0; g < f->groups; g++) {
                        if (used[g]) continue;
                        int same = 0;
                        for (int p = 0; p < pot && !relax; p++)
                            same |= rd32(g_mem, groups[g][p] + 0x53) == rd32(g_mem, club + 0x53);
                        if (!same) cand[n++] = g;
                    }
                    if (!n) {
                        ok = 0;
                        break;
                    }
                    int g = cand[random_below(n)];
                    if (rt_unwinding) return 0;
                    used[g] = 1;
                    groups[g][pot] = club;
                }
            }
            if (ok) return 1;
        }
    return 0;
}

/* Sorts n clubs by the European seed (0x586f60, as the original's draws 0x585435). */
static int sort_by_seed(uint32_t *clubs, int n)
{
    uint32_t list = game_malloc(4u * (uint32_t)n);
    if (!list) return 0;
    for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, clubs[i]);
    uint32_t q[4] = {list, (uint32_t)n, 4, F_SEED_ORDER};
    call_cdecl(F_QSORT, 4, q);
    if (rt_unwinding) return 0;
    for (int i = 0; i < n; i++) clubs[i] = rd32(g_mem, list + 4u * (uint32_t)i);
    game_free(list);
    return !rt_unwinding;
}

/* ---- The league phase. */

static void draw_league_stage(uint32_t uc, const UcGroups *f)
{
    uint32_t clubs[SEASON_LEAGUE_CLUBS + 8];
    int n = uc_group_entrants(uc, clubs, SEASON_LEAGUE_CLUBS + 8);
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, uc + 0x40);
    if (rt_unwinding) return;
    if (n != SEASON_LEAGUE_CLUBS) {
        fprintf(stderr, "recomp: uefa: %s league phase: %d clubs, not 36\n", uc_name(uc), n);
        return;
    }
    int weekday = 0;
    const SeasonLeagueDay *days = season_uefa_league_days((char)is_uc(uc), (int)year, &weekday);
    uint32_t st = season_uefa_league_make(uc, clubs, f->league, 0, uc_group_name(0), days, weekday);
    if (rt_unwinding || !st) return;
    wr32(g_mem, rd32(g_mem, uc + 0xc), st);
    wr32(g_mem, uc + 0x30, 0);
    season_uefa_league_news(st);
    if (!rt_unwinding)
        fprintf(stderr, "recomp: uefa: %s %u/%02u: league phase drawn\n", uc_name(uc), year, (year + 1) % 100);
}

static void draw_league_knockout(uint32_t uc, uint32_t year)
{
    uint32_t league = stage_at(uc, 0);
    if (!readable(league)) return;
    uint32_t ca[2] = {KO_PO_ALL, 4};
    uint32_t list = call_cdecl(F_CALLOC, 2, ca);
    uint32_t tiers = rt_unwinding || !readable(list) ? 0 : game_malloc(KO_PO_ALL);
    if (rt_unwinding) return;
    uint32_t table = 0, obj = 0;
    if (tiers && season_uefa_league_knockout_list(league, list, tiers)) {
        uint32_t bodies = rd32(g_mem, RULING_BODIES);
        uint32_t body = readable(bodies) ? rd32(g_mem, rd32(g_mem, bodies) + 4u * (uint32_t)(int8_t)g_mem[uc + 0x50]) : 0;
        for (int i = 0; i < KO_PO_ALL && readable(body) && !rt_unwinding; i++) {
            uint32_t a[1] = {rd32(g_mem, list + 4u * (uint32_t)i)};
            call_this(F_BOOKINGS, body, 1, a);
        }
        table = rt_unwinding ? 0 : ko_table(uc, 1);
        uint32_t sz[1] = {0xb2};
        obj = table && !rt_unwinding ? call_cdecl(F_NEW, 1, sz) : 0;
    }
    if (rt_unwinding) return;
    if (readable(obj)) {
        uint32_t args[15] = {uc, KO_PO_ALL, list, KO_ROUNDS, rd32(g_mem, uc + 4), table, year, 1, 2, 0, 0x14, 1, 0, 0,
                             tiers};
        call_this(F_CUP_STAGE, obj, 15, args);
        if (rt_unwinding) return;
        wr32(g_mem, rd32(g_mem, uc + 0xc) + 4u, obj);
    }
    game_free(list);
    game_free(tiers);
    game_free(table);
    if (rt_unwinding || !readable(obj)) return;
    uint32_t r0[1] = {0};
    call_this(F_SET_UP_ROUND, obj, 1, r0);
    if (rt_unwinding) return;
    wr32(g_mem, uc + 0x30, 1);
    fprintf(stderr, "recomp: uefa: %s knockout phase play-offs drawn\n", uc_name(uc));
}

static void draw_group_stage(uint32_t uc)
{
    UcGroups f;
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, uc + 0x40);
    if (!uc_format(is_uc(uc), season_uefa_row((int)year), &f) || f.groups + 1 != (int32_t)rd32(g_mem, uc + 0x2c)) {
        fprintf(stderr, "recomp: uefa: UEFA Cup groups: no format for %u with %d stages\n", year,
                (int32_t)rd32(g_mem, uc + 0x2c));
        return;
    }
    if (f.league) {
        draw_league_stage(uc, &f);
        return;
    }
    int want = f.groups * f.clubs;
    uint32_t clubs[MAX_GROUPS * MAX_GROUP_CLUBS];
    int n = uc_group_entrants(uc, clubs, MAX_GROUPS * MAX_GROUP_CLUBS);
    if (n != want) {
        fprintf(stderr, "recomp: uefa: UEFA Cup groups: %d clubs, not %d; no group stage\n", n, want);
        return;
    }
    if (!sort_by_seed(clubs, n)) return;
    uint32_t groups[MAX_GROUPS][MAX_GROUP_CLUBS];
    if (rt_unwinding || !draw_groups(&f, clubs, groups)) return;
    for (int g = 0; g < f.groups && !rt_unwinding; g++) {
        uint32_t members = game_malloc(4u * (uint32_t)f.clubs);
        uint32_t table = group_table(year, f.days);
        uint32_t sz[1] = {0xee};                                      /* as 0x5860b3 */
        uint32_t obj = members && table ? call_cdecl(F_NEW, 1, sz) : 0;
        if (rt_unwinding || !readable(obj)) return;
        for (int k = 0; k < f.clubs; k++) wr32(g_mem, members + 4u * (uint32_t)k, groups[g][k]);
        /* Two small byte tables on the game stack: the order of the table (4, 1, 2, 0, as 0x585ad9) and the places
         * that go through (+0xbe: the top two or three). */
        uint32_t saved_esp = cpu.esp;
        cpu.esp -= 16;
        uint32_t order = cpu.esp, places = cpu.esp + 8;
        g_mem[order] = 4, g_mem[order + 1] = 1, g_mem[order + 2] = 2, g_mem[order + 3] = 0;
        g_mem[places] = (uint8_t)f.through, g_mem[places + 1] = 0, g_mem[places + 2] = 0, g_mem[places + 3] = 0;
        /* The arguments as draw_phase2_groups gives them. */
        uint32_t a[22] = {uc, (uint32_t)f.clubs, members, (uint32_t)f.meetings, rd32(g_mem, uc + 4), table,
                          (uint32_t)f.days, 3, 1, 8, order, places, year, (uint32_t)g, uc_group_name(g), 0xf, 2, 0, 8,
                          0xffffffffu, 0, 2};
        call_this(F_LEAGUE_STAGE, obj, 22, a);
        if (rt_unwinding) return;
        cpu.esp = saved_esp;
        wr32(g_mem, rd32(g_mem, uc + 0xc) + 4u * (uint32_t)g, obj);
        game_free(members);
        game_free(table);
        if (!rt_unwinding) call_this(F_GROUP_NEWS, obj, 0, NULL);
    }
    if (rt_unwinding) return;
    wr32(g_mem, uc + 0x30, (uint32_t)(f.groups - 1));    /* the last group, as draw_phase2_groups leaves it (0x586182) */
    fprintf(stderr, "recomp: uefa: %s %u/%02u: %d groups of %d drawn\n", is_uc(uc) == 'k' ? "Conference League" : "UEFA Cup",
            year, (year + 1) % 100, f.groups, f.clubs);
}

/* ---- The knockout stage of 32 ---- */

/* The rounds of 32 and 16 and the quarter-finals, semi-finals and final, from the original's records. */
static uint32_t ko_table(uint32_t uc, int ko_po)
{
    int rounds = 0;
    uint32_t orig = original_table(uc, &rounds);
    if (!orig) return 0;
    static const int codes[KO_ROUNDS] = {30, 40, 0x78, 0x82, 0x96};
    uint32_t t = game_malloc(KO_ROUNDS * ROUND_SIZE);
    for (int r = 0; t && r < KO_ROUNDS; r++) {
        uint32_t rec = record_of(orig, rounds, codes[r]);
        if (!rec) {
            game_free(t);
            t = 0;
            break;
        }
        memcpy(g_mem + t + (uint32_t)r * ROUND_SIZE, g_mem + rec, ROUND_SIZE);
    }
    game_free(orig);
    if (!t || rt_unwinding) return 0;
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, uc + 0x40);
    int clubs = KO_CLUBS;
    for (int r = 0; r < KO_ROUNDS; r++, clubs /= 2)
        set_round(t + (uint32_t)r * ROUND_SIZE, r, codes[r], clubs, r == 0 ? KO_CLUBS : 0, 0, r == 0 ? 0x200 : 0,
                  r < KO_ROUNDS - 1 ? 7 : 0);
    if (ko_po) {
        /* Slice 24. */
        set_round(t, 0, codes[0], KO_PO_CLUBS, KO_PO_CLUBS, 0, 0x200, 7);
        set_round(t + ROUND_SIZE, 1, codes[1], 16, KO_PO_ALL - KO_PO_CLUBS, KO_PO_CLUBS, 0x400, 7);
        g_mem[t + ROUND_SIZE + 0xb] = 4;
        for (int r = 2, n = 8; r < KO_ROUNDS; r++, n /= 2)
            set_round(t + (uint32_t)r * ROUND_SIZE, r, codes[r], n, 0, 0, 0, r < KO_ROUNDS - 1 ? 7 : 0);
    }
    wr16(g_mem, t + (KO_ROUNDS - 1) * ROUND_SIZE + 0xd, 0x83);       /* the final's flags, as 0x902b38 */
    static const int dates[KO_ROUNDS][6] = {
        {17, 11, 0, 17, 1, 1}, {25, 1, 1, 10, 2, 1}, {18, 2, 1, 7, 3, 1}, {15, 3, 1, 28, 3, 1}, {6, 4, 1, 18, 4, 1}};
    for (int r = 0; r < KO_ROUNDS && !rt_unwinding; r++)
        set_date(t, r, dates[r][0], dates[r][1], dates[r][2], dates[r][3], dates[r][4], dates[r][5],
                 r == KO_ROUNDS - 1 ? 4 : 0, year);
    if (!rt_unwinding) season_uefa_no_away_goals(t, KO_ROUNDS, (int)year);
    /* O259: the real dates of the season (season_uefa_dates.c); a round with no row keeps the dates above. */
    static const int kinds[KO_ROUNDS] = {SEASON_UEFA_KO_PO, SEASON_UEFA_KO_R16, SEASON_UEFA_KO_QF, SEASON_UEFA_KO_SF,
                                         SEASON_UEFA_KO_FINAL};
    int dated = rt_unwinding ? 0 : season_uefa_ko_dates(t, is_uc(uc) == 'k' ? 'k' : 'u', (int)year, kinds, KO_ROUNDS);
    if (!rt_unwinding && season_uefa_ko_dates_log(is_uc(uc) == 'k' ? 'k' : 'u', (int)year))
        fprintf(stderr, "recomp: uefa: %s %u/%02u: knockout dates of %d of %d rounds from the dates table\n",
                uc_name(uc), year, (year + 1) % 100, dated, KO_ROUNDS);
    return rt_unwinding ? 0 : t;
}

/* Pairs each unseeded club with a seeded one: not of its own group, of another nation when a draw is found. */
static int pair_ko(const uint32_t *seed, const int *seed_group, const uint32_t *unseed, const int *unseed_group,
                   int *out, int ties)
{
    for (int relax = 0; relax < 3; relax++)
        for (int attempt = 0; attempt < 50; attempt++) {
            int used[KO_TIES] = {0}, ok = 1;
            for (int i = 0; i < ties && ok; i++) {
                int cand[KO_TIES], n = 0;
                for (int j = 0; j < ties; j++) {
                    if (used[j]) continue;
                    if (relax < 2 && unseed_group[i] >= 0 && unseed_group[i] == seed_group[j]) continue;
                    if (relax < 1 && rd32(g_mem, unseed[i] + 0x53) == rd32(g_mem, seed[j] + 0x53)) continue;
                    cand[n++] = j;
                }
                if (!n) {
                    ok = 0;
                    break;
                }
                out[i] = cand[random_below(n)];
                if (rt_unwinding) return 0;
                used[out[i]] = 1;
            }
            if (ok) return 1;
        }
    return 0;
}

/* Slice 24 (2021/22 on): the knockout stage of 24 clubs. */
/* Slice 24. */
static int ecl_take_el_thirds(uint32_t ecl)
{
    uint32_t table = rd32(g_mem, COMP_TABLE);
    int32_t key = (int32_t)rd32(g_mem, KEY_UC);
    uint32_t el = readable(table) && key >= 0 ? rd32(g_mem, table + 4u * (uint32_t)key) : 0;
    UcGroups fe;
    if (is_uc(el) != 'e' || !groups_layout(el) || !uc_format('e', season_uefa_row((int16_t)rd16(g_mem, el + 0x40)), &fe) ||
        fe.groups != 8 || ko_slot(el) != fe.groups)
        return -1;
    if ((int32_t)rd32(g_mem, el + 0x30) < fe.groups)
        fprintf(stderr, "recomp: uefa: Conference League: the Europa League knockout is not drawn yet\n");
    int count = (int16_t)rd16(g_mem, ecl + 0x3e), put = 0;
    uint32_t e = rd32(g_mem, ecl + 0xa7), list = rd32(g_mem, ecl + 0x14);
    for (int g = 0; g < 8 && readable(e) && !rt_unwinding; g++) {
        uint32_t st = stage_at(el, g), at = e + 6u * (uint32_t)(count - 8 + g);
        uint32_t club = readable(st) ? row_club(st, 2) : 0;
        if (rt_unwinding || !readable(club) || readable(rd32(g_mem, at))) continue;
        wr32(g_mem, at, club);
        g_mem[at + 5] = 0;
        int16_t m = (int16_t)rd16(g_mem, ecl + 0x36);
        if (readable(list) && m < (int16_t)rd16(g_mem, ecl + 0x38)) {
            wr32(g_mem, list + 6u * (uint32_t)m, club);
            g_mem[list + 6u * (uint32_t)m + 4] = 5;
            wr16(g_mem, ecl + 0x36, (uint16_t)(m + 1));
        }
        wr32(g_mem, club + 0x1db, (uint32_t)season_uefa_ecl_id());
        put++;
    }
    fprintf(stderr, "recomp: uefa: Conference League: %d Europa League thirds in the slots from %d\n", put, count - 8);
    return put;
}

/* The knockout draw waits while a slot of the thirds is empty: the competition calls advance_stage again each day
 * (Cup::update_for_date 0x51f890). */
static int first_wait(uint32_t uc, uint32_t year)
{
    static struct { uint32_t uc, year; } seen[4];
    static int next;
    for (int i = 0; i < 4; i++)
        if (seen[i].uc == uc && seen[i].year == year) return 0;
    seen[next].uc = uc, seen[next].year = year;
    next = (next + 1) % 4;
    return 1;
}

static void draw_knockout_po(uint32_t uc, const UcGroups *f, uint32_t year, int groups)
{
    uint32_t seed[8], unseed[8], winner[8];
    int seed_group[8], unseed_group[8], nw = 0, ns = 0;
    int ecl = is_uc(uc) == 'k';
    int32_t ecl_id = season_uefa_ecl_id();
    if (ecl && ecl_take_el_thirds(uc) < 0) {
        fprintf(stderr, "recomp: uefa: Conference League knockout: the Europa League has no 8 groups\n");
        return;
    }
    if (rt_unwinding) return;
    for (int g = 0; g < f->groups; g++) {
        uint32_t st = stage_at(uc, g);
        if (!readable(st)) return;
        for (int p = 0; p < f->clubs && !rt_unwinding; p++) {
            uint32_t club = row_club(st, p);
            if (rt_unwinding) return;
            if (p >= 2) {
                /* A Europa League third that the Conference League has taken keeps its id (slice 24). */
                if (readable(club) && !(p == 2 && ecl_id >= 0 && (int32_t)rd32(g_mem, club + 0x1db) == ecl_id))
                    wr32(g_mem, club + 0x1db, 0xffffffffu);
                continue;
            }
            if (!readable(club)) return;
            if (p == 0 && nw < 8) winner[nw++] = club;
            else if (p == 1 && ns < 8) seed[ns] = club, seed_group[ns++] = g;
        }
    }
    int count = (int16_t)rd16(g_mem, uc + 0x3e);
    uint32_t entries = rd32(g_mem, uc + 0xa7);
    for (int k = 0; k < 8; k++) {
        unseed[k] = readable(entries) ? rd32(g_mem, entries + 6u * (uint32_t)(count - 8 + k)) : 0;
        unseed_group[k] = -1;
        if (!readable(unseed[k])) {
            if (first_wait(uc, year))
                fprintf(stderr, "recomp: uefa: %s knockout: no %s third in slot %d, so the draw waits\n", uc_name(uc),
                        ecl ? "Europa League" : "Champions League", count - 8 + k);
            return;
        }
    }
    if (nw != 8 || ns != 8) {
        fprintf(stderr, "recomp: uefa: %s knockout: %d winners and %d runners-up\n", uc_name(uc), nw, ns);
        return;
    }
    int pair[KO_TIES];
    if (!pair_ko(seed, seed_group, unseed, unseed_group, pair, 8)) return;
    uint32_t ca[2] = {KO_PO_ALL, 4};
    uint32_t list = call_cdecl(F_CALLOC, 2, ca);
    if (rt_unwinding || !readable(list)) return;
    uint32_t tiers = game_malloc(KO_PO_ALL);
    if (rt_unwinding) return;
    if (!tiers) {
        game_free(list);
        return;
    }
    for (int i = 0; i < 8; i++) {
        wr32(g_mem, list + 8u * (uint32_t)i, unseed[i]);
        wr32(g_mem, list + 8u * (uint32_t)i + 4, seed[pair[i]]);
        wr32(g_mem, list + 4u * (uint32_t)(KO_PO_CLUBS + i), winner[i]);
    }
    for (int i = 0; i < KO_PO_ALL; i++) g_mem[tiers + (uint32_t)i] = i < KO_PO_CLUBS ? 1 : 2;
    uint32_t bodies = rd32(g_mem, RULING_BODIES);
    uint32_t body = readable(bodies) ? rd32(g_mem, rd32(g_mem, bodies) + 4u * (uint32_t)(int8_t)g_mem[uc + 0x50]) : 0;
    for (int i = 0; i < KO_PO_ALL && readable(body) && !rt_unwinding; i++) {
        uint32_t a[1] = {rd32(g_mem, list + 4u * (uint32_t)i)};
        call_this(F_BOOKINGS, body, 1, a);
    }
    uint32_t table = rt_unwinding ? 0 : ko_table(uc, 1);
    uint32_t sz[1] = {0xb2};
    uint32_t obj = table && !rt_unwinding ? call_cdecl(F_NEW, 1, sz) : 0;
    if (rt_unwinding) return;
    if (!readable(obj)) {                       /* no stage: give back what this draw allocated */
        game_free(list);
        game_free(tiers);
        game_free(table);
        return;
    }
    uint32_t args[15] = {uc, KO_PO_ALL, list, KO_ROUNDS, rd32(g_mem, uc + 4), table, year, (uint32_t)groups, 2, 0, 0x14,
                         1, 0, 0, tiers};
    call_this(F_CUP_STAGE, obj, 15, args);
    if (rt_unwinding) return;
    wr32(g_mem, rd32(g_mem, uc + 0xc) + 4u * (uint32_t)groups, obj);
    game_free(list);
    game_free(tiers);
    game_free(table);
    uint32_t r0[1] = {0};
    if (!rt_unwinding) call_this(F_SET_UP_ROUND, obj, 1, r0);
    if (rt_unwinding) return;
    wr32(g_mem, uc + 0x30, (uint32_t)groups);
    fprintf(stderr, "recomp: uefa: %s knockout round play-offs drawn\n", uc_name(uc));
}

/* The draw of the round of 32. */
static void draw_knockout(uint32_t uc)
{
    UcGroups f;
    int groups = ko_slot(uc);
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, uc + 0x40);
    if (!uc_format(is_uc(uc), season_uefa_row((int)year), &f) || f.groups != groups) return;
    if (f.league) {
        draw_league_knockout(uc, year);
        return;
    }
    if (f.ko_po) {
        draw_knockout_po(uc, &f, year, groups);
        return;
    }
    uint32_t seed[KO_TIES], unseed[KO_TIES];
    int seed_group[KO_TIES], unseed_group[KO_TIES], ns = 0, nu = 0;
    for (int g = 0; g < f.groups; g++) {
        uint32_t st = stage_at(uc, g);
        if (!readable(st)) return;
        for (int p = 0; p < f.clubs && !rt_unwinding; p++) {
            uint32_t club = row_club(st, p);
            if (rt_unwinding) return;
            if (p >= f.through) {                                     /* out, as the fourths of 0x5862fe */
                if (readable(club)) wr32(g_mem, club + 0x1db, 0xffffffffu);
                continue;
            }
            if (!readable(club)) return;
            int seeded = p == 0 || (f.through == 3 && p == 1);
            if (seeded && ns < KO_TIES) seed[ns] = club, seed_group[ns++] = g;
            else if (!seeded && nu < KO_TIES) unseed[nu] = club, unseed_group[nu++] = g;
        }
    }
    int count = (int16_t)rd16(g_mem, uc + 0x3e);
    uint32_t entries = rd32(g_mem, uc + 0xa7), thirds[8];
    for (int k = 0; k < 8; k++) {                                     /* the slots of the Champions League thirds */
        thirds[k] = readable(entries) ? rd32(g_mem, entries + 6u * (uint32_t)(count - 8 + k)) : 0;
        if (!readable(thirds[k])) {
            if (first_wait(uc, year))
                fprintf(stderr, "recomp: uefa: UEFA Cup knockout: no Champions League third in slot %d, so the draw "
                        "waits\n", count - 8 + k);
            return;
        }
    }
    if (!sort_by_seed(thirds, 8)) return;
    for (int k = 0; k < 8; k++) {
        if (ns < KO_TIES && k < KO_TIES - f.groups * (f.through == 3 ? 2 : 1)) seed[ns] = thirds[k], seed_group[ns++] = -1;
        else if (nu < KO_TIES) unseed[nu] = thirds[k], unseed_group[nu++] = -1;
    }
    if (ns != KO_TIES || nu != KO_TIES) {
        fprintf(stderr, "recomp: uefa: UEFA Cup knockout: %d seeded and %d unseeded clubs\n", ns, nu);
        return;
    }
    int pair[KO_TIES];
    if (!pair_ko(seed, seed_group, unseed, unseed_group, pair, KO_TIES)) return;
    uint32_t ca[2] = {KO_CLUBS, 4};
    uint32_t list = call_cdecl(F_CALLOC, 2, ca);
    if (rt_unwinding || !readable(list)) return;
    for (int i = 0; i < KO_TIES; i++) {                               /* the seeded club plays the second leg at home */
        wr32(g_mem, list + 8u * (uint32_t)i, unseed[i]);
        wr32(g_mem, list + 8u * (uint32_t)i + 4, seed[pair[i]]);
    }
    uint32_t bodies = rd32(g_mem, RULING_BODIES);
    uint32_t body = readable(bodies) ? rd32(g_mem, rd32(g_mem, bodies) + 4u * (uint32_t)(int8_t)g_mem[uc + 0x50]) : 0;
    for (int i = 0; i < KO_CLUBS && readable(body) && !rt_unwinding; i++) {
        uint32_t a[1] = {rd32(g_mem, list + 4u * (uint32_t)i)};
        call_this(F_BOOKINGS, body, 1, a);
    }
    uint32_t table = rt_unwinding ? 0 : ko_table(uc, 0);
    uint32_t sz[1] = {0xb2};
    uint32_t obj = table && !rt_unwinding ? call_cdecl(F_NEW, 1, sz) : 0;
    if (rt_unwinding) return;
    if (!readable(obj)) {                       /* slice 24: no stage, so give back the list and the table */
        game_free(list);
        game_free(table);
        return;
    }
    uint32_t args[15] = {uc, KO_CLUBS, list, KO_ROUNDS, rd32(g_mem, uc + 4), table, year, (uint32_t)groups, 2, 0, 0x14,
                         1, 0, 0, 0};
    call_this(F_CUP_STAGE, obj, 15, args);
    if (rt_unwinding) return;
    wr32(g_mem, rd32(g_mem, uc + 0xc) + 4u * (uint32_t)groups, obj);
    game_free(list);
    game_free(table);
    uint32_t r0[1] = {0};
    if (!rt_unwinding) call_this(F_SET_UP_ROUND, obj, 1, r0);
    if (rt_unwinding) return;
    wr32(g_mem, uc + 0x30, (uint32_t)groups);
    fprintf(stderr, "recomp: uefa: UEFA Cup round of 32 drawn\n");
}

/* ---- Wraps ---- */

void o_005a8f60(void);
void o_0051fc00(void);
void o_00519a90(void);
void o_009030e0(void);

/* The empty function 0x5a8f60: slot 10 (advance_stage) of the UEFA Cup's vtable and of many others. */
RT_WRAP(005a8f60, empty_or_uc_advance)
{
    uint32_t uc = cpu.ecx;
    if (season_con_champ_advance(uc)) {              /* 0.7.4 slice 28: the CONCACAF Champions Cup's chain */
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    if (season_arg_advance(uc)) {                    /* 0.7.2 gap row 48: the Argentine Primera's title stages */
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    if (season_bel_po_advance(uc)) {                 /* issue 150: the Belgian First Division's stages */
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    if (season_europe_po_advance(uc)) {              /* 0.7.4 slice 3: a European play-off (season_europe_po.c) */
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    if (season_uk_po_advance(uc)) {                  /* 0.7.4 slice 18: Wales, Northern Ireland, the Irish play-out */
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    if (season_den_advance(uc)) {                    /* 0.7.4 slice 15: the Superliga's play-offs */
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    if (season_kor_stages_advance(uc)) {             /* 0.7.4 slice 4: the K League's championship of 2004 to 2006 */
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    if (season_por_third_advance(uc)) {              /* 0.7.4 slice 12: Portugal's third tier after its series */
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    if (season_gre_po_advance(uc)) {                 /* 0.7.4 slice 14: the Greek play-offs (season_gre_po.c) */
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    if (season_playoffs_advance(uc)) {               /* slice 19: a league's play-off (season_playoffs.c) */
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    if (!groups_layout(uc)) {
        if (season_cup_groups_advance(uc)) {            /* slice 21c: a domestic cup with groups */
            if (!rt_unwinding) rt_ret_cdecl(0);
            return;
        }
        o_005a8f60();
        return;
    }
    int32_t now = (int32_t)rd32(g_mem, uc + 0x30);
    if (now == -1) draw_group_stage(uc);
    else if (now == ko_slot(uc) - 1) draw_knockout(uc);
    else if (now >= 0 && now < ko_slot(uc) - 1) wr32(g_mem, uc + 0x30, (uint32_t)(now + 1));
    if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
}

/* A season whose UEFA Cup has groups: the year of the object (+0x40, the game year that the constructor gives it at
 * 0x902317, before the load) or the year before (a load from January to June). */
static int groups_near(uint32_t uc)
{
    int year = (int16_t)rd16(g_mem, uc + 0x40), k = is_uc(uc) == 'k';
    const SeasonUefa *a = season_uefa_row(year), *b = season_uefa_row(year - 1);
    return (a && (k ? a->ecl_groups : a->uc_groups)) || (b && (k ? b->ecl_groups : b->uc_groups));
}

/* Cup::load_from_disk, thiscall (by_comp_id) ret 4: the stage array of a UEFA Cup before its stages load. */
RT_WRAP(0051fc00, cup_load)
{
    uint32_t obj = cpu.ecx;
    if (is_uc(obj) && groups_near(obj) && !readable(rd32(g_mem, obj + 0xc))) {
        uint32_t saved_ecx = cpu.ecx;
        ensure_stage_array(obj);
        if (rt_unwinding) return;
        cpu.ecx = saved_ecx;
    }
    if (!is_uc(obj)) {                                  /* slice 21c: a domestic cup with groups */
        uint32_t saved_ecx = cpu.ecx;
        season_cup_groups_load(obj);
        if (rt_unwinding) return;
        cpu.ecx = saved_ecx;
    }
    o_0051fc00();
    if (!rt_unwinding && cpu.eax) season_load_clear_stages(obj);  /* load sweep: the slots after +0x30 */
}

/* Cup::record_season_history 0x519a90 (slot 12): a UEFA Cup with groups records its season from the knockout stage,
 * as EuropeanCup::record_season_honours 0x584ad0 does (a jump to slot +0x30 of the stage). */
RT_WRAP(00519a90, cup_honours)
{
    uint32_t uc = cpu.ecx;
    uint32_t ko = groups_layout(uc) && (int32_t)rd32(g_mem, uc + 0x30) == ko_slot(uc) ? stage_at(uc, ko_slot(uc)) : 0;
    if (!readable(ko)) ko = season_cup_groups_ko(uc);  /* slice 21c: a domestic cup with groups */
    if (!readable(ko)) ko = season_con_champ_final(uc);
    if (!readable(ko)) {
        if (season_cup_forms_void(uc)) {                /* 0.7.4 slice 26: a new cup whose draw failed */
            rt_ret_stdcall(0, 0);
            return;
        }
        o_00519a90();
        return;
    }
    cpu.ecx = ko;
    rt_jump(rd32(g_mem, rd32(g_mem, ko) + 0x30));
}

/* Uefa_Cup slot 17 0x9030e0 (club, outcome, stage, &code, fixture, arg) ret 0x18. */
RT_WRAP(009030e0, uc_result)
{
    uint32_t uc = cpu.ecx;
    if (!groups_layout(uc)) {
        o_009030e0();
        return;
    }
    static int original = -1;
    if (original < 0) {
        const char *v = getenv("RECOMP_TEST_UC_OUTCOME");
        original = v && !strcmp(v, "original");
    }
    uint32_t club = rt_arg(0), fixture = rt_arg(4), mark = readable(club) ? rd32(g_mem, club + 0x1db) : 0;
    int outcome = (int8_t)rt_arg(1), stage = (int8_t)rt_arg(2);
    int code = readable(fixture) ? (int16_t)rd16(g_mem, fixture + 0x30) : 0;
    int pass = season_uefa_cup_outcome(stage, outcome), keep = 0;
    uint32_t year = (uint32_t)(int16_t)rd16(g_mem, uc + 0x40);
    const char *name = readable(club) ? win_str(club + 4) : "?";
    const char *cup = is_uc(uc) == 'k' ? "Conference League" : year < 2009 ? "UEFA Cup" : "Europa League";
    if (pass != outcome && original) {
        int base = code < 1000 ? code - code % 10 : code;
        keep = base >= 220 && base <= 270;
        fprintf(stderr, "recomp: uefa: %s %u/%02u: %.50s won round %d of the round table: outcome 1, the cup "
                "winners record 0x86a800 (fixture +0x3a %d, test: the code before issue 119)\n", cup, year,
                (year + 1) % 100, name, code, readable(fixture) ? g_mem[fixture + 0x3a] : -1);
    } else if (pass != outcome) {
        g_mem[cpu.esp + 8] = (uint8_t)pass;
        fprintf(stderr, "recomp: uefa: %s %u/%02u: %.50s won round %d of the round table: goes on, outcome %d "
                "(not the cup winner)\n", cup, year, (year + 1) % 100, name, code, pass);
    }
    uint32_t stages = rd32(g_mem, uc + 0x2c);
    wr32(g_mem, uc + 0x2c, 0);
    o_009030e0();
    wr32(g_mem, uc + 0x2c, stages);
    if (keep && !rt_unwinding) wr32(g_mem, club + 0x1db, mark);
}

void o_00903120(void);

/* Uefa_Cup slot 22 0x903120, collect_club_list. */
RT_WRAP(00903120, uc_registration_clubs)
{
    uint32_t uc = cpu.ecx, out = rt_arg(0), phase = rt_arg(1) & 0xffu, rec = rd32(g_mem, uc + 4);
    if (phase != 3 || !groups_layout(uc) || !readable(out) || !readable(rec)) {
        o_00903120();
        return;
    }
    uint32_t id = rd32(g_mem, rec), table = rd32(g_mem, 0xae23b4u);
    int32_t clubs = (int32_t)rd32(g_mem, 0xae235cu), n = 0;
    for (int32_t i = 0; readable(table) && i < clubs; i++)
        n += rd32(g_mem, table + (uint32_t)i * 0x245u + 0x1db) == id;
    uint32_t list = game_malloc(4u * (uint32_t)(n ? n : 1));
    if (rt_unwinding) return;
    int32_t k = 0;
    for (int32_t i = 0; readable(list) && i < clubs && k < n; i++) {
        uint32_t club = table + (uint32_t)i * 0x245u;
        if (rd32(g_mem, club + 0x1db) == id) wr32(g_mem, list + 4u * (uint32_t)k++, club);
    }
    wr32(g_mem, out, list);
    rt_ret_stdcall(readable(list) ? (uint32_t)k : 0u, 2);
}

/* ---- The Intertoto Cup of 3 rounds, its 11 winners in the UEFA Cup Q2. */

#define UIC_VTABLE 0x0096bb8cu
#define UIC_WINNERS 11
#define UC_SLOTS_ORIGINAL 145           /* 0x902ba7 */
#define UC_SLOTS_UIC 153                /* 145 and 8 more Intertoto winners; the table holds 161 (0x902b9d) */

static int uic_to_q2(const SeasonUefa *r)
{
    return r && r->uic_rounds == 3 && r->uic_winners == UIC_WINNERS && r->uic_entry && !strcmp(r->uic_entry, "Q2") &&
           r->uc_groups == 8 && season_uefa_cl_round_of_16(r);
}

/* The UEFA Cup takes the 11 winners: it has 9 stages, 153 slots, and the Intertoto Cup has 3 rounds. */
static int uic_handover(uint32_t uc, uint32_t uic)
{
    return groups_layout(uc) && (int16_t)rd16(g_mem, uc + 0x3e) == UC_SLOTS_UIC && readable(uic) &&
           (int16_t)rd16(g_mem, uic + 0x3c) == 3 && readable(rd32(g_mem, uc + 0xa3));
}

/* 0x633deb: the slot of the first winner, counted back from the UEFA Cup's slot count (0x1b in the original): the
 * last 11 new slots of its Q2 (round 1 of its table: +0x1e first slot, +0x1c new clubs). */
uint32_t rt_uefa_uic_back(uint32_t uc, uint32_t uic)
{
    if (!uic_handover(uc, uic)) return 0x1bu;
    uint32_t q2 = rd32(g_mem, uc + 0xa3) + ROUND_SIZE;
    int start = (int16_t)rd16(g_mem, q2 + 0x1e) + (int16_t)rd16(g_mem, q2 + 0x1c) - UIC_WINNERS;
    return (uint32_t)((int16_t)rd16(g_mem, uc + 0x3e) - start);
}

/* 0x633df3: the number of winners (3 in the original). */
uint32_t rt_uefa_uic_winners(uint32_t uc, uint32_t uic) { return uic_handover(uc, uic) ? UIC_WINNERS : 3u; }

void o_00633300(void);
void o_00902b90(void);

/* Intertoto_Cup::create_round_table, thiscall (stage, &rounds, &name, &league) ret 0x10: stage -1 at the constructor
 * and at each new season. */
RT_WRAP(00633300, uic_round_table)
{
    uint32_t uic = cpu.ecx, out_rounds = rt_arg(1);
    int8_t stage = (int8_t)rt_arg(0);
    o_00633300();
    if (rt_unwinding || stage != -1 || !readable(uic) || rd32(g_mem, uic) != UIC_VTABLE) return;
    uint32_t t = cpu.eax;
    if (!readable(t) || !uic_to_q2(season_uefa_row((int16_t)rd16(g_mem, uic + 0x40)))) return;
    if ((int16_t)rd16(g_mem, t + 7) != 10 || (int16_t)rd16(g_mem, t + ROUND_SIZE + 7) != 20 ||
        (int16_t)rd16(g_mem, t + 2 * ROUND_SIZE + 7) != 30)
        return;
    set_round(t, 0, 10, 40, 40, 0, rd16(g_mem, t + 0xd), 0);
    set_round(t + ROUND_SIZE, 1, 20, 36, 16, 40, rd16(g_mem, t + ROUND_SIZE + 0xd), 0);
    set_round(t + 2 * ROUND_SIZE, 2, 30, 22, 4, 56, rd16(g_mem, t + 2 * ROUND_SIZE + 0xd), 0);
    if (readable(out_rounds)) wr16(g_mem, out_rounds, 3);
    fprintf(stderr, "recomp: uefa: Intertoto Cup %d with 3 rounds\n", (int16_t)rd16(g_mem, uic + 0x40));
}

/* Uefa_Cup::build_entrants, thiscall () returning 1: the gap of the Intertoto winners in the Q2 slots. */
#define UC_ENTRANTS_CONSTRUCTOR 0x00902383u     /* the return address of the call at 0x90237e in 0x9022e0 */

RT_WRAP(00902b90, uc_build_entrants)
{
    uint32_t uc = cpu.ecx;
    /* Slice 23: the entrants of the access list (season_uefa_qual.c) in place of the original's. */
    int kind = is_uc(uc);
    /* They free the cup's old entry table +0xa7 first. */
    const SeasonUefa *row = season_uefa_row((int16_t)rd16(g_mem, uc + 0x40));
    if (kind && rd32(g_mem, cpu.esp) == UC_ENTRANTS_CONSTRUCTOR && row && season_uefa_access_places(row->season, 'c', 1))
        wr32(g_mem, uc + 0xa7, 0);
    if ((kind == 'e' && season_uefa_uc_entrants(uc)) || (kind == 'k' && season_uefa_ecl_entrants(uc))) {
        rt_ret_cdecl(1);
        return;
    }
    if (rt_unwinding) return;
    /* Slice 24: the Conference League has no entrants of the original (it would take the Europa League's). */
    if (kind == 'k') {
        fprintf(stderr, "recomp: uefa: Conference League %d: the access list gives no layout\n",
                (int16_t)rd16(g_mem, uc + 0x40));
        wr16(g_mem, uc + 0x36, 0);
        rt_ret_cdecl(1);
        return;
    }
    o_00902b90();
    if (rt_unwinding || cpu.eax != 1 || is_uc(uc) != 'e') return;
    const SeasonUefa *r = season_uefa_row((int16_t)rd16(g_mem, uc + 0x40));
    if (!uic_to_q2(r) || g_mem[uc + 0xb2] != 0 || (int16_t)rd16(g_mem, uc + 0x3e) != UC_SLOTS_ORIGINAL) return;
    /* The sizes of uc_round_table with 153 slots: Q1 and the seeded clubs of Q2 come before the winners. */
    int r1 = season_uefa_uc_round(r, "R1"), q2 = season_uefa_uc_round(r, "Q2");
    int q1 = 2 * (UC_SLOTS_UIC - 8 - r1) - q2;
    int before = q1 + q2 - q1 / 2 - UIC_WINNERS, seeded = UC_SLOTS_ORIGINAL - 0x1b;     /* 118 (0x902cb0) */
    if (r1 != 80 || q2 <= 0 || q2 % 2 || q1 < 2 || before < q1 || before > seeded) return;
    Cpu saved = cpu;
    int16_t listed = (int16_t)rd16(g_mem, uc + 0x36);
    uint32_t list = game_malloc(6u * UC_SLOTS_UIC);
    if (rt_unwinding || !list) return;
    uint32_t old = rd32(g_mem, uc + 0x14);
    if (readable(old) && listed > 0) memcpy(g_mem + list, g_mem + old, 6u * (uint32_t)listed);
    game_free(old);
    if (rt_unwinding) return;
    wr32(g_mem, uc + 0x14, list);
    wr16(g_mem, uc + 0x38, UC_SLOTS_UIC);
    uint32_t e = rd32(g_mem, uc + 0xa7);
    memmove(g_mem + e + 6u * (uint32_t)(before + UIC_WINNERS), g_mem + e + 6u * (uint32_t)before,
            6u * (uint32_t)(seeded - before));
    memset(g_mem + e + 6u * (uint32_t)before, 0, 6u * UIC_WINNERS);
    memset(g_mem + e + 6u * (uint32_t)(seeded + UIC_WINNERS), 0, 6u * (uint32_t)(UC_SLOTS_UIC - seeded - UIC_WINNERS));
    wr16(g_mem, uc + 0x3e, UC_SLOTS_UIC);
    cpu = saved;
}
