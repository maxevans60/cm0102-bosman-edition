/* The phases of the cup engine (0.7.4 slice 23, L8, issue 142; the row format and the call:
 * docs/research/2026-12-01-format-shapes.md, "The cup engine", and season_cups.h, "Phases").
 *
 * An engine row with group stages (G in its types) plays its season in phases: knockouts and group stages, in the
 * row's order, the last a knockout that ends in the final. The engine builds each phase when the one before it is
 * complete. A phase is one or more stage objects of the cup: a knockout a Cup_Stage (0x522e00, as slice 5's
 * knockout and EuropeanCup's stages), a group stage one League_Stage (0x68b100) a group, with the arguments of the
 * group stages of slice 21c (season_cup_groups.c, as EuropeanCup::draw_phase2_groups 0x5860dd..0x58611d).
 *
 * - A Cup class (RusCup, TurCup, JapJCup and any class of the cup table): its own round table is the row's first
 *   knockout (the rounds before the first G), so the class's own rounds play it as before; a row that starts with a
 *   group stage gets an own table of one round that never plays (+0xb1 set at once, as slice 21c's formats with no
 *   base rounds), mapped on the first two clubs of the list so that map_fixture_tree 0x518790 reads only the list's
 *   own places (it boxes on a round of no tie, 0x51886c). The stages are the phases after it: Cup::update_for_date
 *   0x51f890 updates the stages 0 to +0x30 (0x51f957..0x51f96e) once +0xb1 is set and calls slot 10 (+0x28) while
 *   +0x30 < +0x2c - 1 when every stage up to +0x30 is complete (0x51f8da..0x51f904): slot 10 (its wrap in
 *   season_uefa_cup.c, season_cup_groups_advance) builds the next phase. The season's honours come from the last
 *   stage (the wrap of Cup::record_season_honours 0x519a90), the staff records run as for a cup with no stages (the
 *   wrap of 0x519890 in season_cup_groups.c), and a save keeps +0x2c, +0x30, the stages and the list
 *   (Cup::save_cup_to_disk 0x5210f0); the stage array is made before a load (season_cup_phases_load).
 * - A League class (ItaCCup, GreCup): every phase is a stage, as slice 5 builds the knockout of ItaCup and HolCup
 *   (season_cup_engine.c): the object's own group has no club, its +0x2c is the row's stages and +0x30 the last
 *   stage built. League::update_for_date 0x6847c0 calls advance_stage (vtable +0x28; its wraps in
 *   season_cup_engine.c) when every stage up to +0x30 is complete, which builds the next phase. The ordered entrant
 *   list is the class's list (+0xee, +0xf2 places), which save_extra_data writes (GreCup 0x5e9fb0) and
 *   load_extra_data reads back (0x5e9e8e..0x5e9ea0, ItaCCup 0x63e464..0x63e470).
 *
 * The entrant list follows the row (0.7.4 slice 23, X17 and C12): the class's clubs and, when the row holds more,
 * the nation's other clubs with a squad (season_cup_engine_more), the strongest `entrants` of them, in the order in
 * which they enter, the weakest first (season_cups.h, "Phases"). With too few clubs the first knockout is smaller
 * (fit_entry: its earlier rounds, then its last round, so that the group stage after it draws fewer clubs).
 *
 * Dates: the class's own dates (its round table; the knockout table of a League class), planned for all phases at
 * once (season_cup_phase_when: every round and every match day of a group stage a week from the next). A phase built
 * on or after the day of its first draw or match (a match put back) moves its dates on by whole weeks.
 *
 * The base game (2001/02, changing rules off) and RECOMP_SEASON_CODE=off get none of it (Q152, Q342): the table has
 * no row before 2002 and every entry tests season_cup_engine_on(). */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_cups.h"
#include "season_shape.h"
#include "season_cup_engine.h"
#include "season_uefa_league.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAME_DATE 0xae2c90u             /* s16 day of the year (0 = 1 January), s16 year */
#define COMP_RECORD 0x4u
#define COMP_STAGES 0xcu
#define COMP_STAGE_COUNT 0x2cu
#define COMP_STAGE_NOW 0x30u
#define COMP_YEAR 0x40u
#define CUP_ROUND_COUNT 0x3cu
#define CUP_TEAMS 0x3eu
#define CUP_ROUNDS 0xa3u
#define CUP_TEAM_LIST 0xa7u             /* 6 bytes a club: the club, +4 1 (TurCup::collect_entrants 0x8fccf1), +5 the
                                         * club's state in the cup (1 won its last tie, 2 lost, 0x51b307..0x51b31f) */
#define CUP_BASE_DONE 0xb1u
#define LEAGUE_CLUBS 0x3eu
#define LEAGUE_TABLE 0xb1u
#define LEAGUE_LIST 0xeeu
#define LEAGUE_LIST_COUNT 0xf2u
#define ROUND_SIZE CUP_ENGINE_ROUND_SIZE
#define GROUP_ROUND_SIZE 0x41u          /* a match day of a League round table (0x68a160) */
#define VT_CREATE_TABLE 0x3cu
#define NAME_TABLE 0x7f60u              /* a stage name of our own (season_round_names_game.c): the one table of a season */
#define WEEK 7

#define F_NEW 0x00944cf1u
#define F_DELETE 0x00944c94u           /* operator delete, cdecl (block), as 0x683ab6 */
#define FIXED_SIZE 0x10u                /* an entry of a fixed match list (0x683903) */
#define F_RANDOM 0x0090cfc0u            /* utils_random, cdecl (range) */
#define F_LEAGUE_ROW 0x006826d0u        /* League::get_table_row, thiscall (index) */
#define F_LEAGUE_STAGE 0x0068b100u      /* League_Stage::League_Stage, thiscall, 22 arguments */
#define F_GROUP_NEWS 0x00684230u        /* League::send_group_draw_news, thiscall () */
#define F_CUP_STAGE 0x00522e00u         /* Cup_Stage::Cup_Stage, thiscall, 15 arguments */
#define F_GROUP_DATE 0x0068a160u        /* league_round_set_date, cdecl (table, round, day, month, years, weekday,
                                         * time, year, 0) */
#define F_GROUP_SLOT 0x0068a1c0u        /* league_round_set_match_slot, cdecl (table, round, slot, weekday, kind,
                                         * option, value) */
#define MAX_CLUBS CUP_ENGINE_MAX_CLUBS
#define rd(p) season_cup_engine_readable(p)

/* The phases of an object's season. */
typedef struct {
    const SeasonCupRow *row;
    SeasonCupPhase ph[SEASON_CUP_PHASE_MAX];
    int n;
    int league;                         /* a League class: every phase is a stage */
    int own;                            /* a Cup class whose row starts with a knockout: phase 0 is its own table */
    int slot[SEASON_CUP_PHASE_MAX];     /* the first stage slot of each phase, -1 for the own table */
    int stages;                         /* the stage objects of the season (+0x2c) */
    int list_first[SEASON_CUP_PHASE_MAX];   /* the first place of the entrant list of each phase's new clubs */
} Layout;

static int layout_of(uint32_t obj, const SeasonCupRow *row, int list_count, Layout *L)
{
    memset(L, 0, sizeof *L);
    if (!season_cup_engine_groups_row(row)) return 0;
    L->row = row;
    L->n = season_cup_phases(row, L->ph);
    if (!L->n) return 0;
    L->league = season_cup_engine_league(obj) != NULL;
    L->own = !L->league && L->ph[0].kind == 'K';
    int s = 0;
    for (int i = 0; i < L->n; i++) {
        L->slot[i] = i == 0 && L->own ? -1 : s;
        if (L->slot[i] >= 0) s += L->ph[i].stages;
    }
    L->stages = s;
    /* The places of the list: the first knockout's may be fewer than the row's (a smaller first round for want of
     * clubs), so they are counted back from the list's end. */
    int later = 0;
    for (int i = 1; i < L->n; i++) later += L->ph[i].list_new;
    int first = list_count >= 0 ? list_count - later : L->ph[0].list_new;
    if (first < 0) return 0;
    L->list_first[0] = 0;
    /* A row that starts with a group stage draws the clubs of the list (fit_entry may have fewer, 0.7.4 slice 24). */
    if (L->ph[0].kind == 'G') L->ph[0].list_new = (int16_t)first;
    int at = first;
    for (int i = 1; i < L->n; i++) {
        L->list_first[i] = at;
        at += L->ph[i].list_new;
    }
    return 1;
}

