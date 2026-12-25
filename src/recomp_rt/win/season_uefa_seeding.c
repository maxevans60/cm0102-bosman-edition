/* The UEFA places of each club from the access list by association rank. */
#include "win.h"
#include "season_english.h"
#include "season.h"
#include "season_europe_po.h"
#include "season_uefa.h"
#include "season_nation.h"
#include "season_playoffs.h"
#include "season_intl.h"

#include <stdio.h>
#include <string.h>

#define KEY_CL 0x9cf6e8u
#define KEY_UC 0x9cf6f0u
#define COMP_RECORDS 0xae23d0u          /* comp records, 0x6b bytes each */
#define LEAGUE_TABLE 0xb63d60u          /* league table entries, 0x48 bytes: +0 nation, +0x1e cup, +0x22 league cup */
#define LEAGUE_ENGLAND 0xb64150u        /* the England entry's nation (key_nation_build_table 0x667150) */
#define LEAGUE_FRANCE 0xb641e0u
/* The club table and its count, as collect_european_clubs 0x904040 walks them (count [0xae235c] at 0x9040df, table
 * [0xae23b4] at 0x9040e5, 0x245 bytes a club at 0x9041b9). */
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u

#define F_PICK 0x009050d0u              /* thiscall (records, short count, nation id, char n, skip placed, skip human) */
#define F_HISTORY_CLUB 0x004afd80u      /* cdecl (comp record, k): k 0 the last winner, 1 the runner-up */
#define F_NATION_INDEX 0x00669340u      /* key_nation_index_of_nation, cdecl (nation): the league table index */
#define F_RANDOM 0x0090cfc0u            /* utils_random, cdecl (range) */
#define F_FREE 0x009452cau

#define MAX_PLACED 400
#define MAX_NATIONS 60                  /* the entries at this+0 (0x438 / 0x12) */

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

/* ---- The placed clubs ---- */

typedef struct {
    uint32_t club;
    char comp;          /* 'c', 'e' or 'k' (slice 24: the Conference League) */
    int code;
    int rank;           /* 1 is the top association */
    int champion;       /* a Champions League club that is its nation's champion (the Champions Path) */
    int order;          /* the order of the places, for ties of rank */
    int holder;         /* a title holder's place (open item 70: it never gives way to the association limit) */
    int extra;          /* a place from outside the list: a title holder's or a European Performance Spot */
} Placed;

static Placed placed[MAX_PLACED];
static int n_placed;

static int has_place(uint32_t club) { return readable(club) && (int32_t)rd32(g_mem, club + 0x1db) != -1; }

static int32_t ecl_id = -1;             /* slice 24: the Conference League record id of assign_all, -1 for none */

static void add(uint32_t club, char comp, int code, int rank, int champion)
{
    if (!readable(club) || has_place(club) || !readable(rd32(g_mem, club + 0x53)) || n_placed >= MAX_PLACED) return;
    if (comp == 'k' && ecl_id < 0) return;
    /* The mark of a place, as 0x90430e. */
    wr32(g_mem, club + 0x1db, comp == 'k' ? (uint32_t)ecl_id : rd32(g_mem, comp == 'c' ? KEY_CL : KEY_UC));
    placed[n_placed] = (Placed){club, comp, code, rank, champion, n_placed, 0, 0};
    n_placed++;
}

/* add for a title holder: its place is marked as a holder's. */
static void add_holder(uint32_t club, char comp, int code, int rank, int champion)
{
    int before = n_placed;
    add(club, comp, code, rank, champion);
    if (n_placed > before) placed[before].holder = placed[before].extra = 1;
}

/* The Champions League places of the clubs of a nation (a nation record, club +0x53). */
static int cl_clubs_of(uint32_t nation)
{
    int n = 0;
    for (int i = 0; i < n_placed; i++)
        n += placed[i].club && placed[i].comp == 'c' && rd32(g_mem, placed[i].club + 0x53) == nation;
    return n;
}

/* Open item 70: the association limit of season s (season_uefa_cl_cap). */
static int rank_of_nation(uint32_t self, int entries, uint32_t nation);

static void keep_limit(uint32_t self, int entries, int s)
{
    int cap = season_uefa_cl_cap(s);
    for (int i = 0; i < n_placed; i++) {
        if (!placed[i].club || placed[i].comp != 'c') continue;
        uint32_t nation = rd32(g_mem, placed[i].club + 0x53);
        while (cl_clubs_of(nation) > cap) {
            int last = -1;
            for (int j = 0; j < n_placed; j++)
                if (placed[j].club && placed[j].comp == 'c' && !placed[j].holder &&
                    rd32(g_mem, placed[j].club + 0x53) == nation && (last < 0 || placed[j].order > placed[last].order))
                    last = j;
            if (last < 0) break;
            fprintf(stderr, "recomp: uefa: %d/%02d: %.50s gives its Champions League place to a title holder (at "
                    "most %d clubs of one association)\n", s, (s + 1) % 100, win_str(placed[last].club + 4), cap);
            wr32(g_mem, placed[last].club + 0x1db, 0xffffffffu);
            placed[last].club = 0;
            int rank = rank_of_nation(self, entries, nation);
            if (rank <= entries && g_mem[self + 0x12u * (uint32_t)(rank - 1) + 0xc])
                g_mem[self + 0x12u * (uint32_t)(rank - 1) + 0xc]--;
        }
    }
}

static uint32_t pick(uint32_t self, uint32_t records, int count, uint32_t nation_id, int n, int skip_placed)
{
    uint32_t a[6] = {records, (uint32_t)count, nation_id, (uint32_t)n, (uint32_t)skip_placed, 0};
    uint32_t c = call_this(F_PICK, self, 6, a);
    return rt_unwinding ? 0 : c;
}

