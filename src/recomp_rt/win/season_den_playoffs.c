/* The Superliga's play-offs after its split (0.7.4 slice 15: P28, P34 and P35). The ties: season_den_plan.c.
 *
 * Real life. Sources read on 2 December 2026: the "European play-offs" and "Relegation play-offs" sections of
 * en.wikipedia.org "2016-17 Danish Superliga" to "2026-27 Danish Superliga", and of da.wikipedia.org "Superligaen
 * 2016-17" to "Superligaen 2026-27" (the rule texts, the dates and grounds of each match).
 * - 2016/17 to 2019/20, Europe. The winner of each group of 4 plays the runner-up of the other, two legs, the
 *   runner-up at home first (Odense v Silkeborg, AaB v Randers, 2017). The two winners play two legs; the club with the
 *   most points has the second leg at home (en.wikipedia 2018-19). The winner plays one match at the ground of the lowest
 *   championship-round club with a European place (da.wikipedia: "den lavest placerede indehaver af en europæisk
 *   billet", "på udebane"). Away goals: SønderjyskE v Hobro 3-3 in 2018. The cup winner has its own place and
 *   leaves the play-offs; its opponent goes on (en.wikipedia 2018-19; SønderjyskE v Horsens in 2020).
 * - 2016/17 and 2017/18, relegation. The 4th of each group v the 3rd of the other, the 3rd with the second leg at home.
 *   The winners meet: the winner stays, the loser plays the 1st Division's 3rd, with the second leg at home. The losers
 *   meet: the loser goes down, the winner plays the 1st Division's 2nd, which has the second leg at home. In both the
 *   better club has the second leg at home (AGF, Horsens 2017; Randers, Silkeborg 2018). Away goals count after extra
 *   time (Viborg v Helsingør 3-3 in 2017: Helsingør up). 2018/19: no first round, the two 3rds and the two 4ths meet.
 * - 2019/20: the two 4ths go down, and the two 3rds meet (Hobro v Lyngby, the better club at home second); the loser
 *   goes down. The season was played in full to July 2020, so L22 cuts nothing here.
 * - From 2020/21: the 7th v the lowest championship-round club with a European place, one match at that club's ground,
 *   extra time and penalties (AGF v AaB 2021, AaB v Viborg 2022). The 8th plays when the 7th won the cup (da.wikipedia
 *   2025-26; for 2020/21 to 2024/25 an inference). 2027/28: no page yet, as 2026/27 (inference).
 * No source: the away goals rule of 2018/19 and 2019/20 (no tie level on aggregate); the rule of 2016/17 and 2017/18 is
 * held.
 *
 * The game. DenPrm (vtable 0x9696e4) is a plain league: advance_stage +0x28 0x5a8f60, result handler +0x44 0x686940,
 * final places +0xa4 0x68aa30. DenPrm::set_up_rules 0x553a00 and DenFirst::set_up_rules 0x5523b0 write all four places
 * (+0xbe to +0xc1 at 0x553a49..0x553a5b and 0x5523f8..0x55240a), so a season with no play-off needs no reset of them.
 * Each tie is a Cup_Stage of two clubs in the Superliga's stage array (season_po_knockout_make), also a tie with a 1st
 * Division club (as season_playoffs.c does for its ties between divisions). +0x2c is the count of the ties, +0x30 the
 * last one made. The day's update (after League::update_for_date 0x6847c0) makes each tie whose clubs are known:
 * the first ties start when the two groups are complete, while the championship round still plays, as in real life (a
 * stage beside a live table: season_arg_stages.c). +0x2c comes down to the made stages once no tie is left
 * to make. Nothing is kept outside the save: season_den_walk reads the stages and their clubs again each time.
 *
 * The places of 2016/17 to 2019/20: +0xc1 is 0, because the last rows of the table are not the clubs that go down, and
 * 0x684cd0 would send them down by the table. When the table is complete the clubs that the ties (and in 2019/20 the two
 * 4th places) send down get status 3, and a 1st Division club that won its tie status 0, so the chain 0x689c80 moves
 * them. The 1st Division gets 2 play-off places (+0xbf). A 1st Division club that may not go up gives its place to the
 * next club (season_playoffs_rows).
 *
 * The European place: after record_final_positions 0x68aa30 the last tie's winner takes the place (club +0x5f) of the
 * championship-round club, as season_europe_po.c. The shape europe:N of slice 3 does not fit here: the ties of the two
 * groups and the relegation ties share the stage array, and the 7th of 2020/21 on meets a place that moves.
 *
 * Only in a season game with changing rules and the league sizes on. RECOMP_DEN_PLAYOFFS=off (tests) turns it off. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_den_groups.h"
#include "season_den_plan.h"
#include "season_den_playoffs.h"
#include "season_europe_po.h"
#include "season_league.h"
#include "season_names.h"
#include "season_playoffs.h"
#include "season_po_shapes.h"
#include "season_rules.h"
#include "season_second_teams.h"
#include "season_shape.h"
#include "season_sizes.h"
#include "season_uefa.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KEY_FIRST 0x9cf5b0u             /* the 1st Division (0x553a68) */
#define GAME_DATE 0x00ae2c90u
#define COMP_STAGES 0x0cu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_NOW 0x30u
#define COMP_CLUBS 0x3eu
#define COMP_YEAR 0x40u
#define COMP_TABLE 0xb1u
#define UP 0xbeu
#define UP_PLAYOFF 0xbfu
#define DOWN_PLAYOFF 0xc0u
#define DOWN 0xc1u
#define CUP_LIST 0xa7u                  /* 6 bytes an entry, +0 the club */
#define ROW_SIZE 0x3bu
#define ROW_PLAYED 0x11u
#define ROW_FOR 0x15u                   /* s16 goals for, +0x17 against, +0x19 points (the compare 0x683264..0x683275) */
#define ROW_AGAINST 0x17u
#define ROW_POINTS 0x19u
#define ROW_STATUS 0x37u
#define CLUB_NATION 0x53u
#define CLUB_LAST_PLACE 0x5fu
#define TOP 6                           /* the championship round */
#define TABLE_MAX 16
#define CUP_WAIT 21                     /* the last tie waits for the cup final, as season_europe_po.c */
#define ENTRY_COMPS 256

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int on(void)
{
    static int off = -1;
    if (off < 0) off = getenv("RECOMP_DEN_PLAYOFFS") && !strcmp(getenv("RECOMP_DEN_PLAYOFFS"), "off");
    return !off && season_sizes_on() && season_game_changes() && season_changing_rules() && season_rules_count();
}

