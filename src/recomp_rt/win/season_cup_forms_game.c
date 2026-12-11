/* The new league and regional cups in the game (season_cup_forms.h, 0.7.4 slice 26, L9). A cup is a new competition of
 * season_new_cups.c (an object of the class ItaSuper, a Cup of the original). Its own round table is one round that never
 * plays (+0xb1 is set), and every step of its form is one or more stage objects, as the group seasons of the 0.6.0 cups
 * (season_cup_groups.c has the evidence of the stage loop of Cup::update_for_date 0x51f890): a round is a Cup_Stage
 * (0x522e00) of one round whose clubs pair as its list gives them (flag 0x200, map_fixture_tree 0x519279), a group a
 * League_Stage (0x68b100). A step whose clubs do not all meet plays one League_Stage with the fixed match list at +0xea
 * (season_uefa_league.c). A save keeps +0x2c, +0x30, the stages and the club list (Cup::save_cup_to_disk 0x5210f0).
 *
 * The club list (+0xa7, 6 bytes a club) holds the new clubs of every step, in the order of the form. Its byte +4 holds
 * the step of the club (low 5 bits, from 1) and its group in a step of one table (high 3 bits, from 1), so a load finds
 * both. The wrap of the picker (season_super_cups.c) makes the list when the edition starts.
 *
 * An edition starts on its own day (season_cup_forms_day), 25 days before its first match, and not on the update day
 * of the cup's entry: the calendar-year cups of a July entry would miss every edition. So the cup's slot of
 * start_new_season (vtable +8) does nothing on the entry's day (season_cup_forms_slots). With changing rules off every
 * edition takes the form of the start season, at its dates of the new year. A game that starts (in July) after the first
 * rounds of an edition plays its late form, when the row has one (the Australia Cup, whose rounds start in February).
 *
 * L33: the sources F, S and N take the real clubs of the edition by name, and a missing place takes a club of the same
 * nation, from the divisions nearest to the entry level (season_cup_forms.h). The places that the game itself decides (a
 * division's table, the state champions after the first edition) are the game's. */
#include "win.h"
#include "season_english.h"
#include "season.h"
#include "season_bra_states.h"
#include "season_change.h"
#include "season_comps.h"
#include "season_cup_engine.h"
#include "season_cup_forms.h"
#include "season_cup_forms_game.h"
#include "season_cups.h"
#include "season_shape.h"
#include "season_uefa_league.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define GAME_DATE 0xae2c90u             /* s16 day of the year (0 = 1 January), s16 year */
#define CUP_RECORD 0x4u
#define CUP_STAGES 0xcu
#define CUP_STAGE_COUNT 0x2cu
#define CUP_STAGE_NOW 0x30u
#define CUP_TEAMS 0x3eu
#define CUP_YEAR 0x40u
#define CUP_TEAM_LIST 0xa7u
#define CUP_BASE_DONE 0xb1u
#define ROUND_SIZE 0x68u
#define DAY_SIZE 0x41u
#define CLUB_NATION 0x53u
#define CLUB_DIVISION 0x57u
#define CLUB_LAST_DIVISION 0x5bu
#define CLUB_LAST_PLACE 0x5fu
#define CLUBS 0xae23b4u
#define CLUB_SIZE 0x245u
#define CLUB_COUNT 0xae235cu
#define CLUB_COUNT_LESS 0xae2350u
#define COMP_RECORDS 0xae23d0u
#define COMP_RECORD_COUNT 0xae2378u
#define RECORD_SIZE 0x6bu
#define CUP_TIES 0xadu
#define TIE_SIZE 0x35u
#define JULY_1 181                      /* a season game starts in July */
#define START_LEAD 25                   /* the days from the start of an edition to its first match */
#define DRAW_LEAD 8                     /* the days from the draw of a step to its first match */

#define F_LEAGUE_ROW 0x006826d0u
#define F_RANDOM 0x0090cfc0u
#define F_NEW 0x00944cf1u
#define F_DELETE 0x00944c94u
#define F_LEAGUE_STAGE 0x0068b100u
#define F_GROUP_NEWS 0x00684230u
#define F_CUP_STAGE 0x00522e00u
#define F_SET_UP_ROUND 0x0051c800u
#define F_DRAW_DATE 0x00521e60u
#define F_MATCH_DATE 0x00521eb0u
#define F_GROUP_DATE 0x0068a160u
#define F_GROUP_SLOT 0x0068a1c0u
#define F_PLACED 0x004afd80u            /* comp_util_get_latest_placed_club, cdecl (record, place) */
#define F_START_SEASON 0x0065fc90u      /* ItaSuper::start_new_season */

#define rd(p) season_cup_engine_readable(p)
#define call season_cup_engine_call

static int season_game(void)
{
    const char *v = getenv("RECOMP_CUPS");
    return !(v && !strcmp(v, "off")) && season_comps_on();
}

static int year_of(uint32_t cup) { return (int16_t)rd16(g_mem, cup + CUP_YEAR); }

/* The edition whose form an object of year y plays. */
static int form_edition(const char *file, int y)
{
    return season_changing_rules() ? y : season_new_cup_row_edition(file, season_start_year());
}

static long day_number(int year, int day0)
{
    CupFormDay d = {1, 0, 0};
    return season_cup_form_abs(&d, year) + day0;
}

/* The form of the edition of a year: the late one when the game started after its first rounds. The start date does not
 * change, so a load finds the same form. */
static const CupForm *form_for(const char *file, int year)
{
    int edition = form_edition(file, year), start = season_start_year();
    const CupFormRow *r = season_cup_form_row(file, edition);
    const CupForm *f = season_cup_form(file, edition);
    if (!f || !r->late || year > start) return f;
    return season_cup_form_abs(&f->step[0].day[0], year) < day_number(start, JULY_1) ? season_cup_form_at(file, edition, 1) : f;
}

static const CupForm *form_of(uint32_t cup)
{
    if (!season_game() || !rd(cup)) return NULL;
    const char *file = season_change_file(cup);
    if (!file || !season_cup_form_is(file)) return NULL;
    return form_for(file, year_of(cup));
}

static long today(void) { return day_number((int16_t)rd16(g_mem, GAME_DATE + 2), (int16_t)rd16(g_mem, GAME_DATE)); }

long season_cup_forms_first_match(const char *file, int edition)
{
    const CupForm *f = form_for(file, edition);
    return f ? season_cup_form_abs(&f->step[0].day[0], edition) : -1;
}

long season_cup_forms_today(void) { return today(); }
long season_cup_forms_day_of(int year, int day0) { return day_number(year, day0); }

static int random_below(int n)
{
    if (n <= 1) return 0;
    uint32_t a[1] = {(uint32_t)n};
    int k = (int)call(F_RANDOM, 0, 1, a);
    return k < 0 || k >= n ? 0 : k;
}

static const char *club_name(uint32_t club) { return rd(club) ? season_english_field(club, 4) : "-"; }

static uint32_t stage_at(uint32_t cup, int slot)
{
    uint32_t arr = rd32(g_mem, cup + CUP_STAGES);
    return rd(arr) ? rd32(g_mem, arr + 4u * (uint32_t)slot) : 0;
}

/* ---- The club list ---- */

static int list_fresh(uint32_t cup, int *fresh)
{
    uint32_t list = rd32(g_mem, cup + CUP_TEAM_LIST);
    int n = (int16_t)rd16(g_mem, cup + CUP_TEAMS);
    for (int i = 0; i < CUP_FORM_STEPS; i++) fresh[i] = 0;
    for (int i = 0; rd(list) && i < n && i < CUP_FORM_CLUBS; i++) {
        int s = (g_mem[list + 6u * (uint32_t)i + 4] & 31) - 1;
        if (s >= 0 && s < CUP_FORM_STEPS) fresh[s]++;
    }
    return rd(list) ? n : 0;
}

static const CupFormPlan *plan_of(uint32_t cup, const CupForm *f)
{
    static CupFormPlan plan;                /* of the cup of the call that runs (every entry makes it again) */
    int fresh[CUP_FORM_STEPS];
    list_fresh(cup, fresh);
    season_cup_form_plan(f, fresh, &plan);
    return &plan;
}

static int owned(uint32_t cup, const CupForm **f, const CupFormPlan **skip)
{
    *f = form_of(cup);
    if (!*f || (int32_t)rd32(g_mem, cup + CUP_STAGE_COUNT) <= 0) return 0;
    *skip = plan_of(cup, *f);
    return 1;
}

int season_cup_forms_owns(uint32_t cup)
{
    const CupForm *f;
    const CupFormPlan *skip;
    return owned(cup, &f, &skip);
}

/* ---- The clubs of the sources of new clubs ---- */

typedef struct {
    const char *prefix;                     /* of the file */
    const char *division[3][4];             /* the records of the divisions 1 to 3 */
} NationCups;

/* The records of the data (club_comp.dat). Argentina's second tier is the two zones of the 2001 data or one division,
 * Finland's is two groups or one. */
static const NationCups nations[] = {
    {"new_arg_", {{"Argentine Premier Division"},
                  {"Argentine Second Division", "Argentine Metropolitan Zone", "Argentine Interior Zone"},
                  {"Argentine Third Division"}}},
    {"new_aus_", {{"Australian National Soccer League"}, {NULL}, {NULL}}},
    {"new_bra_", {{"Brazilian National First Division"}, {"Brazilian National Second Division"},
                  {"Brazilian National Third Division"}}},
    {"new_por_", {{"Portuguese Premier League"}, {"Portuguese Second League"}, {"Portuguese Second Division B"}}},
    {"new_fin_", {{"Finnish Premier Division"},
                  {"Finnish First Division", "Finnish First Division North", "Finnish First Division South"}, {NULL}}},
};

static const NationCups *nation_of(const char *file)
{
    for (size_t i = 0; i < sizeof nations / sizeof nations[0]; i++)
        if (!strncmp(file, nations[i].prefix, strlen(nations[i].prefix))) return &nations[i];
    return NULL;
}

typedef struct {
    uint32_t club[CUP_FORM_CLUBS];
    uint8_t step[CUP_FORM_CLUBS];           /* from 1 */
    int16_t got[CUP_FORM_STEPS][CUP_FORM_SRC];      /* the real clubs of a source F or N */
    int n;
} Picks;

static int picked(const Picks *p, uint32_t club)
{
    for (int i = 0; i < p->n; i++)
        if (p->club[i] == club) return 1;
    return 0;
}

static int take(Picks *p, uint32_t club, int step)
{
    if (!rd(club) || p->n >= CUP_FORM_CLUBS || picked(p, club)) return 0;
    p->club[p->n] = club;
    p->step[p->n++] = (uint8_t)(step + 1);
    return 1;
}

/* A second team of a club, by its name ("Benfica B"): these cups have none. */
static int second_team(uint32_t club)
{
    const char *s = club_name(club);
    size_t n = strlen(s);
    static const char *const ends[] = {" B", " II", " C", " Reserves", " U23", " U21", " U-23", "/2"};
    for (size_t i = 0; i < sizeof ends / sizeof ends[0]; i++) {
        size_t m = strlen(ends[i]);
        if (n > m && !strcmp(s + n - m, ends[i])) return 1;
    }
    return 0;
}