static int list_count_of(uint32_t obj)
{
    return season_cup_engine_league(obj) ? (int32_t)rd32(g_mem, obj + LEAGUE_LIST_COUNT)
                                         : (int16_t)rd16(g_mem, obj + CUP_TEAMS);
}

static uint32_t list_club(uint32_t obj, int i)
{
    if (season_cup_engine_league(obj)) {
        uint32_t list = rd32(g_mem, obj + LEAGUE_LIST);
        return rd(list) ? rd32(g_mem, list + 4u * (uint32_t)i) : 0;
    }
    uint32_t list = rd32(g_mem, obj + CUP_TEAM_LIST);
    return rd(list) ? rd32(g_mem, list + 6u * (uint32_t)i) : 0;
}

/* The layout of an object that plays the phases of its season now (+0x2c is the row's stages). */
static int owned(uint32_t obj, Layout *L)
{
    if (!rd(obj) || !layout_of(obj, season_cup_engine_row_of(obj), list_count_of(obj), L)) return 0;
    return (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) == L->stages;
}

int season_cup_phases_owns(uint32_t obj)
{
    Layout L;
    return owned(obj, &L);
}

const char *season_cup_phases_name(int id) { return id == (int)NAME_TABLE ? "League Phase" : NULL; }

static int phase_of_slot(const Layout *L, int s)
{
    for (int i = 0; i < L->n; i++)
        if (L->slot[i] >= 0 && s >= L->slot[i] && s < L->slot[i] + L->ph[i].stages) return i;
    return -1;
}

int season_cup_phases_stage_kind(uint32_t obj, int s)
{
    Layout L;
    int i = owned(obj, &L) ? phase_of_slot(&L, s) : -1;
    return i < 0 ? 0 : L.ph[i].kind;
}

static uint32_t stage_at(uint32_t obj, int s)
{
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    return rd(arr) ? rd32(g_mem, arr + 4u * (uint32_t)s) : 0;
}

int season_cup_phases_paired(uint32_t obj, int s)
{
    Layout L;
    int i = owned(obj, &L) ? phase_of_slot(&L, s) : -1;
    return i > 0 && L.ph[i].kind == 'K' && L.ph[i - 1].kind == 'G' ? L.row->groups[L.ph[i - 1].spec].pair : 0;
}

int season_cup_phases_bracket(uint32_t obj, int s)
{
    Layout L;
    int i = owned(obj, &L) ? phase_of_slot(&L, s) : -1;
    return i > 0 && L.ph[i].kind == 'K' ? L.ph[i].bracket : 0;
}

int season_cup_phases_pens(uint32_t obj, int s)
{
    Layout L;
    int i = owned(obj, &L) ? phase_of_slot(&L, s) : -1;
    return i >= 0 && L.ph[i].kind == 'G' ? L.row->groups[L.ph[i].spec].pens : 0;
}

uint32_t season_cup_phases_final(uint32_t obj)
{
    Layout L;
    if (!owned(obj, &L) || (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW) != L.stages - 1) return 0;
    uint32_t st = stage_at(obj, L.stages - 1);
    return rd(st) ? st : 0;
}


uint32_t season_cup_phases_ko(uint32_t cup) { return season_cup_phases_final(cup); }

static int random_below(int n)
{
    if (n <= 1) return 0;
    uint32_t a[1] = {(uint32_t)n};
    int k = (int)season_cup_engine_call(F_RANDOM, 0, 1, a);
    return k < 0 || k >= n ? 0 : k;
}

static int today(void)
{
    return season_cup_day_serial((int16_t)rd16(g_mem, GAME_DATE + 2), (int16_t)rd16(g_mem, GAME_DATE));
}

/* A serial day as d/m/yyyy, for the log. */
static const char *day_text(int serial, char *buf, size_t size)
{
    int d = 0, m = 0, y = 0;
    season_cup_day_date(serial, 0, &d, &m, &y);
    snprintf(buf, size, "%d/%d/%d", d, m + 1, y);
    return buf;
}

/* ---- The plan: the round records and the dates of all phases ---- */

typedef struct {
    uint8_t rec[SEASON_CUP_ENGINE_MAX][ROUND_SIZE];     /* knockout round k: the class round it copies, typed */
    SeasonCupWhen ko[SEASON_CUP_ENGINE_MAX];
    int day[SEASON_CUP_ENGINE_MAX][SEASON_CUP_GROUP_DAYS];  /* the match days of the G at word w */
    int first_id;
} Plan;

/* The class's own table (the template): a Cup class's create_round_table of stage -1, a League class's create_schedule
 * of its knockout stage (their wraps leave it as the class makes it while season_cup_engine_template is set). */
static uint32_t template_of(uint32_t obj, int *count, int *first_id)
{
    const SeasonLeagueCup *k = season_cup_engine_league(obj);
    uint32_t buf = season_cup_engine_malloc(12);
    if (!buf) return 0;
    uint32_t a[4] = {k ? (uint32_t)k->ko_slot : 0xffffffffu, buf, buf + 4, buf + 8};
    season_cup_engine_template = 1;
    uint32_t t = season_cup_engine_call(rd32(g_mem, rd32(g_mem, obj) + VT_CREATE_TABLE), obj, 4, a);
    season_cup_engine_template = 0;
    if (rt_unwinding) return 0;
    *count = (int16_t)rd16(g_mem, buf);
    *first_id = (int16_t)rd16(g_mem, buf + 4);
    season_cup_engine_free(buf);
    return rt_unwinding ? 0 : t;
}

/* The plan of the row on the class table tmpl of c rounds. */
static int plan_on(uint32_t tmpl, int c, const Layout *L, int year, Plan *P)
{
    const SeasonCupRow *row = L->row;
    int K = season_cup_engine_ko_rounds(row), span[SEASON_CUP_ENGINE_MAX], k = 0;
    if (c < 1 || c > SEASON_CUP_ENGINE_MAX || !rd(tmpl) || !rd(tmpl + (uint32_t)c * ROUND_SIZE) || (K < 1 && !row->groups[0].title))
        return 0;
    SeasonCupWhen tw[SEASON_CUP_ENGINE_MAX];
    for (int r = 0; r < c; r++) {
        uint32_t rec = tmpl + (uint32_t)r * ROUND_SIZE;
        tw[r].draw = season_cup_engine_when_of(rec, 0, year);
        tw[r].match = season_cup_engine_when_of(rec, 3, year);
        tw[r].last = tw[r].match + (g_mem[rec + 0x21] == 2 ? g_mem[rec + 0x22] : 0);
    }
    for (int w = 0; w < row->rounds; w++) {
        if (row->types[w] == 'G') continue;
        uint8_t *at = P->rec[k];
        memcpy(at, g_mem + tmpl + (uint32_t)season_cup_engine_source(K, c, k) * ROUND_SIZE, ROUND_SIZE);
        SeasonCupRound x = {(uint16_t)(at[0x0d] | at[0x0e] << 8), (uint16_t)(at[0x0f] | at[0x10] << 8), at[0x20],
                            at[0x21], at[0x22]};
        season_cups_apply(row->types[w], &x);
        x.first = (uint16_t)(x.first & ~0x200u);        /* every round is drawn (season_cup_engine.c, build_table) */
        at[0x0d] = (uint8_t)x.first, at[0x0e] = (uint8_t)(x.first >> 8);
        at[0x0f] = (uint8_t)x.deciding, at[0x10] = (uint8_t)(x.deciding >> 8);
        at[0x20] = x.replays, at[0x21] = x.legs, at[0x22] = x.days;
        span[k] = x.legs == 2 ? x.days : 0;
        k++;
    }
    if (!season_cup_phase_when(tw, c, row, year, span, P->ko, P->day)) return 0;
    for (k = 0; row->dates && k < K; k++)
        if (P->rec[k][0x21] == 2 && span[k]) P->rec[k][0x22] = (uint8_t)span[k];
    return 1;
}

static int make_plan(uint32_t obj, const Layout *L, Plan *P)
{
    int c = 0;
    uint32_t tmpl = template_of(obj, &c, &P->first_id);
    if (rt_unwinding || !tmpl) return 0;
    int ok = plan_on(tmpl, c, L, (int16_t)rd16(g_mem, obj + COMP_YEAR), P);
    season_cup_engine_free(tmpl);
    return ok && !rt_unwinding;
}