static int is_file(uint32_t obj, const char *want)
{
    const char *f = readable(obj) ? season_change_file(obj) : NULL;
    return f && !strcmp(f, want);
}

static int year_of(uint32_t obj) { return (int16_t)rd16(g_mem, obj + COMP_YEAR); }

/* The Superliga in an edition whose rules step gave it stages. */
static int live(uint32_t obj, DenPlan *p)
{
    if (!on() || !is_file(obj, "den_prm")) return 0;
    int32_t count = (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT);
    int season = season_sizes_row_season(obj, "den_prm");
    return count >= 1 && count <= DEN_TIES_MAX && readable(rd32(g_mem, obj + COMP_STAGES)) &&
           readable(rd32(g_mem, obj + COMP_TABLE)) && season >= 0 &&
           season_den_plan(season, (int16_t)rd16(g_mem, obj + COMP_CLUBS), p) && count <= p->n;
}

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

/* League::check_complete 0x689ad0 (vtable +0x10): the table (0, 0), or the table and the stages (1, 1). */
static int complete(uint32_t obj, int stages)
{
    uint32_t a[2] = {(uint32_t)stages, (uint32_t)stages};
    return (call_this(rd32(g_mem, rd32(g_mem, obj) + 0x10), obj, 2, a) & 0xff) && !rt_unwinding;
}

static uint32_t row_at(uint32_t obj, int i) { return rd32(g_mem, obj + COMP_TABLE) + (uint32_t)i * ROW_SIZE; }

/* ---- The rules step ---- */

/* The 1st Division's 2nd and 3rd play the Superliga's clubs this season. */
static int first_plays(const DenPlan *p)
{
    for (int t = 0; t < p->n; t++)
        if (p->t[t].first == DEN_F3 || p->t[t].second == DEN_F2) return 1;
    return 0;
}

