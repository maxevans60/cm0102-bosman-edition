/* The cup engine by season (0.7.4 slice 5, L8, issue 142; spec docs/specs/2026-12-01-release-0.7.4-spec.md, slice 5;
 * the row format and the call: the research notes, "The cup engine"). */
#include "win.h"
#include "season_english.h"
#include "../rt_host.h"
#include "season.h"
#include "season_change.h"
#include "season_cups.h"
#include "season_rules.h"
#include "season_shape.h"
#include "season_cup_engine.h"
#include "season_cup_fields.h"
#include "season_clubs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_STAGES 0xcu            /* Comp ** */
#define COMP_STAGE_COUNT 0x2cu      /* s32 */
#define COMP_STAGE_NOW 0x30u        /* s32 */
#define COMP_YEAR 0x40u             /* s16 */
#define COMP_RECORD 0x4u
#define LEAGUE_CLUBS 0x3eu          /* s16 clubs of the object's own table */
#define LEAGUE_TABLE 0xb1u          /* the object's own table, 0x3b bytes a row */
#define CUP_ROUNDS 0xa3u          /* a Cup: its round table */
#define CUP_LIST 0xeeu              /* ItaCup and HolCup: the entrants (club pointers) */
#define CUP_LIST_COUNT 0xf2u        /* s32 */
#define CUP_TEAMS 0x3eu             /* a Cup: s16 clubs of the list */
#define CUP_TEAM_LIST 0xa7u         /* a Cup: 6 bytes a club */
#define CUP_ROUND_COUNT 0x3cu
#define ROUND_SIZE 0x68u
#define CUP_STAGE_VTABLE 0x00969468u
#define VT_CREATE_SCHEDULE 0x3cu    /* create_round_table / create_schedule (stage, short *count, short *first, out) */

#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_COUNT_LESS 0xae2350u   /* the clubs are [0xae235c] - 2 * [0xae2350] */
#define CLUB_SIZE 0x245u
#define CLUB_NATION 0x53u
#define CLUB_DIVISION 0x57u
#define CLUB_REPUTATION 0x80u
#define CLUB_NAME 0x4u
#define CLUB_SHORT 0x38u
#define CLUB_LAST_DIVISION 0x5bu
#define CLUB_LAST_POSITION 0x5fu    /* s8, its last league place (League::record_final_positions 0x68aa30) */
#define RECORD_NAME 0x4u
#define RECORD_LEVEL 0x69u
#define RECORD_NATION 0x5du
#define NO_LEVEL (-1000)
#define MAX_CLUBS 512

#define F_MALLOC 0x00944e46u
#define F_FREE 0x009452cau
#define F_NEW 0x00944cf1u
#define F_CUP_STAGE 0x00522e00u     /* Cup_Stage::Cup_Stage, thiscall, 15 arguments */

typedef SeasonLeagueCup LeagueCup;

static const LeagueCup league_cups[] = {
    {"ita_cup", 0x0096c318u, 7, 8, 0xec},           /* ItaCup: slot 7 (0x63fa28), +0x2c 8 (0x63e982), 0x63f25f */
    {"hol_cup", 0x0096b7b8u, 0x13, 0x14, 0xec},     /* HolCup: slot 0x13 (0x5f476d), +0x2c 0x14 (0x5f34d8), 0x5f3d79 */
    /* 0.7.4 slice 23. */
    {"ita_c_cup", 0x0096c264u, 0xf, 0x10, 0x127},
    {"gre_cup", 0x0096b4b4u, 0xa, 0xb, 0xec},
    /* 0.7.4 slice 24. */
    {"wel_lge_cup", 0x00971034u, 5, 6, 0xb1},
    {"kor_league_cup", 0x0096ce84u, 1, 2, 0x127},
};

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
    if (readable(p) && !rt_unwinding) call_cdecl(F_FREE, 1, a);
}

static int engine_on(void)
{
    const char *v = getenv("RECOMP_CUPS");
    return season_code_on() && !(v && !strcmp(v, "off"));
}

/* The season whose row a cup takes: its year (+0x40) with changing rules on, the start year with them off. */
static int cup_season(uint32_t cup) { return season_rule_year((int16_t)rd16(g_mem, cup + COMP_YEAR)); }

const SeasonCupRow *season_cup_engine_lookup(const char *file, int season)
{
    const SeasonCupRow *row = season_cups_row(file, season);
    return season_cup_engine_row(row) && !season_rules_count() ? NULL : row;
}

static const SeasonCupRow *engine_row_of(uint32_t cup)
{
    if (!engine_on() || !readable(cup)) return NULL;
    const SeasonCupRow *row = season_cup_engine_lookup(season_change_file(cup), cup_season(cup));
    return season_cup_engine_row(row) ? row : NULL;
}

/* ---- Clubs ---- */

static int level_of(uint32_t club)
{
    uint32_t d = rd32(g_mem, club + CLUB_DIVISION);
    return readable(d) ? (int16_t)rd16(g_mem, d + RECORD_LEVEL) : NO_LEVEL;
}

static int nation_id(uint32_t club)
{
    uint32_t n = rd32(g_mem, club + CLUB_NATION);
    return readable(n) ? (int32_t)rd32(g_mem, n) : -1;
}

/* 1 for a club that the top-up gives no virtual player to (top_up_club_squad 0x90dae0: club id [0x9d00a8] at
 * 0x90db40, [0x9d00a4] at 0x90db54). */
static int never_topped_up(uint32_t club)
{
    uint32_t id = rd32(g_mem, club);
    return id == rd32(g_mem, 0x9d00a8u) || id == rd32(g_mem, 0x9d00a4u);
}

/* A second team or a side of a reserve division ("Reserve" of the databases): not an entrant to add. */
static int second_team(uint32_t club)
{
    uint32_t d = rd32(g_mem, club + CLUB_DIVISION);
    return (season_clubs_reserve_name(season_english_field(club, CLUB_NAME)) && strcmp(season_english_field(club, CLUB_NAME), "Willem II")) ||
           (readable(d) && !strncmp(season_english_name(d), "Reserve", 7));
}

/* The nation whose football a club belongs to: the nation of its division (the division record's nation, +0x5d), or
 * its own with no division. */
static uint32_t football_nation(uint32_t club)
{
    uint32_t d = rd32(g_mem, club + CLUB_DIVISION), n = readable(d) ? rd32(g_mem, d + RECORD_NATION) : 0;
    return readable(n) ? n : rd32(g_mem, club + CLUB_NATION);
}

/* Below 0 when club a is weaker than b: the lower division level (record +0x69; no division lowest), then the lower
 * reputation (+0x80). */
static int strength_cmp(uint32_t a, uint32_t b)
{
    int la = level_of(a), lb = level_of(b);
    if (la != lb) return la < lb ? -1 : 1;
    int ra = (int16_t)rd16(g_mem, a + CLUB_REPUTATION), rb = (int16_t)rd16(g_mem, b + CLUB_REPUTATION);
    return ra < rb ? -1 : ra > rb;
}

/* Insertion sort (stable, a list of at most MAX_CLUBS): the weakest first, or the strongest first. */
static void sort_clubs(uint32_t *c, int n, int strongest_first)
{
    for (int i = 1; i < n; i++)
        for (int k = i; k > 0; k--) {
            int d = strength_cmp(c[k - 1], c[k]);
            if (strongest_first ? d >= 0 : d <= 0) break;
            uint32_t t = c[k];
            c[k] = c[k - 1], c[k - 1] = t;
        }
}

/* The clubs of the class's list (+0xee, +0xf2 places). */
static int gather(uint32_t self, uint32_t *out)
{
    uint32_t list = rd32(g_mem, self + CUP_LIST);
    int count = (int32_t)rd32(g_mem, self + CUP_LIST_COUNT), n = 0;
    for (int i = 0; readable(list) && i < count && i < MAX_CLUBS && n < MAX_CLUBS; i++) {
        uint32_t club = rd32(g_mem, list + 4u * (uint32_t)i);
        int dup = 0;
        for (int k = 0; k < n && !dup; k++) dup = out[k] == club;
        if (readable(club) && !dup) out[n++] = club;
    }
    return n;
}