/* The table of knockout phase i: `teams` the clubs of its first round (the pool after a G), entries from entry[]. */
static uint32_t block_table(const Layout *L, const Plan *P, int i, const int16_t *entry, int year, int shift)
{
    const SeasonCupPhase *p = &L->ph[i];
    int K = season_cup_engine_ko_rounds(L->row);
    uint32_t t = season_cup_engine_malloc((uint32_t)p->rounds * ROUND_SIZE);
    if (!t) return 0;
    int carry = 0, first = 0, after_groups = i > 0;
    for (int r = 0; r < p->rounds; r++) {
        int k = p->ko_first + r, w = p->word + r;
        uint32_t at = t + (uint32_t)r * ROUND_SIZE;
        memcpy(g_mem + at, P->rec[k], ROUND_SIZE);
        /* A round of the double elimination takes its clubs alone (season_cup_bracket_clubs), all of them new to it. */
        int news = p->bracket ? p->clubs : entry[w];
        int teams = r == 0 && after_groups ? news : carry + news, code = season_cup_engine_code(K, k);
        /* The names of the bracket's rounds (name function 0x4b4850): the quarter-finals of both brackets, then their
         * semi-finals and path finals as semi-finals, the superfinal as the final. */
        if (p->bracket) code = i == L->n - 1 ? 150 : p->bracket <= 3 ? 120 : 130;
        if (p->bracket) {
            /* The draw of a bracket round is the open draw, so that season_cup_engine_drawn sets its ties: Cup's draw of a
             * round 0x51c420 calls the seeded draw 0x51d2d0 for +0x0d bit 0x400 (0x51c4c7..0x51c4df), 0x51d9f0 for +0x0b
             * bit 4 (0x51c5d4..0x51c5dd) and the open draw randomize_round_teams 0x51e220 only without both and without
             * 0x200 (0x51c5e4..0x51c5f1). The class round that the record copies may hold either. */
            g_mem[at + 0x0b] = (uint8_t)(g_mem[at + 0x0b] & ~4u);
            wr16(g_mem, at + 0x0d, (uint16_t)(rd16(g_mem, at + 0x0d) & ~0x600u));
        }
        wr16(g_mem, at + 0x07, (uint16_t)code);
        wr16(g_mem, at + 0x09, (uint16_t)r);
        g_mem[at + 0x17] = (uint8_t)(code >= 120 ? 6 : 4);
        wr16(g_mem, at + 0x18, (uint16_t)teams);
        wr16(g_mem, at + 0x1a, (uint16_t)(teams / 2));
        wr16(g_mem, at + 0x1c, (uint16_t)news);
        wr16(g_mem, at + 0x1e, (uint16_t)first);
        season_cup_engine_set_when(at, 0, P->ko[k].draw + shift, year);
        season_cup_engine_set_when(at, 3, P->ko[k].match + shift, year);
        first += news;
        carry = teams / 2;
    }
    return t;
}

/* The whole weeks that move a phase built late: its first draw (a knockout) or match day (a group stage) after today.
 * A phase built on that day moves too: the update of the day may have passed it (Cup::update_for_date draws a round
 * only on its draw day, 0x51f9d0..0x51f9ef). */
static int late_weeks(int first_day)
{
    int now = today(), weeks = 0;
    while (first_day + WEEK * weeks <= now) weeks++;
    return weeks;
}

/* ---- The clubs ---- */

/* Points a match, then goal difference, then goals (season_cup_groups.c, row_score: league_compare_table_rows
 * 0x683210 reads points at +0x19, goals for +0x15 and against +0x17 of the section +0xad). */
static double row_score(uint32_t stage, uint32_t row, int clubs, int meetings)
{
    uint32_t at = row + 0xeu * (uint32_t)(int32_t)rd32(g_mem, stage + 0xad);
    int points = (int16_t)rd16(g_mem, at + 0x19), gf = (int16_t)rd16(g_mem, at + 0x15), ga = (int16_t)rd16(g_mem, at + 0x17);
    int games = (clubs - 1) * meetings;
    return (games > 0 ? 1000.0 * points / games : 0) + (gf - ga) + gf / 1000.0;
}

static uint32_t table_row(uint32_t stage, int pos)
{
    uint32_t a[1] = {(uint32_t)pos};
    uint32_t row = season_cup_engine_call(F_LEAGUE_ROW, stage, 1, a);
    return rt_unwinding || !rd(row) ? 0 : row;
}

/* The winners of knockout phase i: the clubs of its list (the object's own list for the own table) whose state is 1
 * after its last round. */
static int winners_of(uint32_t obj, const Layout *L, int i, uint32_t *out)
{
    uint32_t cup = L->slot[i] < 0 ? obj : stage_at(obj, L->slot[i]);
    if (!rd(cup)) return 0;
    uint32_t list = rd32(g_mem, cup + CUP_TEAM_LIST);
    int count = (int16_t)rd16(g_mem, cup + CUP_TEAMS), n = 0;
    for (int k = 0; rd(list) && k < count && k < MAX_CLUBS && n < MAX_CLUBS; k++) {
        uint32_t club = rd32(g_mem, list + 6u * (uint32_t)k);
        if (rd(club) && g_mem[list + 6u * (uint32_t)k + 5] == 1) out[n++] = club;
    }
    return n;
}

/* The losers of knockout phase i (0.8.3, the double elimination): the clubs of its list whose state is 2 after its
 * round (Cup::process_fixture 0x51a150 writes 1 to the winner's +5 and 2 to the loser's, 0x51b307..0x51b31f; 3 and 4 in
 * a round of code 0x8c, which no bracket round has). */
static int losers_of(uint32_t obj, const Layout *L, int i, uint32_t *out)
{
    uint32_t cup = L->slot[i] < 0 ? obj : stage_at(obj, L->slot[i]);
    if (!rd(cup)) return 0;
    uint32_t list = rd32(g_mem, cup + CUP_TEAM_LIST);
    int count = (int16_t)rd16(g_mem, cup + CUP_TEAMS), n = 0;
    for (int k = 0; rd(list) && k < count && k < MAX_CLUBS && n < MAX_CLUBS; k++) {
        uint32_t club = rd32(g_mem, list + 6u * (uint32_t)k);
        if (rd(club) && g_mem[list + 6u * (uint32_t)k + 5] == 2) out[n++] = club;
    }
    return n;
}

/* The qualifiers of group phase i, best first: the places that go through by place, then the best of the next place
 * by score. */
static int qualifiers_of(uint32_t obj, const Layout *L, int i, uint32_t *out)
{
    const SeasonCupGroupSpec *g = &L->row->groups[L->ph[i].spec];
    struct { uint32_t club; double score; } next[SEASON_CUP_GROUPS_MAX];
    int n = 0, nn = 0;
    for (int place = 0; g->up && place < g->per; place++)       /* the upper groups first */
        for (int x = 0; x < g->up; x++) {
            uint32_t st = stage_at(obj, L->slot[i] + x), row = rd(st) ? table_row(st, place) : 0;
            if (rt_unwinding || !row) return -1;
            if (n < MAX_CLUBS) out[n++] = rd32(g_mem, row);
        }
    int per = g->up ? g->lp : g->per;
    for (int place = 0; place <= per; place++)
        for (int x = g->up; x < g->groups; x++) {
            uint32_t st = stage_at(obj, L->slot[i] + x);
            int clubs = rd(st) ? (int16_t)rd16(g_mem, st + LEAGUE_CLUBS) : 0;
            if (place >= clubs) continue;
            uint32_t row = table_row(st, place);
            if (rt_unwinding || !row) return -1;
            if (place < per && n < MAX_CLUBS) out[n++] = rd32(g_mem, row);
            else if (place == per && g->next > 0 && nn < SEASON_CUP_GROUPS_MAX)
                next[nn].club = rd32(g_mem, row), next[nn++].score = row_score(st, row, clubs, g->meetings);
        }
    for (int a = 1; a < nn; a++)
        for (int b = a; b > 0 && next[b].score > next[b - 1].score; b--) {
            __typeof__(next[0]) t = next[b];
            next[b] = next[b - 1], next[b - 1] = t;
        }
    for (int a = 0; a < nn && a < g->next && n < MAX_CLUBS; a++) out[n++] = next[a].club;
    return n;
}

/* ---- Building a phase ---- */

