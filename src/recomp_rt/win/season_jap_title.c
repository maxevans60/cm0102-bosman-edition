/* The J1 championship stage of 2015 and 2016 (0.7.4 slice 19, item S04; rows aus-jap-kor-203 and -204, seasons
 * 2014/15 and 2015/16), and the notes of the J1 seasons of two stages (item X07).
 *
 * Real life: the official outlines www.jleague.jp/championship/2015/outline.html and /2016/outline.html (read 2
 * December 2026): the two stage winners and the top three of the overall table, 3 to 5 clubs, the top of the table in
 * the final. The brackets, grounds and level rules of both years: fin_plan_j1 of season_finals_plan.h. Both real seasons
 * had 3 clubs (2015: Gamba, 3rd, won at Urawa, 2nd, after extra time; 2016: Kashima, 3rd, won at Kawasaki, 2nd). The
 * final has two legs, the second at the top of the table (2015 Hiroshima, 2016 Urawa, who lost on away goals).
 *
 * The original. JapJ1 plays two halves (stages 0 and 1, stage tables made by add_result 0x663940) and the final of the
 * two half winners in stage 2 (advance_stage 0x6639c0 calls create_championship_final_stage 0x663a50 when +0x30
 * reaches 2, 0x663a3b..0x663a44). Its result handler 0x663db0: stage 0 code 6 gives the half winner its record
 * (0x663dc2..0x663e49); stage 1 gives the second half's winner its record, or, when it also won the first half
 * (0x663e54..0x663e65), the title (status 5, Staff_Records::add_league_champions_record 0x868c50) and +0x2c 2: no final
 * (0x663e6b..0x663f26); stage 2 code 1 the title, code 2 the finalist's record (0x663fa7..). The honours 0x664390 read
 * the halves when +0x2c is 2 and else call +0x30 of stages[2] (0x6643f3..0x6643fb). The news 0x6640a0 has texts for
 * stages 0, 1 and 2 only (0x664171, 0x664252; any other stage: none, 0x664385).
 *
 * Here, in a row of the championship stage with the size engine on: advance_stage at +0x30 1 (both halves complete)
 * takes the qualifiers, gives the stage array 2 + the plan's ties (+0x2c), and builds each batch of ties from stage 2
 * (season_finals.c); a second-half winner who won the first half too only qualifies (the record and status of the
 * other second-half winners, 0x663f29..0x663f9e); the last tie is the class's final for the result handler and the
 * news (stage 2), the ties before it have no news and no record; the honours call +0x30 of the last tie. With fewer
 * days to the season change than the ties need, the top of the table is the champion and the League's honours
 * 0x684640 take the table (the nearest form).
 *
 * The base game: every function here needs the size engine (a season game) and a J1 row of the championship stage. */
#include "win.h"
#include "season_change.h"
#include "season_finals.h"
#include "season_jap_title.h"
#include "season_jap_vision.h"
#include "season_po_shapes.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_sizes.h"

#include <stdio.h>
#include <string.h>

#define F_CHAMPIONS_RECORD 0x00868c50u  /* Staff_Records::add_league_champions_record, thiscall (club, record) */
#define F_STAGE_RECORD 0x0086bdd0u      /* Staff_Records, thiscall (club, record, 0, 0x96, 0x28): a half's winner */
#define STAFF_RECORDS 0x00dd7f00u
#define COMP_RECORD 4u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_LAST 0x30u
#define COMP_YEAR 0x40u
#define COMP_TABLE 0xb1u
#define ROW_SIZE 0x3bu
#define ROW_STATUS 0x37u
#define ST_CHAMPION 5
#define HALVES 2                        /* stages 0 and 1; the class's final is stage 2 */
#define CLASS_STAGES 3
#define TABLE_MAX 64

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static const char *club_name(uint32_t club) { return readable(club) ? win_str(club + 4) : "?"; }

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static int is_j1(uint32_t obj)
{
    const char *file = readable(obj) ? season_change_file(obj) : NULL;
    return file && !strcmp(file, "jap_j1");
}

int season_jap_title_row(int season)
{
    const SeasonRule *r = season_rules_row_of("jap_j1", season);
    return r && r->season == season && r->playoffs_text &&
           strstr(r->playoffs_text, "championship stage of 3 to 5 clubs") != NULL;
}

void season_jap_title_form(uint32_t obj, int season)
{
    char forms[220];
    if (season_jap_title_row(season) &&
        fin_plan_j1_forms((int16_t)rd16(g_mem, obj + COMP_YEAR), season_sizes_count(obj), forms, sizeof forms))
        season_shape_form(obj, season, forms);
}

/* A J1 of a season of the championship stage. */
static int row_on(uint32_t obj)
{
    return is_j1(obj) && season_sizes_on() && season_jap_title_row(season_sizes_row_season(obj, "jap_j1"));
}

/* ... with its halves (+0x2c 3, or more once the stage is drawn). */
static int on(uint32_t obj) { return (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) >= CLASS_STAGES && row_on(obj); }