static int club_total(uint32_t *base)
{
    *base = rd32(g_mem, CLUBS);
    int n = (int32_t)rd32(g_mem, CLUB_COUNT) - 2 * (int32_t)rd32(g_mem, CLUB_COUNT_LESS);
    return rd(*base) && n > 0 && n < 200000 ? n : 0;
}

/* The clubs of division d (1 to 3) of the nation, best first: by their place in it in the last season, then the
 * clubs new to it by strength. No second teams. */
static int division(const NationCups *k, int d, uint32_t *out, int max)
{
    uint32_t base;
    int total = club_total(&base), n = 0, rank[96];
    for (int r = 0; r < 4 && k->division[d - 1][r]; r++) {
        uint32_t rec = season_comps_record(k->division[d - 1][r]);
        if (!rec) continue;
        for (int i = 0; i < total && n < max && n < 96; i++) {
            uint32_t c = base + CLUB_SIZE * (uint32_t)i;
            if (rd32(g_mem, c + CLUB_DIVISION) != rec || second_team(c)) continue;
            int place = (int8_t)g_mem[c + CLUB_LAST_PLACE];
            int rk = rd32(g_mem, c + CLUB_LAST_DIVISION) == rec && place > 0 ? place : 100;
            int at = n++;
            while (at > 0 && (rank[at - 1] > rk ||
                              (rank[at - 1] == rk && season_cup_engine_strength(out[at - 1], c) < 0)))
                out[at] = out[at - 1], rank[at] = rank[at - 1], at--;
            out[at] = c, rank[at] = rk;
        }
    }
    return n;
}

static int nation_id(uint32_t club)
{
    uint32_t n = rd32(g_mem, club + CLUB_NATION);
    return rd(n) ? (int32_t)rd32(g_mem, n) : -1;
}

static int cup_nation(const NationCups *k)
{
    uint32_t base;
    int total = club_total(&base);
    for (int r = 0; r < 4 && k->division[0][r]; r++) {
        uint32_t rec = season_comps_record(k->division[0][r]);
        for (int i = 0; rec && i < total; i++)
            if (rd32(g_mem, base + CLUB_SIZE * (uint32_t)i + CLUB_DIVISION) == rec)
                return nation_id(base + CLUB_SIZE * (uint32_t)i);
    }
    return -1;
}

/* The clubs of division d by a rule of a source: U and R those whose last division is the one below or above, by their
 * place there; T the table of the division's object now (one object, get_table_row 0x6826d0). */
static int division_by(const NationCups *k, const CupFormSrc *s, uint32_t *out, int max)
{
    if (s->kind == 'D') return division(k, s->step, out, max);
    int n = 0;
    if (s->kind == 'O') {
        n = division(k, s->step, out, max);
        int nation = cup_nation(k), m = 0;
        for (int i = 0; i < n; i++)
            if (nation_id(out[i]) == nation) out[m++] = out[i];
        return m;
    }
    if (s->kind == 'T') {
        uint32_t objects = rd32(g_mem, 0xadadfcu);
        for (int r = 0; r < 4 && k->division[s->step - 1][r] && !n; r++) {
            uint32_t rec = season_comps_record(k->division[s->step - 1][r]);
            uint32_t league = rec && rd(objects) ? rd32(g_mem, objects + 4u * rd32(g_mem, rec)) : 0;
            int clubs = rd(league) ? (int16_t)rd16(g_mem, league + CUP_TEAMS) : 0;
            for (int i = 0; i < clubs && i < 40 && n < max; i++) {
                uint32_t a[1] = {(uint32_t)i}, row = call(F_LEAGUE_ROW, league, 1, a);
                uint32_t club = rt_unwinding || !rd(row) ? 0 : rd32(g_mem, row);
                if (rd(club) && !second_team(club)) out[n++] = club;
            }
        }
        return n;
    }
    uint32_t all[96];
    int total = division(k, s->step, all, 96), from = s->step + (s->kind == 'U' ? 1 : -1);
    for (int r = 0; from >= 1 && from <= 3 && r < 4 && k->division[from - 1][r]; r++) {
        uint32_t rec = season_comps_record(k->division[from - 1][r]);
        for (int i = 0; rec && i < total && n < max; i++) {
            if (rd32(g_mem, all[i] + CLUB_LAST_DIVISION) != rec) continue;
            int at = n++, place = (int8_t)g_mem[all[i] + CLUB_LAST_PLACE];
            while (at > 0 && (int8_t)g_mem[out[at - 1] + CLUB_LAST_PLACE] > place) out[at] = out[at - 1], at--;
            out[at] = all[i];
        }
    }
    return n;
}

/* The group of a club by its name in the real clubs (a state or a federation), or "". */
static const char *real_group(const char *file, uint32_t club)
{
    int i = season_cup_form_club(season_cup_form_nation(file), club_name(club));
    return i < 0 ? "" : season_cup_form_clubs[i].group;
}

static int in_states(const CupFormSrc *s, uint32_t club)
{
    char code[3];
    if (!s->state_count) return 1;
    if (!season_bra_states_club(club, code)) snprintf(code, sizeof code, "%.2s", real_group("new_bra_", club));
    for (int i = 0; i < s->state_count; i++)
        if (!strcmp(code, s->states[i])) return 1;
    return 0;
}

/* The level of a club in its nation: 1 to 3 the divisions, 4 the others. The records of the divisions once for a pass
 * over the clubs. */
typedef struct { uint32_t rec[3][4]; } Levels;

static Levels levels_of(const NationCups *k)
{
    Levels l;
    memset(&l, 0, sizeof l);
    for (int d = 0; d < 3; d++)
        for (int r = 0; r < 4 && k->division[d][r]; r++) l.rec[d][r] = season_comps_record(k->division[d][r]);
    return l;
}

static int nation_level(const Levels *l, uint32_t club)
{
    uint32_t div = rd32(g_mem, club + CLUB_DIVISION);
    for (int d = 0; d < 3; d++)
        for (int r = 0; r < 4; r++)
            if (rd(div) && l->rec[d][r] == div) return d + 1;
    return 4;
}

/* The real clubs of an edition in this game: each of the nation's clubs whose long name is one of a club of the tables. */
#define REAL_MAX 1024
typedef struct {
    const char *file;
    int edition, nation;
    uint32_t club[REAL_MAX];                /* by the index of season_cup_form_clubs */
} Real;

static const Real *real_of(const char *file, int edition, int nation)
{
    static Real real;
    uint32_t base;
    int total = club_total(&base);
    char n = season_cup_form_nation(file);
    memset(&real, 0, sizeof real);
    real.file = file, real.edition = edition, real.nation = nation;
    for (int i = 0; n && i < total; i++) {
        uint32_t c = base + CLUB_SIZE * (uint32_t)i;
        if (nation_id(c) != nation || second_team(c)) continue;
        int x = season_cup_form_club(n, club_name(c));
        if (x >= 0 && x < REAL_MAX && !real.club[x]) real.club[x] = c;
    }
    return &real;
}

/* 1 for a club that the edition names (under any label). */
static int reserved(const Real *real, uint32_t club)
{
    int x = real->file ? season_cup_form_club(season_cup_form_nation(real->file), club_name(club)) : -1;
    return x >= 0 && season_cup_form_names(real->file, real->edition, 0, x);
}

/* The club of the nation (of the source's states) that is not picked and fits best: with a level (F) the nearest one to
 * it, a lower division before a higher one at the same distance, then the strongest. Clubs that the edition names wait
 * for their own places, unless all = 1. 0 with none. */
static uint32_t best_free(const NationCups *k, const Picks *p, const Real *real, const CupFormSrc *s, int all)
{
    uint32_t base, best = 0;
    int total = club_total(&base), far = 0;
    Levels levels = levels_of(k);
    for (int i = 0; i < total; i++) {
        uint32_t c = base + CLUB_SIZE * (uint32_t)i;
        if (nation_id(c) != real->nation) continue;
        int away = 0;
        if (s->kind == 'F' && s->level) {
            int l = nation_level(&levels, c);
            if (l == 1) continue;           /* a first division club enters by its own places only (T1.1-10 can leave one out) */
            away = l >= s->level ? 2 * (l - s->level) : 2 * (s->level - l) + 1;
        }
        if (best && (away > far || (away == far && season_cup_engine_strength(c, best) <= 0))) continue;
        if (second_team(c) || picked(p, c) || !in_states(s, c) || (!all && reserved(real, c))) continue;
        best = c, far = away;
    }
    return best;
}

static uint32_t fill_club(const NationCups *k, const Picks *p, const Real *real, const CupFormSrc *s)
{
    uint32_t c = best_free(k, p, real, s, 0);
    return c ? c : best_free(k, p, real, s, 1);
}

/* Takes the real clubs of a source: in the order of the page, for N the strongest first (the CBF ranking, whose places
 * these are, is not in the game). */
static int take_real(const NationCups *k, Picks *p, const Real *real, const CupFormSrc *s, int step, int got)
{
    Levels levels = levels_of(k);
    int names[CUP_FORM_CLUBS];
    uint32_t list[CUP_FORM_CLUBS];
    int n = season_cup_form_named(real->file, real->edition, s->label, names, CUP_FORM_CLUBS), m = 0;
    for (int i = 0; i < n; i++) {
        uint32_t c = names[i] < REAL_MAX ? real->club[names[i]] : 0;
        const char *group = season_cup_form_clubs[names[i]].group;
        int in = !s->state_count;
        for (int x = 0; x < s->state_count && !in; x++) in = !strcmp(group, s->states[x]);
        if (!c || !in || picked(p, c) || (s->kind == 'F' && nation_level(&levels, c) == 1)) continue;
        int at = m++;
        while (s->kind == 'N' && at > 0 && season_cup_engine_strength(list[at - 1], c) < 0) list[at] = list[at - 1], at--;
        list[at] = c;
    }
    for (int i = 0; i < m && got < s->count; i++) got += take(p, list[i], step);
    return got;
}

static uint32_t placed(uint32_t rec, int place)
{
    if (!rd(rec)) return 0;
    uint32_t a[2] = {rec, (uint32_t)place};
    uint32_t club = call(F_PLACED, 0, 2, a);
    return rt_unwinding || !rd(club) ? 0 : club;
}

/* The champion (place 0) or runner-up (1) of the state championship of a state in its last edition: the record named
 * "... State Championship" (the 15 of the data and the 12 of season_bra_states.c) whose latest club is of the state. */
static uint32_t state_place(const CupFormSrc *s, int place)
{
    uint32_t base = rd32(g_mem, COMP_RECORDS);
    int n = (int32_t)rd32(g_mem, COMP_RECORD_COUNT);
    for (int i = 0; rd(base) && i < n && i < 100000; i++) {
        uint32_t rec = base + RECORD_SIZE * (uint32_t)i;
        const char *name = season_change_data_name(rec);
        if (!name || !strstr(name, "State Championship")) continue;
        uint32_t club = placed(rec, place);
        if (rt_unwinding) return 0;
        if (club && in_states(s, club)) return club;
    }
    return 0;
}