static uint32_t group_table(const Plan *P, int word, int days, int year, int shift)
{
    uint32_t t = season_cup_engine_malloc((uint32_t)days * GROUP_ROUND_SIZE);
    for (int d = 0; t && d < days && !rt_unwinding; d++) {
        int dd = 0, mm = 0, yy = 0;
        season_cup_day_date(P->day[word][d] + shift, year, &dd, &mm, &yy);
        uint32_t a[9] = {t, (uint32_t)d, (uint32_t)dd, (uint32_t)mm, (uint32_t)yy, 0xffffffffu, 2, (uint32_t)year, 0};
        season_cup_engine_call(F_GROUP_DATE, 0, 9, a);
        uint32_t s[7] = {t, (uint32_t)d, 0, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0};
        if (!rt_unwinding) season_cup_engine_call(F_GROUP_SLOT, 0, 7, s);
    }
    return rt_unwinding ? 0 : t;
}

/* The fixed match list of a league phase (new[] of the game, the count before the first entry; an entry: +2 the year,
 * +8 the home club's id, +0xc the away club's, as season_uefa_league.c): clubs[] the strongest first,
 * with two sections the first section before the other. */
static uint32_t league_list(const uint32_t *clubs, int n, int days, int year, int north, int pots)
{
    int16_t home[SEASON_CUP_LEAGUE_CLUBS * SEASON_CUP_LEAGUE_MATCHES / 2], away[SEASON_CUP_LEAGUE_CLUBS * SEASON_CUP_LEAGUE_MATCHES / 2];
    int matches;
    if (north) {                        /* two sections, each drawn by itself: their matches of a day together */
        int16_t h[2][SEASON_CUP_LEAGUE_CLUBS * SEASON_CUP_LEAGUE_MATCHES / 2], a[2][SEASON_CUP_LEAGUE_CLUBS * SEASON_CUP_LEAGUE_MATCHES / 2];
        int m0 = season_cup_league_draw(north, pots, random_below, h[0], a[0]);
        int m1 = rt_unwinding ? 0 : season_cup_league_draw(n - north, pots, random_below, h[1], a[1]);
        matches = 0;
        for (int d = 0; m0 && m1 && d < days; d++)
            for (int s = 0; s < 2; s++)
                for (int i = 0, per = (s ? m1 : m0) / days; i < per; i++, matches++) {
                    home[matches] = (int16_t)(h[s][d * per + i] + (s ? north : 0));
                    away[matches] = (int16_t)(a[s][d * per + i] + (s ? north : 0));
                }
    } else {
        matches = season_cup_league_draw(n, pots, random_below, home, away);
    }
    if (rt_unwinding || matches != n / 2 * days) return 0;
    uint32_t size[1] = {4u + FIXED_SIZE * (uint32_t)matches};
    uint32_t block = season_cup_engine_call(F_NEW, 0, 1, size);
    if (rt_unwinding || !rd(block)) return 0;
    memset(g_mem + block, 0, size[0]);
    wr32(g_mem, block, (uint32_t)matches);
    for (int i = 0; i < matches; i++) {
        uint32_t e = block + 4 + FIXED_SIZE * (uint32_t)i;
        wr16(g_mem, e + 2, (uint16_t)year);
        wr32(g_mem, e + 8, rd32(g_mem, clubs[home[i]]));
        wr32(g_mem, e + 0xc, rd32(g_mem, clubs[away[i]]));
    }
    return block + 4;
}

static int build_groups(uint32_t obj, const Layout *L, const Plan *P, int i)
{
    const SeasonCupPhase *p = &L->ph[i];
    const SeasonCupGroupSpec *g = &L->row->groups[p->spec];
    uint32_t clubs[MAX_CLUBS];
    int n = 0, year = (int16_t)rd16(g_mem, obj + COMP_YEAR);
    char what[200];
    if (i > 0 && !g->pass) n = winners_of(obj, L, i - 1, clubs);
    for (int k = 0; k < p->list_new && n < MAX_CLUBS; k++) {
        uint32_t c = list_club(obj, L->list_first[i] + k);
        if (rd(c)) clubs[n++] = c;
    }
    int sizes[SEASON_CUP_GROUPS_MAX];
    if (!season_cup_spec_sizes(g, n, sizes)) {
        snprintf(what, sizeof what, "group stage of phase %d: %d clubs for %d groups (the row: %d)", i + 1, n,
                 g->groups, p->clubs);
        season_cup_engine_log(obj, what);
        return 0;
    }
    season_cup_engine_sort(clubs, n, 1);
    if (season_cup_spec_north(g, n)) {
        /* Two sections: the northernmost clubs of each pot, then the others, each section in the order of the pots. */
        uint32_t other[MAX_CLUBS];
        int size = n / g->pots, up = g->north / g->pots, a = 0, b = 0;
        for (int k = 0; k < g->pots; k++) {
            uint32_t pot[MAX_CLUBS];
            memcpy(pot, clubs + k * size, sizeof pot[0] * (size_t)size);
            season_cup_north_first(pot, size, up);
            for (int c = 0; c < size; c++) {
                if (c < up) clubs[a++] = pot[c];
                else other[b++] = pot[c];
            }
        }
        memcpy(clubs + a, other, sizeof other[0] * (size_t)b);
    }
    /* Pots of `groups` clubs, the strongest first: one club of each pot a group, the group by chance. The upper groups
     * (up) by themselves with the strongest uc clubs, then the others. */
    uint32_t members[SEASON_CUP_GROUPS_MAX][SEASON_CUP_LEAGUE_CLUBS];
    int filled[SEASON_CUP_GROUPS_MAX] = {0};
    for (int tier = 0; tier < (g->up ? 2 : 1); tier++) {
        int g0 = tier ? g->up : 0, g1 = g->up && !tier ? g->up : g->groups, at = tier ? g->uc : 0, end = g->up && !tier ? g->uc : n;
        for (; at < end && !rt_unwinding; at += g1 - g0) {
            int used[SEASON_CUP_GROUPS_MAX] = {0};
            for (int a = 0; a < g1 - g0 && at + a < end; a++) {
                int cand[SEASON_CUP_GROUPS_MAX], c = 0;
                for (int x = g0; x < g1; x++)
                    if (!used[x] && filled[x] < sizes[x]) cand[c++] = x;
                if (!c) break;
                int x = cand[random_below(c)];
                if (rt_unwinding) return 0;
                used[x] = 1;
                members[x][filled[x]++] = clubs[at + a];
            }
        }
    }
    int shift = WEEK * late_weeks(P->day[p->word][0]);
    for (int x = 0; x < g->groups && !rt_unwinding; x++) {
        int days = g->league ? g->league : season_cup_group_days(filled[x], g->meetings);
        uint32_t mem = season_cup_engine_malloc(4u * (uint32_t)filled[x]);
        uint32_t table = mem ? group_table(P, p->word, days, year, shift) : 0;
        uint32_t sz[1] = {0xee};                                      /* as 0x5860b3 */
        uint32_t st = table ? season_cup_engine_call(F_NEW, 0, 1, sz) : 0;
        if (rt_unwinding) return 0;
        if (!rd(st)) {
            season_cup_engine_free(mem);
            season_cup_engine_free(table);
            season_cup_engine_log(obj, "a group stage: no memory");
            return 0;
        }
        for (int k = 0; k < filled[x]; k++) wr32(g_mem, mem + 4u * (uint32_t)k, members[x][k]);
        uint32_t saved_esp = cpu.esp;
        cpu.esp -= 16;
        uint32_t order = cpu.esp, places = cpu.esp + 8;
        g_mem[order] = 4, g_mem[order + 1] = 1, g_mem[order + 2] = 2, g_mem[order + 3] = 0;
        if (g->league || g->title) g_mem[order] = 1, g_mem[order + 1] = 2, g_mem[order + 2] = 0;    /* no head-to-head */
        /* 0.8.3 (X29): pens, the match flags (argument 18, +0xab) 0x1 without 0x2: a level match goes to penalties after 90
         * minutes, as season_cup_groups.c; League_Stage's points function 0x68aad0 then gives the shoot-out's winner the
         * points of a draw (+0xc3, 0x68ab2a..0x68ab59) and the loser none (0x68ab51), and season_cup_groups_result one
         * more each: 2 and 1. */
        g_mem[places] = (uint8_t)g->per, g_mem[places + 1] = 0, g_mem[places + 2] = 0, g_mem[places + 3] = 0;
        int slot = L->slot[i] + x;
        /* The arguments of season_cup_groups.c (EuropeanCup::draw_phase2_groups 0x5860dd..0x58611d): parent, clubs,
         * list, meetings, record, round table, match days, 3 and 1 points, 8, order, places, year, stage, the group
         * name (0x43d + n: Group A to Group H, the names repeat after the eighth), 0xf, 2, 0, 8, -1, 0, 2. */
        uint32_t a[22] = {obj, (uint32_t)filled[x], mem, (uint32_t)g->meetings, rd32(g_mem, obj + COMP_RECORD), table,
                          (uint32_t)days, 3, 1, 8, order, places, (uint32_t)year, (uint32_t)slot,
                          g->groups == 1 ? NAME_TABLE : 0x43du + (uint32_t)(x % 8), 0xf, 2, 0, 8, 0xffffffffu, 0, 2};
        if (g->pens) a[17] = 1;
        uint32_t fixed = 0;
        if (g->league) {
            /* A league phase: the matches of a club as the twentieth argument (+0xa7, League::check_complete 0x689ad0)
             * and the fixed match list of season_uefa_league.c, which create_fixtures 0x6835c0 plays. */
            a[19] = (uint32_t)days;
            fixed = league_list(members[x], filled[x], days, year, season_cup_spec_north(g, filled[x]), g->pots);
            if (rt_unwinding) return 0;
            if (!fixed) {
                season_cup_engine_log(obj, "a league phase: no match list");
                cpu.esp = saved_esp;
                season_cup_engine_free(mem);
                season_cup_engine_free(table);
                return 0;
            }
            season_uefa_league_fixed(st, fixed);
        }
        season_cup_engine_call(F_LEAGUE_STAGE, st, 22, a);
        if (fixed && !season_uefa_league_fixed_taken() && !rt_unwinding) {
            uint32_t del[1] = {fixed - 4};
            season_cup_engine_call(F_DELETE, 0, 1, del);
            season_cup_engine_log(obj, "a league phase: the match list was not played");
        }
        if (rt_unwinding) return 0;
        cpu.esp = saved_esp;
        wr32(g_mem, rd32(g_mem, obj + COMP_STAGES) + 4u * (uint32_t)slot, st);
        wr32(g_mem, obj + COMP_STAGE_NOW, (uint32_t)slot);
        season_cup_engine_free(mem);
        season_cup_engine_free(table);
        if (!rt_unwinding) season_cup_engine_call(F_GROUP_NEWS, st, 0, NULL);
        if (rt_unwinding) return 0;
        char names[400];
        size_t at = 0;
        names[0] = 0;
        for (int k = 0; k < filled[x] && at + 60 < sizeof names; k++)
            at += (size_t)snprintf(names + at, sizeof names - at, "%s%.50s", k ? ", " : "", win_str(members[x][k] + 4));
        snprintf(what, sizeof what, "group %d of %d: %.150s", x + 1, g->groups, names);
        season_cup_engine_log(obj, what);
    }
    char on[16], from[16];
    snprintf(what, sizeof what, "phase %d: %d clubs drawn in %d groups on %s, match days from %s%s", i + 1, n,
             g->groups, day_text(today(), on, sizeof on), day_text(P->day[p->word][0] + shift, from, sizeof from),
             shift ? ", the dates a week on or more" : "");
    season_cup_engine_log(obj, what);
    return !rt_unwinding;
}

