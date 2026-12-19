/* The qualifying of the CONCACAF Gold Cup and of the OFC Nations Cup (0.7.4 slice 28c, items C33 and C35, issue 193;
 * season_nat_qual.h), of the Africa Cup of Nations and of the Asian Cup (slice 29c, item C36). `gold` and `comp` are the
 * NATQ_C_ of a competition. Sources and decisions: docs/research/2026-12-02-concacaf-ofc.md, for C36
 * docs/research/2026-12-02-nations-finals.md section 4.
 *
 * Each is an object of the class Eur_Super_Cup (ctor 0x57a100, vtable 0x969f80, size 0xb2) on its own new record, as the
 * Finalissima (season_gold_cup.c), in the international entry 1. The class is the Cup base with its own slots 0, 2, 15 and
 * 35 only (docs/research/2026-10-18-gold-cup-class.md section 7.1). The object plays the chain of its edition in its
 * stages (season_club_chain_game.c); the entrants are national teams:
 *   - the constructor takes two teams (0x57a500, called at 0x57a18e) and one round (0x57a3c0, at 0x57a1d6), which is never
 *     played: +0xb1 is set, so Cup::update_for_date 0x51f890 does no draw of the cup's own (0x51f9f9..0x51fa01) and calls
 *     slot 10 while the stages up to +0x30 are complete and +0x30 < +0x2c - 1 (0x51f8cb..0x51f904); then it ends the
 *     edition once (0x51f90c..0x51f92f: the honours, slot 12, and +0x4c);
 *   - the kind +0x42 is 4, as the Finalissima (the reason is at finalissima_make), and the stages take 4 too;
 *   - slot 2 (start_new_season 0x57a750) only runs the hooks of the season change. The next edition starts here, 25 days
 *     before its first match, with the steps of that function: the stages freed, Comp_Stats archived (0x4a1c50, 0x57a769),
 *     the year, +0x4c;
 *   - it has no winner: the honours, the staff records and the fate texts of a place in a stage do nothing.
 * A save keeps +0x2c, +0x30, +0x40, +0x4c, +0xb1 and the stages (Cup::save_cup_to_disk 0x5210f0: 0x521535, 0x521293,
 * 0x5212df; load 0x51fc00: 0x520c40, 0x51ff18, 0x52007e).
 *
 * Only with changing rules on. A nation that the data cannot field leaves its place empty (L28, logged): its tie has no
 * match and the other team is through, its group has a team fewer. When no tie or group of the edition has two teams,
 * nothing is played and the team that is there is through. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_club_chain_game.h"
#include "season_comps.h"
#include "season_intl.h"
#include "season_nat_qual.h"
#include "season_nl.h"
#include "season_uefa_days.h"

#include <stdio.h>
#include <string.h>

#define ENTRY 1
#define SUPER_CTOR 0x0057a100u          /* Eur_Super_Cup, thiscall (year, record), ret 8 */
#define SUPER_SIZE 0xb2u
#define SUPER_VTABLE 0x00969f80u
#define GAME_NEW 0x00944cf1u
#define GAME_MALLOC 0x00944e46u
#define GAME_FREE 0x009452cau
#define TABLE_SORT 0x006827d0u          /* League table sort, thiscall (0) */
#define STATS_ARCHIVE 0x004a1c50u       /* Comp_Stats, thiscall (1) */

#define NATIONS 0xae23a8u
#define NATION_COUNT 0xae2350u
#define NATION_SIZE 0x122u
#define HOSTS 0xb5e134u                 /* HostCountry: +0 rows of 0x22 bytes, +4 the count (season_gold_cup.c) */
#define HOST_ROW 0x22u

#define F_RECORD 0x4u
#define F_STATS 0x8u
#define F_STAGES 0xcu
#define F_STAGE_COUNT 0x2cu
#define F_STAGE_NOW 0x30u
#define F_TEAMS 0x3eu
#define F_YEAR 0x40u
#define F_KIND 0x42u
#define F_DRAWN 0x45u
#define F_COMPLETE 0x4cu
#define F_BASE_DONE 0xb1u
#define F_TABLE 0xb1u
#define ROW_SIZE 0x3bu
#define CLUB_REPUTATION 0x80u
#define START_BEFORE 25
#define F_CUP_LIST 0xa7u                 /* Cup: entries of 6 bytes, +0 the club, +4 a seed byte (0x57a51e) */
#define KEPT_DIRECT 100