static const SeasonCompDef *def_of(const char *file)
{
    for (int i = 0; i < season_comp_def_count; i++)
        if (season_comp_defs[i] && !strcmp(season_comp_defs[i]->file, file)) return season_comp_defs[i];
    return NULL;
}

/* The new clubs of every step, in the order of the form. The steps from the last to the first, so the places that the
 * form gives by name (the best clubs, which enter last) go first; within a step the sources in their order. `year` is
 * the year of the edition: the state championships decide the places of an edition after the first of a game (the
 * edition of the year after the start comes before them). */
static int pick(const char *file, int year, const CupForm *f, uint32_t rec, Picks *p)
{
    const NationCups *k = nation_of(file);
    p->n = 0;
    if (!k) return 0;
    int nation = cup_nation(k);
    if (nation < 0) return 0;
    const Real *real = real_of(file, form_edition(file, year), nation);
    int earned = year > season_start_year() + 1;
    /* The places that the form gives (D with places, S, H) of all steps, then whole divisions, then the real clubs of N
     * and F, then the fills of N and F. */
    for (int pass = 0; pass < 4; pass++)
        for (int i = f->steps - 1; i >= 0; i--)
            for (int x = 0; x < f->step[i].srcs && !rt_unwinding; x++) {
                const CupFormSrc *s = &f->step[i].src[x];
                int when = strchr("SHUTR", s->kind) || (strchr("DO", s->kind) && s->from) ? 0 : strchr("DO", s->kind) ? 1 : 2;
                if (!season_cup_form_fresh(s) || (when != pass && !(when == 2 && pass == 3))) continue;
                uint32_t d[96];
                int n = 0, got = 0;
                switch (s->kind) {
                case 'D':
                case 'O':
                case 'U':
                case 'R':
                case 'T':
                    n = division_by(k, s, d, 96);
                    for (int c = 0; c < n; c++)
                        if (!s->from || (c + 1 >= s->from && c + 1 <= s->to)) take(p, d[c], i);
                    break;
                case 'S':
                    if (!earned) got = take_real(k, p, real, s, i, got);
                    for (int place = 0; place < 2 && got < s->count; place++) got += take(p, state_place(s, place), i);
                    if (earned) got = take_real(k, p, real, s, i, got);
                    for (uint32_t c; got < s->count && !rt_unwinding && (c = fill_club(k, p, real, s)) != 0;)
                        got += take(p, c, i);
                    p->got[i][x] = (int16_t)got;
                    break;
                case 'H':
                    take(p, placed(rec, 0), i);
                    break;
                default:
                    if (pass == 2) {
                        p->got[i][x] = (int16_t)take_real(k, p, real, s, i, 0);
                        break;
                    }
                    got = p->got[i][x];
                    for (uint32_t c; got < s->count && (c = fill_club(k, p, real, s)) != 0;) got += take(p, c, i);
                }
            }
    /* A state with fewer clubs in the game than its places (F326: the Piauí of a database of 2016 holds one club, and
     * the Copa do Nordeste of 2026 gives it two): its other places go to the best free clubs of the step's region, the
     * states of all its places, after every source has taken its own clubs. Without them the edition could never
     * start, and the cup held its last edition for good. */
    for (int i = f->steps - 1; i >= 0 && !rt_unwinding; i--) {
        CupFormSrc wide;
        if (!season_cup_form_region(&f->step[i], &wide)) continue;
        for (int x = 0; x < f->step[i].srcs && !rt_unwinding; x++) {
            const CupFormSrc *s = &f->step[i].src[x];
            if (s->kind != 'S' || !season_cup_form_fresh(s)) continue;
            for (uint32_t c; p->got[i][x] < s->count && !rt_unwinding && (c = fill_club(k, p, real, &wide)) != 0;)
                p->got[i][x] = (int16_t)(p->got[i][x] + take(p, c, i));
        }
    }
    return rt_unwinding ? 0 : p->n;
}

/* 1 when the picks can play the form: each group stage gets its clubs (a step of one table all of them, its matches
 * are planned for them; groups at least half and two a group). */
static int can_play(const CupForm *f, const Picks *p)
{
    int fresh[CUP_FORM_STEPS] = {0};
    for (int c = 0; c < p->n; c++) fresh[p->step[c] - 1]++;
    return season_cup_form_can_play(f, fresh, p->n);
}

int season_cup_forms_ready(const char *file, int edition, uint32_t rec)
{
    const CupForm *f = form_for(file, edition);
    static Picks p;
    if (!f) return 0;
    pick(file, edition, f, rec, &p);
    return !rt_unwinding && can_play(f, &p);
}

/* F391: the clubs of a state (uf, any case) that the edition would take, in the order of pick (the places that the form
 * gives first: a state source takes the champion and the runner-up of the state's last edition, or the real clubs in
 * the first edition of a game). The same pick as season_cup_forms_teams; it only reads. 0 for a cup with no form. */
int season_cup_forms_state_clubs(const char *file, int edition, const char *uf, uint32_t *out, int max)
{
    const CupForm *f = form_for(file, edition);
    static Picks p;
    if (!f || !uf) return 0;
    pick(file, edition, f, 0, &p);
    int n = 0;
    for (int i = 0; i < p.n && n < max && !rt_unwinding; i++) {
        char code[3];
        if (season_bra_states_club(p.club[i], code) && !strcasecmp(code, uf)) out[n++] = p.club[i];
    }
    return rt_unwinding ? 0 : n;
}

int season_cup_forms_teams(uint32_t cup, const char *file)
{
    int year = year_of(cup);
    const CupForm *f = form_for(file, year);
    static Picks p;
    if (!f) return 0;
    pick(file, year, f, rd32(g_mem, cup + CUP_RECORD), &p);
    if (rt_unwinding || !can_play(f, &p)) {
        if (!rt_unwinding) fprintf(stderr, "recomp: cup forms: %s %d: %d clubs, the form cannot be played\n", file, year, p.n);
        return 0;
    }
    /* A form whose clubs all come from other cups (the Copa Verde of 2026) has no clubs of its own: two clubs with no step
     * (byte +4 0), which play nothing, hold the two places of the own round table. */
    const NationCups *k = nation_of(file);
    while (p.n < 2 && k) {
        static const Real none;             /* a copy with the nation: no names to keep */
        Real *r = malloc(sizeof *r);
        if (!r) return 0;
        *r = none, r->nation = cup_nation(k);
        uint32_t c = best_free(k, &p, r, &f->step[0].src[0], 1);
        free(r);
        if (!c) return 0;
        p.club[p.n] = c, p.step[p.n++] = 0;
    }
    uint32_t list = season_cup_engine_malloc(6u * (uint32_t)p.n);
    if (!list) return 0;
    for (int i = -1, at = 0; i < f->steps; i++)
        for (int c = 0; c < p.n; c++) {
            if (p.step[c] != i + 1) continue;
            wr32(g_mem, list + 6u * (uint32_t)at, p.club[c]);
            g_mem[list + 6u * (uint32_t)at + 4] = (uint8_t)(i + 1);
            at++;
        }
    wr32(g_mem, cup + CUP_TEAM_LIST, list);
    wr16(g_mem, cup + CUP_TEAMS, (uint16_t)p.n);
    /* The test seam: the clubs of each step, and how many of them the edition names. */
    Real names = {file, form_edition(file, year), 0, {0}};
    for (int i = 0; i < f->steps; i++) {
        int got = 0, by_name = 0;
        for (int c = 0; c < p.n; c++)
            if (p.step[c] == i + 1) got++, by_name += reserved(&names, p.club[c]);
        if (!got) continue;
        fprintf(stderr, "recomp: cup forms: %s %d: %d new clubs at step %d, %d by name:", file, year, got, i + 1, by_name);
        for (int c = 0; c < p.n; c++)
            if (p.step[c] == i + 1) fprintf(stderr, " %.40s,", club_name(p.club[c]));
        fprintf(stderr, "\n");
    }
    return 1;
}

/* ---- The set-up of an edition ---- */

static void free_stages(uint32_t cup)
{
    uint32_t arr = rd32(g_mem, cup + CUP_STAGES);
    int32_t now = (int32_t)rd32(g_mem, cup + CUP_STAGE_NOW);
    for (int i = 0; rd(arr) && i <= now && i < CUP_FORM_STAGES && !rt_unwinding; i++) {
        uint32_t st = rd32(g_mem, arr + 4u * (uint32_t)i);
        if (rd(st)) {
            uint32_t a[1] = {1};
            call(rd32(g_mem, rd32(g_mem, st)), st, 1, a);       /* the scalar deleting destructor */
        }
        if (!rt_unwinding) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    }
}

static int new_array(uint32_t cup)
{
    uint32_t big = season_cup_engine_malloc(4u * CUP_FORM_STAGES);
    if (!big) return 0;
    uint32_t old = rd32(g_mem, cup + CUP_STAGES);
    if (rd(old)) season_cup_engine_free(old);
    if (rt_unwinding) return 0;
    wr32(g_mem, cup + CUP_STAGES, big);
    return 1;
}

/* After create_round_table of stage -1 (season_super_cups.c): the class's table of one round in cpu.eax. It never
 * plays: one tie of the first two places of the list, so that map_fixture_tree 0x518790 reads only the list. */
int season_cup_forms_rounds(uint32_t cup, const char *file, uint32_t count_ptr)
{
    uint32_t one = cpu.eax;
    int year = year_of(cup), clubs = (int16_t)rd16(g_mem, cup + CUP_TEAMS);
    const CupForm *f = form_for(file, year);
    if (!f || !rd(one) || !rd(count_ptr)) return 0;
    wr16(g_mem, one + 0x07, 150);
    wr16(g_mem, one + 0x09, 0);
    wr16(g_mem, one + 0x18, 2);
    wr16(g_mem, one + 0x1a, 1);
    wr16(g_mem, one + 0x1c, 2);
    wr16(g_mem, one + 0x1e, 0);
    g_mem[one + 0x20] = 0;
    g_mem[one + 0x21] = 1;
    g_mem[one + 0x22] = 0;
    /* The dates of the last match of the form (a read of the dates shows them, Comp::build_match_date_list 0x48d500). */
    const CupFormStep *last = &f->step[f->steps - 1];
    int y, m, d;
    season_cup_form_date(season_cup_form_abs(&last->day[last->days - 1], year), &y, &m, &d);
    CupFormDay new_year = {1, 0, 0};
    int serial = season_cup_day_serial(y, (int)(season_cup_form_abs(&last->day[last->days - 1], year) -
                                                season_cup_form_abs(&new_year, y)));
    season_cup_engine_set_when(one, 0, serial - DRAW_LEAD, year);
    season_cup_engine_set_when(one, 3, serial, year);
    if (count_ptr != cup + 0x3cu) return 1;         /* a read of the dates: the running season stays */
    Cpu saved = cpu;
    if ((int32_t)rd32(g_mem, cup + CUP_STAGE_NOW) >= 0 && rd(rd32(g_mem, cup + CUP_STAGES))) free_stages(cup);
    if (rt_unwinding || !new_array(cup)) return 1;
    cpu = saved;
    const CupFormPlan *skip = plan_of(cup, f);
    /* The form notes of the season go: a key counts only when the edition drew its last step (note_form). */
    const CupFormRow *r = season_cup_form_row(file, form_edition(file, year));
    season_shape_form(cup, year, NULL);
    season_shape_form(cup, year - (r ? r->row_shift : 0), NULL);
    int first = 0, not_played = 0;
    while (first < f->steps - 1 && skip->slot[first] < 0) first++;
    for (int i = 0; i < f->steps; i++) not_played += skip->slot[i] < 0;
    wr32(g_mem, cup + CUP_STAGE_COUNT, (uint32_t)skip->stages);
    wr32(g_mem, cup + CUP_STAGE_NOW, 0xffffffffu);
    g_mem[cup + CUP_BASE_DONE] = 1;
    season_cup_form_date(season_cup_form_abs(&f->step[first].day[0], year), &y, &m, &d);
    fprintf(stderr, "recomp: cup forms: %s %d: %d steps, %d clubs, %d steps not played, from %d.%d.%d\n", file,
            year, f->steps, clubs, not_played, d, m + 1, y);
    return 1;
}