/* ---- The double elimination (0.8.3, issue 184, X29) ---- */

/* The points of a club in the groups of phase gi (League::get_table_row 0x6826d0 of each group, points at +0x19 of the
 * table section +0xad, as row_score), or -1 when it played in none of them. */
static int group_points(uint32_t obj, const Layout *L, int gi, uint32_t club)
{
    for (int x = 0; x < L->ph[gi].stages; x++) {
        uint32_t st = stage_at(obj, L->slot[gi] + x);
        int clubs = rd(st) ? (int16_t)rd16(g_mem, st + LEAGUE_CLUBS) : 0;
        for (int pos = 0; pos < clubs; pos++) {
            uint32_t row = table_row(st, pos);
            if (rt_unwinding) return -1;
            if (row && rd32(g_mem, row) == club)
                return (int16_t)rd16(g_mem, row + 0xeu * (uint32_t)(int32_t)rd32(g_mem, st + 0xad) + 0x19);
        }
    }
    return -1;
}

/* The clubs of one source of bracket round i: writes out[] (and the group of each club for 'g') and returns the count, or
 * -1. */
static int bracket_source(uint32_t obj, const Layout *L, int gi, char kind, int from, uint32_t *out, int *group)
{
    uint32_t q[MAX_CLUBS];
    int n = 0, groups = L->ph[gi].stages;
    if (kind == 'g') {
        int nq = qualifiers_of(obj, L, gi, q);
        if (nq < 0 || (from + 1) * groups > nq) return -1;
        for (int x = 0; x < groups; x++) group[n] = x, out[n++] = q[from * groups + x];
        return n;
    }
    if (kind == 'p') return gi > 0 ? winners_of(obj, L, gi - 1, out) : -1;
    if (kind == 'w') return winners_of(obj, L, gi + 1 + from, out);
    if (kind == 'l') return losers_of(obj, L, gi + 1 + from, out);
    return 0;
}

/* The clubs of bracket phase i in list order: the home sides (of the first legs) of the ties, then their opponents in the
 * same order, so tie t is place t at home to place n / 2 + t (season_cup_phases_bracket, the draw of
 * season_cup_engine_drawn). Returns the count, or -1. */
static int bracket_clubs(uint32_t obj, const Layout *L, int i, uint32_t *clubs)
{
    const SeasonCupPhase *p = &L->ph[i];
    int gi = i - p->bracket;
    if (gi < 1 || L->ph[gi].kind != 'G') return -1;
    const SeasonCupGroupSpec *g = &L->row->groups[L->ph[gi].spec];
    SeasonCupBracket br[SEASON_CUP_BRACKET_MAX];
    if (p->bracket > season_cup_bracket(g->de, br)) return -1;
    const SeasonCupBracket *b = &br[p->bracket - 1];
    static uint32_t a[MAX_CLUBS], o[MAX_CLUBS];
    int ga[MAX_CLUBS], go[MAX_CLUBS];
    int na = bracket_source(obj, L, gi, b->a, b->a_from, a, ga), no = b->b ? bracket_source(obj, L, gi, b->b, b->b_from, o, go) : 0;
    if (rt_unwinding || na < 0 || no < 0) return -1;
    if (!b->b) {
        /* One source: drawn in pairs. */
        for (int k = na - 1; k > 0; k--) {
            int r = random_below(k + 1);
            uint32_t t = a[k];
            a[k] = a[r], a[r] = t;
        }
        if (rt_unwinding || na % 2) return -1;
        no = na / 2;
        for (int k = 0; k < no; k++) o[k] = a[2 * k + 1], a[k] = a[2 * k];
        na = no;
    } else {
        if (na != no) return -1;
        /* The opponents drawn; the upper quarter-finals pair clubs of different groups (a few draws again, then each
         * group's club moved on by one). */
        int diff = b->a == 'g' && b->b == 'g', ok = 0;
        for (int tries = 0; tries < (diff ? 50 : 1) && !ok && !rt_unwinding; tries++) {
            for (int k = no - 1; k > 0; k--) {
                int r = random_below(k + 1);
                uint32_t t = o[k];
                int tg = go[k];
                o[k] = o[r], o[r] = t, go[k] = go[r], go[r] = tg;
            }
            ok = 1;
            for (int k = 0; diff && k < na; k++) ok = ok && ga[k] != go[k];
        }
        if (rt_unwinding) return -1;
        if (!ok) {
            uint32_t t[MAX_CLUBS];
            for (int k = 0; k < na; k++) {
                int want = (ga[k] + 1) % L->ph[gi].stages;
                t[k] = 0;
                for (int m = 0; m < no; m++)
                    if (go[m] == want) t[k] = o[m];
                if (!t[k]) return -1;
            }
            for (int k = 0; k < na; k++) o[k] = t[k];
        }
    }
    for (int k = 0; k < na; k++) {
        int swap = 0;
        if (b->host == 'd') {
            swap = random_below(2);
        } else if (b->host == 'p') {
            int pa = group_points(obj, L, gi, a[k]), po = group_points(obj, L, gi, o[k]);
            swap = po < pa || (po == pa && random_below(2));
        } else if (b->host == 'o') {
            swap = group_points(obj, L, gi, a[k]) >= 0;     /* a club of the groups: the upper bracket's club at home */
        }
        if (rt_unwinding) return -1;
        clubs[k] = swap ? o[k] : a[k];
        clubs[na + k] = swap ? a[k] : o[k];
    }
    return 2 * na;
}