void season_den_rules(uint32_t obj)
{
    DenPlan p;
    season_den2_rules(obj);         /* slice 15b: the 2nd Divisions */
    if (rt_unwinding || !on() || !readable(obj)) return;
    if (is_file(obj, "den_first")) {
        int season = season_sizes_row_season(obj, "den_first");
        if (season >= 0 && season_den_plan(season, season_sizes_clubs("den_prm", season), &p) && first_plays(&p))
            g_mem[obj + UP_PLAYOFF] = 2;
        return;
    }
    if (!is_file(obj, "den_prm")) return;
    int season = season_sizes_row_season(obj, "den_prm");
    int has = season >= 0 && season_den_plan(season, season_sizes_clubs("den_prm", season), &p);
    if (has && p.ndown) g_mem[obj + DOWN] = g_mem[obj + DOWN_PLAYOFF] = 0;
    /* set_up_rules in the middle of a season (the new_game pass of season_sizes.c): the stages of this edition stay. */
    if (has && (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) >= 0 && readable(rd32(g_mem, obj + COMP_TABLE))) {
        int n = (int16_t)rd16(g_mem, obj + COMP_CLUBS);
        for (int i = 0; i < n && i < 64; i++)
            if ((int8_t)g_mem[row_at(obj, i) + ROW_PLAYED] > 0) return;
    }
    if (!has) {
        if ((int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) > 0) {
            wr32(g_mem, obj + COMP_STAGE_COUNT, 0);
            wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
        }
        return;
    }
    /* A new array each edition, as season_europe_po.c: a load sizes it from the saved count. */
    uint32_t arr = season_sizes_game_malloc(4u * DEN_TIES_MAX);
    if (!arr) return;
    memset(g_mem + arr, 0, 4u * DEN_TIES_MAX);
    wr32(g_mem, obj + COMP_STAGES, arr);
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)p.n);
    wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
    char form[240];
    season_shape_europe(obj, season, season_den_clubs(&p, DEN_EUROPE));
    if (p.ndown) season_shape_playout(obj, season, season_den_clubs(&p, DEN_RELEGATION));
    season_shape_form(obj, season, season_den_text(&p, form, sizeof form));
    fprintf(stderr, "recomp: den playoffs: %d: %d ties after the split\n", season, p.n);
}

void season_den_report_places(uint32_t obj, int *down)
{
    DenPlan p;
    if (!live(obj, &p) || !p.ndown) return;
    const SeasonRule *r = season_rules_row_of("den_prm", season_sizes_row_season(obj, "den_prm"));
    if (r && r->down >= 0) *down = r->down;
}

/* ---- What the walk asks ---- */

typedef struct {
    uint32_t obj;
    int table_done, groups_done, cup_ready, n;
    uint32_t order[TABLE_MAX], cup;
} Den;

/* What is known today. The clubs in table order have the groups in their sections (season_split.c): the group clubs
 * are complete at 26 and 6 matches. */
static void den_begin(Den *d, uint32_t obj)
{
    memset(d, 0, sizeof *d);
    d->obj = obj;
    int n = (int16_t)rd16(g_mem, obj + COMP_CLUBS), split = 0;
    d->table_done = complete(obj, 0);
    if (rt_unwinding || n < TOP || n > TABLE_MAX) return;
    for (int i = 0; i < n; i++) split += (int8_t)g_mem[row_at(obj, i) + ROW_PLAYED] >= DEN_SPLIT_2016;
    if (!d->table_done && (n != DEN_CLUBS_2016 || split < n - TOP)) return;     /* too early: no sort of the table */
    d->n = season_po_order(obj, d->order, TABLE_MAX);
    if (rt_unwinding || d->n != n) {
        d->table_done = d->n = 0;
        return;
    }
    d->groups_done = n == DEN_CLUBS_2016;
    for (int i = TOP; i < n && d->groups_done; i++) {
        int r = season_po_row_of(obj, d->order[i]);
        d->groups_done = r >= 0 && (int8_t)g_mem[row_at(obj, r) + ROW_PLAYED] >= DEN_SPLIT_2016;
    }
    uint32_t nation = readable(d->order[0]) ? rd32(g_mem, d->order[0] + CLUB_NATION) : 0, ru = 0;
    int final = readable(nation) ? season_uefa_cup_final_clubs(nation, &d->cup, &ru) : -1;
    if (rt_unwinding) return;
    if (final <= 0) d->cup = 0;
    d->cup_ready = final != 0 || season_playoffs_days_left(obj) <= CUP_WAIT;
}