/* The nation of the football of most clubs of the list: the first club may be a foreign one. */
static uint32_t most_nation(const uint32_t *out, int n)
{
    int votes = 0;
    uint32_t nation = 0;
    for (int i = 0; i < n; i++) {
        int same = 0;
        uint32_t f = football_nation(out[i]);
        for (int j = 0; j < n; j++) same += football_nation(out[j]) == f;
        if (same > votes) votes = same, nation = f;
    }
    return nation;
}

/* A club of the nation's football that the top-up can fill. A club with no nation of its own gets no virtual player
 * (0x90db33). */
static int can_play(uint32_t club, uint32_t nation)
{
    return football_nation(club) == nation && !never_topped_up(club) && nation_id(club) >= 0;
}

/* A club that can enter as a club of the nation. */
static int can_enter(uint32_t club, uint32_t nation) { return can_play(club, nation) && !second_team(club); }

/* ---- The field. */
#define FIELD_POOL 2048

int season_cup_engine_field(uint32_t cup, uint32_t *out, int n, int want)
{
    const char *file = season_change_file(cup);
    const SeasonCupField *f = season_cup_field(file, cup_season(cup));
    const SeasonCupFieldNames *names = season_cup_field_named(file, cup_season(cup));
    uint32_t nation = f ? most_nation(out, n) : 0, table = rd32(g_mem, CLUBS);
    if (!readable(nation) || !readable(table)) return 0;
    static SeasonCupFieldPick pool[FIELD_POOL];
    int total = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, CLUB_COUNT_LESS), m = 0, got[4] = {0};
    for (int k = 0; k < total && k < 200000 && m < FIELD_POOL; k++) {
        uint32_t c = table + CLUB_SIZE * (uint32_t)k;
        if (!can_play(c, nation)) continue;
        int real = season_cup_field_names_club(names, season_english_field(c, CLUB_NAME));
        if (!real && (second_team(c) || season_cup_field_second(season_english_field(c, CLUB_NAME)) ||
                      season_cup_field_second(season_english_field(c, CLUB_SHORT))))
            continue;
        uint32_t d = rd32(g_mem, c + CLUB_DIVISION);
        const char *div = readable(d) ? season_change_data_name(d) : NULL;
        SeasonCupFieldPick p = {c, season_cup_field_division(f->full, div), season_cup_field_division(f->near, div),
                                real, level_of(c), (int16_t)rd16(g_mem, c + CLUB_REPUTATION), 0, 0};
        pool[m++] = p;
    }
    m = season_cup_field_pick(pool, m, want < MAX_CLUBS ? want : MAX_CLUBS);
    for (int i = 0; i < m; i++) out[i] = pool[i].club, got[pool[i].group]++;
    char what[120];
    snprintf(what, sizeof what, "the field: %d clubs of %d, %d of the divisions that enter, %d named, %d filled", m, want,
             got[0], got[1], got[2] + got[3]);
    season_cup_engine_log(cup, what);
    return m;
}

int season_cup_engine_field_fit(uint32_t cup, uint32_t *out, int n, int total)
{
    return total < n ? season_cup_engine_field(cup, out, n, total) : n;
}

int season_cup_engine_has_field(uint32_t cup) { return season_cup_field(season_change_file(cup), cup_season(cup)) != NULL; }

/* The list the strongest first turned round: the weakest first, as the engine's lists stand. */
void season_cup_engine_turn(uint32_t *clubs, int n)
{
    for (int i = 0; i < n / 2; i++) {
        uint32_t t = clubs[i];
        clubs[i] = clubs[n - 1 - i], clubs[n - 1 - i] = t;
    }
}

/* The clubs to add for want of clubs stay at or below the strongest division of the list: the Scottish Challenge Cup
 * holds no Premiership club, so it gets none (0.7.4 slice 24). */
int season_cup_engine_more(uint32_t *out, int n, int want)
{
    if (n >= want || n == 0) return n;
    int most = NO_LEVEL;
    uint32_t nation = most_nation(out, n);
    if (!readable(nation)) return n;
    for (int i = 0; i < n; i++)
        if (football_nation(out[i]) == nation && level_of(out[i]) > most) most = level_of(out[i]);
    uint32_t table = rd32(g_mem, CLUBS);
    int clubs = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, CLUB_COUNT_LESS);
    while (n < want && n < MAX_CLUBS && readable(table)) {
        uint32_t best = 0;
        for (int k = 0; k < clubs && k < 200000; k++) {
            uint32_t c = table + CLUB_SIZE * (uint32_t)k;
            if (!can_enter(c, nation) || level_of(c) > most) continue;
            int in = 0;
            for (int j = 0; j < n && !in; j++) in = out[j] == c;
            if (!in && (!best || strength_cmp(c, best) > 0)) best = c;
        }
        if (!best) break;
        out[n++] = best;
    }
    return n;
}

/* ---- The table ---- */

static int when_of(uint32_t rec, uint32_t day_at, int year)
{
    return season_cup_day_serial(year + (int8_t)g_mem[rec + day_at + 2], (int16_t)rd16(g_mem, rec + day_at));
}

static void set_when(uint32_t rec, uint32_t day_at, int serial, int year)
{
    int y = 0, d = 0;
    season_cup_day_split(serial, &y, &d);
    wr16(g_mem, rec + day_at, (uint16_t)d);
    g_mem[rec + day_at + 2] = (uint8_t)(int8_t)(y - year);
}

/* The engine's table of the row (entry: the row's, or the fitted layout) from the class table tmpl of c rounds, in a
 * new block of the game's heap; 0 when the rounds do not fit the class's dates. */
static uint32_t build_table(uint32_t tmpl, int c, const SeasonCupRow *row, const int16_t *entry, int year)
{
    int rounds = row->rounds;
    if (c < 1 || c > SEASON_CUP_ENGINE_MAX || !readable(tmpl) || !readable(tmpl + (uint32_t)c * ROUND_SIZE)) return 0;
    SeasonCupWhen tw[SEASON_CUP_ENGINE_MAX], w[SEASON_CUP_ENGINE_MAX];
    int span[SEASON_CUP_ENGINE_MAX];
    for (int k = 0; k < c; k++) {
        uint32_t rec = tmpl + (uint32_t)k * ROUND_SIZE;
        tw[k].draw = when_of(rec, 0, year);
        tw[k].match = when_of(rec, 3, year);
        tw[k].last = tw[k].match + (g_mem[rec + 0x21] == 2 ? g_mem[rec + 0x22] : 0);
    }
    uint32_t t = game_malloc((uint32_t)rounds * ROUND_SIZE);
    if (!t) return 0;
    for (int r = 0; r < rounds; r++) {
        uint32_t at = t + (uint32_t)r * ROUND_SIZE;
        memcpy(g_mem + at, g_mem + tmpl + (uint32_t)season_cup_engine_source(rounds, c, r) * ROUND_SIZE, ROUND_SIZE);
        SeasonCupRound x = {(uint16_t)rd16(g_mem, at + 0x0d), (uint16_t)rd16(g_mem, at + 0x0f), g_mem[at + 0x20],
                            g_mem[at + 0x21], g_mem[at + 0x22]};
        season_cups_apply(row->types[r], &x);
        /* No fixed bracket (0x200): the ties of each round are drawn (map_fixture_tree 0x518dc6, draw 0x51c5e4). */
        wr16(g_mem, at + 0x0d, (uint16_t)(x.first & ~0x200u));
        wr16(g_mem, at + 0x0f, x.deciding);
        g_mem[at + 0x20] = x.replays;
        g_mem[at + 0x21] = x.legs;
        g_mem[at + 0x22] = x.days;
        span[r] = x.legs == 2 ? x.days : 0;
    }
    if (row->dates ? season_cup_row_dates(row, year, &tw[c - 1], w, span) != rounds
                   : !season_cup_engine_when(tw, c, rounds, span, w)) {
        game_free(t);
        return 0;
    }
    int first = 0;
    for (int r = 0; r < rounds; r++) {
        uint32_t at = t + (uint32_t)r * ROUND_SIZE;
        int teams = season_cup_engine_teams(entry, rounds, r), fresh = entry[r] > 0 ? entry[r] : 0, code = season_cup_engine_code(rounds, r);
        wr16(g_mem, at + 0x07, (uint16_t)code);
        wr16(g_mem, at + 0x09, (uint16_t)r);
        g_mem[at + 0x17] = (uint8_t)(code >= 120 ? 6 : 4);     /* 4 before the quarter-finals, 6 from them */
        wr16(g_mem, at + 0x18, (uint16_t)teams);
        wr16(g_mem, at + 0x1a, (uint16_t)(teams / 2));
        wr16(g_mem, at + 0x1c, (uint16_t)fresh);
        wr16(g_mem, at + 0x1e, (uint16_t)first);
        set_when(at, 0, w[r].draw, year);
        set_when(at, 3, w[r].match, year);
        if (row->dates && g_mem[at + 0x21] == 2 && span[r]) g_mem[at + 0x22] = (uint8_t)span[r];
        first += fresh;
    }
    return t;
}