/* Knockout phase i: its clubs in list order (the places of each round in turn, the weakest first) and its stage. */
static int build_knockout(uint32_t obj, const Layout *L, const Plan *P, int i, const int16_t *entry)
{
    const SeasonCupPhase *p = &L->ph[i];
    uint32_t clubs[MAX_CLUBS];
    int n = 0, year = (int16_t)rd16(g_mem, obj + COMP_YEAR);
    char what[200];
    if (p->bracket) {
        n = bracket_clubs(obj, L, i, clubs);
        if (n < 0) {
            snprintf(what, sizeof what, "bracket round %d of phase %d: its clubs are not known", p->bracket, i + 1);
            season_cup_engine_log(obj, what);
            return 0;
        }
    } else if (i == 0) {
        /* The first knockout of a League class: the list's first places (a row has a G, so a phase 1). */
        for (int k = 0; k < L->list_first[1] && n < MAX_CLUBS; k++) {
            uint32_t c = list_club(obj, k);
            if (rd(c)) clubs[n++] = c;
        }
    } else {
        /* The pool, from the weakest: the passed winners, the qualifiers (the last first), the byes of the list. */
        if (p->passed && i >= 2) n = winners_of(obj, L, i - 2, clubs);
        uint32_t q[MAX_CLUBS];
        int nq = qualifiers_of(obj, L, i - 1, q);
        if (nq < 0) return 0;
        const SeasonCupGroupSpec *g = &L->row->groups[L->ph[i - 1].spec];
        int winners = g->early && nq > g->groups ? g->groups : 0;       /* early: the byes before the group winners */
        for (int k = 0; g->low && k < p->list_new && n < MAX_CLUBS; k++) {      /* low: the weakest clubs */
            uint32_t c = list_club(obj, L->list_first[i] + k);
            if (rd(c)) clubs[n++] = c;
        }
        for (int k = nq - 1; k >= winners && n < MAX_CLUBS; k--) clubs[n++] = q[k];
        for (int k = 0; !g->low && k < p->list_new && n < MAX_CLUBS; k++) {
            uint32_t c = list_club(obj, L->list_first[i] + k);
            if (rd(c)) clubs[n++] = c;
        }
        for (int k = winners - 1; k >= 0 && n < MAX_CLUBS; k--) clubs[n++] = q[k];
    }
    int want = 0;
    for (int r = 0; r < p->rounds; r++) want += entry[p->word + r];
    if (p->bracket) want = p->clubs;
    if (n != want) {
        snprintf(what, sizeof what, "knockout of phase %d: %d clubs, the rounds take %d", i + 1, n, want);
        season_cup_engine_log(obj, what);
        return 0;
    }
    int shift = WEEK * late_weeks(P->ko[p->ko_first].draw);
    uint32_t t = block_table(L, P, i, entry, year, shift);
    uint32_t list = t ? season_cup_engine_malloc(4u * (uint32_t)n) : 0;
    uint32_t sz[1] = {0xb2};                            /* operator new(0xb2) as 0x63f9b3 */
    uint32_t st = list ? season_cup_engine_call(F_NEW, 0, 1, sz) : 0;
    if (rt_unwinding) return 0;
    if (!rd(st)) {
        season_cup_engine_free(list);
        season_cup_engine_free(t);
        season_cup_engine_log(obj, "a knockout: no memory");
        return 0;
    }
    for (int k = 0; k < n; k++) wr32(g_mem, list + 4u * (uint32_t)k, clubs[k]);
    int slot = L->slot[i];
    /* The arguments of create_knockout_stage (ItaCup 0x63f9fc..0x63fa10, GreCup 0x5e999b..0x5e99bf, ItaCCup
     * 0x63def9..0x63df1d): parent, clubs, list, rounds, record, round table, year, stage, 1, first id, 0x14, 0
     * (Cup::map_fixture_tree maps the list on +0x1c and +0x1e of each round), 0, 0, no pots. The stage is the slot
     * it plays in: its fixtures carry it (season_cup_engine.c, build_ko). The first id goes on by the rounds of the
     * knockouts before it, so no two rounds of the season share one. */
    uint32_t args[15] = {obj, (uint32_t)n, list, (uint32_t)p->rounds, rd32(g_mem, obj + COMP_RECORD), t, (uint32_t)year,
                         (uint32_t)slot, 1, (uint32_t)(P->first_id + p->ko_first), 0x14, 0, 0, 0, 0};
    season_cup_engine_call(F_CUP_STAGE, st, 15, args);
    if (rt_unwinding) return 0;
    season_cup_engine_free(list);
    season_cup_engine_free(t);
    if (rt_unwinding) return 0;
    wr32(g_mem, rd32(g_mem, obj + COMP_STAGES) + 4u * (uint32_t)slot, st);
    wr32(g_mem, obj + COMP_STAGE_NOW, (uint32_t)slot);
    char on[16], from[16];
    snprintf(what, sizeof what, "phase %d: a knockout of %d rounds, %d clubs, drawn on %s, first match %s%s", i + 1,
             p->rounds, n, day_text(today(), on, sizeof on), day_text(P->ko[p->ko_first].match + shift, from, sizeof from),
             shift ? ", the dates a week on or more" : "");
    season_cup_engine_log(obj, what);
    return 1;
}

static int build_phase(uint32_t obj, const Layout *L, int i)
{
    Plan *P = malloc(sizeof *P);
    if (!P) return 0;
    int ok = make_plan(obj, L, P);
    if (ok) ok = L->ph[i].kind == 'G' ? build_groups(obj, L, P, i) : build_knockout(obj, L, P, i, L->row->entry);
    else if (!rt_unwinding) season_cup_engine_log(obj, "the phases do not fit the class's dates");
    free(P);
    return ok && !rt_unwinding;
}

/* A phase that cannot be built ends the season after the phases played (+0x2c is the stages built, so the update
 * records the season when they are complete, Cup::update_for_date 0x51f8f5..0x51f909, League::update_for_date). */
static void phases_failed(uint32_t obj)
{
    int32_t now = (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW);
    wr32(g_mem, obj + COMP_STAGE_COUNT, (uint32_t)(now + 1 > 0 ? now + 1 : 0));
    season_cup_engine_log(obj, "a phase was not built: the season ends after the phases played");
}

int season_cup_phases_advance(uint32_t obj)
{
    Layout L;
    if (!owned(obj, &L)) return 0;
    int32_t now = (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW);
    int next = now < 0 ? (L.own ? 1 : 0) : phase_of_slot(&L, now) + 1;
    if (next < 0 || next >= L.n || (next == 0 && L.league)) return 1;   /* a League class builds phase 0 at its set-up */
    Cpu saved = cpu;
    int ok = build_phase(obj, &L, next);
    if (rt_unwinding) return 1;
    cpu = saved;
    if (!ok) phases_failed(obj);
    return 1;
}

/* ---- The season's set-up ---- */

/* The entries of a row for `have` clubs: the row's, or with fewer clubs a smaller first knockout. First its earlier
 * rounds give up clubs and its last round keeps its size (season_cup_engine_shrink, as season_cup_engine_fit); then
 * its last round takes fewer new clubs, so the group stage after it draws fewer clubs, as long as the groups can be
 * played (season_cup_phases). The phases after the first keep their new clubs, so the places of the list stay
 * (layout_of counts them back from its end). A row that starts with a group stage draws fewer clubs in its groups, as
 * long as they can be played (a league phase keeps its count; 0.7.4 slice 24). Writes entry[] and
 * returns the clubs of the list, or 0 when the row cannot be played with `have` clubs. */