void season_cup_forms_load(uint32_t cup)
{
    if (!season_game() || !rd(cup) || rd(rd32(g_mem, cup + CUP_STAGES))) return;
    const char *file = season_change_file(cup);
    if (!file || !season_cup_form_is(file)) return;
    Cpu saved = cpu;
    new_array(cup);
    if (!rt_unwinding) cpu = saved;
}

/* ---- The clubs of a step ---- */

typedef struct { uint32_t club; int group; } Entrant;

static int has(const Entrant *e, int n, uint32_t club)
{
    for (int i = 0; i < n; i++)
        if (e[i].club == club) return 1;
    return 0;
}

static int put(Entrant *e, int n, uint32_t club, int group)
{
    if (!rd(club) || n >= CUP_FORM_CLUBS || has(e, n, club)) return n;
    e[n].club = club, e[n].group = group;
    return n + 1;
}

static uint32_t table_row(uint32_t stage, int pos)
{
    if (!rd(stage) || pos >= (int16_t)rd16(g_mem, stage + CUP_TEAMS)) return 0;
    uint32_t a[1] = {(uint32_t)pos};
    uint32_t row = call(F_LEAGUE_ROW, stage, 1, a);
    return rt_unwinding || !rd(row) ? 0 : row;
}

/* Points a match, then goal difference, then goals (season_cup_groups.c row_score, 0x683210). */
static double row_score(uint32_t stage, uint32_t row)
{
    uint32_t at = row + 0xeu * (uint32_t)(int32_t)rd32(g_mem, stage + 0xad);
    int played = (int8_t)g_mem[row + 0x11], points = (int16_t)rd16(g_mem, at + 0x19);
    int gf = (int16_t)rd16(g_mem, at + 0x15), ga = (int16_t)rd16(g_mem, at + 0x17);
    /* 0.8.3: the younger side last (an age in days times 1e-9 is below a goal's 1e-3; 0 when not known). */
    return (played > 0 ? 1000.0 * points / played : 0) + (gf - ga) + gf / 1000.0 -
           season_cup_ages_mean(stage, rd32(g_mem, row)) * 1e-9;
}

/* The group (from 0) of a club in the table of a C or Z step: the list's byte. */
static int table_group(uint32_t cup, uint32_t club)
{
    uint32_t list = rd32(g_mem, cup + CUP_TEAM_LIST);
    int n = (int16_t)rd16(g_mem, cup + CUP_TEAMS);
    for (int i = 0; rd(list) && i < n; i++)
        if (rd32(g_mem, list + 6u * (uint32_t)i) == club) return (g_mem[list + 6u * (uint32_t)i + 4] >> 5) - 1;
    return -1;
}

/* Place `place` (from 1) of group g of a group step: its row, the stage in *st, or 0. */
static uint32_t group_row(uint32_t cup, const CupForm *f, int step, const CupFormPlan *skip, int g, int place, uint32_t *st)
{
    const CupFormStep *s = &f->step[step];
    *st = stage_at(cup, skip->slot[step] + (s->kind == 'G' ? g : 0));
    if (s->kind == 'G') season_cup_ages_sort(*st);     /* 0.8.3: the Taça da Liga's age tie-break (season_cup_ages.c) */
    if (rt_unwinding) return 0;
    if (s->kind == 'G' || s->kind == 'S') return table_row(*st, place - 1);
    int seen = 0, n = rd(*st) ? (int16_t)rd16(g_mem, *st + CUP_TEAMS) : 0;
    for (int pos = 0; pos < n; pos++) {
        uint32_t row = table_row(*st, pos);
        if (rt_unwinding || !row) return 0;
        if (table_group(cup, rd32(g_mem, row)) == g && ++seen == place) return row;
    }
    return 0;
}

static int collect(uint32_t cup, const CupForm *f, int step, const CupFormPlan *skip, Entrant *e);
static void sort_strongest(Entrant *e, int n);

/* The winners of a knockout step in the order of its list: its stage's winners and, for a step with byes, the clubs that
 * are in no tie. A step that the edition skips gives all its clubs. */
static int winners(uint32_t cup, const CupForm *f, int step, const CupFormPlan *skip, int won, Entrant *e, int n)
{
    uint32_t st = skip->slot[step] < 0 ? 0 : stage_at(cup, skip->slot[step]);
    uint32_t list = rd(st) ? rd32(g_mem, st + CUP_TEAM_LIST) : 0;
    int count = rd(st) ? (int16_t)rd16(g_mem, st + CUP_TEAMS) : 0;
    for (int i = 0; rd(list) && i < count; i++)
        if (g_mem[list + 6u * (uint32_t)i + 5] == (won ? 1 : 2)) n = put(e, n, rd32(g_mem, list + 6u * (uint32_t)i), -1);
    if (!won || (skip->slot[step] >= 0 && count >= f->step[step].clubs)) return n;
    Entrant *all = malloc(sizeof *all * CUP_FORM_CLUBS);
    int m = all ? collect(cup, f, step, skip, all) : 0;
    if (m > f->step[step].real && !rt_unwinding) {      /* the draw left the weakest out */
        sort_strongest(all, m);
        m = f->step[step].real;
    }
    for (int i = 0; i < m && !rt_unwinding; i++) {
        int in = 0;
        for (int j = 0; rd(list) && j < count && !in; j++) in = rd32(g_mem, list + 6u * (uint32_t)j) == all[i].club;
        if (!in) n = put(e, n, all[i].club, all[i].group);
    }
    free(all);
    return n;
}

static int collect(uint32_t cup, const CupForm *f, int step, const CupFormPlan *skip, Entrant *e)
{
    const CupFormStep *s = &f->step[step];
    uint32_t list = rd32(g_mem, cup + CUP_TEAM_LIST), st = 0;
    int count = (int16_t)rd16(g_mem, cup + CUP_TEAMS), n = 0, fresh = 0;
    for (int x = 0; x < s->srcs && !rt_unwinding; x++) {
        const CupFormSrc *src = &s->src[x];
        int groups = src->kind == 'g' || src->kind == 'b' ? f->step[src->step].groups : 0;
        int base = groups ? 100 * (src->step + 1) : 0;
        switch (src->kind) {
        case 'w':
        case 'l':
            n = winners(cup, f, src->step, skip, src->kind == 'w', e, n);
            break;
        case 'g':
            for (int g = 0; g < groups; g++) {
                if (src->group >= 0 && src->group != g) continue;
                uint32_t row = group_row(cup, f, src->step, skip, g, src->from, &st);
                if (rt_unwinding) return 0;
                if (row) n = put(e, n, rd32(g_mem, row), base + g);
            }
            break;
        case 'b': {
            int used[CUP_FORM_GROUPS] = {0};
            for (int c = 0; c < src->count; c++) {
                int best = -1;
                double top = 0;
                uint32_t club = 0;
                for (int g = 0; g < groups; g++) {
                    uint32_t row = used[g] ? 0 : group_row(cup, f, src->step, skip, g, src->from, &st);
                    if (rt_unwinding) return 0;
                    if (!row) continue;
                    double sc = row_score(st, row);
                    if (best < 0 || sc > top) best = g, top = sc, club = rd32(g_mem, row);
                }
                if (best < 0) break;
                used[best] = 1;
                n = put(e, n, club, base + best);
            }
            break;
        }
        case 'C': {
            const SeasonCompDef *d = def_of(src->file);
            uint32_t club = d ? placed(season_comps_record_of(d), 0) : 0;
            if (rt_unwinding) return 0;
            n = put(e, n, club, -1);
            break;
        }
        default:
            /* The new clubs of the step, all at its first source of new clubs. */
            if (fresh++) break;
            for (int i = 0; rd(list) && i < count && i < CUP_FORM_CLUBS; i++)
                if ((g_mem[list + 6u * (uint32_t)i + 4] & 31) == step + 1)
                    n = put(e, n, rd32(g_mem, list + 6u * (uint32_t)i), -1);
        }
    }
    return n;
}

/* ---- The draws ---- */

static void failed(uint32_t cup, const char *why)
{
    int32_t now = (int32_t)rd32(g_mem, cup + CUP_STAGE_NOW);
    fprintf(stderr, "recomp: cup forms: %s %d: FAILED (%s), the cup ends\n", season_change_file(cup), year_of(cup), why);
    wr32(g_mem, cup + CUP_STAGE_COUNT, (uint32_t)(now + 1));
}

/* The days of a step from `from` on: a step that comes late (its first day is past) moves on as a whole. */
static void step_days(uint32_t cup, const CupFormStep *s, long *out)
{
    int year = year_of(cup);
    long move = 0;
    for (int i = 0; i < s->days; i++) out[i] = season_cup_form_abs(&s->day[i], year);
    while (out[0] + move <= today() + 1) move += s->kind == 'K' ? 1 : 7;
    for (int i = 0; i < s->days; i++) out[i] += move;
    if (move)
        fprintf(stderr, "recomp: cup forms: %s %d: a step moves %ld days on\n", season_change_file(cup), year, move);
}

static void round_days(uint32_t table, uint32_t fn, int nargs, long day, int year, int extra)
{
    int y, m, d;
    season_cup_form_date(day, &y, &m, &d);
    uint32_t a[9] = {table, 0, (uint32_t)d, (uint32_t)m, (uint32_t)(y - year), 0xffffffffu, (uint32_t)(nargs == 7 ? year : 1),
                     (uint32_t)year, (uint32_t)extra};
    call(fn, 0, nargs, a);
}