/* The row (from 0) of the lowest championship-round club with a European league place, or -1: the place after the
 * direct ones of the coming access list, the cup winner's counted out (season_europe_po.c build with a first place of
 * 0). */
static int europe_row(const Den *d)
{
    uint32_t nation = readable(d->order[0]) ? rd32(g_mem, d->order[0] + CLUB_NATION) : 0, w = 0, ru = 0;
    int seeding = -1, places = readable(nation) ? season_uefa_league_places(nation, &seeding) : -1;
    if (rt_unwinding || places < 1) return -1;
    int direct = places - 1, cup_row = -1, ru_row = -1;
    season_uefa_cup_final_clubs(nation, &w, &ru);
    for (int i = 0; i < d->n; i++) {
        if (w && d->order[i] == w) cup_row = i;
        if (ru && d->order[i] == ru) ru_row = i;
    }
    if (cup_row >= 0 && cup_row < direct && season_uefa_cup_runner_up_takes(seeding) && ru &&
        (ru_row < 0 || ru_row >= direct))
        cup_row = ru_row;
    SeasonEuropeForm f = {0};
    int row = season_europe_po_first_row(&f, direct, cup_row, d->n);
    if (row >= 0 && row == cup_row) row++;
    return row >= 0 && row < TOP ? row : -1;
}

static unsigned den_club(void *ctx, int src)
{
    Den *d = ctx;
    if (src >= DEN_A && src < DEN_X) return d->groups_done ? d->order[TOP + src] : 0;
    if (src == DEN_X || src == DEN_P7) {
        if (!d->table_done || !d->cup_ready) return 0;
        if (src == DEN_P7) return d->n <= TOP + 1 ? DEN_NONE : d->order[TOP] == d->cup ? d->order[TOP + 1] : d->order[TOP];
        int row = europe_row(d);
        if (rt_unwinding) return 0;
        return row >= 0 ? d->order[row] : DEN_NONE;
    }
    uint32_t first = st_league_of(KEY_FIRST);
    if (!readable(first) || !readable(rd32(g_mem, first + COMP_TABLE))) return DEN_NONE;
    if (!complete(first, 0)) return 0;
    int rows[2], found = season_playoffs_rows(first, (int8_t)g_mem[first + UP], rows, 2), want = src == DEN_F3;
    if (rt_unwinding) return 0;
    return found > want ? rd32(g_mem, row_at(first, rows[want])) : DEN_NONE;
}

static int den_out(void *ctx, unsigned club) { return club && club == ((Den *)ctx)->cup; }

static uint32_t stage_at(uint32_t obj, int slot)
{
    if (slot < 0 || slot > (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW)) return 0;
    uint32_t s = season_po_stage_at(obj, slot);
    return readable(s) ? s : 0;
}

static int den_at(void *ctx, int slot, unsigned *a, unsigned *b)
{
    uint32_t s = stage_at(((Den *)ctx)->obj, slot), list = s ? rd32(g_mem, s + CUP_LIST) : 0;
    if (!readable(list)) return 0;
    *a = rd32(g_mem, list), *b = rd32(g_mem, list + 6);
    return 1;
}

static int den_result(void *ctx, int slot, unsigned *w, unsigned *l)
{
    uint32_t s = stage_at(((Den *)ctx)->obj, slot), win = 0, lose = 0;
    if (!s || !season_po_knockout_winners(s, &win, &lose)) return 0;
    *w = win, *l = lose;
    return 1;
}

static DenSide side_of(Den *d) { return (DenSide){d, den_club, den_out, den_at, den_result}; }

/* ---- The ties ---- */