static uint32_t history_club_of(int32_t id, int k)
{
    uint32_t recs = rd32(g_mem, COMP_RECORDS);
    if (id < 0 || !readable(recs)) return 0;
    uint32_t a[2] = {recs + 0x6bu * (uint32_t)id, (uint32_t)k};
    uint32_t c = call_cdecl(F_HISTORY_CLUB, 2, a);
    return rt_unwinding || !readable(c) ? 0 : c;
}

static uint32_t history_club(uint32_t key, int k) { return history_club_of((int32_t)rd32(g_mem, key), k); }

/* The winner (k 0) or runner-up (k 1) of the cup at offset off (0x1e cup, 0x22 league cup) of the nation's
 * league table entry, or 0. */
static uint32_t cup_club(uint32_t nation, uint32_t off, int k)
{
    uint32_t a[1] = {nation};
    int idx = (int8_t)call_cdecl(F_NATION_INDEX, 1, a);
    if (rt_unwinding || idx < 0 || idx >= 35) return 0;
    uint32_t entry = LEAGUE_TABLE + 0x48u * (uint32_t)idx;
    uint32_t rec = rd32(g_mem, entry + off);
    if (rd32(g_mem, entry) != nation || !readable(rec)) return 0;
    uint32_t b[2] = {rec, (uint32_t)k};
    uint32_t c = call_cdecl(F_HISTORY_CLUB, 2, b);
    return rt_unwinding || !readable(c) ? 0 : c;
}

uint32_t season_uefa_cup_winner(uint32_t nation) { return cup_club(nation, 0x1e, 0); }

/* 1 when the final of the nation's cup is played. */
int season_uefa_cup_final_played(uint32_t nation)
{
    uint32_t a[1] = {nation};
    int idx = (int8_t)call_cdecl(F_NATION_INDEX, 1, a);
    if (rt_unwinding || idx < 0 || idx >= 35) return 1;
    uint32_t entry = LEAGUE_TABLE + 0x48u * (uint32_t)idx, rec = rd32(g_mem, entry + 0x1e), recs = rd32(g_mem, 0xae23d0u);
    uint32_t objects = rd32(g_mem, 0xadadfcu);
    if (rd32(g_mem, entry) != nation || !readable(rec) || !readable(recs) || !readable(objects) || rec < recs) return 1;
    uint32_t obj = rd32(g_mem, objects + 4u * ((rec - recs) / 0x6bu));
    return !readable(obj) || g_mem[obj + 0xb1u] != 0;
}

/* The club that takes the cup place when the cup winner has a place already (0.6.2 open item 222). */
#define CUP_RUNNER_UP_LAST 2014
static uint32_t cup_runner_up(uint32_t nation, int season)
{
    return season > CUP_RUNNER_UP_LAST ? 0 : cup_club(nation, 0x1e, 1);
}

static int rank_of_nation(uint32_t self, int entries, uint32_t nation)
{
    for (int i = 0; i < entries; i++)
        if (rd32(g_mem, self + 0x12u * (uint32_t)i + 4) == nation) return i + 1;
    return 99;
}

/* ---- 0.7.4 slice 3: the European play-off shape (season_europe_po.c) ---- */

int season_uefa_cup_runner_up_takes(int season) { return season <= CUP_RUNNER_UP_LAST; }

/* This season's final of the nation's cup. */
#define CUP_STAGE_VTABLE 0x00969468u
#define CUP_WINNER_SLOT 0x00519a90u
int season_uefa_cup_final_clubs(uint32_t nation, uint32_t *winner, uint32_t *runner_up)
{
    uint32_t a[1] = {nation};
    *winner = *runner_up = 0;
    int idx = (int8_t)call_cdecl(F_NATION_INDEX, 1, a);
    if (rt_unwinding || idx < 0 || idx >= 35) return -1;
    uint32_t entry = LEAGUE_TABLE + 0x48u * (uint32_t)idx, rec = rd32(g_mem, entry + 0x1e), objects = rd32(g_mem, 0xadadfcu);
    int32_t id = readable(rec) ? (int32_t)rd32(g_mem, rec) : -1, slots = (int32_t)rd32(g_mem, 0xadadf8u);
    if (rd32(g_mem, entry) != nation || id < 0 || id >= slots || !readable(objects)) return -1;
    uint32_t cup = rd32(g_mem, objects + 4u * (uint32_t)id), stage = cup;
    if (!readable(cup)) return -1;
    /* A cup that holds its own list: Cup_Stage, or a class whose slot 12 (+0x30) is Cup_Stage's 0x519a90. */
    uint32_t vt = rd32(g_mem, cup);
    if (vt != CUP_STAGE_VTABLE && !(readable(vt) && rd32(g_mem, vt + 0x30u) == CUP_WINNER_SLOT)) {
        /* Only the last stage of the edition (+0x30 at +0x2c - 1) holds the final. */
        int32_t now = (int32_t)rd32(g_mem, cup + 0x30u), count = (int32_t)rd32(g_mem, cup + 0x2cu);
        uint32_t arr = rd32(g_mem, cup + 0x0cu);
        stage = now >= 0 && now < 64 && now == count - 1 && readable(arr) ? rd32(g_mem, arr + 4u * (uint32_t)now) : 0;
        if (!readable(stage) || rd32(g_mem, stage) != CUP_STAGE_VTABLE) return 0;
    }
    uint32_t list = rd32(g_mem, stage + 0xa7u);
    int n = (int16_t)rd16(g_mem, stage + 0x3eu);
    if (!g_mem[stage + 0xb1u] || !readable(list)) return 0;
    for (int i = 0; i < n && i < 512; i++) {
        int fate = g_mem[list + 6u * (uint32_t)i + 5];
        if (fate == 1) *winner = rd32(g_mem, list + 6u * (uint32_t)i);
        if (fate == 2) *runner_up = rd32(g_mem, list + 6u * (uint32_t)i);
    }
    return readable(*winner) ? 1 : 0;
}