static void log_line(uint32_t cup, const char *what)
{
    int y = (int16_t)rd16(g_mem, cup + COMP_YEAR);
    fprintf(stderr, "recomp: cup engine: %s %d/%02d: %s\n", season_change_file(cup), y, (y + 1) % 100, what);
}

/* ---- Shared with the phases (season_cup_engine.h) ---- */

int season_cup_engine_template;

int season_cup_engine_readable(uint32_t p) { return readable(p); }
int season_cup_engine_on(void) { return engine_on(); }
const SeasonCupRow *season_cup_engine_row_of(uint32_t cup) { return engine_row_of(cup); }
uint32_t season_cup_engine_call(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    return self ? call_this(fn, self, nargs, args) : call_cdecl(fn, nargs, args);
}
uint32_t season_cup_engine_malloc(uint32_t size) { return game_malloc(size); }
void season_cup_engine_free(uint32_t p) { game_free(p); }
int season_cup_engine_strength(uint32_t a, uint32_t b) { return strength_cmp(a, b); }
void season_cup_engine_sort(uint32_t *clubs, int n, int strongest_first) { sort_clubs(clubs, n, strongest_first); }
void season_cup_engine_log(uint32_t cup, const char *what) { log_line(cup, what); }
int season_cup_engine_when_of(uint32_t rec, uint32_t day_at, int year) { return when_of(rec, day_at, year); }
void season_cup_engine_set_when(uint32_t rec, uint32_t day_at, int serial, int year)
{
    set_when(rec, day_at, serial, year);
}

/* The place of a club in the last season of the division it plays in now. */
static int last_place(uint32_t club)
{
    int p = (int8_t)g_mem[club + CLUB_LAST_POSITION];
    return p < 1 || rd32(g_mem, club + CLUB_LAST_DIVISION) != rd32(g_mem, club + CLUB_DIVISION) ? 127 : p;
}

/* 1 for a club that the page names and whose real club is not in the list under another name. */
static int named_free(const SeasonCupFieldNames *names, uint32_t club, const uint32_t *list, int n)
{
    int x = season_cup_field_names_club(names, season_english_field(club, CLUB_NAME));
    for (int i = 0; i < n && x; i++)
        if (season_cup_field_names_club(names, season_english_field(list[i], CLUB_NAME)) == x) return 0;
    return x != 0;
}

/* The clubs of an entrant rule (season_cup_engine_who) for a nation, the strongest word first; 0 when a word finds
 * too few clubs. */
static int who_clubs(uint32_t cup, uint32_t some_club, const char *who, uint32_t *out)
{
    int want[SEASON_CUP_WHO_MAX], at[SEASON_CUP_WHO_MAX], plus[SEASON_CUP_WHO_MAX];
    int words = season_cup_engine_who(who, want, at, plus), n = 0, nation = nation_id(some_club);
    const SeasonCupFieldNames *names = season_cup_field_named(season_change_file(cup), cup_season(cup));
    uint32_t table = rd32(g_mem, CLUBS);
    int clubs = (int)rd32(g_mem, CLUB_COUNT) - 2 * (int)rd32(g_mem, CLUB_COUNT_LESS);
    if (nation < 0 || !readable(table)) return 0;
    for (int w = 0; w < words; w++) {
        int level = 32767;                              /* the level of rank at[w] */
        for (int rank = 0; rank < at[w]; rank++) {
            int next = NO_LEVEL;
            for (int k = 0; k < clubs && k < 200000; k++) {
                uint32_t c = table + CLUB_SIZE * (uint32_t)k;
                if (nation_id(c) == nation && level_of(c) < level && level_of(c) > next) next = level_of(c);
            }
            if (next == NO_LEVEL) return 0;
            level = next;
        }
        for (int i = 0; i < want[w] && n < MAX_CLUBS; i++) {
            uint32_t best = 0;
            for (int k = 0; k < clubs && k < 200000; k++) {
                uint32_t c = table + CLUB_SIZE * (uint32_t)k;
                if (nation_id(c) != nation || (plus[w] ? level_of(c) > level : level_of(c) != level)) continue;
                int in = 0;
                for (int j = 0; j < n && !in; j++) in = out[j] == c;
                if (in || second_team(c) || never_topped_up(c)) continue;
                int pc = last_place(c), pb = best ? last_place(best) : 127;
                if (plus[w] && best) {
                    int nc = named_free(names, c, out, n), nb = named_free(names, best, out, n);
                    if (nc != nb) {
                        if (nc) best = c;
                        continue;
                    }
                }
                if (!best || (!plus[w] && pc != pb ? pc < pb : strength_cmp(c, best) > 0)) best = c;
            }
            if (!best) return plus[w] ? n : 0;          /* a last word of fewer clubs: a smaller first round */
            out[n++] = best;
        }
    }
    return n;
}

/* The entrant list of a Cup class follows a knockout row (0.7.4 slice 23, X17 and C12): the class's clubs and, when
 * the row holds more, the nation's other clubs with a squad; the strongest `want` of them. */
static int follow_row(uint32_t cup, const SeasonCupRow *row, int16_t *layout)
{
    uint32_t clubs[MAX_CLUBS], list = rd32(g_mem, cup + CUP_TEAM_LIST);
    int count = (int16_t)rd16(g_mem, cup + CUP_TEAMS), n = 0, want = season_cup_engine_clubs(row->entry, row->rounds);
    for (int i = 0; readable(list) && i < count && i < MAX_CLUBS; i++) {
        uint32_t club = rd32(g_mem, list + 6u * (uint32_t)i);
        int dup = 0;
        for (int k = 0; k < n && !dup; k++) dup = clubs[k] == club;
        if (readable(club) && !dup) clubs[n++] = club;
    }
    uint32_t rule[MAX_CLUBS];
    int named = n && row->who ? who_clubs(cup, clubs[0], row->who, rule) : 0;
    if (n && row->who && !named)
        log_line(cup, "the entrant rule finds too few clubs, the strongest clubs enter");
    if (named) {
        n = named;
        memcpy(clubs, rule, (size_t)n * sizeof clubs[0]);
    }
    int field = named ? 0 : season_cup_engine_field(cup, clubs, n, want);
    if (field) n = field;
    if (!named && !field && n == want && n == count) {
        for (int r = 0; r < SEASON_CUP_ENGINE_MAX; r++) layout[r] = row->entry[r];
        return n;                                       /* the class's list is the row's: as slice 5 */
    }
    if (!named && !field) n = season_cup_engine_more(clubs, n, want);
    if (rt_unwinding) return 0;
    int total = season_cup_engine_fit(row->entry, row->rounds, n, layout);
    if (!total) return 0;
    if (field) season_cup_engine_field_fit(cup, clubs, n, total);
    if (named || field) {                               /* the strongest first: turned round */
        season_cup_engine_turn(clubs, total);
    } else {
        sort_clubs(clubs, n, 1);
        sort_clubs(clubs, total, 0);
    }
    uint32_t mine = game_malloc(6u * (uint32_t)total);
    if (!mine) return 0;
    for (int i = 0; i < total; i++) {
        wr32(g_mem, mine + 6u * (uint32_t)i, clubs[i]);
        g_mem[mine + 6u * (uint32_t)i + 4] = 1;
    }
    game_free(list);
    if (rt_unwinding) return 0;
    wr32(g_mem, cup + CUP_TEAM_LIST, mine);
    wr16(g_mem, cup + CUP_TEAMS, (uint16_t)total);
    return total;
}