static int better(uint32_t obj, uint32_t a, uint32_t b)
{
    uint32_t at[2] = {a, b};
    int v[2][3];
    for (int k = 0; k < 2; k++) {
        int r = season_po_row_of(obj, at[k]);
        if (r < 0) return k;
        uint32_t row = row_at(obj, r);
        int gf = (int16_t)rd16(g_mem, row + ROW_FOR), ga = (int16_t)rd16(g_mem, row + ROW_AGAINST);
        v[k][0] = (int16_t)rd16(g_mem, row + ROW_POINTS);
        v[k][1] = gf - ga;
        v[k][2] = gf;
    }
    for (int k = 0; k < 3; k++)
        if (v[0][k] != v[1][k]) return v[0][k] > v[1][k];
    return season_po_row_of(obj, a) < season_po_row_of(obj, b);
}

static int in_list(uint32_t club, const uint32_t *list, int n)
{
    for (int i = 0; i < n; i++)
        if (list[i] == club) return 1;
    return 0;
}

/* The statuses once the table is complete: status 3 for the clubs that the ties send down, status 0 for a 1st Division
 * club that won its tie. */
static void apply(uint32_t obj, const DenPlan *p, const DenSide *s, const DenState *st, const Den *d, int forced)
{
    if (!p->ndown || !d->table_done) return;
    uint32_t down[5], up[2], first = st_league_of(KEY_FIRST);
    int nd = 0, nu = 0;
    for (int k = 0; k < p->ndown; k++) {
        uint32_t c = season_den_source(s, st, p->down[k]);
        if (readable(c)) down[nd++] = c;
    }
    /* The season change came with ties open (the wait of 60 days ran out): the lowest places, as the row's count. */
    const SeasonRule *r = season_rules_row_of("den_prm", season_sizes_row_season(obj, "den_prm"));
    for (int i = d->n - 1; forced && r && i >= TOP && nd < r->down && nd < 5; i--)
        if (!in_list(d->order[i], down, nd)) down[nd++] = d->order[i];
    for (int t = 0; t < p->n && nu < 2; t++)
        if ((p->t[t].first == DEN_F3 || p->t[t].second == DEN_F2) && readable(st->win[t])) up[nu++] = st->win[t];
    for (int i = 0; i < d->n; i++) {
        uint32_t row = row_at(obj, i);
        if (in_list(rd32(g_mem, row), down, nd)) g_mem[row + ROW_STATUS] = ST_DOWN;
        else if (g_mem[row + ROW_STATUS] == ST_DOWN) g_mem[row + ROW_STATUS] = ST_NONE;
    }
    if (!nu || !readable(first) || !readable(rd32(g_mem, first + COMP_TABLE))) return;
    int n = (int16_t)rd16(g_mem, first + COMP_CLUBS);
    for (int i = 0; i < n && i < 64; i++)
        if (in_list(rd32(g_mem, row_at(first, i)), up, nu)) g_mem[row_at(first, i) + ROW_STATUS] = ST_UP;
}

static const char *club_name(uint32_t club) { return readable(club) ? win_str(club + 4) : "?"; }

static void step(uint32_t obj, const DenPlan *p)
{
    for (int guard = 0; guard <= DEN_TIES_MAX && !rt_unwinding; guard++) {
        Den d;
        DenState st;
        den_begin(&d, obj);
        if (rt_unwinding || (!d.groups_done && !d.table_done)) return;
        DenSide s = side_of(&d);
        season_den_walk(p, &s, &st);
        if (rt_unwinding) return;
        apply(obj, p, &s, &st, &d, 0);
        if (!st.open) {
            /* Every tie is made or not played: the season closes after the stages that stand (0x6849aa..0x6849cf). */
            if ((int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) != st.slots)
                wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)st.slots);
            return;
        }
        /* A stage that the walk gives to no tie (a save of another plan): no tie goes over it. */
        if (st.next < 0 || st.slots != (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) + 1) return;
        const DenTie *t = &p->t[st.next];
        uint32_t club[2] = {st.a, st.b};
        if (t->better_second && better(obj, st.a, st.b)) club[0] = st.b, club[1] = st.a;
        if (!season_po_knockout_make(obj, st.slots, club, 2, t->legs, t->legs, SEASON_PO_NAME_PLAYOFF)) {
            if (!rt_unwinding)
                fprintf(stderr, "recomp: den playoffs: %d: tie %d not made\n", year_of(obj), st.next);
            return;
        }
        fprintf(stderr, "recomp: den playoffs: %d: tie %d (stage %d): %.40s at home first, %.40s, %d leg%s, day %d of %d\n",
                year_of(obj), st.next, st.slots, club_name(club[0]), club_name(club[1]), t->legs, t->legs == 1 ? "" : "s",
                (int16_t)rd16(g_mem, GAME_DATE), (int16_t)rd16(g_mem, GAME_DATE + 2));
    }
}