static int fit_entry(const Layout *L, int have, int16_t *entry)
{
    const SeasonCupRow *row = L->row;
    int want = season_cup_engine_entrants(row);
    for (int w = 0; w < SEASON_CUP_ENGINE_MAX; w++) entry[w] = row->entry[w];
    if (have >= want) return want;
    if (L->ph[0].kind != 'K') {
        SeasonCupRow fewer = *row;
        SeasonCupPhase fp[SEASON_CUP_PHASE_MAX];
        fewer.entry[0] = (int16_t)(row->entry[0] - (want - have));
        if (fewer.entry[0] < 1 || season_cup_phases(&fewer, fp) != L->n) return 0;
        entry[0] = fewer.entry[0];
        return have;
    }
    int need = season_cup_engine_shrink(entry, L->ph[0].rounds, want - have), last = L->ph[0].word + L->ph[0].rounds - 1;
    SeasonCupRow fitted = *row;
    SeasonCupPhase ph[SEASON_CUP_PHASE_MAX];
    /* A group stage after it with pass=1 takes none of its winners: a smaller last round there would make the pool
     * after the groups hold more byes than the row's (layout_of reads the row's). */
    int passed = L->n > 1 && L->ph[1].kind == 'G' && row->groups[L->ph[1].spec].pass;
    while (need > 0 && entry[last] >= 2 && !passed) {
        for (int w = 0; w < SEASON_CUP_ENGINE_MAX; w++) fitted.entry[w] = entry[w];
        fitted.entry[last] = (int16_t)(entry[last] - 2);
        if (!season_cup_phases(&fitted, ph)) break;
        entry[last] = fitted.entry[last];
        need -= 2;
    }
    if (need > 0) return 0;
    for (int w = 0; w < SEASON_CUP_ENGINE_MAX; w++) fitted.entry[w] = entry[w];
    return season_cup_engine_entrants(&fitted);
}

/* The entrant list of the row: of the `have` clubs (the class's clubs and more of the nation) the strongest that the
 * fitted row takes, weakest first (cup: clubs[] is its field, the strongest first; 0 for a list with no field). Writes clubs[] and entry[]
 * and returns the count, or 0. */
static int entrants(const Layout *L, uint32_t *clubs, int have, int16_t *entry, uint32_t cup)
{
    int want = fit_entry(L, have, entry);
    if (!want) return 0;
    if (cup) {
        season_cup_engine_field_fit(cup, clubs, have, want);
        season_cup_engine_turn(clubs, want);
    } else {
        season_cup_engine_sort(clubs, have, 1);
        season_cup_engine_sort(clubs, want, 0);
    }
    if (L->ph[0].kind == 'G' && L->n > 1 && L->row->groups[0].low) {
        /* The byes are the weakest clubs: from the start of the list to their places, after the clubs of the groups. */
        uint32_t t[MAX_CLUBS];
        int byes = L->ph[1].list_new;
        for (int i = 0; i < want; i++) t[(i + want - byes) % want] = clubs[i];
        memcpy(clubs, t, sizeof clubs[0] * (size_t)want);
    }
    return want;
}

static void free_old_stages(uint32_t obj)
{
    uint32_t arr = rd32(g_mem, obj + COMP_STAGES);
    int32_t now = (int32_t)rd32(g_mem, obj + COMP_STAGE_NOW);
    for (int i = 0; rd(arr) && i <= now && i < CUP_ENGINE_STAGE_SLOTS && !rt_unwinding; i++) {
        uint32_t st = rd32(g_mem, arr + 4u * (uint32_t)i);
        if (rd(st)) {
            uint32_t a[1] = {1};
            season_cup_engine_call(rd32(g_mem, rd32(g_mem, st)), st, 1, a);     /* the scalar deleting destructor */
        }
        if (!rt_unwinding) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    }
    if (!rt_unwinding) wr32(g_mem, obj + COMP_STAGE_NOW, 0xffffffffu);
}

/* A stage array of CUP_ENGINE_STAGE_SLOTS slots (the old one goes, its first `keep` slots copied). */
static int big_array(uint32_t obj, int keep)
{
    uint32_t old = rd32(g_mem, obj + COMP_STAGES);
    uint32_t big = season_cup_engine_malloc(4u * CUP_ENGINE_STAGE_SLOTS);
    if (!big) return 0;
    if (rd(old)) {
        if (keep > 0) memcpy(g_mem + big, g_mem + old, 4u * (uint32_t)(keep < CUP_ENGINE_STAGE_SLOTS ? keep : CUP_ENGINE_STAGE_SLOTS));
        season_cup_engine_free(old);
        if (rt_unwinding) return 0;
    }
    wr32(g_mem, obj + COMP_STAGES, big);
    return 1;
}

static void log_setup(uint32_t obj, const Layout *L, const Plan *P, int clubs, int want)
{
    char what[400], day[16];
    snprintf(what, sizeof what, "%d phases, %d knockout rounds and %d groups, %d clubs (the row: %d)%s", L->n,
             season_cup_engine_ko_rounds(L->row), season_cup_engine_group_count(L->row), clubs, want,
             clubs == want ? "" : ", the first round smaller for want of clubs");
    season_cup_engine_log(obj, what);
    /* The plan: the first match of each knockout round and the match days of each group stage. */
    size_t at = (size_t)snprintf(what, sizeof what, "dates:");
    for (int i = 0; i < L->n && at + 40 < sizeof what; i++) {
        const SeasonCupPhase *p = &L->ph[i];
        if (p->kind == 'G') {
            at += (size_t)snprintf(what + at, sizeof what - at, " groups %s", day_text(P->day[p->word][0], day, sizeof day));
            at += (size_t)snprintf(what + at, sizeof what - at, " to %s;",
                                   day_text(P->day[p->word][p->days - 1], day, sizeof day));
        } else {
            for (int r = 0; r < p->rounds && at + 20 < sizeof what; r++)
                at += (size_t)snprintf(what + at, sizeof what - at, " %s",
                                       day_text(P->ko[p->ko_first + r].match, day, sizeof day));
            at += (size_t)snprintf(what + at, sizeof what - at, ";");
        }
    }
    season_cup_engine_log(obj, what);
}

int season_cup_phases_table(uint32_t cup, uint32_t count_ptr, const SeasonCupRow *row)
{
    Layout L;
    uint32_t tmpl = cpu.eax;
    int setup = count_ptr == cup + CUP_ROUND_COUNT, c = (int16_t)rd16(g_mem, count_ptr), year = (int16_t)rd16(g_mem, cup + COMP_YEAR);
    if (!layout_of(cup, row, -1, &L) || c < 1 || !rd(tmpl)) return 0;
    int want = season_cup_engine_entrants(row), n = 0;
    int16_t entry[SEASON_CUP_ENGINE_MAX];
    uint32_t clubs[MAX_CLUBS];
    if (setup) {
        int count = (int16_t)rd16(g_mem, cup + CUP_TEAMS);
        for (int k = 0; k < count && k < MAX_CLUBS; k++) {
            uint32_t club = list_club(cup, k);
            int dup = 0;
            for (int j = 0; j < n && !dup; j++) dup = clubs[j] == club;
            if (rd(club) && !dup) clubs[n++] = club;
        }
        int field = season_cup_engine_field(cup, clubs, n, want);
        n = field ? field : season_cup_engine_more(clubs, n, want);
        if (rt_unwinding) return 0;
        n = entrants(&L, clubs, n, entry, field > 0 ? cup : 0);
        if (!n) {
            season_cup_engine_log(cup, "not applied: too few clubs for the row, the class's rounds play");
            return 0;
        }
    } else {
        /* A read of the dates (Comp::build_match_date_list 0x48d500): the season's list is made. */
        n = (int16_t)rd16(g_mem, cup + CUP_TEAMS);
        if (!layout_of(cup, row, n, &L)) return 0;
        if (!fit_entry(&L, n, entry)) return 0;     /* the first rounds as the list holds them */
    }
    Plan *P = malloc(sizeof *P);
    if (!P) return 0;
    int ok = plan_on(tmpl, c, &L, year, P), rounds = L.own ? L.ph[0].rounds : 1;
    Plan *shown = NULL;
    uint32_t t = 0;
    if (ok && L.own) {
        t = block_table(&L, P, 0, entry, year, 0);
    } else if (ok) {
        /* A row that starts with a group stage: one round of the class's first, on the list's first two clubs, that
         * never plays (+0xb1 is set). */
        t = season_cup_engine_malloc(ROUND_SIZE);
        if (t) {
            memcpy(g_mem + t, g_mem + tmpl, ROUND_SIZE);
            wr16(g_mem, t + 0x18, 2);
            wr16(g_mem, t + 0x1a, 1);
            wr16(g_mem, t + 0x1c, 2);
            wr16(g_mem, t + 0x1e, 0);
        }
    }
    if (rt_unwinding || !t) {
        free(P);
        if (!rt_unwinding && setup) season_cup_engine_log(cup, "not applied: the phases do not fit the class's dates");
        return 0;
    }
    shown = P;
    if (setup) {
        /* The list of the row, in order (6 bytes a club, as TurCup::collect_entrants 0x8fcb90 writes it). */
        uint32_t list = season_cup_engine_malloc(6u * (uint32_t)n);
        if (!list) {
            free(shown);
            season_cup_engine_free(t);
            return 0;
        }
        for (int k = 0; k < n; k++) {
            wr32(g_mem, list + 6u * (uint32_t)k, clubs[k]);
            g_mem[list + 6u * (uint32_t)k + 4] = 1;
        }
        season_cup_engine_free(rd32(g_mem, cup + CUP_TEAM_LIST));
        if (rt_unwinding) {
            free(shown);
            return 0;
        }
        wr32(g_mem, cup + CUP_TEAM_LIST, list);
        wr16(g_mem, cup + CUP_TEAMS, (uint16_t)n);
        if ((int32_t)rd32(g_mem, cup + COMP_STAGE_NOW) >= 0) free_old_stages(cup);
        if (rt_unwinding || !big_array(cup, 0)) {
            free(shown);
            if (!rt_unwinding) season_cup_engine_free(t);
            return 0;
        }
        Layout now;
        layout_of(cup, row, n, &now);
        wr32(g_mem, cup + COMP_STAGE_COUNT, (uint32_t)now.stages);
        wr32(g_mem, cup + COMP_STAGE_NOW, 0xffffffffu);
        if (!now.own) g_mem[cup + CUP_BASE_DONE] = 1;
        season_shape_cup(cup, year, season_cup_engine_ko_rounds(row), season_cup_engine_group_count(row));
        log_setup(cup, &now, shown, n, want);
    }
    free(shown);
    season_cup_engine_free(tmpl);
    if (rt_unwinding) return 0;
    cpu.eax = t;
    wr16(g_mem, count_ptr, (uint16_t)rounds);
    return 1;
}