static int nation_suspended(const SeasonUefa *r, uint32_t nation);
static int count_tokens(const char *s);
#define SEEDING 0x00de1f58u             /* the Uefa_Seeding object (this of 0x9035a0) */

/* A nation's total after the next roll_coefficients 0x903b50. */
static float total_after_roll(uint32_t rec)
{
    double v[6];
    for (int k = 0; k < 6; k++) memcpy(&v[k], g_mem + rec + 0xe0u + 8u * (uint32_t)k, sizeof v[k]);
    return (float)((((v[5] + v[4]) + v[3]) + v[2]) + v[1]);
}

/* The league places of a nation in the next seeding, before it runs. */
int season_uefa_league_places(uint32_t nation, int *season)
{
    int cl, el, ecl, r = season_uefa_league_split(nation, season, &cl, &el, &ecl);
    return r < 1 ? -1 : cl + el + ecl;
}

int season_uefa_league_split(uint32_t nation, int *season, int *cl, int *el, int *ecl)
{
    *cl = *el = *ecl = 0;
    uint32_t self = rd32(g_mem, SEEDING);
    int year = (int16_t)rd16(g_mem, 0x00ae2c90u + 2);
    if (!readable(self) || !readable(nation)) return -1;
    if ((int16_t)rd16(g_mem, self + 0x439) >= year) year++;
    const SeasonUefa *r = season_uefa_row(year);
    if (season) *season = year;
    if (!r || !season_uefa_access_places(r->season, 'c', 1)) return -1;
    if (season) *season = r->season;
    int entries = (int8_t)g_mem[self + 0x438], rank = 0;
    if (entries > MAX_NATIONS) entries = MAX_NATIONS;
    if (rank_of_nation(self, entries, nation) > entries || nation_suspended(r, nation)) return 0;
    float mine = total_after_roll(nation);
    rank = 1;
    for (int i = 0; i < entries; i++) {
        uint32_t other = rd32(g_mem, self + 0x12u * (uint32_t)i + 4);
        if (other != nation && readable(other) && (year == 2001 ? i < rank_of_nation(self, entries, nation) - 1
                                                                : total_after_roll(other) > mine))
            rank++;
    }
    int s = r->season, ecl_held = r->ecl_round_count > 0 && season_uefa_ecl_id() >= 0;
    int c = count_tokens(season_uefa_access_places(s, 'c', rank)), e = count_tokens(season_uefa_access_places(s, 'e', rank));
    int k = ecl_held ? count_tokens(season_uefa_access_places(s, 'k', rank)) : 0;
    /* The domestic cup's place: the first Europa League place, or the first Conference League place with none. */
    int e_league = e > 0 ? e - 1 : 0, k_league = e > 0 ? k : (k > 0 ? k - 1 : 0);
    if (nation == rd32(g_mem, LEAGUE_ENGLAND) || nation == rd32(g_mem, LEAGUE_FRANCE)) {
        const char *name = nation == rd32(g_mem, LEAGUE_ENGLAND) ? "England" : "France";
        e_league -= e > 1 && season_uefa_access_league_cup(s, name);
        k_league -= k > 0 && (e > 0 || k > 1) && season_uefa_access_ecl_league_cup(s, name);
    }
    /* Each part stays 0 or more (a league cup's place comes only with two places or more), so the sum is the count of
     * season_uefa_league_places. */
    *cl = c;
    *el = e_league;
    *ecl = k_league;
    return 1;
}

/* Slice 24: 1 when the nation (a nation record) is suspended in row r: its clubs get no place, the title
 * holders included, and no filler comes from it. */
static int nation_suspended(const SeasonUefa *r, uint32_t nation)
{
    if (!r || !r->suspended || !*r->suspended || !readable(nation)) return 0;
    for (int i = 0; i < season_nation_count; i++) {
        int32_t id = (int32_t)rd32(g_mem, season_nations[i].key_global);
        if (id >= 0 && (int32_t)rd32(g_mem, nation) == id) return season_uefa_suspended(r, season_nations[i].name);
    }
    return 0;
}

static int club_suspended(const SeasonUefa *r, uint32_t club)
{
    return readable(club) && nation_suspended(r, rd32(g_mem, club + 0x53));
}

static int count_tokens(const char *s)
{
    int n = 0;
    for (const char *p = s; p && *p;) {
        while (*p == ' ') p++;
        if (!*p) break;
        n++;
        while (*p && *p != ' ') p++;
    }
    return n;
}

/* The k-th token of s as a code, 0 when s has fewer. */
static int token_code(char comp, const char *s, int k)
{
    for (const char *p = s; p && *p;) {
        while (*p == ' ') p++;
        const char *e = p;
        while (*e && *e != ' ') e++;
        if (e == p) break;
        if (k-- == 0) return season_uefa_code(comp, p, (int)(e - p));
        p = e;
    }
    return 0;
}

/* ---- The cascade ---- */

/* The paths of the entry codes, from the group stage down. The Champions League's group stage is in both. */
static const int CL_CHAMPIONS[] = {SEASON_UEFA_CL_G, SEASON_UEFA_CL_PO_CP, SEASON_UEFA_CL_Q3_CP, SEASON_UEFA_CL_Q2_CP,
                                   SEASON_UEFA_CL_Q1, SEASON_UEFA_CL_PR};