/* The flags of a round's deciding match. A one-match round has no away goals. */
static uint16_t level_flags(int level, int legs)
{
    switch (level) {
    case CUP_LEVEL_P: return CUP_PENALTIES | (legs == 2 ? CUP_NO_AWAY_GOALS : 0);
    case CUP_LEVEL_A: return CUP_PENALTIES;
    case CUP_LEVEL_AE: return CUP_PENALTIES | CUP_EXTRA_TIME;
    case CUP_LEVEL_B: return 0x800u | (legs == 2 ? CUP_NO_AWAY_GOALS : 0);     /* season_ladder.c, 0x51f64c..0x51f670 */
    }
    return CUP_PENALTIES | CUP_EXTRA_TIME | (legs == 2 ? CUP_NO_AWAY_GOALS : 0);
}

static int round_code(const CupForm *f, int step)
{
    const CupFormStep *s = &f->step[step];
    if (s->code) return s->code;
    if (step == f->steps - 1 || s->title) return 150;
    if (s->clubs <= 4) return 130;
    if (s->clubs <= 8) return 120;
    int r = 0;
    for (int i = 0; i < step; i++) r += f->step[i].kind == 'K';
    return 10 * (r < 8 ? r + 1 : 8);
}

static void shuffle(Entrant *e, int n)
{
    for (int i = n - 1; i > 0 && !rt_unwinding; i--) {
        int j = random_below(i + 1);
        Entrant t = e[i];
        e[i] = e[j], e[j] = t;
    }
}

/* Issue 192: an A-League club (its division is the A-League's record, club +0x57) and a club of New Zealand. */
static int aus_top(uint32_t club)
{
    uint32_t rec = season_comps_record("Australian National Soccer League");
    return rd(club) && rec && rd32(g_mem, club + CLUB_DIVISION) == rec;
}

static int pair_random(int k, void *ctx)
{
    (void)ctx;
    return random_below(k);
}

/* Orders e[0..n-1] into pairs (2i the first club of tie i) by the step's rule; clubs of one group apart when a draw
 * of 60 finds it. */
static void pairs(const CupFormStep *s, Entrant *e, int n)
{
    Entrant *out = malloc(sizeof *out * (size_t)n);
    int half = n / 2;
    for (int t = 0; out && t < 60 && !rt_unwinding; t++) {
        int same = 0;
        if (s->pair == 'g') {
            /* The clubs of one federation meet; those left over (a federation with an odd count, a club whose federation
             * the tables do not give) meet each other. */
            int at = 0, end = n;
            char *used = calloc((size_t)n, 1);
            const char **group = calloc((size_t)n, sizeof *group);
            shuffle(e, n);
            for (int i = 0; group && i < n; i++) group[i] = real_group("new_aus_", e[i].club);
            for (int i = 0; used && group && i < n; i++) {
                int with = -1;
                if (used[i]) continue;
                used[i] = 1;
                for (int j = i + 1; *group[i] && with < 0 && j < n; j++)
                    if (!used[j] && !strcmp(group[i], group[j])) with = j;
                if (with < 0) out[--end] = e[i];
                else used[with] = 1, out[at++] = e[i], out[at++] = e[with];
            }
            if (!used || !group) memcpy(out, e, sizeof *out * (size_t)n);
            free(used);
            free((void *)group);
        }
        else if (s->pair && strchr("amzy", s->pair)) {
            /* Issue 192: the Australia Cup's draws by kind (season_cup_form_kind_pairs). */
            int *kind = malloc(sizeof *kind * (size_t)n), *order = malloc(sizeof *order * (size_t)n), tops = 0;
            for (int i = 0; kind && i < n; i++) {
                int top = aus_top(e[i].club);
                if (s->pair == 'a') kind[i] = top ? (tops++ < 4 ? 0 : 1) : 2;
                else if (s->pair == 'm') kind[i] = !top;
                else {
                    char z = season_cup_form_aus_zone(real_group("new_aus_", e[i].club), club_name(e[i].club));
                    if (s->pair == 'y' && z == 'N') z = 'W';
                    kind[i] = z == 'E' ? 0 : z == 'N' ? 1 : z == 'S' ? 2 : z == 'W' ? 3 : 7;
                }
            }
            if (kind && order && season_cup_form_kind_pairs(s->pair, n, kind, pair_random, NULL, order))
                for (int i = 0; i < n; i++) out[i] = e[order[i]];
            else
                memcpy(out, e, sizeof *out * (size_t)n);
            free(kind);
            free(order);
        }
        else if (s->pair == 'o') memcpy(out, e, sizeof *out * (size_t)n);
        else if (s->pair == 'w') memcpy(out, e, sizeof *out * (size_t)n);
        else if (s->pair == 't') {
            /* Four pots by strength: the first against the third, the second against the fourth. */
            int at = 0, q = half / 2;
            for (int part = 0; part < 2; part++) {
                int from = part ? q : 0, size = part ? half - q : q;
                shuffle(e + half + from, size);
                for (int i = 0; i < size; i++) out[at++] = e[from + i], out[at++] = e[half + from + i];
            }
        }
        else if (strchr("drq", s->pair) && s->pair)
            for (int i = 0; i < half; i++) out[2 * i] = e[i], out[2 * i + 1] = e[n - 1 - i];
        else {
            if (s->pair == 's') shuffle(e + half, n - half);
            else shuffle(e, n);
            for (int i = 0; i < half; i++) {
                out[2 * i] = s->pair == 's' ? e[i] : e[2 * i];
                out[2 * i + 1] = s->pair == 's' ? e[half + i] : e[2 * i + 1];
            }
        }
        for (int i = 0; i < half; i++) same += out[2 * i].group >= 0 && out[2 * i].group == out[2 * i + 1].group;
        if (!same || (s->pair && !strchr("st", s->pair))) break;
    }
    if (out) memcpy(e, out, sizeof *out * (size_t)n);
    free(out);
}

/* The results of a club in the knockout rounds before a step (the Copa do Nordeste of 2003: its final went to the club
 * with the better record of the rounds before, rsssf.org): points a match, goal difference, goals. A stage keeps its ties
 * at +0xad, one array of 0x35 bytes a round (Cup::process_fixture 0x51a150: 0x51a3b4..0x51a3c8): the places of the clubs
 * in the list at +0 and +2, the goals of the first match at +0x14 and +0x15 (the result block +0x43 of the fixture,
 * 0x51a449..0x51a453) and of the second, whose home club is the one at +2, at +0x1e and +0x1f (0x51a43d..0x51a440). */
static double knockout_score(uint32_t cup, const CupForm *f, int step, const CupFormPlan *skip, uint32_t club)
{
    int played = 0, points = 0, gf = 0, ga = 0;
    for (int k = 0; k < step; k++) {
        uint32_t st = f->step[k].kind != 'K' || skip->slot[k] < 0 ? 0 : stage_at(cup, skip->slot[k]);
        uint32_t list = rd(st) ? rd32(g_mem, st + CUP_TEAM_LIST) : 0, all = rd(st) ? rd32(g_mem, st + CUP_TIES) : 0;
        uint32_t ties = rd(all) ? rd32(g_mem, all) : 0;
        int count = rd(st) ? (int16_t)rd16(g_mem, st + CUP_TEAMS) : 0;
        for (int t = 0; rd(list) && rd(ties) && t < count / 2; t++) {
            uint32_t tie = ties + TIE_SIZE * (uint32_t)t;
            for (int side = 0; side < 2; side++) {
                int at = (int16_t)rd16(g_mem, tie + 2u * (uint32_t)side);
                if (at < 0 || at >= count || rd32(g_mem, list + 6u * (uint32_t)at) != club) continue;
                for (int leg = 0; leg < f->step[k].days; leg++) {
                    uint32_t goals = tie + (leg ? 0x1eu : 0x14u);
                    int mine = (int8_t)g_mem[goals + (uint32_t)(side ^ leg)], his = (int8_t)g_mem[goals + (uint32_t)(side ^ leg ^ 1)];
                    played++, gf += mine, ga += his;
                    points += mine > his ? 3 : mine == his;
                }
            }
        }
    }
    return played ? 1000.0 * points / played + (gf - ga) + gf / 1000.0 : -1e9;
}

/* pr: the best first, by the results of the cup's group stages, with none by those of its knockout rounds. */
static void sort_results(uint32_t cup, const CupForm *f, int step, const CupFormPlan *skip, Entrant *e, int n)
{
    double score[CUP_FORM_CLUBS];
    for (int i = 0; i < n; i++) {
        score[i] = -1e9;
        for (int k = 0; k < step; k++) {
            if (f->step[k].kind == 'K') continue;
            for (int g = 0; g < f->step[k].stages; g++) {
                uint32_t st = stage_at(cup, skip->slot[k] + g);
                int m = rd(st) ? (int16_t)rd16(g_mem, st + CUP_TEAMS) : 0;
                for (int pos = 0; pos < m; pos++) {
                    uint32_t row = table_row(st, pos);
                    if (rt_unwinding) return;
                    if (row && rd32(g_mem, row) == e[i].club) score[i] = row_score(st, row);
                }
            }
        }
        if (score[i] < -1e8) score[i] = knockout_score(cup, f, step, skip, e[i].club);
    }
    for (int i = 1; i < n; i++)
        for (int k = i; k > 0 && (score[k] > score[k - 1] ||
                                  (score[k] == score[k - 1] && season_cup_engine_strength(e[k].club, e[k - 1].club) > 0)); k--) {
            Entrant t = e[k];
            double s = score[k];
            e[k] = e[k - 1], score[k] = score[k - 1];
            e[k - 1] = t, score[k - 1] = s;
        }
}

/* pq: by seed, the clubs that entered at a later step first, then the order of the list. */
static void sort_seeds(uint32_t cup, Entrant *e, int n)
{
    uint32_t list = rd32(g_mem, cup + CUP_TEAM_LIST);
    int count = (int16_t)rd16(g_mem, cup + CUP_TEAMS), key[CUP_FORM_CLUBS];
    for (int i = 0; i < n; i++) {
        key[i] = 1 << 20;
        for (int k = 0; rd(list) && k < count; k++)
            if (rd32(g_mem, list + 6u * (uint32_t)k) == e[i].club)
                key[i] = (31 - (g_mem[list + 6u * (uint32_t)k + 4] & 31)) * 1000 + k;
    }
    for (int i = 1; i < n; i++)
        for (int k = i; k > 0 && key[k] < key[k - 1]; k--) {
            Entrant t = e[k];
            int x = key[k];
            e[k] = e[k - 1], key[k] = key[k - 1];
            e[k - 1] = t, key[k - 1] = x;
        }
}

static int cmp_strength(const Entrant *a, const Entrant *b) { return season_cup_engine_strength(a->club, b->club); }

static void sort_strongest(Entrant *e, int n)
{
    for (int i = 1; i < n; i++)
        for (int k = i; k > 0 && cmp_strength(&e[k - 1], &e[k]) < 0; k--) {
            Entrant t = e[k];
            e[k] = e[k - 1], e[k - 1] = t;
        }
}