void season_cup_phases_mapped(uint32_t cup)
{
    Layout L;
    if (!owned(cup, &L) || !L.own) return;
    /* The places after the own table's (the clubs of the later phases) count as done, so the own rounds end (as
     * season_cup_groups.c, mark_later_slots: process_fixture 0x51a150 counts the base rounds done when no club has 0,
     * 0x51b3c8). */
    uint32_t list = rd32(g_mem, cup + CUP_TEAM_LIST);
    int count = (int16_t)rd16(g_mem, cup + CUP_TEAMS);
    for (int k = L.list_first[1]; rd(list) && k < count && k < MAX_CLUBS; k++) g_mem[list + 6u * (uint32_t)k + 5] = 0xff;
}

/* Before Cup::load_from_disk of a Cup class (its constructor makes no stage array): an array for a season of phases,
 * the season of the object or the one before (a load from January to June). */
void season_cup_phases_load(uint32_t cup)
{
    if (!season_cup_engine_on() || !rd(cup) || rd(rd32(g_mem, cup + COMP_STAGES))) return;
    int year = (int16_t)rd16(g_mem, cup + COMP_YEAR);
    const SeasonCupRow *a = season_cup_engine_lookup(season_change_file(cup), season_rule_year(year));
    const SeasonCupRow *b = season_cup_engine_lookup(season_change_file(cup), season_rule_year(year - 1));
    if (!season_cup_engine_groups_row(a) && !season_cup_engine_groups_row(b)) return;
    Cpu saved = cpu;
    big_array(cup, 0);
    if (!rt_unwinding) cpu = saved;
}

void season_cup_phases_end(uint32_t cup)
{
    if (!season_cup_engine_on() || !rd(cup) || (int32_t)rd32(g_mem, cup + COMP_STAGE_COUNT) <= 0) return;
    const char *file = season_change_file(cup);
    int any = 0;
    for (int i = 0; i < season_cup_row_count && !any; i++)
        any = !strcmp(season_cup_rows[i].file, file) && season_cup_engine_groups_row(&season_cup_rows[i]);
    /* A cup whose table has no phases, or a season of the group formats of slice 21c (season_cup_groups.c sets it). */
    if (!any || season_cup_groups(file, season_rule_year((int16_t)rd16(g_mem, cup + COMP_YEAR)))) return;
    Cpu saved = cpu;
    if ((int32_t)rd32(g_mem, cup + COMP_STAGE_NOW) >= 0) free_old_stages(cup);
    if (rt_unwinding) return;
    wr32(g_mem, cup + COMP_STAGE_COUNT, 0);
    wr32(g_mem, cup + COMP_STAGE_NOW, 0xffffffffu);
    cpu = saved;
    season_cup_engine_log(cup, "no phases this season: the stages of the last season go");
}

/* ---- A League class ---- */

int season_cup_phases_league_start(uint32_t self, const SeasonLeagueCup *k)
{
    const SeasonCupRow *row = season_cup_engine_row_of(self);
    Layout L;
    if (!layout_of(self, row, -1, &L)) return 0;
    int want = season_cup_engine_entrants(row), n = 0;
    uint32_t clubs[MAX_CLUBS];
    int16_t entry[SEASON_CUP_ENGINE_MAX];
    uint32_t list = rd32(g_mem, self + LEAGUE_LIST);
    int count = (int32_t)rd32(g_mem, self + LEAGUE_LIST_COUNT);
    for (int i = 0; rd(list) && i < count && i < MAX_CLUBS; i++) {
        uint32_t club = rd32(g_mem, list + 4u * (uint32_t)i);
        int dup = 0;
        for (int j = 0; j < n && !dup; j++) dup = clubs[j] == club;
        if (rd(club) && !dup) clubs[n++] = club;
    }
    int field = season_cup_engine_field(self, clubs, n, want);
    n = field ? field : season_cup_engine_more(clubs, n, want);
    if (rt_unwinding) return 0;
    n = entrants(&L, clubs, n, entry, field > 0 ? self : 0);
    if (!n) {
        season_cup_engine_log(self, "not applied: too few clubs for the row, the class's groups play");
        return 0;
    }
    Plan *P = malloc(sizeof *P);
    if (!P) return 0;
    int ok = make_plan(self, &L, P);
    if (rt_unwinding || !ok) {
        free(P);
        if (!rt_unwinding)
            season_cup_engine_log(self, "not applied: the phases do not fit the class's dates, the class's groups play");
        return 0;
    }
    /* The list of the row, in order, in the class's list (+0xee, +0xf2): its save writes it. */
    uint32_t mine = season_cup_engine_malloc(4u * (uint32_t)n), table = season_cup_engine_malloc(k->table_size);
    if (!mine || !table) {
        free(P);
        season_cup_engine_free(mine);
        season_cup_engine_free(table);
        return 0;
    }
    for (int i = 0; i < n; i++) wr32(g_mem, mine + 4u * (uint32_t)i, clubs[i]);
    season_cup_engine_free(list);
    if (rt_unwinding || !big_array(self, 0)) {
        free(P);
        return rt_unwinding;
    }
    wr32(g_mem, self + LEAGUE_LIST, mine);
    wr32(g_mem, self + LEAGUE_LIST_COUNT, (uint32_t)n);
    /* The object's own group: no club, an empty table (as the class's first group's malloc). */
    wr16(g_mem, self + LEAGUE_CLUBS, 0);
    wr32(g_mem, self + LEAGUE_TABLE, table);
    Layout now;
    layout_of(self, row, n, &now);
    wr32(g_mem, self + COMP_STAGE_COUNT, (uint32_t)now.stages);
    wr32(g_mem, self + COMP_STAGE_NOW, 0xffffffffu);
    ok = now.ph[0].kind == 'G' ? build_groups(self, &now, P, 0) : build_knockout(self, &now, P, 0, entry);
    if (ok && !rt_unwinding) log_setup(self, &now, P, n, want);
    free(P);
    if (rt_unwinding) return 1;
    if (!ok) {
        /* The first phase failed: no stage. The season ends at once (+0x2c 1 and an empty stage would not play). */
        wr32(g_mem, self + COMP_STAGE_COUNT, 0);
        season_cup_engine_log(self, "the first phase was not built: no cup this season");
        return 1;
    }
    season_shape_cup(self, (int16_t)rd16(g_mem, self + COMP_YEAR), season_cup_engine_ko_rounds(row),
                     season_cup_engine_group_count(row));
    return 1;
}

void season_cup_phases_after_load(uint32_t self)
{
    Layout L;
    if (!owned(self, &L)) return;
    if (!big_array(self, L.stages)) return;
}