static const int CL_LEAGUE[] = {SEASON_UEFA_CL_G, SEASON_UEFA_CL_PO_LP, SEASON_UEFA_CL_Q3_LP, SEASON_UEFA_CL_Q2_LP};
static const int EL_MAIN[] = {SEASON_UEFA_EL_G, SEASON_UEFA_EL_PO, SEASON_UEFA_EL_Q3, SEASON_UEFA_EL_Q2,
                              SEASON_UEFA_EL_Q1, SEASON_UEFA_EL_PR};
static const int ECL_MAIN[] = {SEASON_UEFA_ECL_G, SEASON_UEFA_ECL_PO, SEASON_UEFA_ECL_Q3, SEASON_UEFA_ECL_Q2,
                               SEASON_UEFA_ECL_Q1};

static int count_code(char comp, int code)
{
    int n = 0;
    for (int i = 0; i < n_placed; i++) n += placed[i].comp == comp && placed[i].code == code && placed[i].club;
    return n;
}

static int better(const Placed *a, const Placed *b)
{
    return a->rank != b->rank ? a->rank < b->rank : a->order < b->order;
}

/* The index of path p (of n codes) that holds code, or -1. */
static int path_index(const int *p, int n, int code)
{
    for (int i = 0; i < n; i++)
        if (p[i] == code) return i;
    return -1;
}

/* The path of a placed club. */
static void path_of(const Placed *c, const int **p, int *n)
{
    if (c->comp == 'e') *p = EL_MAIN, *n = 6;
    else if (c->comp == 'k') *p = ECL_MAIN, *n = 5;
    else if (path_index(CL_LEAGUE, 4, c->code) > 0 || (c->code == SEASON_UEFA_CL_G && !c->champion))
        *p = CL_LEAGUE, *n = 4;
    else *p = CL_CHAMPIONS, *n = 6;
}

/* The lowest round of a path that the row plays (a target of new clubs above 0, or a round with clubs). */
static int lowest(char comp, const int *p, int n, const int *target)
{
    int low = 0;
    for (int i = 0; i < n; i++)
        if (target[p[i]] > 0 || count_code(comp, p[i])) low = i;
    return low;
}

/* Moves the club i one round down its path. At the lowest round of the path it loses its place. */
static void move_down(int i, const int *target)
{
    const int *p;
    int n;
    path_of(&placed[i], &p, &n);
    int at = path_index(p, n, placed[i].code), low = lowest(placed[i].comp, p, n, target);
    if (at >= 0 && at < low) {
        placed[i].code = p[at + 1];
        return;
    }
    wr32(g_mem, placed[i].club + 0x1db, 0xffffffffu);
    placed[i].club = 0;
}

static const SeasonUefa *cascade_row;   /* the row of assign_all, for the cascade and balance() */

/* Open item 94: the free places the cascade left empty in this seeding (a round of fewer clubs). */
static int kept_empty;

static const char *comp_name(char comp)
{
    return comp == 'c' ? "Champions League" : comp == 'e' ? "Europa League" : "Conference League";
}

/* Slice 24: the filler of a Europa League gap from 2021/22. */
static uint32_t el_cup_filler(uint32_t self, uint32_t records, int count, int entries, int *rank)
{
    const SeasonUefa *r = cascade_row;
    for (int e = 0; r && e < entries && !rt_unwinding; e++) {
        uint32_t ent = self + 0x12u * (uint32_t)e, nation = rd32(g_mem, ent + 4);
        const char *pl = season_uefa_access_places(r->season, 'e', e + 1);
        if (!pl || *pl || nation_suspended(r, nation)) continue;
        uint32_t club = cup_club(nation, 0x1e, 0);
        if (!club || has_place(club)) club = cup_runner_up(nation, r->season);
        if (!club || has_place(club)) club = pick(self, records, count, rd32(g_mem, ent), 1, 1);
        if (club && !has_place(club)) {
            *rank = e + 1;
            return club;
        }
    }
    return 0;
}

static void cascade(char comp, const int *p, int n, const int *target, uint32_t self, uint32_t records, int count,
                    int entries)
{
    for (int at = 0; at < n && !rt_unwinding; at++) {
        int code = p[at];
        for (int guard = 0; guard < MAX_PLACED && count_code(comp, code) > target[code]; guard++) {
            int worst = -1;
            for (int i = 0; i < n_placed; i++)
                if (placed[i].club && placed[i].comp == comp && placed[i].code == code &&
                    (worst < 0 || better(&placed[worst], &placed[i])))
                    worst = i;
            if (worst < 0) break;
            move_down(worst, target);
        }
        for (int guard = 0; guard < MAX_PLACED && count_code(comp, code) < target[code]; guard++) {
            /* The best-ranked club of the rounds below: of the Champions Path first for the group stage. */
            int best = -1;
            for (int pass = 0; pass < 2 && best < 0; pass++) {
                const int *q = p;
                int m = n;
                if (comp == 'c' && code == SEASON_UEFA_CL_G) q = pass ? CL_LEAGUE : CL_CHAMPIONS, m = pass ? 4 : 6;
                else if (pass) break;
                for (int i = 0; i < n_placed; i++) {
                    if (!placed[i].club || placed[i].comp != comp) continue;
                    int k = path_index(q, m, placed[i].code);
                    if (k > path_index(q, m, code) && (best < 0 || better(&placed[i], &placed[best]))) best = i;
                }
            }
            if (best >= 0) {
                placed[best].code = code;
                continue;
            }
            /* No club below (open item 94, UEFA Champions League regulations 2026/27, Art. 3.04 to 3.07 and 4.05):
             * the vacancy has moved up its path to the bottom, and no club of another association comes
             * in. */
            uint32_t club = 0;
            int rank = 0;
            if (comp == 'e') club = el_cup_filler(self, records, count, entries, &rank);
            int before = n_placed;
            if (club) add(club, comp, code, rank, 0);
            if (n_placed == before) {
                int left = target[code] - count_code(comp, code);
                kept_empty += left;
                if (cascade_row)
                    fprintf(stderr, "recomp: uefa: %s %d/%02d: %d free places (entry code %d) stay empty\n",
                            comp_name(comp), cascade_row->season, (cascade_row->season + 1) % 100, left, code);
                break;
            }
            if (cascade_row)
                fprintf(stderr, "recomp: uefa: %s %d/%02d: a free place (entry code %d) for %.50s (club id %d, "
                                "rank %d)\n",
                        comp_name(comp), cascade_row->season, (cascade_row->season + 1) % 100, code,
                        win_str(club + 4), (int32_t)rd32(g_mem, club), rank);
        }
    }
}