/* The level of a club's division (record +0x69), -1 with none. */
static int level_of(uint32_t club)
{
    uint32_t d = rd32(g_mem, club + CLUB_DIVISION);
    return rd(d) ? (int16_t)rd16(g_mem, d + 0x69) : -1;
}

static int draw_round(uint32_t cup, const CupForm *f, int step, const CupFormPlan *skip, Entrant *e, int n)
{
    const CupFormStep *s = &f->step[step];
    int ties = season_cup_form_ties(s->clubs, n), year = year_of(cup), legs = s->days;
    if (ties < 1) return 0;
    if (2 * ties < n) {
        /* Fewer clubs than the round (L27): the strongest have the byes. */
        fprintf(stderr, "recomp: cup forms: %s %d step %d: %d clubs for a round of %d, %d ties\n",
                season_change_file(cup), year, step + 1, n, s->clubs, ties);
        /* Issue 192, pv: the Victorian play-off of 2026 (Football Victoria drew 2 of its 5 round 7 ties; their winners
         * met, the first drawn at home): the clubs of the ties are drawn from the Victorian clubs, the others have byes. */
        int vic = 0;
        for (int i = 0; s->pair == 'v' && i < n; i++) vic += !strcmp(real_group("new_aus_", e[i].club), "VIC");
        if (s->pair == 'v' && vic >= 2 * ties) {
            Entrant keep[CUP_FORM_CLUBS];
            int k = 0;
            for (int i = 0; i < n; i++)
                if (!strcmp(real_group("new_aus_", e[i].club), "VIC")) keep[k++] = e[i];
            shuffle(keep, k);
            n = 2 * ties;
            memcpy(e, keep, sizeof *e * (size_t)n);
        }
        while (n > 2 * ties) {
            int best = 0;
            for (int i = 1; i < n; i++)
                if (cmp_strength(&e[i], &e[best]) > 0) best = i;
            memmove(e + best, e + best + 1, sizeof *e * (size_t)(n - best - 1));
            n--;
        }
    }
    if (s->pair == 'r') sort_results(cup, f, step, skip, e, n);
    if (s->pair == 't') sort_strongest(e, n);
    if (s->pair == 'q') sort_seeds(cup, e, n);
    if (s->pair == 'w')
        for (int i = 0; i + 1 < n; i += 2) sort_results(cup, f, step, skip, e + i, 2);
    if (!rt_unwinding) pairs(s, e, n);
    if (rt_unwinding) return 0;
    long day[CUP_FORM_DAYS];
    step_days(cup, s, day);
    /* F136: a round dated in the year before the edition (the Copa do Nordeste of 2018 to 2022, "@11.11-") is a stage of
     * the year of its first match (season_cup_form_stage_year), so its year offsets are 0 or more. With the edition's
     * year its draw and match dates take offset -1 at round +2 and +5 (cup_set_round_draw_date 0x521e60,
     * cup_set_round_match_date 0x521eb0 store y - year), and the round never got fixtures: its ties stayed as drawn,
     * the stage was never complete and the edition stopped after its first step (run-logs/fix-stalls). Which
     * instruction of the fixture set-up (Cup::set_up_round 0x51c800, 0x51c410, 0x51ebe0) drops such a round is not
     * found. Cup_Stage::Cup_Stage 0x522e00 takes the stage's year as its 7th argument (+0x40 of the stage); the cup's
     * year (+0x40 of the parent) does not change. */
    year = season_cup_form_stage_year(day[0], year);
    uint32_t table = season_cup_engine_malloc(ROUND_SIZE), list = season_cup_engine_malloc(4u * (uint32_t)n);
    uint32_t seeds = season_cup_engine_malloc((uint32_t)n), sz[1] = {0xb2};
    uint32_t obj = table && list && seeds ? call(F_NEW, 0, 1, sz) : 0;
    if (rt_unwinding || !rd(obj)) return 0;
    for (int i = 0; i < n; i += 2) {
        /* The first place of a pair is at home in the first match. */
        int turn = legs == 2 ? s->pair != 0 : s->home == 'a';
        uint32_t a = e[i].club, b = e[i + 1].club;
        if (!s->pair && legs == 1 && !s->home) turn = random_below(2);
        if (legs == 1 && s->home == 'l') turn = level_of(a) == level_of(b) ? random_below(2) : level_of(b) < level_of(a);
        if (legs == 1 && s->home == 'f') {         /* issue 192: b first (at home) when turn is 1 */
            int nza = season_cup_form_aus_nz(club_name(a)), nzb = season_cup_form_aus_nz(club_name(b));
            if (nza != nzb) turn = nza;
            else if (aus_top(a) != aus_top(b)) turn = aus_top(a);
            else turn = random_below(2);
        }
        wr32(g_mem, list + 4u * (uint32_t)i, turn ? b : a);
        wr32(g_mem, list + 4u * (uint32_t)(i + 1), turn ? a : b);
        if (turn) {                                 /* the log below names the club of the first match's home first */
            Entrant t = e[i];
            e[i] = e[i + 1], e[i + 1] = t;
        }
        g_mem[seeds + (uint32_t)i] = (uint8_t)(1 + i % 200);
        g_mem[seeds + (uint32_t)(i + 1)] = (uint8_t)(2 + i % 200);
    }
    int code = round_code(f, step);
    uint16_t flags = level_flags(s->level, legs);
    wr16(g_mem, table + 0x07, (uint16_t)code);
    wr16(g_mem, table + 0x0d, (uint16_t)(0x200u | (legs == 2 ? flags & CUP_NO_AWAY_GOALS : flags)));
    wr16(g_mem, table + 0x0f, legs == 2 ? flags : 0);
    wr16(g_mem, table + 0x11, legs == 2 ? flags : 0);
    g_mem[table + 0x17] = (uint8_t)(code >= 120 && code <= 150 ? 6 : 4);
    wr16(g_mem, table + 0x18, (uint16_t)n);
    wr16(g_mem, table + 0x1a, (uint16_t)(n / 2));
    wr16(g_mem, table + 0x1c, (uint16_t)n);
    g_mem[table + 0x21] = (uint8_t)legs;
    g_mem[table + 0x22] = (uint8_t)(legs == 2 ? day[1] - day[0] : 0);
    round_days(table, F_DRAW_DATE, 7, day[0] - 1, year, 0);
    if (!rt_unwinding) round_days(table, F_MATCH_DATE, 9, day[0], year, s->home == 'n' && legs == 1 ? 4 : 0);
    if (rt_unwinding) return 0;
    int slot = skip->slot[step];
    /* The arguments of season_cup_groups.c draw_knockout, with the list's seeds as the last. */
    uint32_t args[15] = {cup, (uint32_t)n, list, 1, rd32(g_mem, cup + CUP_RECORD), table, (uint32_t)year, (uint32_t)slot,
                         2, 0, 0x14, 1, 0, 0, seeds};
    call(F_CUP_STAGE, obj, 15, args);
    if (rt_unwinding) return 0;
    wr32(g_mem, rd32(g_mem, cup + CUP_STAGES) + 4u * (uint32_t)slot, obj);
    season_cup_engine_free(seeds);
    season_cup_engine_free(list);
    season_cup_engine_free(table);
    uint32_t r0[1] = {0};
    if (!rt_unwinding) call(F_SET_UP_ROUND, obj, 1, r0);
    if (rt_unwinding) return 0;
    wr32(g_mem, cup + CUP_STAGE_NOW, (uint32_t)slot);
    int y, m, d;
    season_cup_form_date(day[0], &y, &m, &d);
    fprintf(stderr, "recomp: cup forms: %s %d step %d: %d ties of %d legs on %d.%d.%d (home first):", season_change_file(cup), year_of(cup),
            step + 1, n / 2, legs, d, m + 1, y);
    for (int i = 0; i + 1 < n; i += 2)
        fprintf(stderr, "%s %.40s v %.40s", i ? "," : "", club_name(e[i].club), club_name(e[i + 1].club));
    fprintf(stderr, "\n");
    return 1;
}

static uint32_t fixed_list(const CupFormList *l, const uint32_t *clubs, int per_day, int year)
{
    uint32_t n = (uint32_t)(l->days * per_day), a[1] = {4u + 16u * n};
    uint32_t block = call(F_NEW, 0, 1, a);
    if (rt_unwinding || !rd(block)) return 0;
    memset(g_mem + block, 0, a[0]);
    wr32(g_mem, block, n);
    for (int d = 0; d < l->days; d++)
        for (int i = 0; i < l->matches[d]; i++) {
            uint32_t at = block + 4 + 16u * (uint32_t)(d * per_day + i);
            wr16(g_mem, at + 2, (uint16_t)year);
            wr32(g_mem, at + 8, rd32(g_mem, clubs[(int)l->home[d][i]]));
            wr32(g_mem, at + 0xc, rd32(g_mem, clubs[(int)l->away[d][i]]));
        }
    return block + 4;
}

/* One League_Stage of n clubs at a slot: a round robin (fixed 0) or the matches of the list, `plays` a club. */
static int make_table(uint32_t cup, const CupFormStep *s, int slot, int name, const uint32_t *clubs, int n, int days,
                      const long *day, int through, uint32_t fixed, int plays)
{
    int year = year_of(cup);
    uint32_t mem = season_cup_engine_malloc(4u * (uint32_t)n);
    uint32_t table = mem ? season_cup_engine_malloc((uint32_t)days * DAY_SIZE) : 0;
    for (int i = 0; table && i < days && !rt_unwinding; i++) {
        int y, m, d;
        season_cup_form_date(day[i], &y, &m, &d);
        uint32_t a[9] = {table, (uint32_t)i, (uint32_t)d, (uint32_t)m, (uint32_t)(y - year), 0xffffffffu, 2, (uint32_t)year, 0};
        call(F_GROUP_DATE, 0, 9, a);
        uint32_t sl[7] = {table, (uint32_t)i, 0, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0};
        if (!rt_unwinding) call(F_GROUP_SLOT, 0, 7, sl);
    }
    uint32_t sz[1] = {0xee};                            /* as 0x5860b3 */
    uint32_t obj = table && !rt_unwinding ? call(F_NEW, 0, 1, sz) : 0;
    if (rt_unwinding || !rd(obj)) return 0;
    for (int i = 0; i < n; i++) wr32(g_mem, mem + 4u * (uint32_t)i, clubs[i]);
    uint32_t saved_esp = cpu.esp;
    cpu.esp -= 16;
    uint32_t order = cpu.esp, places = cpu.esp + 8;
    memset(g_mem + order, 0, 16);
    g_mem[order] = 1, g_mem[order + 1] = 2;             /* goal difference, goals scored (season_uefa_league.c) */
    g_mem[places] = (uint8_t)through;
    uint32_t a[22] = {cup, (uint32_t)n, mem, fixed ? 1u : (uint32_t)s->meetings, rd32(g_mem, cup + CUP_RECORD), table,
                      (uint32_t)days, 3, 1, 8, order, places, (uint32_t)year, (uint32_t)slot, 0x43du + (uint32_t)(name % 8),
                      0xf, 2, 0, 8, fixed ? (uint32_t)plays : 0xffffffffu, 0, 2};
    if (fixed) season_uefa_league_fixed(obj, fixed);
    call(F_LEAGUE_STAGE, obj, 22, a);
    if (rt_unwinding) return 0;
    cpu.esp = saved_esp;
    if (fixed && !season_uefa_league_fixed_taken()) {
        uint32_t fr[1] = {fixed - 4};
        call(F_DELETE, 0, 1, fr);
        fprintf(stderr, "recomp: cup forms: %s: a table did not take its matches\n", season_change_file(cup));
        return 0;
    }
    wr32(g_mem, rd32(g_mem, cup + CUP_STAGES) + 4u * (uint32_t)slot, obj);
    season_cup_engine_free(mem);
    season_cup_engine_free(table);
    if (!rt_unwinding) call(F_GROUP_NEWS, obj, 0, NULL);
    if (rt_unwinding) return 0;
    int y, m, d;
    season_cup_form_date(day[0], &y, &m, &d);
    fprintf(stderr, "recomp: cup forms: %s %d table %d of %d clubs, %d days from %d.%d.%d:", season_change_file(cup), year,
            name + 1, n, days, d, m + 1, y);
    for (int i = 0; i < n; i++) fprintf(stderr, "%s %.40s", i ? "," : "", club_name(clubs[i]));
    fprintf(stderr, "\n");
    return 1;
}