/* ---- A Cup class ---- */

int season_cup_engine_table(uint32_t cup, uint32_t count_ptr, const SeasonCupRow *row)
{
    if (!engine_on() || !season_cup_engine_row(row) || !readable(count_ptr) || season_cup_engine_template) return 0;
    if (season_cup_engine_groups_row(row)) return season_cup_phases_table(cup, count_ptr, row);  /* slice 23 */
    uint32_t tmpl = cpu.eax;
    int c = (int16_t)rd16(g_mem, count_ptr), want = season_cup_engine_clubs(row->entry, row->rounds), n = 0;
    int setup = count_ptr == cup + CUP_ROUND_COUNT;
    char what[160];
    if (c < 1 || c > SEASON_CUP_ENGINE_MAX || !readable(tmpl)) return 0;
    int16_t layout[SEASON_CUP_ENGINE_MAX];
    if (setup) {
        n = follow_row(cup, row, layout);
        if (rt_unwinding) return 0;
    } else {
        /* A read of the dates: the list of the season is made, the first round as it holds it. */
        n = season_cup_engine_fit(row->entry, row->rounds, (int16_t)rd16(g_mem, cup + CUP_TEAMS), layout);
    }
    if (!n) {
        if (setup) {
            snprintf(what, sizeof what, "not applied: too few clubs for the row of %d", want);
            log_line(cup, what);
        }
        return 0;
    }
    int year = (int16_t)rd16(g_mem, cup + COMP_YEAR);
    uint32_t t = build_table(tmpl, c, row, layout, year);
    if (rt_unwinding) return 0;
    if (!t) {
        snprintf(what, sizeof what, "not applied: %d rounds do not fit the class's dates", row->rounds);
        log_line(cup, what);
        return 0;
    }
    game_free(tmpl);
    if (rt_unwinding) return 0;
    cpu.eax = t;
    wr16(g_mem, count_ptr, (uint16_t)row->rounds);
    season_shape_cup(cup, year, row->rounds, 0);
    /* One line for the cup's own table (Cup::set_up_rounds 0x4c15f0 passes +0x3c), none for a read of the dates
     * (Comp::build_match_date_list 0x48d500 passes its own count). */
    if (setup) {
        int len = snprintf(what, sizeof what, "%d rounds, %d clubs%s, ties", row->rounds, n,
                           n == want ? "" : " (the row's first round smaller for want of clubs)");
        for (int r = 0; r < row->rounds && len < (int)sizeof what; r++)
            len += snprintf(what + len, sizeof what - (size_t)len, " %d",
                            season_cup_engine_teams(layout, row->rounds, r) / 2);
        log_line(cup, what);
    }
    return 1;
}

void season_cup_engine_order(uint32_t cup)
{
    if (!readable(cup) || rd32(g_mem, cup) == CUP_STAGE_VTABLE) return;
    const SeasonCupRow *row = engine_row_of(cup);
    /* A row with groups (season_cup_phases.c), an entrant rule or a field (follow_row) wrote its list in order. */
    if (!row || season_cup_engine_groups_row(row) || row->who || season_cup_engine_has_field(cup) || (int16_t)rd16(g_mem, cup + CUP_ROUND_COUNT) != row->rounds) return;
    uint32_t list = rd32(g_mem, cup + CUP_TEAM_LIST), t = rd32(g_mem, cup + CUP_ROUNDS);
    int n = (int16_t)rd16(g_mem, cup + CUP_TEAMS), places = 0;
    for (int r = 0; readable(t) && r < row->rounds; r++) places += (int16_t)rd16(g_mem, t + (uint32_t)r * ROUND_SIZE + 0x1c);
    if (!readable(list) || n != places || n > MAX_CLUBS) return;
    uint8_t entry[6];
    for (int i = 1; i < n; i++)                         /* stable: the class's order among equal clubs stays */
        for (int k = i; k > 0; k--) {
            uint32_t a = list + 6u * (uint32_t)(k - 1), b = a + 6u;
            uint32_t ca = rd32(g_mem, a), cb = rd32(g_mem, b);
            if (!readable(ca) || !readable(cb) || strength_cmp(ca, cb) <= 0) break;
            memcpy(entry, g_mem + a, 6);
            memcpy(g_mem + a, g_mem + b, 6);
            memcpy(g_mem + b, entry, 6);
        }
}

/* ---- The draw of a round within two regions or between two halves. */
typedef struct {
    int16_t place, round, tie;
    uint32_t club;
} Side;

static void write_sides(uint32_t cup, uint32_t ties, int round, const Side *e, int n)
{
    uint32_t all = rd32(g_mem, cup + 0xadu);
    for (int i = 0; i < n; i++) {
        int t = i / 2, s = i % 2;
        uint32_t tie = ties + 0x35u * (uint32_t)t;
        wr16(g_mem, tie + 2u * (uint32_t)s, (uint16_t)e[i].place);
        wr16(g_mem, tie + 0xeu + 2u * (uint32_t)s, (uint16_t)e[i].round);
        wr16(g_mem, tie + 0xau + 2u * (uint32_t)s, (uint16_t)e[i].tie);
        if (e[i].round < 0) continue;
        uint32_t from = rd32(g_mem, all + 4u * (uint32_t)e[i].round) + 0x35u * (uint32_t)e[i].tie;
        wr16(g_mem, from + 0x12u, (uint16_t)round);
        wr16(g_mem, from + 6u, (uint16_t)t);
        wr16(g_mem, from + 8u, s ? 0 : 1);
    }
}

/* The section of the club at a place of the list (recs: the rounds): 1 north, 0 south. */
static int north_section(uint32_t recs, int rounds, uint32_t list, int count, int place)
{
    int won = 0;                                        /* the winners of the north from the round before */
    for (int r = 0; r < rounds; r++) {
        uint32_t rec = recs + ROUND_SIZE * (uint32_t)r;
        int first = (int16_t)rd16(g_mem, rec + 0x1eu), n = (int16_t)rd16(g_mem, rec + 0x1cu);
        int half = (int16_t)rd16(g_mem, rec + 0x18u) / 2, north = half - half % 2 - won;
        if (n < 0) n = 0;
        if (north < 0) north = 0;
        if (north > n) north = n;
        won = (won + north) / 2;
        if (place < first || place >= first + n || first + n > count || n > MAX_CLUBS) continue;
        uint32_t clubs[MAX_CLUBS], club = rd32(g_mem, list + 6u * (uint32_t)place);
        for (int i = 0; i < n; i++) clubs[i] = rd32(g_mem, list + 6u * (uint32_t)(first + i));
        season_cup_north_first(clubs, n, north);
        for (int i = 0; i < north; i++)
            if (clubs[i] == club) return 1;
        return 0;
    }
    return 0;
}