/* The qualifiers and the plan: club[i] the club of q[i]. Returns the clubs, 0 when a half has no table. */
static int plan(uint32_t obj, FinPlan *p, uint32_t *club)
{
    uint32_t order[TABLE_MAX], w[HALVES];
    int n = season_po_order(obj, order, TABLE_MAX);
    if (rt_unwinding || n < 3) return 0;
    /* The half winners as the class takes them: row 0 of each half's table, unsorted (its final reads them so,
     * 0x663ab2..0x663ad6, and so does its double-winner test, 0x663e54..0x663e65). */
    for (int h = 0; h < HALVES; h++) {
        uint32_t st = season_po_stage_at(obj, h), rows = readable(st) ? rd32(g_mem, st + COMP_TABLE) : 0;
        if (!readable(rows)) return 0;
        w[h] = rd32(g_mem, rows);
    }
    int p1 = -1, p2 = -1, q[5];
    for (int i = 0; i < n; i++) {
        if (order[i] == w[0]) p1 = i;
        if (order[i] == w[1]) p2 = i;
    }
    if (p1 < 0 || p2 < 0) return 0;
    int k = fin_plan_j1((int16_t)rd16(g_mem, obj + COMP_YEAR), n, p1, p2, q, p);
    for (int i = 0; i < k; i++) club[i] = order[q[i]];
    return k;
}

/* The top of the table is the champion; the season closes with the stages made. */
static void no_title_stage(uint32_t obj, const char *why)
{
    uint32_t top[TABLE_MAX];
    season_shape_title(obj, season_sizes_row_season(obj, "jap_j1"), 0);
    season_finals_form(obj, season_sizes_row_season(obj, "jap_j1"), NULL);
    int n = season_po_order(obj, top, TABLE_MAX);
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)((int32_t)rd32(g_mem, obj + COMP_STAGE_LAST) + 1));
    if (rt_unwinding || !n) return;
    g_mem[rd32(g_mem, obj + COMP_TABLE) + ROW_STATUS] = ST_CHAMPION;
    uint32_t a[2] = {top[0], rd32(g_mem, obj + COMP_RECORD)};
    call_this(F_CHAMPIONS_RECORD, rd32(g_mem, STAFF_RECORDS), 2, a);
    fprintf(stderr, "recomp: j1 title: %d: no championship stage (%s); %.40s, top of the table, is the champion\n",
            (int16_t)rd16(g_mem, obj + COMP_YEAR), why, club_name(top[0]));
}

/* JapJ1::advance_stage 0x6639c0, thiscall, no argument. */
void o_006639c0(void);
RT_WRAP(006639c0, j1_advance)
{
    uint32_t obj = cpu.ecx;
    if (season_jap_vision_advance(obj)) {           /* 0.7.4 slice 22: the ties of 2026 */
        if (!rt_unwinding) rt_ret_stdcall(0, 0);
        return;
    }
    int last = (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST);
    if (last < HALVES - 1 || !on(obj)) {
        int before = season_sizes_on() && is_j1(obj);
        o_006639c0();
        /* X07: the class's final of the two half winners, as a line of the run (the table's two-legged championship). */
        int now = (int32_t)rd32(g_mem, obj + COMP_STAGE_LAST);
        if (!rt_unwinding && before && last != HALVES && now == HALVES) {
            uint32_t st = season_po_stage_at(obj, HALVES), e = readable(st) ? rd32(g_mem, st + 0xa7u) : 0;
            uint32_t rt = readable(st) ? rd32(g_mem, st + 0xa3u) : 0;
            if (readable(e) && readable(rt))
                fprintf(stderr, "recomp: j1 title: %d: the final of the half winners, %d leg(s): %.40s v %.40s (flags %04x "
                                "%04x)\n", (int16_t)rd16(g_mem, obj + COMP_YEAR), g_mem[rt + 0x21], club_name(rd32(g_mem, e)),
                        club_name(rd32(g_mem, e + 6u)), rd16(g_mem, rt + 0x0d), rd16(g_mem, rt + 0x0f));
        }
        return;
    }
    FinPlan p;
    uint32_t club[5];
    int k = plan(obj, &p, club), next = last + 1 - HALVES, win[FIN_TIES_MAX], lose[FIN_TIES_MAX];
    if (rt_unwinding) return;
    int year = (int16_t)rd16(g_mem, obj + COMP_YEAR);
    if (!k) {
        no_title_stage(obj, "no half table");
    } else if (next == 0) {
        int left = season_po_days_to_change(obj), need = season_finals_days(&p, 0);
        if (left <= need) {                     /* -1: no entry, no update day */
            no_title_stage(obj, "no days before the season change");
        } else {
            /* The stage array of the halves and the ties: the halves keep their slots. */
            uint32_t old = rd32(g_mem, obj + COMP_STAGES);
            uint32_t arr = readable(old) ? season_sizes_game_malloc(4u * (uint32_t)(HALVES + p.n)) : 0;
            if (!arr) {
                no_title_stage(obj, "no stage array");
            } else {
                for (int i = 0; i < HALVES + p.n; i++)
                    wr32(g_mem, arr + 4u * (uint32_t)i, i < HALVES ? rd32(g_mem, old + 4u * (uint32_t)i) : 0);
                wr32(g_mem, obj + COMP_STAGES, arr);
                /* The class's array of 3 came from malloc 0x944e46 (0x66374c, the constructor 0x662ba8) and the class
                 * frees +0xc with free 0x9452ca (0x66373e): the same pair here. */
                season_sizes_game_free(old);
                wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)(HALVES + p.n));
                season_shape_title(obj, season_sizes_row_season(obj, "jap_j1"), k);
                fprintf(stderr, "recomp: j1 title: %d: championship stage of %d clubs (%d ties), %d days to the season "
                                "change (%d needed)\n", year, k, p.n, left, need);
                for (int i = 0; i < FIN_TIES_MAX; i++) win[i] = lose[i] = -1;
                if (season_finals_build(obj, &p, 0, HALVES, club, k, win, lose, SEASON_PO_NAME_CHAMPIONSHIP,
                                        "j1 title") < 0 && !rt_unwinding)
                    no_title_stage(obj, "a tie was not made");
            }
        }
    } else if ((int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) == HALVES + p.n && next < p.n) {
        if (!season_finals_results(obj, &p, next, HALVES, club, k, win, lose)) {
            if (!rt_unwinding) no_title_stage(obj, "a tie has no result");
        } else if (season_finals_build(obj, &p, next, HALVES, club, k, win, lose, SEASON_PO_NAME_CHAMPIONSHIP,
                                       "j1 title") < 0 && !rt_unwinding) {
            no_title_stage(obj, "a tie was not made");
        }
    }
    if (rt_unwinding) return;
    rt_ret_stdcall(0, 0);
}