/* The places of each group that go on, for the table's marks. */
static int through_of(const CupForm *f, int step)
{
    int t = 1;
    for (int i = step + 1; i < f->steps; i++)
        for (int x = 0; x < f->step[i].srcs; x++)
            if (f->step[i].src[x].kind == 'g' && f->step[i].src[x].step == step && f->step[i].src[x].from > t)
                t = f->step[i].src[x].from;
    return t;
}

/* pn: the groups of the edition by name (label a is the first): the Liigacup, whose groups are geographic (fi.wikipedia
 * of 2022 to 2024). A club that the edition does not name goes to the group with room whose clubs it was grouped with
 * most in all editions, then to the one with the fewest clubs. Sets group of each entrant. */
static void real_groups(uint32_t cup, const CupFormStep *s, Entrant *e, int n)
{
    const char *file = season_change_file(cup);
    int edition = form_edition(file, year_of(cup)), count[CUP_FORM_GROUPS] = {0};
    char nation = season_cup_form_nation(file);
    sort_strongest(e, n);
    for (int i = 0; i < n; i++) {
        int x = season_cup_form_club(nation, club_name(e[i].club));
        e[i].group = -1;
        for (int g = 0; g < s->groups && e[i].group < 0; g++)
            if (count[g] < s->size && season_cup_form_names(file, edition, (char)('a' + g), x)) e[i].group = g, count[g]++;
    }
    for (int i = 0; i < n; i++) {
        int x = season_cup_form_club(nation, club_name(e[i].club)), best = -1, most = 0;
        if (e[i].group >= 0) continue;
        for (int g = 0; g < s->groups; g++) {
            int with = 0;
            if (count[g] >= s->size) continue;
            for (int j = 0; j < n; j++)
                if (e[j].group == g) with += season_cup_form_together(file, x, season_cup_form_club(nation, club_name(e[j].club)));
            if (best < 0 || with > most || (with == most && count[g] < count[best])) best = g, most = with;
        }
        e[i].group = best < 0 ? i % s->groups : best;
        count[e[i].group]++;
    }
}

static int draw_tables(uint32_t cup, const CupForm *f, int step, const CupFormPlan *skip, Entrant *e, int n)
{
    const CupFormStep *s = &f->step[step];
    int groups = s->groups, slot = skip->slot[step], through = through_of(f, step);
    long day[CUP_FORM_DAYS];
    if (n < 2 * groups) return 0;
    if (s->pair == 'n') real_groups(cup, s, e, n);
    else if (s->pair != 'o' && s->pair != 'f') sort_strongest(e, n);           /* po: the pots are the form's order */
    step_days(cup, s, day);
    /* Pots of `groups` clubs, one club of each pot a group by chance. With a bigger first group the rest by order. */
    for (int p = 0; s->pair != 'f' && s->pair != 'n' && p * groups < n; p++) shuffle(e + p * groups, (p + 1) * groups <= n ? groups : n - p * groups);
    if (rt_unwinding) return 0;
    if (s->kind == 'G') {
        uint32_t club[CUP_FORM_GROUPS][CUP_FORM_GROUP_CLUBS];
        int count[CUP_FORM_GROUPS] = {0};
        for (int i = 0; i < n; i++) {
            int g = s->pair == 'n' ? e[i].group : i % groups;
            if (count[g] < CUP_FORM_GROUP_CLUBS) club[g][count[g]++] = e[i].club;
        }
        for (int g = 0; g < groups; g++) {
            int days = season_cup_group_days(count[g], s->meetings);
            if (days > s->days || !make_table(cup, s, slot + g, g, club[g], count[g], days, day, through, 0, 0)) return 0;
        }
        wr32(g_mem, cup + CUP_STAGE_NOW, (uint32_t)(slot + groups - 1));
        return 1;
    }
    static CupFormList l;
    uint32_t club[CUP_FORM_TABLE_CLUBS], list = rd32(g_mem, cup + CUP_TEAM_LIST);
    int count = (int16_t)rd16(g_mem, cup + CUP_TEAMS), per_day = 0, played[CUP_FORM_TABLE_CLUBS] = {0};
    if (n > CUP_FORM_TABLE_CLUBS || !season_cup_form_list(s->kind, n, groups, s->meetings, &l) || l.days > s->days) return 0;
    for (int d = 0; d < l.days; d++) {
        if (l.matches[d] > per_day) per_day = l.matches[d];
        for (int i = 0; i < l.matches[d]; i++) played[(int)l.home[d][i]]++, played[(int)l.away[d][i]]++;
    }
    for (int d = 0; d < l.days; d++)
        if (l.matches[d] != n / 2) return 0;            /* create_fixtures reads clubs / 2 entries a day (0x6838ef) */
    for (int i = 0; i < n; i++) {
        club[i] = e[i].club;
        if (played[i] != played[0]) return 0;           /* League::check_complete counts one number (+0xa7) */
        for (int k = 0; rd(list) && k < count; k++)
            if (rd32(g_mem, list + 6u * (uint32_t)k) == club[i])
                g_mem[list + 6u * (uint32_t)k + 4] = (uint8_t)((g_mem[list + 6u * (uint32_t)k + 4] & 31) |
                                                              (season_cup_form_group_of(s->kind, groups, i) + 1) << 5);
    }
    uint32_t fixed = fixed_list(&l, club, per_day, year_of(cup));
    if (!fixed || !make_table(cup, s, slot, 0, club, n, l.days, day, through, fixed, played[0])) return 0;
    wr32(g_mem, cup + CUP_STAGE_NOW, (uint32_t)slot);
    return 1;
}

/* The form that the edition plays, noted when its last step is drawn: each step's key, with its club count before a "/"
 * when it got fewer clubs than the real one, and the count of the knockout rounds that were played. The check accepts a
 * short field only with the counts that the clubs of the start's database give (make_new_cup_forms.py short_ok,
 * new_cup_totals.tsv). */
static void note_form(uint32_t cup, const CupForm *f, const CupFormPlan *skip)
{
    char text[400] = "", key[40];
    size_t at = 0;
    Entrant *e = malloc(sizeof *e * CUP_FORM_CLUBS);
    int rounds = 0, groups = 0;
    for (int i = 0; e && i < f->steps && !rt_unwinding; i++) {
        int n = collect(cup, f, i, skip, e);
        season_cup_form_step_key(&f->step[i], key, sizeof key);
        if (n == f->step[i].real) at += (size_t)snprintf(text + at, sizeof text - at, "%s%s", i ? "," : "", key);
        else at += (size_t)snprintf(text + at, sizeof text - at, "%s%d/%s", i ? "," : "", n, key);
        if (at >= sizeof text) at = sizeof text - 1;
        rounds += f->step[i].kind == 'K' && skip->slot[i] >= 0;
        groups += f->step[i].kind == 'K' ? 0 : f->step[i].groups;
    }
    free(e);
    if (rt_unwinding) return;
    const char *file = season_change_file(cup);
    const CupFormRow *r = season_cup_form_row(file, form_edition(file, year_of(cup)));
    int seasons[2] = {year_of(cup) - (r ? r->row_shift : 0), year_of(cup)};
    for (int i = 0; i < 2; i++) {
        season_shape_cup(cup, seasons[i], rounds, groups);
        season_shape_form(cup, seasons[i], text);
    }
    fprintf(stderr, "recomp: cup forms: %s %d: form %s\n", file, year_of(cup), text);
}

#define WAIT_FOR_CUP 30                 /* the days that a step waits for the winner of another new cup */

/* 1 while a C source of the step (another new cup of the same edition) is not won yet. Its honours are recorded in the
 * update that completes it (0x51f8f5..0x51f909), so a complete cup has its winner in the history. */
static int waits_for_cup(uint32_t cup, const CupFormStep *s)
{
    int year = year_of(cup);
    for (int x = 0; x < s->srcs; x++) {
        if (s->src[x].kind != 'C') continue;
        const SeasonCompDef *d = def_of(s->src[x].file);
        uint32_t other = d ? season_comps_object(d) : 0;
        if (!rd(other) || season_new_cup_held(d->file, form_edition(d->file, year)) != 1) continue;
        if (year_of(other) > year) continue;
        uint32_t done = year_of(other) == year && season_cup_forms_last(other)
                            ? call(rd32(g_mem, rd32(g_mem, other) + 0xcu), other, 0, NULL) & 0xffu : 0;
        if (rt_unwinding || !done) return 1;
    }
    return 0;
}

/* 1 when the first table row of the division has played: a table of a season that runs or has ended. */
static int table_played(const NationCups *k, const CupFormSrc *s)
{
    uint32_t objects = rd32(g_mem, 0xadadfcu), rec = season_comps_record(k->division[s->step - 1][0]);
    uint32_t league = rec && rd(objects) ? rd32(g_mem, objects + 4u * rd32(g_mem, rec)) : 0;
    uint32_t row = rd(league) ? table_row(league, 0) : 0;
    return !rt_unwinding && row && (int8_t)g_mem[row + 0x11] > 0;
}

/* The sources with an "n" (<T1.1-8n), at the draw of `step`, as long as no step with one is drawn: the clubs of the
 * division in these steps' places of the list go, and those of the day take them. The other clubs keep their places (the
 * stages hold their own lists, and nothing but this module reads the cup's). Only the first division has such a source.
 * The places of the A-League are those of its table (T): the league's class writes no last place (club +0x5f) at its
 * season change (AusNsl::start_new_season 0x411de0..0x411f6c; KorLeague's does, 0x66bd71), so D would give the places of
 * the database for ever. The table is the one of the last draw before the league's own change (20 July, entry 9): an
 * unplayed table changes nothing. */