void season_cup_engine_drawn(uint32_t cup, int round)
{
    if (!engine_on() || !readable(cup) || round < 0) return;
    /* The parent of a Cup_Stage: the object of its record. */
    uint32_t parent = cup, rec = rd32(g_mem, cup + COMP_RECORD), objs = rd32(g_mem, 0xadadfcu);
    int stage = rd32(g_mem, cup) == CUP_STAGE_VTABLE, id = readable(rec) ? (int32_t)rd32(g_mem, rec) : -1;
    if (stage) {
        if (id < 0 || id >= (int32_t)rd32(g_mem, 0xadadf8u) || !readable(objs)) return;
        parent = rd32(g_mem, objs + 4u * (uint32_t)id);
        if (!readable(parent)) return;
    }
    const SeasonCupRow *row = engine_row_of(parent);
    int plain = row && !season_cup_engine_groups_row(row);
    int regional = (plain && round < row->regions) || (stage && season_cup_groups_regional(parent, cup, round));
    int paired = !regional && stage && round == 0 && row && !plain && season_cup_phases_paired(parent, (int8_t)g_mem[cup + 0x44]);
    int bracket = !regional && !paired && stage && round == 0 && row && !plain &&
                  season_cup_phases_bracket(parent, (int8_t)g_mem[cup + 0x44]);
    int away = stage && season_cup_groups_guests_away(parent, cup);
    if (!regional && !paired && !bracket && !away) return;
    uint32_t recs = rd32(g_mem, cup + CUP_ROUNDS), all = rd32(g_mem, cup + 0xadu), list = rd32(g_mem, cup + CUP_TEAM_LIST);
    if (!readable(recs) || !readable(all) || !readable(list) || round >= (int16_t)rd16(g_mem, cup + CUP_ROUND_COUNT)) return;
    uint32_t ties = rd32(g_mem, all + 4u * (uint32_t)round);
    int n = 2 * (int16_t)rd16(g_mem, recs + ROUND_SIZE * (uint32_t)round + 0x1au), count = (int16_t)rd16(g_mem, cup + CUP_TEAMS);
    static Side e[MAX_CLUBS];
    if (!readable(ties) || n < (away || bracket ? 2 : 4) || n > MAX_CLUBS) return;
    for (int i = 0; i < n; i++) {
        uint32_t tie = ties + 0x35u * (uint32_t)(i / 2);
        int s = i % 2;
        e[i].place = (int16_t)rd16(g_mem, tie + 2u * (uint32_t)s);
        e[i].round = (int16_t)rd16(g_mem, tie + 0xeu + 2u * (uint32_t)s);
        e[i].tie = (int16_t)rd16(g_mem, tie + 0xau + 2u * (uint32_t)s);
        e[i].club = e[i].place >= 0 && e[i].place < count ? rd32(g_mem, list + 6u * (uint32_t)e[i].place) : 0;
        if (!readable(e[i].club)) {
            log_line(parent, "a round with a winner to come: an open draw");
            return;
        }
    }
    Side out[MAX_CLUBS];
    if (regional) {
        int m = 0, rounds = (int16_t)rd16(g_mem, cup + CUP_ROUND_COUNT), north[MAX_CLUBS];
        for (int i = 0; i < n; i++)
            north[i] = plain ? north_section(recs, rounds, list, count, e[i].place) : season_cup_groups_section(parent, e[i].club) == 0;
        for (int want = 1; want >= 0; want--)
            for (int i = 0; i < n; i++)
                if (north[i] == want) out[m++] = e[i];
    } else if (bracket) {
        /* 0.8.3 (X29): the ties of the list (season_cup_phases.c, bracket_clubs): place t at home to place n / 2 + t. */
        int m = 0;
        for (int t = 0; t < n / 2; t++)
            for (int s = 0; s < 2; s++)
                for (int i = 0; i < n; i++)
                    if (e[i].place == t + s * (n / 2)) out[m++] = e[i];
        if (m != n) return;
    } else if (away) {                                  /* a second team at home to a first team changes sides */
        for (int i = 0; i < n; i += 2) {
            int swap = season_clubs_reserve_name(season_english_field(e[i].club, CLUB_NAME)) &&
                       !season_clubs_reserve_name(season_english_field(e[i + 1].club, CLUB_NAME));
            out[i] = e[i + swap], out[i + 1] = e[i + 1 - swap];
        }
    } else {
        int half = n / 2, weak = 0, strong = 0;
        for (int i = 0; i < n; i++) {
            int below = 0;
            for (int k = 0; k < n; k++) below += e[k].place < e[i].place;
            if (below < half) out[2 * weak++] = e[i];
            else out[2 * strong++ + 1] = e[i];
        }
        if (weak != half) return;
        for (int t = 0; paired == 2 && t < half; t++)   /* the home side by chance: the shuffle's side of the weaker club */
            for (int i = 1; i < n; i += 2)
                if (e[i].place == out[2 * t].place) {
                    Side s = out[2 * t];
                    out[2 * t] = out[2 * t + 1], out[2 * t + 1] = s;
                    break;
                }
    }
    write_sides(cup, ties, round, out, n);
    char what[80];
    snprintf(what, sizeof what, "round %d drawn %s", round + 1, regional ? "within the regions" : bracket ? "as the bracket's ties" : away ? "with the guests away" : "between two halves");
    log_line(parent, what);
}

/* ---- The League classes: the Coppa Italia, the KNVB Cup, the Coppa Italia Serie C and the Greek Cup ---- */

static const LeagueCup *league_cup(uint32_t obj)
{
    if (!readable(obj)) return NULL;
    uint32_t vt = rd32(g_mem, obj);
    for (size_t i = 0; i < sizeof league_cups / sizeof league_cups[0]; i++)
        if (league_cups[i].vtable == vt) return &league_cups[i];
    return NULL;
}

const SeasonLeagueCup *season_cup_engine_league(uint32_t obj) { return league_cup(obj); }

/* The object plays the engine's knockout this season (+0x2c is 1 only then, or in a season of one title table, which is
 * a season of phases). */
static int ko_layout(uint32_t obj)
{
    return league_cup(obj) && (int32_t)rd32(g_mem, obj + COMP_STAGE_COUNT) == 1 && !season_cup_phases_owns(obj);
}

/* The object plays a season of the engine: its knockout (slice 5) or its phases (slice 23). */
static int engine_layout(uint32_t obj) { return ko_layout(obj) || (league_cup(obj) && season_cup_phases_owns(obj)); }

/* The rules report (season_report.c): the clubs of a League cup in a season of the engine, or -1. */
int season_cup_engine_report_clubs(uint32_t obj)
{
    if (!engine_layout(obj)) return -1;
    if (!ko_layout(obj)) return (int32_t)rd32(g_mem, obj + CUP_LIST_COUNT);
    uint32_t stages = rd32(g_mem, obj + COMP_STAGES);
    uint32_t ko = readable(stages) ? rd32(g_mem, stages) : 0;
    return readable(ko) ? (int16_t)rd16(g_mem, ko + LEAGUE_CLUBS) : -1;
}

int season_cup_engine_no_fixtures(uint32_t league)
{
    return engine_layout(league) && (int16_t)rd16(g_mem, league + LEAGUE_CLUBS) == 0;
}