/* The championship stage is drawn and plays: +0x2c above the class's 3. */
static int drawn(uint32_t obj) { return on(obj) && (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) > CLASS_STAGES; }

int season_jap_title_stage(uint32_t obj, int stage)
{
    if (stage < HALVES || stage == 0xff || !drawn(obj)) return stage;
    return stage == (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) - 1 ? HALVES : HALVES + 1;
}

int season_jap_title_result(uint32_t obj, uint32_t club, int code, int stage, uint32_t changed, uint32_t *ret)
{
    if (!on(obj)) return 0;
    if (stage == 1) {
        /* A double winner only qualifies: the class's record and status of a second-half winner. The test is the
         * class's own: row 0 of the first half's table as it stands (0x663e54..0x663e65), not sorted here. */
        uint32_t h1 = season_po_stage_at(obj, 0), rows = readable(h1) ? rd32(g_mem, h1 + COMP_TABLE) : 0;
        if (!readable(rows) || rd32(g_mem, rows) != club) return 0;
        uint32_t a[5] = {club, rd32(g_mem, obj + COMP_RECORD), 0, 0x96, 0x28};
        call_this(F_STAGE_RECORD, rd32(g_mem, STAFF_RECORDS), 5, a);
        if (rt_unwinding) return 1;
        if (readable(changed)) g_mem[changed] = 1;
        int at = season_po_row_of(obj, club);
        if (at >= 0) g_mem[rd32(g_mem, obj + COMP_TABLE) + (uint32_t)at * ROW_SIZE + ROW_STATUS] = (uint8_t)code;
        fprintf(stderr, "recomp: j1 title: %d: %.40s win both halves and go to the championship stage\n",
                (int16_t)rd16(g_mem, obj + COMP_YEAR), club_name(club));
        *ret = 2;
        return 1;
    }
    if (stage >= HALVES && stage != 0xff && drawn(obj) && season_jap_title_stage(obj, stage) != HALVES) {
        *ret = 0;                       /* a tie before the final: no record */
        return 1;
    }
    return 0;
}

int season_jap_title_honours(uint32_t obj)
{
    if (!readable(obj) || !row_on(obj)) return 0;
    int count = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT);
    if (count == 0) return 0;                   /* one table: the caller's own path */
    FinPlan p;
    uint32_t club[5], w, s;
    int k = plan(obj, &p, club);
    if (rt_unwinding) return 0;
    uint32_t last = k && count == HALVES + p.n ? season_po_stage_at(obj, count - 1) : 0;
    if (last && season_po_knockout_winners(last, &w, &s)) {
        call_this(rd32(g_mem, rd32(g_mem, last) + 0x30), last, 0, NULL);
        return 1;
    }
    /* No championship stage, or one that stopped before its final (no_title_stage: +0x2c the stages made): the table,
     * whose top club has the title record. */
    return 2;
}

/* JapJ1::build_fate_news_text 0x6640a0 (thiscall: club index, status, stage, ...; ret 0x28): the last tie is the
 * class's final (stage 2), the ties before it have no news (stage 3: 0x664252..0x664385). */
void o_006640a0(void);
RT_WRAP(006640a0, j1_news)
{
    int stage = (int8_t)g_mem[cpu.esp + 0xc];
    int vision = season_jap_vision_news(cpu.ecx, stage);
    if (vision >= 0) g_mem[cpu.esp + 0xc] = (uint8_t)vision;
    else if (stage >= HALVES) g_mem[cpu.esp + 0xc] = (uint8_t)season_jap_title_stage(cpu.ecx, stage);
    o_006640a0();
}