extern const SeasonCompDef season_nl_concacaf_comp;
extern const SeasonCompDef season_goldcup_qual_comp, season_ofc_qual_comp, season_acn_qual_comp, season_asian_qual_comp;
static uint32_t making_obj;             /* the object whose constructor runs now */
static int making_gold, making_start;

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call_cdecl(uint32_t fn, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t call_this(uint32_t fn, uint32_t self, int nargs, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, nargs, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static const SeasonCompDef *def_of(int comp)
{
    static const SeasonCompDef *const def[NATQ_COMPS] = {&season_ofc_qual_comp, &season_goldcup_qual_comp, &season_acn_qual_comp,
                                                         &season_asian_qual_comp};
    return def[comp];
}
static int comp_of(const SeasonCompDef *d)
{
    int c = 0;
    while (c < NATQ_COMPS - 1 && def_of(c) != d) c++;
    return c;
}
/* Slice 29c: the two confederations whose entrants are the table's and whose last phase has real groups. */
static int by_table(int comp) { return comp == NATQ_C_ACN || comp == NATQ_C_ASIAN; }
static uint32_t object_of(int gold) { return season_comps_on() ? season_comps_object(def_of(gold)) : 0; }
static int year_of(uint32_t obj) { return (int16_t)rd16(g_mem, obj + F_YEAR); }

/* The NATQ_C_ of an object of this file, -1 another object. */
static int which(uint32_t obj)
{
    if (!readable(obj) || !season_comps_on()) return -1;
    if (making_obj == obj) return making_gold;
    for (int c = 0; c < NATQ_COMPS; c++)
        if (obj == season_comps_object(def_of(c))) return c;
    return -1;
}

int season_nat_qual_is(uint32_t obj) { return which(obj) >= 0; }

int season_nat_qual_record(uint32_t rec)
{
    if (!rec || !season_comps_on()) return 0;
    for (int c = 0; c < NATQ_COMPS; c++)
        if (rec == season_comps_record_of(def_of(c))) return 1;
    return making_obj && rd32(g_mem, making_obj + F_RECORD) == rec;
}

/* Changing rules on: the table's Gold Cups, then every two years (season_intl_gold_edition). Not that function: a new
 * game's records are chosen before its rules are set (season_comps.c wanted). */
static int gold_held(int y)
{
    int last = 0;
    for (int i = 0; i < season_nl_gold_cup_count; i++) {
        if (season_nl_gold_cups[i].year == y) return 1;
        if (season_nl_gold_cups[i].year > last) last = season_nl_gold_cups[i].year;
    }
    return last && y > last && (y - last) % 2 == 0;
}

static int ofc_held(int y) { return season_intl_edition("oceania_nations", y) != NULL; }
static int acn_held(int y) { return season_intl_edition("african_nations", y) != NULL; }
static int asian_held(int y) { return season_intl_edition("asia_nations", y) != NULL; }

typedef int (*Held)(int);
static Held held_of(int comp)
{
    static const Held f[NATQ_COMPS] = {ofc_held, gold_held, acn_held, asian_held};
    return f[comp];
}

/* The finals year of the edition that starts in the object's year `start`, 0 with none. */
static int finals_of(int gold, int start)
{
    int y = season_nat_qual_next(gold, start - 1, held_of(gold));
    return y && season_nat_qual_start(gold, y) == start ? y : 0;
}

static const SeasonChain *chain_of(uint32_t obj)
{
    int gold = which(obj);
    return gold >= 0 && season_chain_on() ? season_chain(season_nat_qual_file(gold), year_of(obj)) : NULL;
}

static const SeasonChain *playing(uint32_t obj)
{
    const SeasonChain *c = chain_of(obj);
    return c && (int32_t)rd32(g_mem, obj + F_STAGE_COUNT) == c->stages ? c : NULL;
}

static long first_day(int gold, int start)
{
    const SeasonChain *c = season_chain(season_nat_qual_file(gold), start);
    long first = 0;
    for (int k = 0; c && k < c->steps[0]; k++) {
        long d = season_chain_abs(&c->step[0][k].day[0], start);
        if (!first || d < first) first = d;
    }
    return first;
}

/* ---- Nations ---- */

static uint32_t team_named(const char *name)
{
    int id = season_nl_nation_by_name(name);
    return id >= 0 && season_nl_nation_can_play(id) ? season_nl_nation_team(id) : 0;
}

int season_nat_qual_enters(int gold, int finals, uint32_t nation)
{
    const NatQualEdition *e = season_nat_qual_edition(gold, finals);
    char name[64];
    for (int list = 0; e && list < 2; list++)
        for (int i = 0; season_nat_qual_name(list ? e->out : e->teams, i, name, sizeof name); i++) {
            int id = season_nl_nation_by_name(name);
            if (id >= 0 && rd32(g_mem, NATIONS) + (uint32_t)id * NATION_SIZE == nation) return 1;
        }
    return 0;
}

/* The places of one league (0 is A) of the CONCACAF Nations League of `year`, the best first: the rows of season_nl_rank.
 * Its own groups must be over; the leagues end on different days, so season_nl_concacaf_results (every group) comes too
 * late for the play-in of November. The layout of season_nl.c: group g is the object (g 0) or stage g - 1, the groups of
 * the leagues in order; the stage count is the groups, and one more with quarter-finals. */
static int league_rows(int year, int league, SeasonNlRow *rows)
{
    uint32_t self = season_comps_object(&season_nl_concacaf_comp);
    const SeasonNlEdition *e = NULL;
    for (int i = 0; i < season_nl_edition_count; i++)
        if (!strcmp(season_nl_editions[i].confed, "CONCACAF") && (!e || season_nl_editions[i].year <= year)) e = &season_nl_editions[i];
    if (!readable(self) || !e || e->year > year || !rd32(g_mem, self + F_DRAWN) || league >= e->leagues) return 0;
    int groups = 0, first = 0, n = 0, slots = (int32_t)rd32(g_mem, self + F_STAGE_COUNT);
    for (int l = 0; l < e->leagues; l++) first += l < league ? e->groups[l] : 0, groups += e->groups[l];
    uint32_t arr = rd32(g_mem, self + F_STAGES), st0 = readable(arr) ? rd32(g_mem, arr) : 0;
    if (slots != groups + (e->byes > 0) || !readable(st0) || (int16_t)rd16(g_mem, st0 + F_YEAR) != year) return 0;
    for (int g = first; g < first + e->groups[league]; g++) {
        uint32_t st = g ? rd32(g_mem, arr + 4u * (uint32_t)(g - 1)) : self;
        uint32_t table = readable(st) ? rd32(g_mem, st + F_TABLE) : 0;
        int teams = readable(table) ? (int16_t)rd16(g_mem, st + F_TEAMS) : 0, want = teams ? (int16_t)rd16(g_mem, st + 0xa7u) : 0;
        if (teams <= 0 || want <= 0) return 0;
        for (int r = 0; r < teams; r++)
            if ((int8_t)g_mem[table + (uint32_t)r * ROW_SIZE + 0x11u] < want) return 0;
        uint32_t zero[1] = {0};
        call_this(TABLE_SORT, st, 1, zero);
        if (rt_unwinding) return 0;
        for (int r = 0; r < teams && n < NL_MAX_NATIONS; r++) {
            uint32_t row = table + (uint32_t)r * ROW_SIZE, at = row + 0xeu * rd32(g_mem, st + 0xadu);
            int id = season_nl_nation_of_club(rd32(g_mem, row)), gf = (int16_t)rd16(g_mem, at + 0x15), ga = (int16_t)rd16(g_mem, at + 0x17);
            if (id >= 0)
                rows[n++] = (SeasonNlRow){id, league, g - first + 1, r + 1, (int8_t)g_mem[row + 0x11], (int16_t)rd16(g_mem, at + 0x19),
                                          gf - ga, gf, 0};
        }
    }
    season_nl_rank(rows, n);
    return n;
}

/* Place pos of the rows, the rank-th best (from 0): the nation's team, or 0. */
static uint32_t ranked(const SeasonNlRow *rows, int n, int pos, int rank)
{
    for (int i = 0; i < n; i++)
        if (rows[i].pos == pos && !rank--) return season_nl_nation_can_play(rows[i].nation) ? season_nl_nation_team(rows[i].nation) : 0;
    return 0;
}

/* The Nations League edition that gives the places of the Gold Cup of a year: the one of the year before, after the table
 * (item 209: only two in four autumns hold one) the one before it. */
static int nl_year(int finals, int league, SeasonNlRow *rows, int *n)
{
    int y = finals == 2021 ? 2019 : finals - 1;
    *n = league_rows(y, league, rows);
    if (!*n && finals > 2027 && !rt_unwinding) *n = league_rows(--y, league, rows);
    return *n && !rt_unwinding ? y : 0;
}

/* The entrants from the Nations League. Returns 0 when the game holds no such edition (then the real entrants play).
 * drawn: the nd teams of the play-in that is drawn already, or NULL (then the play-in places of out). */
static int nl_teams(int finals, int phase, uint32_t *out, const uint32_t *drawn, int nd)
{
    SeasonNlRow a[NL_MAX_NATIONS], b[NL_MAX_NATIONS], c[NL_MAX_NATIONS], all[NL_MAX_NATIONS];
    int na = 0, nb = 0, nc = 0, n = 0, year = finals >= 2021 ? nl_year(finals, 0, a, &na) : 0;
    if (!year || rt_unwinding) return 0;
    nc = league_rows(year, 2, c);
    if (finals < 2025) {
        nb = league_rows(year, 1, b);
        if (rt_unwinding || !nb || !nc) return 0;
        for (int k = 0; k < 4; k++) out[n++] = ranked(a, na, 3, k);
        for (int k = 0; k < 4; k++) out[n++] = ranked(b, nb, 2, k);
        for (int k = 0; k < 4; k++) out[n++] = ranked(c, nc, 1, k);
        return n;
    }
    if (rt_unwinding || !nc) return 0;
    /* W 2024-25 CONCACAF Nations League Play-in, "Summary". */
    uint32_t low[4] = {ranked(c, nc, 2, 0), ranked(c, nc, 1, 2), ranked(c, nc, 1, 1), ranked(c, nc, 1, 0)};
    for (int k = 0; k < 4; k++) out[n++] = low[k], out[n++] = ranked(a, na, k < 2 ? 5 : 6, k % 2);
    if (phase < 1) return n;
    int winners[4], nw = 0, m = season_nl_concacaf_results(year, all, winners, &nw);
    nb = league_rows(year, 1, b);
    if (rt_unwinding || m < 8 || nw < 4 || !nb) return 0;
    /* F139: the play-in of November is drawn before League C ends (season_nl.c plans its last match days for the November
     * window), so in a game that plays the Nations League it takes the real teams (entrants), and a nation that the game's
     * League A puts in a place of the preliminary round can be one of them: the chain's list then held it twice and the
     * round had 12 or 13 teams of 14 (collect keeps one). The places of League A go to the quarter-final losers, the
     * thirds and the fourths, then the fifths and the sixths, each nation once and none of the play-in. */
    uint32_t cand[NL_MAX_NATIONS], taken[24];
    int ncand = 0, nt = 0;
    for (int i = 0; i < m && ncand < 4; i++) {                 /* the byes (group 0) and the first two of each group that lost */
        if (all[i].league || (all[i].group > 0 && all[i].pos > 2)) continue;
        int won = 0;
        for (int w = 0; w < nw; w++) won |= winners[w] == all[i].nation;
        if (!won) cand[ncand++] = season_nl_nation_team(all[i].nation);
    }
    for (int k = 0; k < 8; k++) cand[ncand++] = ranked(a, na, 3 + k / 2, k % 2);
    for (int i = 0; i < 8; i++) taken[nt++] = drawn ? (i < nd ? drawn[i] : 0) : out[i];
    int got = season_gold_prelim_fill(cand, ncand, taken, nt, out + n, 8);
    for (int i = 0; i < got; i++) taken[nt++] = out[n++];
    /* A League A that cannot give 8 (a nation the data cannot field, a group short of nations) leaves its places to the
     * next of League B: the seconds, then the thirds. */
    static int logged;                                      /* once an edition: refresh runs each day before the draw */
    if (got < 8 && logged != finals) {
        logged = finals;
        fprintf(stderr, "recomp: national qualifying: gold cup %d: League A gives %d of its 8 places, League B the rest\n",
                finals, got);
    }
    ncand = 0;
    for (int k = 0; k < 8; k++) cand[ncand++] = ranked(b, nb, 2 + k / 4, k % 4);
    got = season_gold_prelim_fill(cand, ncand, taken, nt, out + n, 10 - got);
    (void)got;
    return 18;                                              /* the play-in and the 10 places, an empty one 0 */
}

/* What the object keeps of its edition, in the cup's own list of clubs (+0xa7, +0x3e), which the base cup never plays and a
 * save holds: the seed byte (+4) is the place in the chain's list from 1, or from KEPT_DIRECT + 1 a team that goes straight
 * to the Gold Cup. The Nations League can draw its next edition before the Gold Cup's draw (June 2023: its finals end on 18
 * June, the qualifying on the 20th), and its tables are then gone. The list has no empty entry. */
static int kept(uint32_t obj, int direct, uint32_t *out, int max)
{
    uint32_t list = readable(obj) ? rd32(g_mem, obj + F_CUP_LIST) : 0;
    int n = readable(list) ? (int16_t)rd16(g_mem, obj + F_TEAMS) : 0, count = 0;
    memset(out, 0, sizeof out[0] * (size_t)max);
    for (int i = 0; i < n; i++) {
        uint32_t at = list + 6u * (uint32_t)i;
        int place = (int)g_mem[at + 4] - 1 - (direct ? KEPT_DIRECT : 0);
        if (place < 0 || place >= max || (!direct && place >= KEPT_DIRECT)) continue;
        out[place] = rd32(g_mem, at);
        if (place >= count) count = place + 1;
    }
    return count;
}

static void keep(uint32_t obj, const uint32_t *team, int n, const uint32_t *direct, int m)
{
    uint32_t old = rd32(g_mem, obj + F_CUP_LIST), sz[1] = {6u * (uint32_t)(n + m > 2 ? n + m : 2)}, fr[1] = {old};
    int count = 0;
    for (int i = 0; i < n; i++) count += team[i] != 0;
    for (int i = 0; i < m; i++) count += direct[i] != 0;
    if (count < 2) return;
    uint32_t list = call_cdecl(GAME_MALLOC, 1, sz);
    if (rt_unwinding || !readable(list)) return;
    memset(g_mem + list, 0, sz[0]);
    uint32_t at = list;
    for (int i = 0; i < n + m; i++) {
        uint32_t t = i < n ? team[i] : direct[i - n];
        if (!t) continue;
        wr32(g_mem, at, t);
        g_mem[at + 4] = (uint8_t)(i < n ? i + 1 : KEPT_DIRECT + 1 + i - n);
        at += 6;
    }
    if (readable(old)) call_cdecl(GAME_FREE, 1, fr);
    wr32(g_mem, obj + F_CUP_LIST, list);
    wr16(g_mem, obj + F_TEAMS, (uint16_t)count);
}

/* An edition that starts keeps nothing yet: the seed bytes are 0. */
static void forget(uint32_t obj)
{
    uint32_t list = rd32(g_mem, obj + F_CUP_LIST);
    for (int i = 0; readable(list) && i < (int16_t)rd16(g_mem, obj + F_TEAMS); i++) g_mem[list + 6u * (uint32_t)i + 4] = 0;
}

int season_nat_qual_direct(int finals, uint32_t *out, int max)
{
    uint32_t obj = object_of(1);
    return readable(obj) && year_of(obj) == season_nat_qual_start(1, finals) ? kept(obj, 1, out, max) : 0;
}

/* The entrants of an edition into out (the chain's list): from the Nations League, else the real ones. The count. */
static int entrants(int gold, int finals, int phase, uint32_t *out, int log, const uint32_t *drawn, int nd)
{
    const NatQualEdition *e = season_nat_qual_edition(gold, finals);
    char name[64];
    memset(out, 0, sizeof out[0] * NATQ_MAX);
    int n = gold == NATQ_C_GOLD ? nl_teams(finals, phase, out, drawn, nd) : 0;
    if (rt_unwinding || !e) return 0;
    if (n) {
        if (log)
            for (int i = 0; i < n; i++)
                if (!out[i]) fprintf(stderr, "recomp: national qualifying: gold cup %d: place %d is empty (L28)\n", finals, i + 1);
        return n;
    }
    for (; n < NATQ_MAX && season_nat_qual_entrant(e, n, name, sizeof name); n++) {
        if (!strcmp(name, "-")) continue;                   /* withdrew: the place is empty */
        out[n] = team_named(name);
        if (rt_unwinding) return 0;
        if (!out[n] && log)
            fprintf(stderr, "recomp: national qualifying: %s %d: the data cannot field %s, its place stays empty (L28)\n",
                    def_of(gold)->file, finals, name);
    }
    return n;
}

int season_nat_qual_list(uint32_t obj, const SeasonChain *c, int phase, uint32_t *out)
{
    uint32_t teams[NATQ_MAX];
    int gold = which(obj), n = season_chain_list(c);
    memset(out, 0, sizeof out[0] * CHAIN_CLUBS);
    int have = kept(obj, 0, teams, NATQ_MAX);
    if (!have) have = entrants(gold, finals_of(gold, year_of(obj)), phase, teams, 1, NULL, 0);
    for (int i = 0; i < have && i < n; i++) out[i] = teams[i];
    return n;
}

int season_nat_qual_through(uint32_t obj)
{
    int gold = which(obj);
    const NatQualEdition *e = gold >= 0 ? season_nat_qual_edition(gold, finals_of(gold, year_of(obj))) : NULL;
    return e ? e->through : 1;
}

int season_nat_qual_seat(uint32_t obj, int phase, int first, int count, const int *size, int i)
{
    int comp = which(obj), finals = comp >= 0 ? finals_of(comp, year_of(obj)) : 0;
    const NatQualEdition *e = comp >= 0 ? season_nat_qual_edition(comp, finals) : NULL;
    const SeasonChain *c = chain_of(obj);
    if (!e || !c) return NATQ_NO_SEATS;
    if (phase + 1 < c->phases) {                            /* a first round: the entrants in the order of its groups */
        for (int g = 0; g < count; i -= size[g++])
            if (i < size[g]) return g;
        return -1;
    }
    return e->finals == finals && e->groups ? season_nat_qual_group(e, first, count, i) : NATQ_NO_SEATS;
}

int season_nat_qual_head(uint32_t obj) { return by_table(which(obj)); }

/* The draws of the two were months before the first match. A fixture that comes late meets the friendlies that the game
 * arranges 12 weeks before (0x5cbb00). */
#define TABLE_DRAW_BEFORE 88
int season_nat_qual_draw_before(uint32_t obj, int days) { return by_table(which(obj)) ? TABLE_DRAW_BEFORE : days; }

/* ---- Results ---- */

/* 1 when a tie or a group of the first phase has two teams. */
static int can_play(int gold, int finals, const SeasonChain *c, uint32_t *only)
{
    uint32_t teams[NATQ_MAX];
    uint32_t obj = object_of(gold);
    int n = readable(obj) && year_of(obj) == season_nat_qual_start(gold, finals) ? kept(obj, 0, teams, NATQ_MAX) : 0;
    if (!n) n = entrants(gold, finals, 0, teams, 0, NULL, 0);
    int at = 0, plays = 0;
    *only = 0;
    for (int k = 0; k < c->steps[0]; k++) {
        const ChainStep *s = &c->step[0][k];
        int per = s->kind == 'K' ? 2 * s->all : s->all * s->size, have = 0;
        for (int i = 0; i < per && at + i < n; i++)
            if (teams[at + i]) have++, *only = teams[at + i];
        if (s->kind == 'K' && s->rule == 'b')
            for (int t = 0; t < s->all && at + 2 * t + 1 < n; t++) plays |= teams[at + 2 * t] && teams[at + 2 * t + 1];
        else plays |= s->kind == 'K' ? have > s->all : have >= 2;
        at += per;
    }
    if (by_table(gold)) *only = 0;                          /* no first round: the real finalists play */
    return plays;
}

static int group_over(uint32_t stage)
{
    uint32_t table = readable(stage) ? rd32(g_mem, stage + F_TABLE) : 0;
    int teams = readable(table) ? (int16_t)rd16(g_mem, stage + F_TEAMS) : 0;
    for (int r = 0; r < teams; r++)
        if ((int8_t)g_mem[table + (uint32_t)r * ROW_SIZE + 0x11u] < (int16_t)rd16(g_mem, stage + 0xa7u)) return 0;
    return teams > 0;
}

static uint32_t nation_of_team(uint32_t team) { return readable(team) ? rd32(g_mem, team + 0x53u) : 0; }

/* 1 when the nation of a team is in a list of names. */
static int team_listed(const char *list, uint32_t team)
{
    char name[64];
    for (int i = 0; team && season_nat_qual_name(list, i, name, sizeof name); i++) {
        int id = season_nl_nation_by_name(name);
        if (id >= 0 && rd32(g_mem, NATIONS) + (uint32_t)id * NATION_SIZE == nation_of_team(team)) return 1;
    }
    return 0;
}

/* After the table the hosts are the host row's; the direct teams of Asia stay (Q248). */
static const char *direct_of_edition(const NatQualEdition *e, int finals)
{
    return e->direct && (e->finals == finals || !strcmp(e->file, NATQ_ASIAN)) ? e->direct : "";
}

/* 1 when the team takes no place of its group: a direct one, or after the table a host of the Africa Cup of Nations. */
#define KEY_ACN 0x9cf7acu
static int team_direct(const NatQualEdition *e, int finals, uint32_t team)
{
    int ids[6], n = e->finals != finals && !strcmp(e->file, NATQ_ACN) ? season_intl_host_ids(rd32(g_mem, KEY_ACN), finals, ids) : 0;
    for (int i = 0; i < n; i++)
        if (rd32(g_mem, NATIONS) + (uint32_t)ids[i] * NATION_SIZE == nation_of_team(team)) return 1;
    return team_listed(direct_of_edition(e, finals), team);
}

/* Slice 29c: the teams that the last groups give: the places of each group with the direct teams left out (with
 * host_in a host that plays in a group has one of its places, and the best of the others the rest), then the best of the next
 * place, by points, goal difference and goals per match. */
static int table_winners(uint32_t obj, const SeasonChain *c, const NatQualEdition *e, uint32_t *out, int max)
{
    int finals = finals_of(which(obj), year_of(obj));
    struct { uint32_t team; double score; } next[CHAIN_STAGES];
    int n = 0, m = 0, group = 0, ph = c->phases - 1;
    for (int k = 0; k < c->steps[ph]; k++) {
        const ChainStep *s = &c->step[ph][k];
        for (int g = 0; g < s->all; g++, group++) {
            uint32_t arr = rd32(g_mem, obj + F_STAGES), stage = readable(arr) ? rd32(g_mem, arr + 4u * (uint32_t)(s->stage + g)) : 0;
            uint32_t zero[1] = {0};
            if (!group_over(stage)) return 0;
            call_this(TABLE_SORT, stage, 1, zero);
            if (rt_unwinding) return 0;
            uint32_t table = rd32(g_mem, stage + F_TABLE);
            int teams = (int16_t)rd16(g_mem, stage + F_TEAMS), left = season_nat_qual_places(e, group);
            int full = !e->best_full || (s->size_count ? s->sizes[g] : s->size) == e->best_full;
            for (int p = 0; p < teams && e->host_in; p++) left -= team_direct(e, finals, rd32(g_mem, table + (uint32_t)p * ROW_SIZE));
            for (int p = 0; p < teams && left >= 0; p++) {
                uint32_t row = table + (uint32_t)p * ROW_SIZE, t = rd32(g_mem, row);
                if (team_direct(e, finals, t)) continue;
                if (left-- > 0) {
                    if (n < max) out[n++] = t;
                } else if (e->best && full && !(e->two && e->two == group + 1) && m < CHAIN_STAGES) {
                    next[m].team = t, next[m++].score = season_chain_row_score(stage, row);
                }
            }
        }
    }
    for (int k = 0; k < e->best && k < m && n < max; k++) {
        int best = k;
        for (int j = k + 1; j < m; j++)
            if (next[j].score > next[best].score) best = j;
        __typeof__(next[0]) x = next[k];
        next[k] = next[best], next[best] = x;
        out[n++] = next[k].team;
    }
    return n;
}

int season_nat_qual_winners(int gold, int finals, uint32_t *out, int max)
{
    uint32_t obj = object_of(gold);
    const NatQualEdition *e = season_nat_qual_edition(gold, finals);
    if (!readable(obj) || !e || !season_changing_rules() || year_of(obj) != season_nat_qual_start(gold, finals)) return 0;
    const SeasonChain *c = chain_of(obj);
    if (!c) return 0;
    if (!playing(obj)) {                                    /* nothing to play: the one team that is there */
        uint32_t only;
        if (can_play(gold, finals, c, &only) || rt_unwinding || !only || max < 1) return 0;
        out[0] = only;
        return 1;
    }
    const ChainStep *s = &c->step[c->phases - 1][0];
    if (!season_chain_last(obj, c)) return 0;
    if (by_table(gold) && s->kind == 'G') return table_winners(obj, c, e, out, max);
    if (s->kind == 'K') {
        return season_chain_decided(obj, c, c->phases - 1) ? season_chain_through(obj, c, c->phases - 1, 1, out, max) : 0;
    }
    int n = 0;
    for (int k = 0; k < c->steps[c->phases - 1]; k++) {
        s = &c->step[c->phases - 1][k];
        for (int g = 0; g < s->all; g++) {
            uint32_t arr = rd32(g_mem, obj + F_STAGES), stage = rd32(g_mem, arr + 4u * (uint32_t)(s->stage + g)), zero[1] = {0};
            if (!group_over(stage)) return 0;
            call_this(TABLE_SORT, stage, 1, zero);
            if (rt_unwinding) return 0;
            for (int p = 0; p < e->through && n < max; p++) {
                uint32_t t = season_chain_table_club(obj, s, g, p);
                if (t) out[n++] = t;
            }
        }
    }
    return n;
}

int season_nat_qual_losers(int gold, int finals, uint32_t *out, int max)
{
    uint32_t obj = object_of(gold);
    if (!readable(obj) || year_of(obj) != season_nat_qual_start(gold, finals) || !playing(obj)) return 0;
    const SeasonChain *c = playing(obj);
    return season_chain_last(obj, c) ? season_chain_through(obj, c, c->phases - 1, 0, out, max) : 0;
}

/* 1 when this game plays the qualifying of those finals: the record is in the data (a save of 0.7.3 has none), and the
 * first match comes after the start of the game. */
static int in_game(int gold, int finals)
{
    const NatQualEdition *e = season_nat_qual_edition(gold, finals);
    int start = season_nat_qual_start(gold, finals);
    return e && season_comps_on() && season_changing_rules() && season_chain_on() && season_comps_record(def_of(gold)->record) &&
           first_day(gold, start) > season_abs_day(season_start_year(), 8, 15);
}

long season_nat_qual_last_day(int gold, int finals)
{
    if (!in_game(gold, finals)) return 0;
    int start = season_nat_qual_start(gold, finals);
    const SeasonChain *c = season_chain(season_nat_qual_file(gold), start);
    const ChainStep *s = c ? &c->step[c->phases - 1][0] : NULL;
    return s ? season_chain_abs(&s->day[s->days - 1], start) : 0;
}

/* F461: a game that starts in 2001 runs no entry hook of its start season (season_change.h, "The start season"), and the
 * objects of the qualifying are made only in an entry hook (season_comps.c comps_entry), so the OFC qualifying of
 * March 2002 was never made and the finals of 2002 had no qualifying (as F400 for the Danish Super Cup). With changing
 * rules on, the end of a 2001 new game makes each qualifying object whose first match is still to come (season_comps_make_start;
 * the object is not complete, so the season pass does not start it before its match, as for F400). */
void season_nat_qual_new_game(void)
{
    for (int c = 0; c < NATQ_COMPS && !rt_unwinding; c++)
        if (season_comps_make_start(def_of(c), season_start_year()))
            fprintf(stderr, "recomp: national qualifying: %s made at the end of the new game\n", def_of(c)->file);
}

/* ---- The finals of Africa and Asia (slice 29c, C36) ---- */

#define COMPS 0xadadfcu                 /* competition objects by key id ([0xadadfc][key], 0x90fc89) */
#define KEY_AFRICA 0x9cf77cu            /* the World Cup African Qualifying Section */
#define F_STAGE_TYPE 0x43u              /* 2 a League_Stage (0x68992c..0x6899b5) */

/* The teams that the World Cup's African section gives: the first places of each group of its last round, hosts left out.
 * The class (0x90f210) plays them as its stages (0x90f357: five with no host). The section's year is the World Cup's less
 * 2 (0x910736), the finals are in the year of the World Cup. 0 when the game holds no such tables. */
static int joint_winners(const NatQualJoint *j, uint32_t *out, int max)
{
    uint32_t comps = rd32(g_mem, COMPS), obj = readable(comps) ? rd32(g_mem, comps + 4u * rd32(g_mem, KEY_AFRICA)) : 0;
    if (!readable(obj) || year_of(obj) != j->finals - 2) return 0;
    uint32_t arr = rd32(g_mem, obj + F_STAGES);
    int n = 0, groups = 0, last = (int32_t)rd32(g_mem, obj + F_STAGE_NOW);
    for (int i = 0; readable(arr) && i <= last; i++) {
        uint32_t stage = rd32(g_mem, arr + 4u * (uint32_t)i), zero[1] = {0};
        if (!readable(stage) || g_mem[stage + F_STAGE_TYPE] != 2) continue;
        if (!group_over(stage)) return 0;
        call_this(TABLE_SORT, stage, 1, zero);
        if (rt_unwinding) return 0;
        uint32_t table = rd32(g_mem, stage + F_TABLE);
        int teams = (int16_t)rd16(g_mem, stage + F_TEAMS), left = j->through;
        for (int p = 0; p < teams && left > 0; p++) {
            uint32_t t = rd32(g_mem, table + (uint32_t)p * ROW_SIZE);
            if (team_listed(j->direct, t)) continue;
            left--;
            if (n < max) out[n++] = t;
        }
        groups += left == 0;
    }
    return groups == j->groups ? n : 0;
}

static int add_team(uint32_t *out, int n, int max, uint32_t team)
{
    for (int i = 0; i < n; i++)
        if (out[i] == team) return n;
    if (team && n < max) out[n++] = team;
    return n;
}

int season_nat_qual_finalists(int comp, int finals, uint32_t *out, int max)
{
    const NatQualEdition *e = season_nat_qual_edition(comp, finals);
    const NatQualJoint *j = season_nat_qual_joint(comp, finals);
    if ((!e && !j) || !season_changing_rules() || !season_rules_count()) return 0;   /* no table: the C table does not act */
    uint32_t won[NATQ_MAX];
    char name[64];
    const char *direct = j ? j->direct : direct_of_edition(e, finals);
    int m = j ? joint_winners(j, won, NATQ_MAX) : season_nat_qual_winners(comp, finals, won, NATQ_MAX), n = 0;
    for (int i = 0; !rt_unwinding && season_nat_qual_name(direct, i, name, sizeof name); i++) n = add_team(out, n, max, team_named(name));
    for (int i = 0; !rt_unwinding && i < m; i++) n = add_team(out, n, max, won[i]);
    if (!m && j)
        for (int i = 0; !rt_unwinding && season_nat_qual_name(j->real, i, name, sizeof name); i++) n = add_team(out, n, max, team_named(name));
    if (!m && e && e->finals == finals)
        for (int i = 0; !rt_unwinding && season_nat_qual_real(e, i, name, sizeof name); i++) n = add_team(out, n, max, team_named(name));
    if (rt_unwinding) return 0;
    fprintf(stderr, "recomp: national qualifying: the finals %s of %d: %d teams, %d from the qualifying%s\n", def_of(comp)->file, finals,
            n, m, m ? "" : " (the real teams)");
    return n;
}

void season_nat_qual_note(int comp, int finals, char *out, int room)
{
    const NatQualEdition *e = season_nat_qual_edition(comp, finals);
    const NatQualJoint *j = season_nat_qual_joint(comp, finals);
    uint32_t won[NATQ_MAX];
    char form[CHAIN_FORM_MAX] = "";
    *out = 0;
    if ((!e && !j) || !season_changing_rules() || !season_rules_count()) return;
    int m = j ? joint_winners(j, won, NATQ_MAX) : season_nat_qual_winners(comp, finals, won, NATQ_MAX);
    if (rt_unwinding) return;
    if (!m) {           /* the qualifying of the World Cup of the section's year begins two years before the finals */
        int before = j ? season_start_year() >= finals - 2
                       : first_day(comp, season_nat_qual_start(comp, finals)) <= season_abs_day(season_start_year(), 8, 15);
        snprintf(out, (size_t)room, "q:%s", before ? "real" : "none");
        return;
    }
    if (j) {
        snprintf(out, (size_t)room, "q:wc%dx%d:n%d", j->groups, j->through, m);
        return;
    }
    if (playing(object_of(comp))) season_chain_form(playing(object_of(comp)), form, sizeof form);
    for (char *p = form; *p; p++)
        if (*p == '|') *p = ';';
    snprintf(out, (size_t)room, "q:%s:t%db%d:n%d", form, e->through, e->best, m);
}

void season_nat_qual_draw_day(uint32_t self, int comp)
{
    int year = year_of(self), y, m, d;
    const NatQualJoint *j = season_nat_qual_joint(comp, year);
    long last = season_nat_qual_last_day(comp, year);
    /* The section's last matchday is 12 October (rt_caf_round_date, season_caf_pool.c). */
    if (j && season_intl_on() && season_changing_rules() && season_rules_count() && season_start_year() < year - 2) last = season_abs_day(year - 1, 10, 12);
    long now = season_abs_day(year + (int16_t)rd16(g_mem, self + 0xb8u), 1, 1) + (int16_t)rd16(g_mem, self + 0xb6u);
    if (!last || last + 1 <= now) return;
    season_from_abs_day(last + 1, &y, &m, &d);
    wr16(g_mem, self + 0xb6u, (uint16_t)(season_abs_day(y, m, d) - season_abs_day(y, 1, 1)));
    wr16(g_mem, self + 0xb8u, (uint16_t)(y - year));
    fprintf(stderr, "recomp: national qualifying: the draw of the %s finals of %d is on %d.%d.%d\n", def_of(comp)->file, year, d, m, y);
}

void season_nat_qual_form(int gold, int finals, char *out, int room)
{
    uint32_t teams[NATQ_MAX];
    char form[CHAIN_FORM_MAX];
    *out = 0;
    if (!season_nat_qual_winners(gold, finals, teams, NATQ_MAX) || rt_unwinding || !playing(object_of(gold))) return;
    season_chain_form(playing(object_of(gold)), form, sizeof form);
    snprintf(out, (size_t)room, "%s>", form);
}

/* ---- The object ---- */

/* Each day from 12 days before the first match of a phase to its draw: the teams of the edition as they are now. The places
 * of a phase that is drawn do not change. */
static void refresh(uint32_t obj)
{
    const SeasonChain *c = playing(obj);
    int32_t now = (int32_t)rd32(g_mem, obj + F_STAGE_NOW);
    int gold = which(obj), finals = finals_of(gold, year_of(obj)), ph = -1;
    if (by_table(gold)) return;                             /* the entrants are the table's */
    for (int p = 0; c && p < c->phases; p++)
        if (c->step[p][0].stage == now + 1) ph = p;
    if (ph < 0 || season_chain_today() < season_chain_abs(&c->step[ph][0].day[0], year_of(obj)) - 12) return;
    uint32_t have[NATQ_MAX], team[NATQ_MAX], direct[16];
    int drawn = ph ? season_chain_list_at(c, ph, 0) : 0, h = kept(obj, 0, have, NATQ_MAX), m = 0;
    int n = entrants(gold, finals, ph, team, 0, h ? have : NULL, h ? drawn : 0);
    if (rt_unwinding || !n) return;
    for (int i = 0; i < drawn && h; i++) team[i] = have[i];
    if (gold == NATQ_C_GOLD && finals >= 2021) m = season_gold_cup_direct(finals, direct, 16);
    if (gold == NATQ_C_GOLD && !m && !rt_unwinding) m = kept(obj, 1, direct, 16);
    if (!rt_unwinding) keep(obj, team, n > drawn ? n : drawn, direct, m);
}

static void set_up(uint32_t obj)
{
    const SeasonChain *c = chain_of(obj);
    uint32_t only;
    g_mem[obj + F_BASE_DONE] = 1;
    wr32(g_mem, obj + F_COMPLETE, 0);
    if (c && can_play(which(obj), finals_of(which(obj), year_of(obj)), c, &only)) {
        season_chain_set_up(obj, c, 0);
        return;
    }
    if (rt_unwinding) return;
    season_chain_set_up(obj, NULL, 0);
    fprintf(stderr, "recomp: national qualifying: %s %d: no two teams, nothing is played (L28)\n",
            def_of(which(obj))->file, year_of(obj));
}

/* The next edition on its own day. */
static void next_edition(uint32_t obj)
{
    int gold = which(obj), y = season_nat_qual_next(gold, year_of(obj), held_of(gold));
    int start = y ? season_nat_qual_start(gold, y) : 0;
    if (!start || !season_changing_rules() || season_chain_today() < first_day(gold, start) - (by_table(gold) ? TABLE_DRAW_BEFORE + 2 : START_BEFORE)) return;
    uint32_t stats = rd32(g_mem, obj + F_STATS), one[1] = {1};
    season_chain_set_up(obj, NULL, 0);                      /* frees the stages of the edition that ended */
    if (!rt_unwinding && readable(stats)) call_this(STATS_ARCHIVE, stats, 1, one);
    if (rt_unwinding) return;
    wr16(g_mem, obj + F_YEAR, (uint16_t)start);
    forget(obj);
    set_up(obj);
    if (!rt_unwinding) fprintf(stderr, "recomp: national qualifying: %s of %d starts\n", def_of(gold)->file, y);
}

static void qual_start(void)                                /* slot 2 */
{
    uint32_t self = cpu.ecx;
    season_change_start(self, 0);
    if (!rt_unwinding) season_change_start(self, 1);
    if (!rt_unwinding) rt_ret_stdcall(0, 0);
}

static void qual_update(void)                               /* slot 5, thiscall (Date *today, int), ret 8 */
{
    if (which(cpu.ecx) >= 0) {
        Cpu saved = cpu;
        uint32_t obj = cpu.ecx;
        next_edition(obj);
        if (!rt_unwinding) refresh(obj);
        /* F483: the finals' draw waits for a qualifying tie that a clash moved past its day. */
        const SeasonChain *pc = rt_unwinding ? NULL : playing(obj);
        if (pc && which(obj) == NATQ_C_GOLD && pc->step[pc->phases - 1][0].kind == 'K' && !season_chain_decided(obj, pc, pc->phases - 1))
            season_gold_cup_hold_draw(season_chain_today(), season_nat_qual_last_day(1, year_of(obj)));
        if (rt_unwinding) return;
        cpu = saved;
    }
    rt_jump(0x51f890u);
}

static void qual_advance(void)                              /* slot 10, thiscall () */
{
    const SeasonChain *c = playing(cpu.ecx);
    if (c) season_chain_advance(cpu.ecx, c);
    if (!rt_unwinding) rt_ret_cdecl(0);
}

static void qual_honours(void) { rt_ret_cdecl(0); }         /* slot 12, thiscall (): no winner */
static void qual_staff(void) { rt_ret_stdcall(0, 6); }      /* slot 17, ret 0x18 */
static void qual_fate(void) { rt_jump(0x48c6d0u); }         /* slot 18, the Comp's own text */

int season_nat_qual_base(uint32_t obj, uint32_t two[2])
{
    if (!making_obj || obj != making_obj) return 0;
    uint32_t teams[NATQ_MAX];
    int n = entrants(making_gold, finals_of(making_gold, making_start), 0, teams, 0, NULL, 0), m = 0;
    if (rt_unwinding) return 1;
    for (int i = 0; i < n && m < 2; i++)
        if (teams[i]) two[m++] = teams[i];
    for (int id = 0; id < (int)rd32(g_mem, NATION_COUNT) && m < 2; id++) {
        uint32_t t = season_nl_nation_can_play(id) ? season_nl_nation_team(id) : 0;
        if (rt_unwinding) return 1;
        if (t && (m == 0 || t != two[0])) two[m++] = t;
    }
    return 1;
}

/* A host row of the HostCountry table for each edition at one place (as gold_host_rows of season_gold_cup.c, which gives
 * the layout): the venue code plays a match with venue flag 4 at the host's national stadium (0x85c5ff..0x85c61c,
 * 0x85c727..0x85c78b). The rows are in the save with the table. */
static void host_rows(uint32_t rec, int gold)
{
    uint32_t hc = rd32(g_mem, HOSTS), key = rd32(g_mem, rec);
    uint32_t rows = readable(hc) ? rd32(g_mem, hc) : 0;
    int count = readable(hc) ? (int16_t)rd16(g_mem, hc + 4u) : 0;
    if (!readable(rows) || count <= 0 || count > 1000) return;
    struct { int year, nation, cycle; } plan[16];
    int n = 0;
    for (int i = 0; i < season_nat_qual_edition_count && n < 16; i++) {
        const NatQualEdition *e = &season_nat_qual_editions[i];
        int id = *e->host && !strcmp(e->file, season_nat_qual_file(gold)) ? season_nl_nation_by_name(e->host) : -1, have = 0;
        for (int k = 0; k < count; k++)
            if (rd32(g_mem, rows + (uint32_t)k * HOST_ROW) == key) {
                /* A row with a cycle moves on once its year is past (daily_update 0x5faafa..0x5fab01). */
                int y = (int16_t)rd16(g_mem, rows + (uint32_t)k * HOST_ROW + 4u), cycle = g_mem[rows + (uint32_t)k * HOST_ROW + 0x21u];
                have |= y == e->start || (cycle > 0 && y > e->start && (y - e->start) % cycle == 0);
            }
        if (id < 0 || have) continue;
        /* After the table the last row's form stays (Q248): the OFC host of 2024 every four years. */
        int last = gold == NATQ_C_OFC && (i + 1 == season_nat_qual_edition_count || strcmp(season_nat_qual_editions[i + 1].file, e->file));
        plan[n].year = e->start, plan[n].nation = id, plan[n++].cycle = last ? 4 : 0;
    }
    if (!n) return;
    uint32_t sz[1] = {(uint32_t)(count + n) * HOST_ROW}, now = call_cdecl(GAME_MALLOC, 1, sz), fr[1] = {rows};
    if (rt_unwinding || !readable(now)) return;
    memset(g_mem + now, 0, sz[0]);
    memcpy(g_mem + now, g_mem + rows, (size_t)count * HOST_ROW);
    call_cdecl(GAME_FREE, 1, fr);
    if (rt_unwinding) return;
    for (int k = 0; k < n; k++) {
        uint32_t row = now + (uint32_t)(count + k) * HOST_ROW;
        wr32(g_mem, row, key);
        wr16(g_mem, row + 4u, (uint32_t)plan[k].year);
        for (int j = 0; j < 6; j++) wr32(g_mem, row + 6u + 4u * (uint32_t)j, 0xffffffffu);
        wr32(g_mem, row + 6u, (uint32_t)plan[k].nation);
        wr8(g_mem, row + 0x1eu, 0xfd);                      /* the choice is fixed */
        wr16(g_mem, row + 0x1fu, 1);
        wr8(g_mem, row + 0x21u, (uint8_t)plan[k].cycle);
    }
    wr32(g_mem, hc, now);
    wr16(g_mem, hc + 4u, (uint32_t)(count + n));
}

/* The OFC qualifying of 2004 had two hosts: group 1 in Honiara (the host of the edition), group 2 in Apia (rsssf.org
 * 04oc.html; issue 303). The HostCountry table has one host a year, and set_fixture_venue 0x85c260 reads it as the
 * fixtures of a group are made, so the edition's row names Samoa while group 2 is made. Returns the row whose nation to
 * put back (season_nat_qual_group_host_end), 0 for any other group. */
uint32_t season_nat_qual_group_host(uint32_t cup, int group, uint32_t *nation)
{
    if (which(cup) != NATQ_C_OFC || group != 1 || year_of(cup) != 2004) return 0;
    uint32_t hc = rd32(g_mem, HOSTS), rec = rd32(g_mem, cup + 4u);
    uint32_t rows = readable(hc) ? rd32(g_mem, hc) : 0;
    int count = readable(hc) ? (int16_t)rd16(g_mem, hc + 4u) : 0, samoa = season_nl_nation_by_name("Samoa");
    if (!readable(rows) || !readable(rec) || count <= 0 || count > 1000 || samoa < 0) return 0;
    uint32_t key = rd32(g_mem, rec);
    for (int k = 0; k < count; k++) {
        uint32_t row = rows + (uint32_t)k * HOST_ROW;
        if (rd32(g_mem, row) != key || (int16_t)rd16(g_mem, row + 4u) != 2004) continue;
        *nation = rd32(g_mem, row + 6u);
        wr32(g_mem, row + 6u, (uint32_t)samoa);
        fprintf(stderr, "recomp: national qualifying: OFC 2004 group 2 is played in Samoa\n");
        return row;
    }
    return 0;
}

void season_nat_qual_group_host_end(uint32_t row, uint32_t nation)
{
    if (row) wr32(g_mem, row + 6u, nation);
}

/* The first edition whose first match comes after the game's day (a new game: after 15 August of the start year, the
 * update day of the entry). */
static int first_start(int gold, int season)
{
    long today = season_chain_today(), from = season_abs_day(season_start_year(), 8, 15);
    if (today < from) today = from;
    int start = season - 1;
    for (int i = 0; i < 16; i++) {
        int y = season_nat_qual_next(gold, start, held_of(gold));
        if (!y) return 0;
        start = season_nat_qual_start(gold, y);
        if (first_day(gold, start) > today) return start;
    }
    return 0;
}

static uint32_t make(const SeasonCompDef *d, uint32_t rec, int year, int loading)
{
    int gold = comp_of(d), start = loading ? year : first_start(gold, year);
    if (!loading && !season_changing_rules()) return 0;
    uint32_t v = start ? season_comps_vtable(d, SUPER_VTABLE, 40) : 0, size[1] = {SUPER_SIZE};
    if (!v) return 0;
    season_comps_set_slot(v, 2, "nat_qual_start", qual_start);
    season_comps_set_slot(v, 5, "nat_qual_update", qual_update);
    season_comps_set_slot(v, 10, "nat_qual_advance", qual_advance);
    season_comps_set_slot(v, 12, "nat_qual_honours", qual_honours);
    season_comps_set_slot(v, 17, "nat_qual_staff", qual_staff);
    season_comps_set_slot(v, 18, "nat_qual_fate", qual_fate);
    uint32_t obj = call_cdecl(GAME_NEW, 1, size), ca[2] = {(uint32_t)start, rec};
    if (rt_unwinding || !readable(obj)) return 0;
    making_obj = obj, making_gold = gold, making_start = start;
    obj = call_this(SUPER_CTOR, obj, 2, ca);
    if (!rt_unwinding && readable(obj)) {
        wr32(g_mem, obj, v);
        wr8(g_mem, obj + F_KIND, 4);
        host_rows(rec, gold);                   /* first: set_up makes the groups, which read their host */
        if (!rt_unwinding && !loading) set_up(obj);
    }
    making_obj = 0;
    return rt_unwinding || !readable(obj) ? 0 : obj;
}

/* Season s holds an edition (its first match comes from 15 August of s to 14 August of s + 1). The object is made once,
 * in the first such season from the start season on, and stays. */
static int held(const SeasonCompDef *d, int s)
{
    int gold = comp_of(d);
    if (!season_next_rules() && !season_changing_rules()) return 0;
    for (int start = s; start <= s + 1; start++) {
        int y = finals_of(gold, start);
        long day = y ? first_day(gold, start) : 0;
        if (day > season_abs_day(s, 8, 15) && day <= season_abs_day(s + 1, 8, 15)) return 1;
    }
    return 0;
}

const SeasonCompDef season_goldcup_qual_comp = {"goldcup_qualifying", NATQ_GOLD, "CONCACAF Gold Cup Qualifying", ENTRY, make,
                                                "World Cup CONCACAF Qualifying Section", "Gold Cup Qualifying", 12, 0, held};
const SeasonCompDef season_ofc_qual_comp = {"ofc_nations_qualifying", NATQ_OFC, "OFC Nations Cup Qualifying", ENTRY, make,
                                            "World Cup Oceania Qualifying Section", "OFC Nations Cup Qualifying", 12, 0, held};
const SeasonCompDef season_acn_qual_comp = {"acn_qualifying", NATQ_ACN, "Africa Cup of Nations Qualifying", ENTRY, make,
                                            "World Cup African Qualifying Section", "ACN Qualifying", 12, 0, held};
/* Its own record: the original's spare record "Asian Cup Qualifying" is the UEFA Nations League's (season_nl.c). */
const SeasonCompDef season_asian_qual_comp = {"asian_cup_qualifying", NATQ_ASIAN, "AFC Asian Cup Qualifying", ENTRY, make,
                                              "World Cup Asian Qualifying Section", "Asian Cup Qualifying", 12, 0, held};