static int build_ko(uint32_t self, const LeagueCup *k)
{
    const SeasonCupRow *row = engine_row_of(self);
    if (!row) return 0;
    if (season_cup_engine_groups_row(row)) return season_cup_phases_league_start(self, k);     /* slice 23 */
    int rounds = row->rounds, want = season_cup_engine_clubs(row->entry, rounds), year = (int16_t)rd16(g_mem, self + COMP_YEAR);
    char what[200];
    uint32_t clubs[MAX_CLUBS];
    int n = gather(self, clubs), field = season_cup_engine_field(self, clubs, n, want);
    n = field ? field : season_cup_engine_more(clubs, n, want);
    if (rt_unwinding) return 0;
    int16_t layout[SEASON_CUP_ENGINE_MAX];
    int total = season_cup_engine_fit(row->entry, rounds, n, layout);
    if (!total) {
        snprintf(what, sizeof what, "not applied: %d clubs for %d, the class's groups play", n, want);
        log_line(self, what);
        return 0;
    }
    if (!field) sort_clubs(clubs, n, 1);
    else season_cup_engine_field_fit(self, clubs, n, total);
    n = total;                                          /* the strongest `total` clubs */
    if (field) season_cup_engine_turn(clubs, n);        /* the weakest first: they play the first round */
    else sort_clubs(clubs, n, 0);
    /* The class's knockout table (create_schedule of the knockout stage; its wrap in season_kind_cups.c leaves an
     * engine season's table as the class makes it). */
    uint32_t cnt = game_malloc(8);
    if (!cnt) return 0;
    uint32_t a4[4] = {(uint32_t)k->ko_slot, cnt, cnt + 4, 0};
    uint32_t tmpl = call_this(rd32(g_mem, rd32(g_mem, self) + VT_CREATE_SCHEDULE), self, 4, a4);
    if (rt_unwinding) return 0;
    int c = (int16_t)rd16(g_mem, cnt), first_id = (int16_t)rd16(g_mem, cnt + 4);
    uint32_t t = build_table(tmpl, c, row, layout, year);
    game_free(tmpl);
    game_free(cnt);
    if (rt_unwinding) return 0;
    if (!t) {
        snprintf(what, sizeof what, "not applied: %d rounds do not fit the class's %d knockout dates, the groups play",
                 rounds, c);
        log_line(self, what);
        return 0;
    }
    uint32_t list = game_malloc(4u * (uint32_t)n), table = game_malloc(k->table_size);
    uint32_t sz[1] = {0xb2};                            /* operator new(0xb2) as 0x63f9b3 */
    uint32_t obj = list && table ? call_cdecl(F_NEW, 1, sz) : 0;
    if (rt_unwinding) return 0;
    if (!readable(obj)) {
        game_free(list);
        game_free(table);
        game_free(t);
        log_line(self, "not applied: no memory, the class's groups play");
        return 0;
    }
    for (int i = 0; i < n; i++) wr32(g_mem, list + 4u * (uint32_t)i, clubs[i]);
    /* The arguments of create_knockout_stage (0x63f9fc..0x63fa10): parent, clubs, list, rounds, record, round table,
     * year, stage, 1, first id, 0x14, 0 (Cup::map_fixture_tree, which reads +0x1c and +0x1e), 0, 0, no pots. */
    uint32_t args[15] = {self, (uint32_t)n, list, (uint32_t)rounds, rd32(g_mem, self + COMP_RECORD), t, (uint32_t)year,
                         0, 1, (uint32_t)first_id, 0x14, 0, 0, 0, 0};
    call_this(F_CUP_STAGE, obj, 15, args);
    if (rt_unwinding) return 0;
    game_free(list);
    game_free(t);
    if (rt_unwinding) return 0;
    /* The object's own group: no club, an empty table (as create_first_group_table's malloc(0xec)). */
    wr16(g_mem, self + LEAGUE_CLUBS, 0);
    wr32(g_mem, self + LEAGUE_TABLE, table);
    uint32_t stages = rd32(g_mem, self + COMP_STAGES);
    wr32(g_mem, stages, obj);
    wr32(g_mem, stages + 4u * (uint32_t)k->ko_slot, obj);
    wr32(g_mem, self + COMP_STAGE_COUNT, 1);
    wr32(g_mem, self + COMP_STAGE_NOW, 0);
    /* A first round made smaller for want of clubs keeps the real rounds and the rounds in which the strong clubs
     * enter. */
    season_shape_cup(self, year, rounds, 0);
    int len = snprintf(what, sizeof what, "a knockout of %d rounds, %d clubs (the row: %d)%s, ties", rounds, n, want,
                       n == want ? "" : ", the first round smaller for want of clubs");
    for (int r = 0; r < rounds && len < (int)sizeof what; r++)
        len += snprintf(what + len, sizeof what - (size_t)len, " %d", season_cup_engine_teams(layout, rounds, r) / 2);
    log_line(self, what);
    return 1;
}

/* A season of the class after an engine season: the class's stage count again; the copy of last season's knockout in
 * the class's slot is gone (start_new_season deleted it as slot 0, 0x63f42f). */
static void groups_again(uint32_t self, const LeagueCup *k)
{
    if ((int32_t)rd32(g_mem, self + COMP_STAGE_COUNT) == k->slots) return;
    int was_ko = ko_layout(self);
    uint32_t stages = rd32(g_mem, self + COMP_STAGES), want = 4u * (uint32_t)k->slots;
    if (readable(stages) && rt_is_block(stages) && rt_block_size(stages) < want) {
        uint32_t old = rt_block_size(stages), grown = game_malloc(want);
        if (rt_unwinding) return;
        if (!grown) return;                     /* no room: the count stays at the slots that the array has */
        memcpy(g_mem + grown, g_mem + stages, old);
        wr32(g_mem, self + COMP_STAGES, grown);
        game_free(stages);
        if (rt_unwinding) return;
        stages = grown;
        char what[80];
        snprintf(what, sizeof what, "the stage array grows from %u to %d slots", old / 4u, k->slots);
        log_line(self, what);
    }
    wr32(g_mem, self + COMP_STAGE_COUNT, (uint32_t)k->slots);
    if (was_ko && readable(stages)) wr32(g_mem, stages + 4u * (uint32_t)k->ko_slot, 0);
}

/* The object's own group (thiscall, no arguments, 1 or 0): in an engine season the knockout or the phases instead. */
static int first_group(void)
{
    uint32_t self = cpu.ecx;
    const LeagueCup *k = league_cup(self);
    if (!k || !readable(rd32(g_mem, self + COMP_STAGES))) return 0;
    /* An object that waits for ever (season_kind_cup_breaks.c) plays no season. */
    if ((int16_t)rd16(g_mem, self + COMP_YEAR) >= SEASON_CUPS_NEVER) return 0;
    groups_again(self, k);
    Cpu saved = cpu;
    int built = build_ko(self, k);
    if (rt_unwinding) return 1;
    cpu = saved;
    if (!built) return 0;
    rt_ret_stdcall(1, 0);
    return 1;
}

void o_0063f250(void);
RT_WRAP(0063f250, engine_ita_first_group)
{
    if (first_group() || rt_unwinding) return;
    o_0063f250();
}

void o_005f3d70(void);
RT_WRAP(005f3d70, engine_hol_first_group)
{
    if (first_group() || rt_unwinding) return;
    o_005f3d70();
}

/* ItaCCup::init_first_group 0x63d5e0 and GreCup::create_table 0x5e9260 (the own group, thiscall, 1 or 0; called by
 * the constructor at 0x63cd85 and 0x5e89e5 and by start_new_season at 0x63d84d and 0x5e94bd). */
void o_0063d5e0(void);
RT_WRAP(0063d5e0, engine_ita_c_first_group)
{
    if (first_group() || rt_unwinding) return;
    o_0063d5e0();
}

void o_005e9260(void);
RT_WRAP(005e9260, engine_gre_first_group)
{
    if (first_group() || rt_unwinding) return;
    o_005e9260();
}

/* 0.7.4 slice 24: the own group of WelLgeCup 0x926700 (called at 0x925fd5 and 0x92696d) and KorLeagueCup 0x66c770 (at
 * 0x66c045 and in start_new_season 0x66c900), thiscall, 1 or 0. */
void o_00926700(void);
RT_WRAP(00926700, engine_wel_first_group)
{
    if (first_group() || rt_unwinding) return;
    o_00926700();
}

void o_0066c770(void);
RT_WRAP(0066c770, engine_kor_first_group)
{
    if (first_group() || rt_unwinding) return;
    o_0066c770();
}

/* create_group_stage (thiscall, stage; 1 or 0): no group of the class in an engine season. */
static int no_class_group(void)
{
    if (!engine_layout(cpu.ecx)) return 0;
    rt_ret_stdcall(1, 1);
    return 1;
}

void o_0063f640(void);
RT_WRAP(0063f640, engine_ita_group_stage)
{
    if (!no_class_group()) o_0063f640();
}

void o_005f4220(void);
RT_WRAP(005f4220, engine_hol_group_stage)
{
    if (!no_class_group()) o_005f4220();
}

void o_0063d9e0(void);
RT_WRAP(0063d9e0, engine_ita_c_group_stage)
{
    if (!no_class_group()) o_0063d9e0();
}

void o_005e9650(void);
RT_WRAP(005e9650, engine_gre_group_stage)
{
    if (!no_class_group()) o_005e9650();
}

void o_00926b00(void);
RT_WRAP(00926b00, engine_wel_group_stage)
{
    if (!no_class_group()) o_00926b00();
}

void o_0066cb60(void);
RT_WRAP(0066cb60, engine_kor_group_stage)
{
    if (!no_class_group()) o_0066cb60();
}