static void refresh(uint32_t cup, const CupForm *f, int step)
{
    const char *file = season_change_file(cup);
    const NationCups *k = nation_of(file);
    uint32_t list = rd32(g_mem, cup + CUP_TEAM_LIST);
    int count = (int16_t)rd16(g_mem, cup + CUP_TEAMS), any = 0;
    for (int i = step; i < f->steps; i++)
        for (int x = 0; x < f->step[i].srcs; x++) any |= f->step[i].src[x].now;
    for (int i = 0; i < f->steps; i++)
        for (int x = 0; x < f->step[i].srcs; x++) {
            const CupFormSrc *s = &f->step[i].src[x];
            if (s->now && (i < step || (k && s->kind == 'T' && !table_played(k, s)))) any = 0;
            if (rt_unwinding) return;
        }
    if (!any || !k || !rd(list) || count < 1 || count > CUP_FORM_CLUBS) return;
    static Picks p;
    Levels levels = levels_of(k);
    int moved = 0;
    p.n = 0;
    for (int i = 0; i < count; i++) {
        uint32_t c = rd32(g_mem, list + 6u * (uint32_t)i);
        int at = (g_mem[list + 6u * (uint32_t)i + 4] & 31) - 1, now = 0;
        for (int x = 0; at >= step && at < f->steps && x < f->step[at].srcs; x++) now |= f->step[at].src[x].now;
        if (now && nation_level(&levels, c) == 1) moved++;
        else p.club[p.n] = c, p.step[p.n++] = g_mem[list + 6u * (uint32_t)i + 4];
    }
    int kept = p.n;
    for (int pass = 0; pass < 2; pass++)            /* the places by number first, then the clubs that are left */
        for (int i = f->steps - 1; i >= step; i--)
            for (int x = 0; x < f->step[i].srcs && !rt_unwinding; x++) {
                const CupFormSrc *s = &f->step[i].src[x];
                uint32_t d[96];
                if (!s->now || (s->from ? 0 : 1) != pass) continue;
                int n = division_by(k, s, d, 96);
                for (int c = 0; c < n; c++)
                    if (!s->from || (c + 1 >= s->from && c + 1 <= s->to)) take(&p, d[c], i);
            }
    if (rt_unwinding) return;
    if (p.n == kept) {
        fprintf(stderr, "recomp: cup forms: %s %d: no clubs of the division at step %d, the list stays\n", file, year_of(cup), step + 1);
        return;
    }
    uint32_t fresh = season_cup_engine_malloc(6u * (uint32_t)p.n);
    if (!fresh) return;
    for (int i = 0; i < p.n; i++) {
        wr32(g_mem, fresh + 6u * (uint32_t)i, p.club[i]);
        g_mem[fresh + 6u * (uint32_t)i + 4] = p.step[i];
    }
    wr32(g_mem, cup + CUP_TEAM_LIST, fresh);
    wr16(g_mem, cup + CUP_TEAMS, (uint16_t)p.n);
    season_cup_engine_free(list);
    fprintf(stderr, "recomp: cup forms: %s %d step %d: %d clubs of the division by today's places (%d before)\n", file,
            year_of(cup), step + 1, p.n - kept, moved);
}

int season_cup_forms_advance(uint32_t cup)
{
    const CupForm *f;
    const CupFormPlan *skip;
    if (!owned(cup, &f, &skip)) return 0;
    int32_t now = (int32_t)rd32(g_mem, cup + CUP_STAGE_NOW);
    int step = -1;
    for (int i = 0; i < f->steps; i++)
        if (skip->slot[i] == now + 1) step = i;
    if (step < 0) return 1;
    if (today() < season_cup_form_abs(&f->step[step].day[0], year_of(cup)) - DRAW_LEAD) return 1;
    Cpu saved = cpu;
    if (today() < season_cup_form_abs(&f->step[step].day[0], year_of(cup)) + WAIT_FOR_CUP) {
        int wait = waits_for_cup(cup, &f->step[step]);
        if (rt_unwinding) return 1;
        cpu = saved;
        if (wait) return 1;
        skip = plan_of(cup, f);
    }
    CupFormPlan plan = *skip;               /* the calls below may ask for another cup's plan */
    skip = &plan;
    if (now == -1) {
        /* The first draw: the clubs are picked again, 8 days before the first match (the start of the edition was up to
         * 25 days before it, and the league may have ended since). */
        uint32_t old = rd32(g_mem, cup + CUP_TEAM_LIST);
        season_cup_forms_teams(cup, season_change_file(cup));
        if (!rt_unwinding && rd(old) && rd32(g_mem, cup + CUP_TEAM_LIST) != old) season_cup_engine_free(old);
        if (rt_unwinding) return 1;
        plan = *plan_of(cup, f);
        wr32(g_mem, cup + CUP_STAGE_COUNT, (uint32_t)plan.stages);
        step = 0;
        while (step < f->steps - 1 && plan.slot[step] < 0) step++;
    } else {
        refresh(cup, f, step);
        if (rt_unwinding) return 1;
        plan = *plan_of(cup, f);
        wr32(g_mem, cup + CUP_STAGE_COUNT, (uint32_t)plan.stages);
    }
    Entrant *e = malloc(sizeof *e * CUP_FORM_CLUBS);
    int n = e ? collect(cup, f, step, skip, e) : 0, want = f->step[step].real;
    if (n > want && !rt_unwinding) {
        fprintf(stderr, "recomp: cup forms: %s %d step %d: %d clubs of %d, the weakest out\n", season_change_file(cup),
                year_of(cup), step + 1, n, want);
        sort_strongest(e, n);
        /* The clubs left out leave the edition's club list too (F137): the list holds the clubs of the edition, and
         * +0x3e is its club count (the rules report reads it). */
        uint32_t out[CUP_FORM_CLUBS], list = rd32(g_mem, cup + CUP_TEAM_LIST);
        int gone = 0, count = (int16_t)rd16(g_mem, cup + CUP_TEAMS);
        for (int i = want; i < n; i++) out[gone++] = e[i].club;
        if (rd(list) && count > 0 && count <= CUP_FORM_CLUBS)
            wr16(g_mem, cup + CUP_TEAMS, (uint16_t)season_cup_form_leave_out(g_mem + list, count, step, out, gone));
        n = want;
    }
    int ok =!rt_unwinding && (f->step[step].kind == 'K' ? draw_round(cup, f, step, skip, e, n)
                                                         : draw_tables(cup, f, step, skip, e, n));
    free(e);
    if (rt_unwinding) return 1;
    if (!ok) failed(cup, "a draw");
    else if (step == f->steps - 1) note_form(cup, f, skip);
    if (!rt_unwinding) cpu = saved;
    return 1;
}

uint32_t season_cup_forms_last(uint32_t cup)
{
    const CupForm *f;
    const CupFormPlan *skip;
    if (!owned(cup, &f, &skip)) return 0;
    int32_t count = (int32_t)rd32(g_mem, cup + CUP_STAGE_COUNT);
    if (count != skip->stages || (int32_t)rd32(g_mem, cup + CUP_STAGE_NOW) != count - 1) return 0;
    int slot = count - 1;
    for (int i = 0; i < f->steps; i++)
        if (f->step[i].title && skip->slot[i] >= 0) slot = skip->slot[i];
    uint32_t st = stage_at(cup, slot);
    return rd(st) ? st : 0;
}

/* A cup of a form records its season from its last stage only: one whose draw failed records nothing (its own round
 * table never plays). */
int season_cup_forms_void(uint32_t cup)
{
    return form_of(cup) != NULL && !season_cup_forms_last(cup);
}

/* ---- The start of an edition on its own day ---- */

static int own_day;                     /* 1 while season_cup_forms_day starts a cup */

/* ItaSuper::start_new_season 0x65fc90 in the vtable copy of a form's cup (slot 2): nothing on the entry's update day. */
static void start_slot(void)
{
    if (!own_day) {
        rt_ret_cdecl(1);
        return;
    }
    rt_jump(F_START_SEASON);
}

void season_cup_forms_slots(uint32_t vtable) { season_comps_set_slot(vtable, 2, "cup_forms_start", start_slot); }

/* The edition after `year` that starts now, or 0: its first match lies in the year of the edition, the one before or the
 * one after, so only the editions near the game year are asked. A first step that comes before the end of the edition
 * before (the qualifying round of the Copa do Nordeste of 2019, in April 2018) starts late: it moves on (step_days), up
 * to the second step's days. */
static int edition_due(const char *file, int year, long *until)
{
    int game = (int16_t)rd16(g_mem, GAME_DATE + 2);
    for (int y = game - 2; y <= game + 1; y++) {
        const CupForm *f = y > year ? form_for(file, y) : NULL;
        if (!f) continue;
        long first = season_cup_form_abs(&f->step[0].day[0], y), now = today();
        *until = f->steps > 1 ? season_cup_form_abs(&f->step[1].day[0], y) : first;
        if (now < first - START_LEAD || now >= *until) continue;
        if (!season_changing_rules() || season_new_cup_held(file, y) == 1) return y;
    }
    return 0;
}

/* The first edition whose news belongs to the season change of season s of the cup's entry: s, or s + 1 when the day of
 * edition s is past (a calendar-year cup of a July entry). An edition that is not played has the day of the last form. */
int season_cup_forms_news_edition(const char *file, int s)
{
    for (int e = s; e > s - 30; e--) {
        const CupForm *f = season_cup_form(file, form_edition(file, e));
        if (f) return season_cup_form_abs(&f->step[0].day[0], s) <= today() ? s + 1 : s;
    }
    return s;
}

int season_cup_forms_starting(void) { return own_day; }

void season_cup_forms_day(void)
{
    if (!season_game()) return;
    for (int i = 0; i < season_comp_def_count && !rt_unwinding; i++) {
        const SeasonCompDef *d = season_comp_defs[i];
        if (!d || !season_cup_form_is(d->file)) continue;
        uint32_t cup = season_comps_object(d);
        if (!rd(cup)) continue;
        long until = 0;
        int year = year_of(cup), next = edition_due(d->file, year, &until);
        if (!next) continue;
        const char *why = NULL;
        Cpu saved = cpu;
        if (!season_new_cups_clubs_ready(d->file, next, rd32(g_mem, cup + CUP_RECORD))) {
            why = "its clubs are not in the game";
        } else if (!rt_unwinding) {
            wr16(g_mem, cup + CUP_YEAR, (uint16_t)(next - 1));
            own_day = 1;
            int ok = season_change_late_start(cup);
            own_day = 0;
            if (!rt_unwinding && !ok) {                 /* not complete yet: the next day asks again */
                wr16(g_mem, cup + CUP_YEAR, (uint16_t)year);
                why = "the edition before is not complete";
            }
        }
        if (rt_unwinding) return;
        cpu = saved;
        if (why && today() == until - 1) fprintf(stderr, "recomp: cup forms: %s %d does not start: %s\n", d->file, next, why);
        if (!why) fprintf(stderr, "recomp: cup forms: %s starts the edition %d (after %d)\n", d->file, year_of(cup), year);
    }
}