/* The path of an entry code of comp, as path_of. */
static void code_path(char comp, int code, const int **p, int *n)
{
    Placed c = {0, comp, code, 0, path_index(CL_LEAGUE, 4, code) <= 0, 0, 0, 0};
    path_of(&c, p, n);
}

/* The best-ranked placed club of comp with entry code code, or -1. */
static int best_of_code(char comp, int code)
{
    int best = -1;
    for (int i = 0; i < n_placed; i++)
        if (placed[i].club && placed[i].comp == comp && placed[i].code == code &&
            (best < 0 || better(&placed[i], &placed[best])))
            best = i;
    return best;
}

/* Open item 94: the rounds of comp after free places stayed empty. */
static void balance(char comp)
{
    const SeasonUefa *r = cascade_row;
    for (int guard = 0; r && guard < MAX_PLACED && !rt_unwinding; guard++) {
        int code = 0, short_by = 0, res = season_uefa_balance_probe(r, comp, &code, &short_by);
        if (res == 0) return;
        const int *p;
        int n, i = -1, to = 0, group = path_index(CL_CHAMPIONS, 6, code) == 0 || code == SEASON_UEFA_EL_G ||
                                      code == SEASON_UEFA_ECL_G;
        if (res < 0 || (group && short_by <= 0)) {
            fprintf(stderr, "recomp: uefa: %s %d/%02d: the rounds cannot be balanced (code %d, %d)\n", comp_name(comp),
                    r->season, (r->season + 1) % 100, code, short_by);
            return;
        }
        if (group) {
            for (int pass = 0; pass < 2 && i < 0; pass++) {
                if (comp == 'c') p = pass ? CL_LEAGUE : CL_CHAMPIONS, n = pass ? 4 : 6;
                else if (pass) break;
                else code_path(comp, code, &p, &n);
                for (int at = 1; at < n && i < 0; at++) i = best_of_code(comp, p[at]);
            }
            to = code;
        } else {
            code_path(comp, code, &p, &n);
            int at = path_index(p, n, code);
            i = best_of_code(comp, code);
            if (i >= 0) {                   /* the next round up that the row plays */
                for (int j = at - 1; j >= 0 && !to; j--)
                    if (j == 0 || season_uefa_code_clubs(r, comp, p[j]) > 0) to = p[j];
            } else {                        /* no new club in the round: one comes up from a round below */
                for (int j = at + 1; j < n && i < 0; j++) i = best_of_code(comp, p[j]);
                to = code;
            }
        }
        if (i < 0 || !to) {
            fprintf(stderr, "recomp: uefa: %s %d/%02d: no club to balance entry code %d\n", comp_name(comp), r->season,
                    (r->season + 1) % 100, code);
            return;
        }
        fprintf(stderr, "recomp: uefa: %s %d/%02d: %.50s (club id %d, rank %d) enters at entry code %d, not %d (%s)\n",
                comp_name(comp), r->season, (r->season + 1) % 100, win_str(placed[i].club + 4),
                (int32_t)rd32(g_mem, placed[i].club), placed[i].rank, to, placed[i].code,
                group ? "the group stage is short" : "an odd round");
        placed[i].code = to;
        g_mem[placed[i].club + 0x1df] = (uint8_t)to;
    }
}

/* ---- The wraps ---- */

/* 0.6.2 open item 100. */
uint32_t rt_euro_cfg_year(void)
{
    if (!season_code_on() || rt_season_year == SEASON_FIRST_YEAR || win_data_set_has("euro.cfg"))
        return rt_season_year;
    return 0;
}

/* 0.6.2 open item 222. */
void o_00945a60(void);

RT_WRAP(00945a60, euro_cfg_nation)
{
    uint32_t ret = rd32(g_mem, cpu.esp), line = rt_arg(0), name = rt_arg(1);
    o_00945a60();
    if (rt_unwinding || ret != 0x00905a79u || cpu.eax || !season_code_on() || !readable(line) || !readable(name))
        return;
    char head[64];
    snprintf(head, sizeof head, "%s", win_str(line));
    size_t n = strlen(head);
    while (n && (head[n - 1] == '\r' || head[n - 1] == '\n' || head[n - 1] == ' ')) head[--n] = 0;
    if (head[0] != '*' || !season_intl_renamed_from(head + 1, season_english_name(name - 4u))) return;
    cpu.eax = line;
    fprintf(stderr, "recomp: uefa: euro.cfg: the line %s is the nation %s (renamed)\n", head, win_str(name));
}