/* advance_stage. */
void o_0063d950(void);
RT_WRAP(0063d950, engine_ita_c_advance)
{
    if (season_cup_phases_advance(cpu.ecx)) {
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    o_0063d950();
}

void o_005e95c0(void);
RT_WRAP(005e95c0, engine_gre_advance)
{
    if (season_cup_phases_advance(cpu.ecx)) {
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    o_005e95c0();
}

void o_00926a70(void);
RT_WRAP(00926a70, engine_wel_advance)
{
    if (season_cup_phases_advance(cpu.ecx)) {
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    o_00926a70();
}

void o_0066cad0(void);
RT_WRAP(0066cad0, engine_kor_advance)
{
    if (season_cup_phases_advance(cpu.ecx)) {
        if (!rt_unwinding) rt_ret_cdecl(cpu.eax);
        return;
    }
    o_0066cad0();
}

/* Comp. */
static uint32_t knockout_rounds(uint32_t ko, uint32_t count_ptr, uint32_t first_ptr, uint32_t out_ptr, uint32_t was)
{
    int n = (int16_t)rd16(g_mem, ko + CUP_ROUND_COUNT);
    uint32_t from = rd32(g_mem, ko + CUP_ROUNDS);
    if (n < 1 || n > SEASON_CUP_ENGINE_MAX || !readable(from)) return 0;
    uint32_t t = game_malloc((uint32_t)n * ROUND_SIZE);
    if (!t || rt_unwinding) return 0;
    memcpy(g_mem + t, g_mem + from, (size_t)n * ROUND_SIZE);
    game_free(was);
    if (rt_unwinding) return 0;
    cpu.eax = t;
    wr16(g_mem, count_ptr, (uint16_t)n);
    if (readable(first_ptr)) wr16(g_mem, first_ptr, 0);
    if (readable(out_ptr)) wr32(g_mem, out_ptr, 0);
    return t;
}

void season_cup_engine_schedule(uint32_t self, uint32_t stage, uint32_t count_ptr, uint32_t first_ptr,
                                uint32_t out_ptr)
{
    if (season_cup_engine_template || !readable(count_ptr) || count_ptr == self + 0xa9u) return;
    /* HolCup between its season start and its draw: start_new_season deleted the knockout of slot 0 and set +0x30 to
     * -1 (0x5f3f75..0x5f3f95), and a load in that gap leaves slot 0 unset (0x688e53). */
    if (!engine_layout(self) || (int32_t)rd32(g_mem, self + COMP_STAGE_NOW) < 0) return;
    uint32_t stages = rd32(g_mem, self + COMP_STAGES);
    int s = stage == 0xffu ? -1 : (int)stage;
    if (s < 0 || (ko_layout(self) && s != 0) || s >= (int32_t)rd32(g_mem, self + COMP_STAGE_COUNT)) {
        if (s < 0) wr16(g_mem, count_ptr, 0);
        return;
    }
    uint32_t st = readable(stages) ? rd32(g_mem, stages + 4u * (uint32_t)s) : 0;
    if (!readable(st) || (!ko_layout(self) && season_cup_phases_stage_kind(self, s) != 'K')) {
        wr16(g_mem, count_ptr, 0);                      /* a group stage, or a stage not made yet: no round */
        return;
    }
    knockout_rounds(st, count_ptr, first_ptr, out_ptr, cpu.eax);
}

/* ItaCCup. */
static int schedule_wrap(uint32_t self, const LeagueCup *k)
{
    uint32_t stage = rt_arg(0) & 0xffu, count = rt_arg(1), first = rt_arg(2), out = rt_arg(3);
    if (season_cup_engine_template || !k || !readable(count) || count == self + 0xa9u || stage == 0xffu ||
        (int)stage < k->slots || !season_cup_phases_owns(self))
        return 0;
    wr16(g_mem, count, 0);
    cpu.eax = 0;
    season_cup_engine_schedule(self, stage, count, first, out);
    if (rt_unwinding) return 1;
    rt_ret_stdcall(cpu.eax, 4);
    return 1;
}

/* ItaCCup::create_schedule 0x63cf90, in the wrap of season_ita_c_playoff.c (the Serie C era). 1 when the engine
 * answered the call (the return is done). */
int season_cup_engine_ita_c_schedule(void (*original)(void))
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1), first = rt_arg(2), out = rt_arg(3);
    if (schedule_wrap(self, league_cup(self)) || rt_unwinding) return 1;
    original();
    if (!rt_unwinding) season_cup_engine_schedule(self, stage, count, first, out);
    return 0;
}

void o_005e8bf0(void);
RT_WRAP(005e8bf0, engine_gre_schedule)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1), first = rt_arg(2), out = rt_arg(3);
    if (schedule_wrap(self, league_cup(self)) || rt_unwinding) return;
    o_005e8bf0();
    if (!rt_unwinding) season_cup_engine_schedule(self, stage, count, first, out);
}

/* WelLgeCup 0x9261e0 (a stage of 5 or more the knockout, 0x9261f1) and KorLeagueCup 0x66c240 (1 or more, 0x66c251). */
void o_009261e0(void);
RT_WRAP(009261e0, engine_wel_schedule)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1), first = rt_arg(2), out = rt_arg(3);
    if (schedule_wrap(self, league_cup(self)) || rt_unwinding) return;
    o_009261e0();
    if (!rt_unwinding) season_cup_engine_schedule(self, stage, count, first, out);
}

void o_0066c240(void);
RT_WRAP(0066c240, engine_kor_schedule)
{
    uint32_t self = cpu.ecx, stage = rt_arg(0) & 0xffu, count = rt_arg(1), first = rt_arg(2), out = rt_arg(3);
    if (schedule_wrap(self, league_cup(self)) || rt_unwinding) return;
    o_0066c240();
    if (!rt_unwinding) season_cup_engine_schedule(self, stage, count, first, out);
}

/* The class's functions with a stage argument tell a group. */
static int stage_as_knockout(int arg)
{
    const LeagueCup *k = league_cup(cpu.ecx);
    uint32_t at = cpu.esp + 4u + 4u * (uint32_t)arg;
    int s = (int8_t)g_mem[at];
    if (!k) return s;
    if (ko_layout(cpu.ecx) && s == 0) g_mem[at] = (uint8_t)k->ko_slot;
    else if (s >= 0 && season_cup_phases_owns(cpu.ecx)) {
        int kind = season_cup_phases_stage_kind(cpu.ecx, s);
        if (kind == 'K') g_mem[at] = (uint8_t)k->ko_slot;
        else if (kind == 'G' && s >= k->ko_slot) g_mem[at] = (uint8_t)(k->ko_slot - 1);
    }
    return s;
}

/* The staff records of a knockout read the round table of the knockout slot (+0xc)[ko_slot] (ItaCup 0x63ffc8, ItaCCup
 * 0x63e338, GreCup 0x5e9d68: the code of the next round, +0x6f of the fixture's round). */
static uint32_t alias_slot(int s, uint32_t *old)
{
    const LeagueCup *k = league_cup(cpu.ecx);
    *old = 0;
    if (!k || s < 0 || ko_layout(cpu.ecx) || season_cup_phases_stage_kind(cpu.ecx, s) != 'K') return 0;
    uint32_t arr = rd32(g_mem, cpu.ecx + COMP_STAGES);
    if (!readable(arr)) return 0;
    *old = rd32(g_mem, arr + 4u * (uint32_t)k->ko_slot);
    wr32(g_mem, arr + 4u * (uint32_t)k->ko_slot, rd32(g_mem, arr + 4u * (uint32_t)s));
    return arr + 4u * (uint32_t)k->ko_slot;
}

void o_0063f130(void);
RT_WRAP(0063f130, engine_ita_fate_news)
{
    stage_as_knockout(2);
    o_0063f130();
}

void o_005f3c50(void);
RT_WRAP(005f3c50, engine_hol_fate_news)
{
    stage_as_knockout(2);
    o_005f3c50();
}

void o_0063d4c0(void);
RT_WRAP(0063d4c0, engine_ita_c_fate_news)
{
    stage_as_knockout(2);
    o_0063d4c0();
}