void season_den_update(uint32_t obj)
{
    DenPlan p;
    season_den2_update(obj);
    if (!rt_unwinding && live(obj, &p)) step(obj, &p);
}

int season_den_advance(uint32_t obj)
{
    DenPlan p;
    if (season_den2_live(obj)) {
        season_den2_update(obj);
        return 1;
    }
    if (!live(obj, &p)) return 0;
    step(obj, &p);
    return 1;
}

int season_den_result(uint32_t obj, int stage)
{
    DenPlan p;
    if (stage >= 0 && season_den2_live(obj)) return stage <= (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW);
    /* No news of promotion or relegation by the table; the day's update and the final places set the statuses. */
    return stage >= 0 && stage < DEN_TIES_MAX && live(obj, &p) && stage <= (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW);
}

/* ---- The places and the season change ---- */

void season_den_final_places(uint32_t obj)
{
    DenPlan p;
    season_den2_final_places(obj);
    if (rt_unwinding || !live(obj, &p)) return;
    Den d;
    DenState st;
    den_begin(&d, obj);
    if (rt_unwinding || !d.table_done) return;
    DenSide s = side_of(&d);
    season_den_walk(&p, &s, &st);
    if (rt_unwinding) return;
    int forced = st.open;
    for (int t = 0; t < p.n; t++) forced += st.slot[t] >= 0 && !st.win[t];
    apply(obj, &p, &s, &st, &d, forced > 0);    /* the chain 0x689c20 calls this before it moves the clubs */
    if (season_europe_po_seeded_already(obj) || st.slot[p.final] < 0 || !readable(st.win[p.final])) return;
    uint32_t win = st.win[p.final], lose = st.lose[p.final];
    int wp = (int8_t)g_mem[win + CLUB_LAST_PLACE], lp = (int8_t)g_mem[lose + CLUB_LAST_PLACE];
    if (lp < wp) {
        g_mem[win + CLUB_LAST_PLACE] = (uint8_t)lp;
        g_mem[lose + CLUB_LAST_PLACE] = (uint8_t)wp;
    }
    fprintf(stderr, "recomp: den playoffs: %d: %.40s takes place %d for Europe, %.40s place %d\n", year_of(obj),
            club_name(win), (int8_t)g_mem[win + CLUB_LAST_PLACE], club_name(lose), (int8_t)g_mem[lose + CLUB_LAST_PLACE]);
}

int season_den_holds(uint32_t obj)
{
    DenPlan p;
    return season_den2_holds(obj) ||
           (live(obj, &p) && ((int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) >= 0 || complete(obj, 0)));
}

int season_den_unfinished(int e, int year, const char **file)
{
    uint32_t buf[ENTRY_COMPS];
    int n = season_change_entry_comps(e, buf, ENTRY_COMPS), seen = 0;
    for (int i = 0; i < n && !rt_unwinding; i++) {
        if (is_file(buf[i], "den_second") && year_of(buf[i]) < year && season_den2_holds(buf[i])) {
            seen = 1;
            if (season_den2_unfinished(buf[i])) {
                *file = "den_second";
                return 2;
            }
            continue;
        }
        if (!is_file(buf[i], "den_prm") || year_of(buf[i]) >= year || !season_den_holds(buf[i])) continue;
        seen = 1;
        if ((int32_t)rd32(g_mem, buf[i] + COMP_STAGE_NOW) < 0 || !complete(buf[i], 1)) {
            *file = "den_prm";
            return 2;
        }
    }
    return seen;
}