void o_00904210(void);
void o_00904580(void);
void o_00904e30(void);

/* The row of the seeding year, when it has an access list. */
static const SeasonUefa *access_row(uint32_t self)
{
    const SeasonUefa *r = season_uefa_row((int16_t)rd16(g_mem, self + 0x439));
    return r && season_uefa_access_places(r->season, 'c', 1) ? r : NULL;
}

static void assign_all(uint32_t self, uint32_t records, int count, const SeasonUefa *r)
{
    int s = r->season, entries = (int8_t)g_mem[self + 0x438];
    if (entries > MAX_NATIONS) entries = MAX_NATIONS;
    n_placed = 0;
    cascade_row = r;
    kept_empty = 0;
    /* 1. Champions League places by league position. */
    for (int e = 0; e < entries && !rt_unwinding; e++) {
        uint32_t ent = self + 0x12u * (uint32_t)e;
        const char *pl = season_uefa_access_places(s, 'c', e + 1);
        int n = nation_suspended(r, rd32(g_mem, ent + 4)) ? 0 : count_tokens(pl);
        g_mem[ent + 0xc] = (uint8_t)n;
        g_mem[ent + 0xe] = 0;
        for (int k = 0; k < n && !rt_unwinding; k++)
            add(pick(self, records, count, rd32(g_mem, ent), k + 1, 0), 'c', token_code('c', pl, k), e + 1, k == 0);
    }
    /* 2. The Champions League title holder. */
    uint32_t holder = rt_unwinding ? 0 : history_club(KEY_CL, 0);
    const char *h = season_uefa_access_rule(s, 'h');
    if (holder && h && !rt_unwinding && !club_suspended(r, holder))
        add_holder(holder, 'c', token_code('c', h, 0), rank_of_nation(self, entries, rd32(g_mem, holder + 0x53)), 1);
    /* 3. The Europa League title holder. */
    uint32_t el_holder = rt_unwinding ? 0 : history_club(KEY_UC, 0);
    const char *x = season_uefa_access_rule(s, 'X'), *hh = season_uefa_access_rule(s, 'H');
    if (el_holder && !rt_unwinding && !club_suspended(r, el_holder)) {
        int rank = rank_of_nation(self, entries, rd32(g_mem, el_holder + 0x53));
        if (x) add_holder(el_holder, 'c', token_code('c', x, 0), rank, 0);
        else if (hh) add_holder(el_holder, 'e', token_code('e', hh, 0), rank, 0);
    }
    /* Slice 24: the Conference League title holder (the history winner of its record), before the league places as
     * the other holders: a Europa League group place from 2022/23 ("Y" rows) or a Conference League place ("K").
     * */
    ecl_id = r->ecl_round_count > 0 ? season_uefa_ecl_id() : -1;
    uint32_t ecl_holder = ecl_id >= 0 && !rt_unwinding ? history_club_of(ecl_id, 0) : 0;
    const char *y = season_uefa_access_rule(s, 'Y'), *kk = season_uefa_access_rule(s, 'K');
    if (ecl_holder && (y || kk) && !rt_unwinding && !club_suspended(r, ecl_holder)) {
        int rank = rank_of_nation(self, entries, rd32(g_mem, ecl_holder + 0x53)), had = has_place(ecl_holder);
        if (y) add(ecl_holder, 'e', token_code('e', y, 0), rank, 0);
        else add(ecl_holder, 'k', token_code('k', kk, 0), rank, 0);
        fprintf(stderr, "recomp: uefa: Conference League holder %.50s: %s\n", win_str(ecl_holder + 4),
                had ? "has a place already" : y ? "a Europa League place" : "a Conference League place");
    }
    /* Slice 25: the European Performance Spots. */
    if (r->cl_league && !rt_unwinding) {
        int best[2] = {-1, -1};
        double val[2] = {0, 0};
        uint32_t field = 0x100;
        for (int e = 0; e < entries; e++) {
            uint32_t rec = rd32(g_mem, self + 0x12u * (uint32_t)e + 4);
            double v = 0;
            if (readable(rec)) memcpy(&v, g_mem + rec + 0x108, sizeof v);
            if (v > 0) field = 0x108;
        }
        for (int e = 0; e < entries; e++) {
            uint32_t ent = self + 0x12u * (uint32_t)e, rec = rd32(g_mem, ent + 4);
            if (!readable(rec) || nation_suspended(r, rd32(g_mem, ent + 4))) continue;
            double v;
            memcpy(&v, g_mem + rec + field, sizeof v);
            if (best[0] < 0 || v > val[0]) best[1] = best[0], val[1] = val[0], best[0] = e, val[0] = v;
            else if (best[1] < 0 || v > val[1]) best[1] = e, val[1] = v;
        }
        for (int k = 0; k < 2 && best[k] >= 0 && !rt_unwinding; k++) {
            uint32_t ent = self + 0x12u * (uint32_t)best[k];
            uint32_t club = pick(self, records, count, rd32(g_mem, ent), 1, 1);
            if (rt_unwinding || !readable(club)) continue;
            int before = n_placed;
            add(club, 'c', SEASON_UEFA_CL_G, best[k] + 1, 0);
            if (n_placed > before) placed[before].extra = 1;
            g_mem[ent + 0xc]++;
            fprintf(stderr, "recomp: uefa: European Performance Spot %d/%02d: rank %d (%.3f at +0x%x), %.40s\n", s,
                    (s + 1) % 100, best[k] + 1, val[k], field, win_str(club + 4));
        }
    }
    /* Open item 70: the association limit, after the title holders and the European Performance Spots. */
    if (!rt_unwinding) keep_limit(self, entries, s);
    /* 6, Champions League part (open item 94): the cascade to the round sizes of the row, before the Europa League
     * places, so a club moved out at the bottom of a path can take a Europa League place. */
    int target[SEASON_UEFA_CODE_SLOTS];
    season_uefa_new_clubs(r, 'c', target);
    cascade('c', CL_CHAMPIONS, 6, target, self, records, count, entries);
    cascade('c', CL_LEAGUE, 4, target, self, records, count, entries);
    if (rt_unwinding) return;
    /* 4. Europa League places: the cup winner, the league places, the league cup winner. 5. Fair play. */
    int fair[3] = {-1, -1, -1};
    if (season_uefa_access_rule(s, 'f') && entries > 3)
        for (int k = 0; k < 3 && !rt_unwinding; k++) {
            uint32_t a[1] = {(uint32_t)entries};
            int v = (int)call_cdecl(F_RANDOM, 1, a);
            if (v < 0 || v >= entries || v == fair[0] || v == fair[1]) k--;
            else fair[k] = v;
        }
    for (int e = 0; e < entries && !rt_unwinding; e++) {
        uint32_t ent = self + 0x12u * (uint32_t)e, nation = rd32(g_mem, ent + 4);
        const char *pl = season_uefa_access_places(s, 'e', e + 1);
        if (nation_suspended(r, nation)) {
            g_mem[ent + 0xd] = 0;
            continue;
        }
        int n = count_tokens(pl), extra = e == fair[0] || e == fair[1] || e == fair[2];
        g_mem[ent + 0xd] = (uint8_t)n;
        int league_cup = (nation == rd32(g_mem, LEAGUE_ENGLAND) && season_uefa_access_league_cup(s, "England")) ||
                         (nation == rd32(g_mem, LEAGUE_FRANCE) && season_uefa_access_league_cup(s, "France"));
        for (int k = 0; k < n + extra && !rt_unwinding; k++) {
            int code = k < n ? token_code('e', pl, k) : SEASON_UEFA_EL_Q1;
            uint32_t club = 0;
            if (k == 0) {
                club = cup_club(nation, 0x1e, 0);
                if (has_place(club)) club = cup_runner_up(nation, s);
            } else if (k == n - 1 && league_cup) {
                club = cup_club(nation, 0x22, 0);
            }
            if (!club || has_place(club)) club = pick(self, records, count, rd32(g_mem, ent), 1, 1);
            add(club, 'e', code, e + 1, 0);
        }
    }
    if (rt_unwinding) return;
    /* Slice 24, part b: the Conference League places (its title holder is placed with the other holders). */
    for (int e = 0; ecl_id >= 0 && e < entries && !rt_unwinding; e++) {
        uint32_t ent = self + 0x12u * (uint32_t)e, nation = rd32(g_mem, ent + 4);
        const char *pl = season_uefa_access_places(s, 'k', e + 1);
        if (nation_suspended(r, nation)) continue;
        int n = count_tokens(pl), el = count_tokens(season_uefa_access_places(s, 'e', e + 1));
        int league_cup = nation == rd32(g_mem, LEAGUE_ENGLAND) && season_uefa_access_ecl_league_cup(s, "England");
        for (int k = 0; k < n && !rt_unwinding; k++) {
            uint32_t club = 0;
            if (k == 0 && el == 0) {
                club = cup_club(nation, 0x1e, 0);
                if (has_place(club)) club = cup_runner_up(nation, s);
            } else if (k == n - 1 && league_cup) {
                club = cup_club(nation, 0x22, 0);
            }
            if (!club || has_place(club)) club = pick(self, records, count, rd32(g_mem, ent), 1, 1);
            add(club, 'k', token_code('k', pl, k), e + 1, 0);
        }
    }
    if (rt_unwinding) return;
    /* 6. The cascade to the round sizes of the row (the Champions League's came before step 4). */
    season_uefa_new_clubs(r, 'e', target);
    cascade('e', EL_MAIN, 6, target, self, records, count, entries);
    if (ecl_id >= 0 && !rt_unwinding) {
        season_uefa_new_clubs(r, 'k', target);
        cascade('k', ECL_MAIN, 5, target, self, records, count, entries);
    }
    if (rt_unwinding) return;
    /* Open item 94: the entry codes, then the byes of balance() when a free place stayed empty. */
    for (int i = 0; i < n_placed; i++)
        if (placed[i].club) g_mem[placed[i].club + 0x1df] = (uint8_t)placed[i].code;
    if (kept_empty) {
        balance('c');
        balance('e');
        if (ecl_id >= 0) balance('k');
    }
    if (rt_unwinding) return;
    int n_cl = 0, n_el = 0, n_ecl = 0;
    for (int i = 0; i < n_placed; i++) {
        uint32_t c = placed[i].club;
        if (!c) continue;
        g_mem[c + 0x1df] = (uint8_t)placed[i].code;
        int rank = rank_of_nation(self, entries, rd32(g_mem, c + 0x53));
        if (rank <= entries) g_mem[self + 0x12u * (uint32_t)(rank - 1) + 0x11]++;
        if (placed[i].comp == 'c') n_cl++;
        else if (placed[i].comp == 'k') n_ecl++;
        else n_el++;
    }
    /* Slice 24: the clubs of the club table with a UEFA place from a suspended nation (0 when the rule holds). */
    int n_susp = 0;
    uint32_t clubs = rd32(g_mem, CLUBS);
    int n_clubs = (int32_t)rd32(g_mem, CLUB_COUNT);
    for (int i = 0; r->suspended && *r->suspended && readable(clubs) && i < n_clubs; i++) {
        uint32_t c = clubs + CLUB_SIZE * (uint32_t)i, id = rd32(g_mem, c + 0x1db);
        if ((id == rd32(g_mem, KEY_CL) || id == rd32(g_mem, KEY_UC) || (ecl_id >= 0 && id == (uint32_t)ecl_id)) &&
            club_suspended(r, c))
            n_susp++;
    }
    fprintf(stderr, "recomp: uefa: access list %d/%02d: %d Champions League and %d Europa League places\n", s,
            (s + 1) % 100, n_cl, n_el);
    if (ecl_id >= 0)
        fprintf(stderr, "recomp: uefa: access list %d/%02d: %d Conference League places\n", s, (s + 1) % 100, n_ecl);
    if (r->suspended && *r->suspended)
        fprintf(stderr, "recomp: uefa: suspended %s: %d clubs with a place\n", r->suspended, n_susp);
    /* For the tests: England's places (the England entry's nation, LEAGUE_ENGLAND). */
    int en_cl = 0, en_g = 0, en_el = 0;
    for (int i = 0; i < n_placed; i++)
        if (placed[i].club && rd32(g_mem, placed[i].club + 0x53) == rd32(g_mem, LEAGUE_ENGLAND)) {
            if (placed[i].comp == 'c') en_cl++, en_g += placed[i].code == SEASON_UEFA_CL_G;
            else if (placed[i].comp == 'e') en_el++;
        }
    fprintf(stderr, "recomp: uefa: England %d/%02d: %d Champions League places, %d in the group stage, %d Europa "
            "League places\n", s, (s + 1) % 100, en_cl, en_g, en_el);
    /* For the tests. */
    for (int e = 0; kept_empty && e < entries; e++) {
        uint32_t nation = rd32(g_mem, self + 0x12u * (uint32_t)e + 4);
        int clubs = cl_clubs_of(nation), extra = 0;
        for (int i = 0; i < n_placed; i++)
            extra += placed[i].comp == 'c' && placed[i].extra && placed[i].club &&
                     rd32(g_mem, placed[i].club + 0x53) == nation;
        if (readable(nation) && (clubs || extra))
            fprintf(stderr, "recomp: uefa: places %d/%02d rank %d %.40s: %d Champions League clubs, %d in the list, "
                            "%d title holders and performance spots\n", s, (s + 1) % 100, e + 1, win_str(nation + 4),
                    clubs, nation_suspended(r, nation) ? 0 : count_tokens(season_uefa_access_places(s, 'c', e + 1)),
                    extra);
    }
}