void o_005e9140(void);
RT_WRAP(005e9140, engine_gre_fate_news)
{
    stage_as_knockout(2);
    o_005e9140();
}

void o_009265e0(void);                 /* WelLgeCup: the stage at [esp+0xc], 0x9265e0 */
RT_WRAP(009265e0, engine_wel_fate_news)
{
    stage_as_knockout(2);
    o_009265e0();
}

void o_0066c650(void);                 /* KorLeagueCup: 0x66c650 */
RT_WRAP(0066c650, engine_kor_fate_news)
{
    stage_as_knockout(2);
    o_0066c650();
}

static void staff_records(void (*original)(void))
{
    uint32_t old = 0, at = alias_slot(stage_as_knockout(2), &old);
    original();
    if (at) wr32(g_mem, at, old);                       /* the slot's own stage back, unwinding too */
}

void o_0063ff00(void);
RT_WRAP(0063ff00, engine_ita_staff_records) { staff_records(o_0063ff00); }

void o_005f4d40(void);
RT_WRAP(005f4d40, engine_hol_staff_records) { staff_records(o_005f4d40); }

void o_0063e270(void);
RT_WRAP(0063e270, engine_ita_c_staff_records) { staff_records(o_0063e270); }

void o_005e9ca0(void);
RT_WRAP(005e9ca0, engine_gre_staff_records) { staff_records(o_005e9ca0); }

void o_009271e0(void);                 /* [esp+0xc] at 0x9271e0; the next round's code from slot 5, 0x9272a8 */
RT_WRAP(009271e0, engine_wel_staff_records) { staff_records(o_009271e0); }

void o_0066d090(void);                 /* [esp+0xc] at 0x66d090; slot 1, 0x66d15b */
RT_WRAP(0066d090, engine_kor_staff_records) { staff_records(o_0066d090); }

void o_00640480(void);
RT_WRAP(00640480, engine_ita_club_progress)
{
    stage_as_knockout(1);
    o_00640480();
}

void o_005f5390(void);
RT_WRAP(005f5390, engine_hol_club_progress)
{
    stage_as_knockout(1);
    o_005f5390();
}

void o_0063e7f0(void);
RT_WRAP(0063e7f0, engine_ita_c_club_progress)
{
    stage_as_knockout(1);
    o_0063e7f0();
}

void o_005ea2d0(void);
RT_WRAP(005ea2d0, engine_gre_club_progress)
{
    stage_as_knockout(1);
    o_005ea2d0();
}

void o_00927760(void);                 /* [esp+0xc] after one push, 0x92776e */
RT_WRAP(00927760, engine_wel_club_progress)
{
    stage_as_knockout(1);
    o_00927760();
}

void o_0066d650(void);                 /* 0x66d65e */
RT_WRAP(0066d650, engine_kor_club_progress)
{
    stage_as_knockout(1);
    o_0066d650();
}

/* record_season_honours (vtable +0x30; ItaCCup 0x63d770, GreCup 0x5e93e0: a jump to slot +0x30 of the stage in the
 * knockout slot, 0x63d773, 0x5e93e3; League::update_for_date calls it at the season's end with no argument). */
static void honours(void (*original)(void))
{
    const LeagueCup *k = league_cup(cpu.ecx);
    uint32_t final = k ? season_cup_phases_final(cpu.ecx) : 0, arr = rd32(g_mem, cpu.ecx + COMP_STAGES), old = 0;
    /* The phases built the season (the object's own group has no club, as in season_cup_phases_league_start; the
     * class's own form fills it) but no final: a phase was not built. */
    if (k && !final && engine_on() && season_cup_engine_groups_row(engine_row_of(cpu.ecx)) &&
        (int16_t)rd16(g_mem, cpu.ecx + LEAGUE_CLUBS) == 0) {
        log_line(cpu.ecx, "no final this season: no honours");
        rt_ret_cdecl(cpu.eax);
        return;
    }
    uint32_t at = final && readable(arr) ? arr + 4u * (uint32_t)k->ko_slot : 0;
    if (at) {
        old = rd32(g_mem, at);
        wr32(g_mem, at, final);
    }
    original();
    if (at) wr32(g_mem, at, old);                       /* the slot's own stage back, unwinding too */
}

void o_0063d770(void);
RT_WRAP(0063d770, engine_ita_c_honours) { honours(o_0063d770); }

void o_00926890(void);                 /* slot 5, 0x926893 */
RT_WRAP(00926890, engine_wel_honours) { honours(o_00926890); }

/* KorLeagueCup's is the shared 0x595160 (a jump to slot +0x30 of stage 1; its wrap is in season_cup_groups.c). */
int season_cup_engine_kor_honours(void (*original)(void))
{
    const LeagueCup *k = league_cup(cpu.ecx);
    if (!k) return 0;
    honours(original);
    return 1;
}
/* The Greek Cup's honours 0x5e93e0, in the wrap of season_bra_third.c (other classes use the function too). */
void season_cup_engine_gre_honours(void (*original)(void)) { honours(original); }

/* GreCup. */
int season_cup_engine_ko_fixture(uint32_t comp, uint32_t fixture)
{
    if (!engine_on() || !readable(fixture) || !league_cup(comp)) return -1;
    int s = (int16_t)rd16(g_mem, fixture + 0x30);
    if (ko_layout(comp)) return s == 0;
    if (!season_cup_phases_owns(comp)) return -1;
    int kind = season_cup_phases_stage_kind(comp, s);
    return kind ? kind == 'K' : -1;
}

/* After the constructor. */
static void after_constructor(uint32_t self)
{
    if (!engine_on()) return;
    const LeagueCup *k = league_cup(self);
    if (!k) return;
    uint32_t eax = cpu.eax;
    if (season_cup_phases_owns(self) && (int32_t)rd32(g_mem, self + COMP_STAGE_NOW) >= 0) {
        season_cup_phases_after_load(self);
        if (rt_unwinding) return;
    } else {
        /* +0x30 is -1 between HolCup's season start (0x5f3f95) and its draw (0x5f4034): a save then holds no stage,
         * and the array of one slot that the load makes is not cleared (0x688e53), so there is no knockout to
         * put back. */
        if (!ko_layout(self) || (int32_t)rd32(g_mem, self + COMP_STAGE_NOW) < 0) return;
        uint32_t old = rd32(g_mem, self + COMP_STAGES), ko = readable(old) ? rd32(g_mem, old) : 0;
        if (!readable(ko)) return;
        uint32_t big = game_malloc(4u * (uint32_t)k->slots);
        if (!big || rt_unwinding) return;
        wr32(g_mem, big, ko);
        wr32(g_mem, big + 4u * (uint32_t)k->ko_slot, ko);
        wr32(g_mem, self + COMP_STAGES, big);
        game_free(old);
        if (rt_unwinding) return;
    }
    /* The load makes no own table for a League of no club. */
    if (!readable(rd32(g_mem, self + LEAGUE_TABLE))) {
        uint32_t table = game_malloc(k->table_size);
        if (rt_unwinding) return;
        if (table) wr32(g_mem, self + LEAGUE_TABLE, table);
    }
    cpu.eax = eax;
}

void o_0063e900(void);
RT_WRAP(0063e900, engine_ita_constructor)
{
    uint32_t self = cpu.ecx;
    o_0063e900();
    if (!rt_unwinding) after_constructor(self);
}

void o_005f3450(void);
RT_WRAP(005f3450, engine_hol_constructor)
{
    uint32_t self = cpu.ecx;
    o_005f3450();
    if (!rt_unwinding) after_constructor(self);
}

/* ItaCCup's constructor 0x63cc40 has its wrap in season_kind_cup_breaks.c, which calls this after it. */
void season_cup_engine_after_constructor(uint32_t self)
{
    if (!rt_unwinding) after_constructor(self);
}

void o_005e88a0(void);
RT_WRAP(005e88a0, engine_gre_constructor)
{
    uint32_t self = cpu.ecx;
    o_005e88a0();
    if (!rt_unwinding) after_constructor(self);
}