/* Uefa_Seeding::assign_champions_league_places, thiscall (records, short count) ret 8. */
RT_WRAP(00904210, uefa_assign_cl)
{
    uint32_t self = cpu.ecx;
    const SeasonUefa *r = access_row(self);
    if (!r) {
        o_00904210();
        return;
    }
    uint32_t records = rt_arg(0);
    int count = (int16_t)rt_arg(1);
    assign_all(self, records, count, r);
    if (!rt_unwinding) rt_ret_stdcall(0, 2);
}

/* The losing semi-finalists of each nation's domestic cup (record_cup_semi_final_losers 0x905790): 50 entries of 12
 * bytes at this+0x440, the cup's record id at +0, the two clubs' indexes at +4 and +8. */
#define SEMI_LOSERS 0x440u
#define SEMI_ENTRIES 50
#define SEMI_SIZE 12u

/* Uefa_Seeding::assign_uefa_cup_places, thiscall (records, short count) ret 8: given by the wrap above in a season of
 * the access list. */
RT_WRAP(00904580, uefa_assign_uc)
{
    uint32_t self = cpu.ecx, records = rt_arg(0);
    int count = (int16_t)rt_arg(1);
    if (access_row(self)) {
        rt_ret_stdcall(0, 2);
        return;
    }
    const SeasonUefa *r = season_uefa_row((int16_t)rd16(g_mem, self + 0x439));
    if (!r || !r->uc_groups) {
        o_00904580();
        if (!rt_unwinding) season_europe_po_fair_play(self, records, count);         /* item 306 */
        return;
    }
    uint32_t ids[SEMI_ENTRIES];
    for (int i = 0; i < SEMI_ENTRIES; i++) {
        uint32_t at = self + SEMI_LOSERS + SEMI_SIZE * (uint32_t)i;
        ids[i] = rd32(g_mem, at);
        wr32(g_mem, at, 0xffffffffu);
    }
    o_00904580();
    if (rt_unwinding) return;
    for (int i = 0; i < SEMI_ENTRIES; i++) wr32(g_mem, self + SEMI_LOSERS + SEMI_SIZE * (uint32_t)i, ids[i]);
    season_europe_po_fair_play(self, records, count);
}

/* Uefa_Seeding::assign_intertoto_places, thiscall (records, short count) ret 8: none. The volunteer list goes
 * as 0x904fc0..0x904fe1 frees it. */
RT_WRAP(00904e30, uefa_assign_uic)
{
    uint32_t self = cpu.ecx;
    if (!access_row(self)) {
        o_00904e30();
        return;
    }
    uint32_t list = rd32(g_mem, self + 0x43b);
    if (readable(list)) {
        uint32_t a[1] = {list};
        call_cdecl(F_FREE, 1, a);
        if (rt_unwinding) return;
    }
    wr32(g_mem, self + 0x43b, 0);
    g_mem[self + 0x43f] = 0;
    rt_ret_stdcall(0, 2);
}

void o_00904040(void);

/* collect_european_clubs 0x904040, thiscall. */
RT_WRAP(00904040, uefa_collect)
{
    season_playoffs_final_places();
    if (rt_unwinding) return;
    o_00904040();
}
