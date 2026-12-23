/* The game part of the club cup chains (season_club_chain_game.h, 0.7.4 slice 27): the stages of a Cup object play the
 * steps of its chain. The stages are the ones that the cup group engine of 0.6.0 makes (season_cup_groups.c has the
 * evidence of the Cup's stage loop): a group is a League_Stage (0x68b100), a knockout step a Cup_Stage (0x522e00) of
 * one round, whose clubs pair as its list gives them and whose first club is at home in the first match
 * (Cup_Stage::map_fixture_tree 0x5241e0, as season_bel_playoffs.c make_tie). The cup's own round table (+0xa3) is not
 * played: +0xb1 is set, so Cup::update_for_date 0x51f890 calls slot 10 each day while the stages up to +0x30 are
 * complete and +0x30 < +0x2c - 1 (0x51f8da..0x51f8f5). A league stage takes its matches from the fixed list at +0xea
 * (season_uefa_league.c). A save keeps +0x2c, +0x30 and the stages (Cup::save_cup_to_disk 0x5210f0). */
#include "win.h"
#include "season_english.h"
#include "season.h"
#include "season_afc_clubs.h"
#include "season_change.h"
#include "season_club_chain_game.h"
#include "season_orphan_fixtures.h"
#include "season_comps.h"
#include "season_rules.h"
#include "season_con_champ.h"
#include "season_cups.h"
#include "season_nat_qual.h"
#include "season_ofc_champ.h"
#include "season_shape.h"
#include "season_tie_legs.h"
#include "season_uefa_days.h"
#include "season_uefa_league.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAME_DATE 0xae2c90u             /* s16 day of the year (0 = 1 January), s16 year */
#define CUP_STAGES 0xcu
#define CUP_STAGE_COUNT 0x2cu
#define CUP_STAGE_NOW 0x30u
#define CUP_YEAR 0x40u
#define CUP_TEAMS 0x3eu
#define CUP_TEAM_LIST 0xa7u             /* 6 bytes a club: the club, the seed, the fate (+5, 1 a winner) */
#define CUP_BASE_DONE 0xb1u
#define ROUND_SIZE 0x68u
#define DAY_SIZE 0x41u                  /* a match day of a League round table (0x68a160) */
#define CLUB_NATION 0x53u
#define CLUB_REPUTATION 0x80u
#define NATIONS_TABLE 0xae23a8u
#define NATION_SIZE 0x122u

#define F_LEAGUE_ROW 0x006826d0u        /* League::get_table_row, thiscall (index) */
#define F_RANDOM 0x0090cfc0u
#define F_MALLOC 0x00944e46u
#define F_FREE 0x009452cau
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

typedef struct {
    uint32_t club;
    int group;                          /* the group it comes from, -1 none */
    char zone;                          /* 'W', 'E' or 0: the club's, or that of the place of a hole */
} Entrant;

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

static int game_random(int n, void *ctx)
{
    (void)ctx;
    if (rt_unwinding) return -1;
    if (n <= 1) return 0;
    uint32_t a[1] = {(uint32_t)n};
    int k = (int)call_cdecl(F_RANDOM, 1, a);
    return rt_unwinding ? -1 : k < 0 || k >= n ? 0 : k;
}

int season_chain_on(void)
{
    const char *v = getenv("RECOMP_CUPS");                  /* as season_game of season_cup_groups.c */
    if (v && !strcmp(v, "off")) return 0;
    /* No rules table: the chains are not known, and the base game stays the original (L2). */
    return season_code_on() && season_rules_count() && (season_start_year() != SEASON_FIRST_YEAR || season_changing_rules());
}

static int object_year(uint32_t cup) { return (int16_t)rd16(g_mem, cup + CUP_YEAR); }

int season_chain_year(uint32_t cup) { return season_rule_year(object_year(cup)); }

const SeasonChain *season_chain_for(uint32_t cup, const char *file)
{
    return season_chain_on() && readable(cup) ? season_chain(file, season_chain_year(cup)) : NULL;
}

const SeasonChain *season_chain_playing(uint32_t cup, const char *file)
{
    const SeasonChain *c = season_chain_for(cup, file);
    return c && (int32_t)rd32(g_mem, cup + CUP_STAGE_COUNT) == c->stages ? c : NULL;
}

long season_chain_first_day(const char *file, int y)
{
    const SeasonChain *c = season_chain(file, season_rule_year(y));
    return c ? season_chain_abs(&c->step[0][0].day[0], y) : 0;
}

long season_chain_today(void)
{
    return season_abs_day((int16_t)rd16(g_mem, GAME_DATE + 2), 1, 1) + (int16_t)rd16(g_mem, GAME_DATE);
}

/* ---- The stages ---- */

static uint32_t stage_at(uint32_t cup, int i)
{
    uint32_t arr = rd32(g_mem, cup + CUP_STAGES);
    return readable(arr) ? rd32(g_mem, arr + 4u * (uint32_t)i) : 0;
}

/* The stage arrays made in this game, as season_cup_groups.c: a pair counts only while the cup still holds it. */
static struct { uint32_t cup, arr; } made[16];

void season_chain_reset(void) { memset(made, 0, sizeof made); }

static int big_array(uint32_t cup)
{
    uint32_t arr = rd32(g_mem, cup + CUP_STAGES);
    for (int i = 0; i < 16; i++)
        if (arr && made[i].cup == cup && made[i].arr == arr) return 1;
    uint32_t big = game_malloc(4u * (CHAIN_STAGES + 1));
    if (!big) return 0;
    game_free(arr);                     /* the stages are gone (free_stages) */
    if (rt_unwinding) return 0;
    wr32(g_mem, cup + CUP_STAGES, big);
    int slot = 15;
    for (int i = 0; i < 16; i++)
        if (made[i].cup == cup || !made[i].cup) {
            slot = i;
            break;
        }
    made[slot].cup = cup, made[slot].arr = big;
    return 1;
}

/* Deletes the stages up to +0x30 (as EuropeanCup::start_new_season 0x584e04..0x584e28). */
static void free_stages(uint32_t cup)
{
    uint32_t arr = rd32(g_mem, cup + CUP_STAGES);
    int32_t now = (int32_t)rd32(g_mem, cup + CUP_STAGE_NOW);
    for (int i = 0; readable(arr) && i <= now && i <= CHAIN_STAGES && !rt_unwinding; i++) {
        uint32_t st = rd32(g_mem, arr + 4u * (uint32_t)i);
        if (readable(st)) {
            uint32_t a[1] = {1};
            call_this(rd32(g_mem, rd32(g_mem, st)), st, 1, a);      /* the scalar deleting destructor */
        }
        if (!rt_unwinding) wr32(g_mem, arr + 4u * (uint32_t)i, 0);
    }
    if (!rt_unwinding) wr32(g_mem, cup + CUP_STAGE_NOW, 0xffffffffu);
}

void season_chain_set_up(uint32_t cup, const SeasonChain *c, int class_stages)
{
    Cpu saved = cpu;
    if ((int32_t)rd32(g_mem, cup + CUP_STAGE_NOW) >= 0) free_stages(cup);
    if (rt_unwinding) return;
    if (c && big_array(cup)) {
        wr32(g_mem, cup + CUP_STAGE_COUNT, (uint32_t)c->stages);
        wr32(g_mem, cup + CUP_STAGE_NOW, 0xffffffffu);
        if (!season_ofc_champ_is(cup)) g_mem[cup + CUP_BASE_DONE] = 1;     /* a League has its table there */
        char form[CHAIN_FORM_MAX];
        season_chain_form(c, form, sizeof form);
        fprintf(stderr, "recomp: club chain: %s %d: %d phases, %d stages, %s\n", c->file, object_year(cup), c->phases,
                c->stages, form);
    } else if (!rt_unwinding && !c && (int32_t)rd32(g_mem, cup + CUP_STAGE_COUNT) != class_stages) {
        wr32(g_mem, cup + CUP_STAGE_COUNT, (uint32_t)class_stages);
        wr32(g_mem, cup + CUP_STAGE_NOW, 0xffffffffu);
    }
    if (!rt_unwinding) cpu = saved;
}

uint32_t season_chain_last(uint32_t cup, const SeasonChain *c)
{
    if (!c || (int32_t)rd32(g_mem, cup + CUP_STAGE_NOW) != c->stages - 1) return 0;
    uint32_t st = stage_at(cup, c->stages - 1);
    return readable(st) ? st : 0;
}

/* ---- Results of the steps ---- */

static int tie_club(uint32_t stage, int tie, int won, uint32_t *out)
{
    uint32_t list = readable(stage) ? rd32(g_mem, stage + CUP_TEAM_LIST) : 0;
    int n = readable(stage) ? (int16_t)rd16(g_mem, stage + CUP_TEAMS) : 0;
    if (!readable(list) || 2 * tie + 1 >= n) return 0;
    int first = g_mem[list + 12u * (uint32_t)tie + 5] == 1, second = g_mem[list + 12u * (uint32_t)tie + 11] == 1;
    if (first == second) return 0;
    *out = rd32(g_mem, list + 12u * (uint32_t)tie + (first == (won != 0) ? 0u : 6u));
    return readable(*out);
}

int season_chain_result(uint32_t cup, const SeasonChain *c, int ph, int won, uint32_t *out, int max)
{
    int n = 0;
    for (int k = 0; ph >= 0 && ph < c->phases && k < c->steps[ph]; k++) {
        const ChainStep *s = &c->step[ph][k];
        if (s->kind != 'K' || s->stage > (int32_t)rd32(g_mem, cup + CUP_STAGE_NOW)) continue;
        for (int t = 0; t < s->all && n < max; t++) n += tie_club(stage_at(cup, s->stage), t, won, &out[n]);
    }
    return n;
}

int season_chain_losers_ranked(uint32_t cup, const SeasonChain *c, int ph, uint32_t *out, int max)
{
    const ChainStep *s = &c->step[ph][0];
    uint32_t stage = stage_at(cup, s->stage), ties = readable(stage) ? rd32(g_mem, stage + 0xadu) : 0;
    uint32_t round = readable(ties) ? rd32(g_mem, ties) : 0;
    double score[CHAIN_CLUBS];
    int n = 0;
    for (int t = 0; readable(round) && s->kind == 'K' && t < s->all && n < max; t++) {
        uint32_t club = 0, first = rd32(g_mem, rd32(g_mem, stage + CUP_TEAM_LIST) + 12u * (uint32_t)t);
        if (!tie_club(stage, t, 0, &club)) continue;
        uint32_t tie = round + 0x35u * (uint32_t)t;
        /* Goals at 90 minutes of the home and the away club: match 1 at +0x14, match 2 at +0x1e (0x51a449, 0x51a43d). */
        int a1 = (int8_t)g_mem[tie + 0x14], b1 = (int8_t)g_mem[tie + 0x15], b2 = (int8_t)g_mem[tie + 0x1e],
            a2 = (int8_t)g_mem[tie + 0x1f];
        int won1 = club == first ? a1 : b1, lost1 = club == first ? b1 : a1;
        int won2 = club == first ? a2 : b2, lost2 = club == first ? b2 : a2, away = club == first ? a2 : b1;
        int points = (won1 > lost1 ? 3 : won1 == lost1) + (won2 > lost2 ? 3 : won2 == lost2);
        double sc = points * 1e6 + (won1 + won2 - lost1 - lost2) * 1e4 + (won1 + won2) * 100 + away;
        int at = n++;
        for (; at > 0 && score[at - 1] < sc; at--) score[at] = score[at - 1], out[at] = out[at - 1];
        score[at] = sc, out[at] = club;
    }
    return n;
}

static uint32_t row_at(uint32_t stage, int place)
{
    if (!readable(stage) || place >= (int16_t)rd16(g_mem, stage + CUP_TEAMS)) return 0;
    uint32_t a[1] = {(uint32_t)place};
    uint32_t row = call_this(F_LEAGUE_ROW, stage, 1, a);
    return rt_unwinding || !readable(row) ? 0 : row;
}

uint32_t season_chain_table_club(uint32_t cup, const ChainStep *s, int g, int place)
{
    uint32_t row = row_at(stage_at(cup, s->stage + g), place);
    uint32_t club = row ? rd32(g_mem, row) : 0;
    return readable(club) ? club : 0;
}

/* Points a match, then goal difference, then goals (as season_cup_groups.c row_score: 0x683210). */
double season_chain_row_score(uint32_t stage, uint32_t row)
{
    uint32_t at = row + 0xeu * (uint32_t)(int32_t)rd32(g_mem, stage + 0xad);
    int played = (int8_t)g_mem[row + 0x11], points = (int16_t)rd16(g_mem, at + 0x19);
    int gf = (int16_t)rd16(g_mem, at + 0x15), ga = (int16_t)rd16(g_mem, at + 0x17);
    return (played > 0 ? 1000.0 * points / played : 0) + (gf - ga) + gf / 1000.0;
}

/* ---- Zones and nations ---- */

/* The nations of select_qualified_clubs: the first list (0x40b96e..0x40ba56, 23 nations, entrant slots 0 to 15 at
 * 0x40be27) and the second (0x40ba44..0x40bb68, 19 nations, slots 16 to 31 at 0x40be83), by the address of their key.
 * Australia joined the AFC in 2006, in the East. Entries of the first list in SOUTH are of the West from the edition
 * of 2017 (row year 2016), as the qualifying pages of 2016 (India in the East) and 2017 (in the West) show. */
static const uint32_t zone_east[] = {0x9cf238, 0x9cf264, 0x9cf298, 0x9cf340, 0x9cf34c, 0x9cf350, 0x9cf36c, 0x9cf374,
                                     0x9cf388, 0x9cf3ac, 0x9cf3b8, 0x9cf3bc, 0x9cf3e0, 0x9cf3ec, 0x9cf404, 0x9cf46c,
                                     0x9cf484, 0x9cf48c, 0x9cf4b8, 0x9cf4c4, 0x9cf42c, 0x9cf508, 0x9cf410, 0x9cf224};
static const uint32_t zone_west[] = {0x9cf200, 0x9cf234, 0x9cf354, 0x9cf358, 0x9cf370, 0x9cf378, 0x9cf380, 0x9cf384,
                                     0x9cf390, 0x9cf40c, 0x9cf414, 0x9cf43c, 0x9cf458, 0x9cf4b0, 0x9cf4bc, 0x9cf4e4,
                                     0x9cf4fc, 0x9cf4e0, 0x9cf518};
static const uint32_t zone_south[] = {0x9cf238, 0x9cf34c, 0x9cf3bc, 0x9cf3ec, 0x9cf410, 0x9cf48c};
#define SOUTH_WEST_FROM 2016

static int in_keys(int32_t id, const uint32_t *keys, size_t n)
{
    for (size_t i = 0; i < n; i++)
        if ((int32_t)rd32(g_mem, keys[i]) == id) return 1;
    return 0;
}

char season_chain_zone(uint32_t club, int y)
{
    uint32_t nation = readable(club) ? rd32(g_mem, club + CLUB_NATION) : 0;
    if (!readable(nation)) return 0;
    int32_t id = (int32_t)rd32(g_mem, nation);
    if (id < 0) return 0;
    if (y >= 2008 && y <= 2012) {                       /* slice i1: a West club in the East; F385: India in the West */
        const char *code = nation == season_chain_nation("UAE") ? "UAE" : nation == season_chain_nation("UZB") ? "UZB"
                         : nation == season_chain_nation("IND") ? "IND" : NULL;
        char moved = code ? season_afc_moved(code, season_english_field(club, 4), season_english_field(club, 0x38), y) : 0;
        if (moved) return moved;
    }
    if (in_keys(id, zone_west, sizeof zone_west / sizeof zone_west[0])) return 'W';
    if (y >= SOUTH_WEST_FROM && in_keys(id, zone_south, sizeof zone_south / sizeof zone_south[0])) return 'W';
    return in_keys(id, zone_east, sizeof zone_east / sizeof zone_east[0]) ? 'E' : 0;
}

uint32_t season_chain_nation(const char *code)
{
    /* The nation keys (docs/research/data-map/index.cpp.md, g_key_nation_*). */
    static const struct { const char *code; uint32_t key; } keys[] = {
        {"ARG", 0x9cf218}, {"BOL", 0x9cf254}, {"BRA", 0x9cf260}, {"CHI", 0x9cf294}, {"COL", 0x9cf29c},
        {"ECU", 0x9cf2d4}, {"PAR", 0x9cf420}, {"PER", 0x9cf428}, {"URU", 0x9cf4f4}, {"VEN", 0x9cf504},
        {"MEX", 0x9cf3d0}, {"USA", 0x9cf4f8}, {"CRC", 0x9cf2a8}, {"HON", 0x9cf33c},
        {"CAN", 0x9cf280}, {"GUA", 0x9cf324}, {"SLV", 0x9cf2e0}, {"PAN", 0x9cf418}, {"NCA", 0x9cf3f8},
        {"BLZ", 0x9cf248}, {"PUR", 0x9cf438}, {"TRI", 0x9cf4d4}, {"JAM", 0x9cf368}, {"HAI", 0x9cf334},
        {"GUY", 0x9cf330}, {"DOM", 0x9cf2cc}, {"SUR", 0x9cf4a0}, {"FIJ", 0x9cf2f8}, {"NZL", 0x9cf3f4},
        {"NCL", 0x9cf530}, {"PNG", 0x9cf41c}, {"SOL", 0x9cf478}, {"TAH", 0x9cf4b4}, {"VAN", 0x9cf500},
        {"SAM", 0x9cf514}, {"COK", 0x9cf2a4}, {"ASA", 0x9cf52c}, {"TGA", 0x9cf4d0}, {"AUS", 0x9cf224},
        /* Slice i1: the AFC. */
        {"IRN", 0x9cf354}, {"IRQ", 0x9cf358}, {"KSA", 0x9cf458}, {"UAE", 0x9cf4e4}, {"KUW", 0x9cf380}, {"QAT", 0x9cf43c},
        {"TJK", 0x9cf4bc}, {"TKM", 0x9cf4e0}, {"UZB", 0x9cf4fc}, {"YEM", 0x9cf518}, {"JOR", 0x9cf370}, {"PLE", 0x9cf414},
        {"SYR", 0x9cf4b0}, {"BHR", 0x9cf234}, {"KGZ", 0x9cf384}, {"LIB", 0x9cf390}, {"OMA", 0x9cf40c}, {"CHN", 0x9cf298},
        {"JPN", 0x9cf36c}, {"KOR", 0x9cf484}, {"THA", 0x9cf4c4}, {"VIE", 0x9cf508}, {"HKG", 0x9cf340}, {"MDV", 0x9cf3bc},
        {"SIN", 0x9cf46c}, {"MAC", 0x9cf3ac}, {"BRU", 0x9cf264}, {"IDN", 0x9cf350}, {"IND", 0x9cf34c}, {"SRI", 0x9cf48c},
        {"MYA", 0x9cf3e0}, {"MAS", 0x9cf3b8}, {"PHI", 0x9cf42c}, {"BAN", 0x9cf238}, {"CAM", 0x9cf374}};
    for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        if (strcmp(code, keys[i].code)) continue;
        int32_t id = (int32_t)rd32(g_mem, keys[i].key);
        uint32_t base = rd32(g_mem, NATIONS_TABLE);
        return id >= 0 && base ? base + (uint32_t)id * NATION_SIZE : 0;
    }
    return 0;
}

static uint32_t nation_of(uint32_t club) { return readable(club) ? rd32(g_mem, club + CLUB_NATION) : 0; }

static int reputation(uint32_t club) { return (int16_t)rd16(g_mem, club + CLUB_REPUTATION); }

static const char *club_name(uint32_t club) { return readable(club) ? win_str(club + 4) : "-"; }

/* ---- The entrants of a step ---- */

static int holds(const Entrant *e, int n, uint32_t club)
{
    for (int i = 0; i < n; i++)
        if (e[i].club == club) return 1;
    return 0;
}

static int add(Entrant *e, int n, uint32_t club, int group)
{
    if (!readable(club) || n >= CHAIN_CLUBS || holds(e, n, club)) return n;
    e[n].club = club, e[n].group = group, e[n].zone = 0;
    return n + 1;
}

static int in_zone(const ChainStep *s, uint32_t club, int y)
{
    return (s->zone != 'W' && s->zone != 'E') || season_chain_zone(club, y) == s->zone;
}

/* Slice i1: the AFC Champions League and ACL Two too (L28). A step with no tie left there, and a group of one club,
 * is a table of one club (a League_Stage with no match), so that the stages of the cup stay in order. */
static int afc_holes(const SeasonChain *c) { return season_chain_empty_places(c->file); }     /* and the CONMEBOL cups (S11) */

static int collect(uint32_t cup, const SeasonChain *c, int ph, int k, Entrant *e);
static int holes_on(uint32_t cup, const SeasonChain *c);
static int add_hole(Entrant *e, int n);
static ChainRecord record_of(uint32_t cup, const SeasonChain *c, int from, int ph, uint32_t club);

/* A place of a table that no club has (L28): a hole of the zone, when the step takes it. */
static int table_hole(uint32_t cup, const SeasonChain *c, const ChainStep *s, char zone, Entrant *e, int n)
{
    if (!afc_holes(c) || rt_unwinding || ((s->zone == 'W' || s->zone == 'E') && zone != s->zone)) return n;
    (void)cup;
    n = add_hole(e, n);
    e[n - 1].zone = zone;
    return n;
}

static char part_zone(const ChainStep *t, int g) { return !t->zone ? 0 : g < t->west ? 'W' : 'E'; }

static int is_bracket(char rule) { return rule == 't' || rule == 'V' || rule == 'v' || rule == 'e'; }

/* A group's number over all the cup, so that two clubs of one group are known in the next phase. */
static int from_tables(uint32_t cup, const SeasonChain *c, const ChainStep *s, const ChainSrc *x, int y, Entrant *e, int n)
{
    for (int k = 0; k < c->steps[x->phase]; k++) {
        const ChainStep *t = &c->step[x->phase][k];
        int parts = t->kind == 'G' ? t->all : t->kind == 'L' ? 2 : 0;
        if (x->kind == 'g' && t->kind == 'G' && (s->rule == 'd' || s->res)) {       /* in the order of their results */
            int done[CHAIN_STAGES] = {0};
            for (int i = 0; i < parts; i++) {
                int best = -1;
                double score = 0;
                uint32_t club = 0;
                for (int g = 0; g < parts; g++) {
                    uint32_t row = done[g] ? 0 : row_at(stage_at(cup, t->stage + g), x->place - 1);
                    if (rt_unwinding) return n;
                    if (!row) continue;
                    double sc = season_chain_row_score(stage_at(cup, t->stage + g), row);
                    if (best < 0 || sc > score) best = g, score = sc, club = rd32(g_mem, row);
                }
                if (best < 0) break;
                done[best] = 1;
                n = add(e, n, club, t->stage + best);
            }
        } else if (x->kind == 'g' && t->kind == 'G')
            for (int g = 0; g < parts; g++) {
                uint32_t club = season_chain_table_club(cup, t, g, x->place - 1);
                if (rt_unwinding) return n;
                if (club && in_zone(s, club, y)) n = add(e, n, club, t->stage + g);
                else if (!club && s->rule == 'F' && holes_on(cup, c)) n = add_hole(e, n);      /* each keeps its place */
                else if (!club) n = table_hole(cup, c, s, part_zone(t, g), e, n);
            }
        if (x->kind == 't' && t->kind == 'L')
            for (int g = 0; g < parts; g++)
                for (int p = 0; p < x->place; p++) {
                    uint32_t club = season_chain_table_club(cup, t, g, p);
                    if (rt_unwinding) return n;
                    if (club && in_zone(s, club, y)) n = add(e, n, club, -1);
                    else if (!club) n = table_hole(cup, c, s, g ? 'E' : 'W', e, n);
                }
        for (int z = 0; x->kind == 'b' && t->kind == 'G' && z < 2; z++) {
            struct { uint32_t club; double score; int group; } best[12];
            int m = 0;
            if ((s->zone == 'W' && z) || (s->zone == 'E' && !z)) continue;
            for (int g = 0; g < parts && m < 12; g++) {
                if (t->zone && (g < t->west) == (z == 1)) continue;
                if (!t->zone && z) continue;
                uint32_t row = row_at(stage_at(cup, t->stage + g), x->place - 1);
                if (rt_unwinding) return n;
                if (!row) continue;
                best[m].club = rd32(g_mem, row), best[m].group = t->stage + g;
                best[m++].score = season_chain_row_score(stage_at(cup, t->stage + g), row);
            }
            for (int i = 0; i < x->count && i < m; i++) {
                int b = i;
                for (int j = i + 1; j < m; j++)
                    if (best[j].score > best[b].score) b = j;
                __typeof__(best[0]) swap = best[i];
                best[i] = best[b], best[b] = swap;
                n = add(e, n, best[i].club, best[i].group);
            }
            int parts_z = !t->zone ? parts : z ? parts - t->west : t->west;
            for (int i = m; parts_z > 0 && i < x->count; i++) n = table_hole(cup, c, s, t->zone ? (z ? 'E' : 'W') : 0, e, n);
        }
    }
    return n;
}

/* The club list of the cup (Cup +0xa7), or the one that the Oceania League object makes for each phase. */
static int club_list(uint32_t cup, const SeasonChain *c, int ph, uint32_t *out)
{
    if (season_ofc_champ_is(cup)) return season_ofc_champ_list(cup, c, ph, out);
    if (season_nat_qual_is(cup)) return season_nat_qual_list(cup, c, ph, out);     /* slice 28c: national teams */
    uint32_t list = rd32(g_mem, cup + CUP_TEAM_LIST);
    int n = (int16_t)rd16(g_mem, cup + CUP_TEAMS);
    if (!readable(list)) return 0;
    if (n > CHAIN_CLUBS) n = CHAIN_CLUBS;
    for (int i = 0; i < n; i++) out[i] = rd32(g_mem, list + 6u * (uint32_t)i);
    return n;
}

/* Slice 28b (L28): a place of the CONCACAF Champions Cup with no club of its nation in the database stays empty. Its
 * entrant is the club 0 (a hole), in the place of its source. A tie with a hole has no match: its stage does not hold
 * it and the other club is through (step_club). In a group the place is missing. */
static int holes_on(uint32_t cup, const SeasonChain *c)
{
    return season_con_champ_is(cup) || season_nat_qual_is(cup) || afc_holes(c);
}

static int add_hole(Entrant *e, int n)
{
    if (n >= CHAIN_CLUBS) return n;
    e[n].club = 0, e[n].group = -1, e[n].zone = 0;
    return n + 1;
}

static int rank(uint32_t club);

/* 1 for a rule whose pairs are the order of the sources: a tie with a hole keeps its number. With every other rule
 * the ties with a hole come last (put_byes_last). */
static int fixed_pairs(char rule) { return rule == 'b' || rule == 'B' || rule == 'h' || rule == 'c'; }

/* The winner (won 1) or the loser of tie t of a knockout step, with its ties with a hole. 0 when there is none. */
static int step_club(uint32_t cup, const SeasonChain *c, int ph, int k, int t, int won, uint32_t *out)
{
    const ChainStep *s = &c->step[ph][k];
    uint32_t stage = s->stage <= (int32_t)rd32(g_mem, cup + CUP_STAGE_NOW) ? stage_at(cup, s->stage) : 0;
    int held = readable(stage) ? (int16_t)rd16(g_mem, stage + CUP_TEAMS) / 2 : 0;
    if (!holes_on(cup, c) || (!held && !(afc_holes(c) && readable(stage))) || held >= s->all) return tie_club(stage, t, won, out);
    Entrant e[CHAIN_CLUBS];
    int n = collect(cup, c, ph, k, e);
    if (rt_unwinding) return 0;
    if (fixed_pairs(s->rule)) {
        int at = 0;
        for (int i = 0; i <= t && 2 * i + 1 < n; i++) {
            uint32_t a = e[2 * i].club, b = e[2 * i + 1].club;
            if (a && b) {
                if (i == t) return tie_club(stage, at, won, out);
                at++;
            } else if (i == t) {
                *out = won ? (a ? a : b) : 0;
                return *out != 0;
            }
        }
        return 0;
    }
    uint32_t list = rd32(g_mem, stage + CUP_TEAM_LIST);
    if (s->rule == 'Y' || s->rule == 'Z') {             /* slice 28c: tie t holds the t-th seed, whatever ties are left out */
        for (int i = 1; i < n; i++)
            for (int j = i; j > 0 && rank(e[j].club) > rank(e[j - 1].club); j--) {
                Entrant x = e[j];
                e[j] = e[j - 1], e[j - 1] = x;
            }
        uint32_t seed = t < n ? e[t].club : 0;
        for (int j = 0; seed && j < 2 * held && readable(list); j++)
            if (rd32(g_mem, list + 6u * (uint32_t)j) == seed) return tie_club(stage, j / 2, won, out);
        *out = won ? seed : 0;
        return *out != 0;
    }
    if (t < held) return tie_club(stage, t, won, out);
    if (!won) return 0;
    for (int i = 0, at = held; i < n; i++) {            /* the clubs that no tie holds, in the order of the sources */
        int in = !e[i].club;
        for (int j = 0; j < 2 * held && !in && readable(list); j++) in = rd32(g_mem, list + 6u * (uint32_t)j) == e[i].club;
        if (!in && at++ == t) {
            *out = e[i].club;
            return 1;
        }
    }
    return 0;
}

int season_chain_through(uint32_t cup, const SeasonChain *c, int ph, int won, uint32_t *out, int max)
{
    int n = 0;
    for (int k = 0; k < c->steps[ph] && !rt_unwinding; k++)
        for (int t = 0; c->step[ph][k].kind == 'K' && t < c->step[ph][k].all && n < max && !rt_unwinding; t++)
            {
                uint32_t club = 0;
                int got = step_club(cup, c, ph, k, t, won, &club);
                if (got || won) out[n++] = got ? club : 0;      /* a tie of two empty places has no winner: 0 */
            }
    return rt_unwinding ? 0 : n;
}

int season_chain_decided(uint32_t cup, const SeasonChain *c, int ph)
{
    for (int k = 0; k < c->steps[ph]; k++) {
        const ChainStep *s = &c->step[ph][k];
        uint32_t stage = s->kind == 'K' && s->stage <= (int32_t)rd32(g_mem, cup + CUP_STAGE_NOW) ? stage_at(cup, s->stage) : 0, x;
        if (!readable(stage)) return 0;
        for (int t = 0; t < (int16_t)rd16(g_mem, stage + CUP_TEAMS) / 2; t++)
            if (!tie_club(stage, t, 1, &x)) return 0;
    }
    return 1;
}

/* The order of the five clubs with byes in their places (rule c), by reputation. A hole is last. */
static void seat_byes(Entrant *e, int n)
{
    uint32_t club[8];
    int m = 0;
    for (int t = 0; t < 8 && n == 16; t++)
        if (season_chain_seat(t) >= 0) club[m++] = e[2 * t + 1].club;
    for (int i = 1; i < m; i++)
        for (int k = i; k > 0 && club[k] && (!club[k - 1] || reputation(club[k]) > reputation(club[k - 1])); k--) {
            uint32_t x = club[k];
            club[k] = club[k - 1], club[k - 1] = x;
        }
    for (int t = 0; t < 8 && n == 16; t++)
        if (season_chain_seat(t) >= 0) e[2 * t + 1].club = club[season_chain_seat(t)];
}

/* The clubs of a step in the order of its sources; new clubs come from the club list. */
static int collect(uint32_t cup, const SeasonChain *c, int ph, int k, Entrant *e)
{
    const ChainStep *s = &c->step[ph][k];
    int y = season_chain_year(cup), n = 0, want = season_chain_step_clubs(s, 0), open = 0;
    int at = season_chain_list_at(c, ph, k), end = at + s->fresh;
    uint32_t out[CHAIN_CLUBS], list[CHAIN_CLUBS];
    int count = club_list(cup, c, ph, list);
    if (rt_unwinding) return 0;
    for (int i = 0; i < s->srcs && !rt_unwinding; i++) {
        const ChainSrc *x = &s->src[i];
        int m = 0;
        switch (x->kind) {
        case 'n':
            for (int j = 0; j < x->count && at < end && at < count; j++, at++)
                if (!list[at] && holes_on(cup, c)) {
                    n = add_hole(e, n);
                    if (s->zone) e[n - 1].zone = at - (end - s->fresh) < s->fresh_w ? 'W' : 'E';
                } else {
                    n = add(e, n, list[at], -1);
                }
            break;
        case 'f':
            open = 1;
            break;
        case 'w':
        case 'l':
            if (x->tie >= 0) {
                int t = x->tie;
                for (int q = 0; q < c->steps[x->phase]; q++) {
                    const ChainStep *b = &c->step[x->phase][q];
                    if (b->kind != 'K') continue;
                    if (t < b->all) {
                        m = step_club(cup, c, x->phase, q, t, x->kind == 'w', out);
                        if (!m && holes_on(cup, c)) n = add_hole(e, n);
                        break;
                    }
                    t -= b->all;
                }
            } else if (holes_on(cup, c)) {
                for (int q = 0; q < c->steps[x->phase]; q++)
                    for (int t = 0; c->step[x->phase][q].kind == 'K' && t < c->step[x->phase][q].all; t++) {
                        uint32_t club = 0;
                        const ChainStep *b = &c->step[x->phase][q];
                        if (step_club(cup, c, x->phase, q, t, x->kind == 'w', &club)) {
                            if (in_zone(s, club, y)) n = add(e, n, club, -1);
                        } else if ((x->kind == 'w' || s->rule == 'F') && (!afc_holes(c) || (s->zone != 'W' && s->zone != 'E') || b->zone == s->zone)) {
                            n = add_hole(e, n);
                            if (b->zone == 'W' || b->zone == 'E') e[n - 1].zone = b->zone;
                        }
                    }
            } else {
                m = season_chain_result(cup, c, x->phase, x->kind == 'w', out, CHAIN_CLUBS);
                if (s->res && x->kind == 'w')           /* slice i1: the best records of their ties first (Pot 1 of 2017 to 2020) */
                    for (int i = 1; i < m; i++)
                        for (int j = i; j > 0; j--) {
                            ChainRecord a = record_of(cup, c, x->phase, x->phase + 1, out[j]);
                            ChainRecord b = record_of(cup, c, x->phase, x->phase + 1, out[j - 1]);
                            if (season_chain_record_cmp(&a, &b) <= 0) break;
                            uint32_t t = out[j];
                            out[j] = out[j - 1], out[j - 1] = t;
                        }
            }
            for (int j = 0; j < m; j++)
                if (in_zone(s, out[j], y)) n = add(e, n, out[j], -1);
            break;
        case 'g':
        case 'b':
        case 't':
            n = from_tables(cup, c, s, x, y, e, n);
            break;
        default:
            m = season_chain_outside(cup, x->kind, out, x->count);
            for (int j = 0; j < m && !rt_unwinding; j++) n = add(e, n, out[j], -1);
            if (m < x->count)
                fprintf(stderr, "recomp: club chain: %s %d phase %d: %d of %d clubs of source %c\n", c->file,
                        object_year(cup), ph, m, x->count, x->kind);
        }
    }
    if (rt_unwinding) return 0;
    if (s->rule == 'c') seat_byes(e, n);
    if (s->zone || open)
        for (; at < end && at < count && n < want; at++)
            n = !list[at] && holes_on(cup, c) ? add_hole(e, n) : add(e, n, list[at], -1);
    if (afc_holes(c)) {                                 /* slice i1: every place that has no club is a hole of its zone */
        int have[2] = {0, 0};
        for (int i = 0; i < n; i++) {
            if (e[i].club) e[i].zone = season_chain_zone(e[i].club, y);
            if (e[i].zone) have[e[i].zone == 'E']++;
        }
        for (int i = 0; i < n && s->zone; i++)
            if (!e[i].zone) {
                int z = have[0] < season_chain_step_clubs(s, 'W') ? 0 : 1;
                e[i].zone = z ? 'E' : 'W', have[z]++;
            }
        while (n < want) {
            n = add_hole(e, n);
            if (!s->zone) continue;
            int z = have[0] < season_chain_step_clubs(s, 'W') ? 0 : 1;
            e[n - 1].zone = z ? 'E' : 'W', have[z]++;
        }
        return n;
    }
    /* A place that no source fills (a nation or a competition with too few clubs in the database, L5). */
    for (int z = 0; z < 2 && !rt_unwinding; z++) {
        char zone = s->zone ? (z ? 'E' : 'W') : 0;
        int need = season_chain_step_clubs(s, zone), have = 0;
        if (zone && need == 0) continue;
        for (int i = 0; i < n; i++) have += !zone || season_chain_zone(e[i].club, y) == zone;
        for (; have < need && n < want; have++) {
            uint32_t skip[2 * CHAIN_CLUBS];
            int m = 0;
            for (int i = 0; i < n; i++) skip[m++] = e[i].club;
            for (int i = 0; i < count && m < 2 * CHAIN_CLUBS; i++) skip[m++] = list[i];
            uint32_t club = season_chain_spare(cup, zone, skip, m);
            if (rt_unwinding || !club) break;
            fprintf(stderr, "recomp: club chain: %s %d phase %d: %.50s takes an open place\n", c->file, object_year(cup),
                    ph, club_name(club));
            n = add(e, n, club, -1);
        }
        if (!zone) break;
    }
    return n;
}

/* ---- Dates ---- */

typedef struct { int day, month, year; } GameDay;      /* month 0 to 11, year after the object's */

static GameDay game_day(long abs, int y)
{
    int yy, m, d;
    season_from_abs_day(abs, &yy, &m, &d);
    return (GameDay){d, m - 1, yy - y};
}

/* The days of a step as days since 1970. A step that starts too late (a game that starts inside the edition, a tie
 * of the phase before that ended late) moves its first days: the day after today, the next ones 3 days apart. */
static int step_days(uint32_t cup, const ChainStep *s, int east, long *out)
{
    int y = object_year(cup), n = east && s->days_e ? s->days_e : s->days;
    const ChainDay *d = east && s->days_e ? s->day_e : s->day;
    long from = season_chain_today() + 1;
    for (int i = 0; i < n; i++) {
        out[i] = season_chain_abs(&d[i], y);
        if (out[i] < from) {
            fprintf(stderr, "recomp: club chain: a match day of %d moves %ld days\n", y, from - out[i]);
            out[i] = from;
        }
        from = out[i] + (season_nat_qual_is(cup) ? 2 : 3);       /* a national group has a match every second day */
    }
    return n;
}

/* ---- The draw of a step ---- */

static void failed(uint32_t cup, const SeasonChain *c, const char *why)
{
    int32_t now = (int32_t)rd32(g_mem, cup + CUP_STAGE_NOW);
    fprintf(stderr, "recomp: club chain: %s %d: FAILED (%s), the cup ends\n", c->file, object_year(cup), why);
    wr32(g_mem, cup + CUP_STAGE_COUNT, (uint32_t)(now + 1));
    season_chain_note(cup, "failed");
    season_shape_fail();
}

/* The third place match of a chain: the code of a fourth round, with its name in docs/research/round-names.tsv. Not
 * the Cup's own code 0x8c: a Cup ends its count of rounds before a round of that code (0x51c6a9, 0x51caea), so a stage
 * of one such round never ends. */
#define THIRD_PLACE_CODE 40

/* The round's name (season_new_cup_round_code): final 150, semi-final 130, quarter-final 120, else by number. */
static int round_code(uint32_t obj, const SeasonChain *c, int ph, const ChainStep *s)
{
    if (season_nat_qual_is(obj)) return 10 * (ph < 4 ? ph + 1 : 4);      /* a qualifying has no final */
    int groups = 0, eq = s->zone == 'W' || s->zone == 'E' ? 2 * s->all : s->all;
    for (int p = 0; p < ph; p++) groups |= c->step[p][0].kind != 'K';
    if (ph == c->phases - 1 && s->all == 1) return s->srcs && s->src[0].kind == 'l' ? THIRD_PLACE_CODE : 150;
    int cup = c->step[c->phases - 1][0].all == 1 && c->step[c->phases - 1][0].kind == 'K';
    if (cup && (groups || ph >= c->phases - 3)) {
        if (eq == 2) return 130;
        if (eq == 4) return 120;
    }
    return groups ? 20 : 10 * (ph < 4 ? ph + 1 : 4);
}

static int rank(uint32_t club) { return club ? reputation(club) : -100000; }

/* The draw of round one from 2024: the opponents of the three pre-seeded clubs are clubs of the database. */
static int seeds_play(const Entrant *e, int *pair, int n)
{
    for (int i = 0; i < 3 && i < n / 2; i++) {
        if (e[pair[2 * i]].club && e[pair[2 * i + 1]].club) continue;
        int cand[CHAIN_CLUBS], m = 0;
        for (int t = 3; t < n / 2; t++)
            if (e[pair[2 * t]].club && e[pair[2 * t + 1]].club) cand[m++] = t;
        int j = m ? game_random(m, NULL) : 0;
        if (j < 0) return 0;
        for (int q = 0; m && q < 2; q++)                /* the unseeded club of the pair (no nation rule) */
            if (pair[2 * i + q] >= n / 2)
                for (int r = 0; r < 2; r++)
                    if (pair[2 * cand[j] + r] >= n / 2) {
                        int x = pair[2 * i + q];
                        pair[2 * i + q] = pair[2 * cand[j] + r], pair[2 * cand[j] + r] = x;
                        q = r = 2;
                    }
    }
    return 1;
}

/* Takes the ties with a hole out of the pairs and logs the clubs that are through. Returns the clubs left. */
static int drop_byes(uint32_t cup, const SeasonChain *c, int ph, const Entrant *e, int *pair, int n)
{
    int m = 0;
    for (int i = 0; i + 1 < n; i += 2) {
        uint32_t a = e[pair[i]].club, b = e[pair[i + 1]].club;
        if (a && b)
            pair[m] = pair[i], pair[m + 1] = pair[i + 1], m += 2;
        else if (a || b)
            fprintf(stderr, "recomp: club chain: %s %d phase %d: %.50s has no opponent (L28)\n", c->file, object_year(cup),
                    ph, club_name(a ? a : b));
    }
    return m;
}

/* The record of a club in the knockout phases from..ph - 1 of the edition. */
static ChainRecord record_of(uint32_t cup, const SeasonChain *c, int from, int ph, uint32_t club)
{
    ChainRecord r = {0, 0, 0, 0};
    for (int q = from; q < ph; q++)
        for (int k = 0; k < c->steps[q]; k++) {
            const ChainStep *s = &c->step[q][k];
            uint32_t stage = s->kind == 'K' ? stage_at(cup, s->stage) : 0, ties = readable(stage) ? rd32(g_mem, stage + 0xadu) : 0;
            uint32_t round = readable(ties) ? rd32(g_mem, ties) : 0, list = readable(stage) ? rd32(g_mem, stage + CUP_TEAM_LIST) : 0;
            int n = readable(round) && readable(list) ? (int16_t)rd16(g_mem, stage + CUP_TEAMS) / 2 : 0;
            for (int t = 0; t < n; t++) {
                uint32_t first = rd32(g_mem, list + 12u * (uint32_t)t), second = rd32(g_mem, list + 12u * (uint32_t)t + 6u);
                if (club != first && club != second) continue;
                /* Goals as in season_chain_losers_ranked: match 1 at +0x14, the second leg at +0x1e, home first. */
                uint32_t tie = round + 0x35u * (uint32_t)t;
                int a1 = (int8_t)g_mem[tie + 0x14], b1 = (int8_t)g_mem[tie + 0x15];
                int b2 = (int8_t)g_mem[tie + 0x1e], a2 = (int8_t)g_mem[tie + 0x1f];
                season_chain_record_add(&r, club == first ? a1 : b1, club == first ? b1 : a1, club != first);
                if (s->days == 2) season_chain_record_add(&r, club == first ? a2 : b2, club == first ? b2 : a2, club == first);
            }
        }
    return r;
}

/* Rule h: the club with the better record is at home in the second leg, or in the one match. Equal records (and a
 * club that had no opponent): the first of the pair in the order of the sources (inference). */
static void home_by_record(uint32_t cup, const SeasonChain *c, int ph, const ChainStep *s, const Entrant *e, int *pair, int n)
{
    for (int i = 0; i + 1 < n; i += 2) {
        ChainRecord a = record_of(cup, c, s->record, ph, e[pair[i]].club), b = record_of(cup, c, s->record, ph, e[pair[i + 1]].club);
        int better = season_chain_record_cmp(&a, &b) >= 0 ? 0 : 1, home = s->days == 2 ? 1 - better : better;
        fprintf(stderr, "recomp: club chain: %s %d phase %d: record %.40s %d %+d %d %d, %.40s %d %+d %d %d\n", c->file,
                object_year(cup), ph, club_name(e[pair[i]].club), a.points, a.diff, a.goals, a.away,
                club_name(e[pair[i + 1]].club), b.points, b.diff, b.goals, b.away);
        if (home) {
            int x = pair[i];
            pair[i] = pair[i + 1], pair[i + 1] = x;
        }
    }
}

/* Slice i1: the seed of a club in the bracket of the Copa Sudamericana (the lower number is the higher seed). Phase p is
 * the round of 16: with rule t, V, v or e tie i holds the seeds i + 1 (at home in the second leg) and 16 - i; else the
 * clubs of its sources in order (the groups by their results), and a club that came through the phase before it has the
 * place that it had there (seeds 9 to 24 from 2023). */
static int seed_of(uint32_t cup, const SeasonChain *c, int p, uint32_t club)
{
    const ChainStep *s = &c->step[p][0];
    if (is_bracket(s->rule)) {
        uint32_t stage = stage_at(cup, s->stage), list = readable(stage) ? rd32(g_mem, stage + CUP_TEAM_LIST) : 0;
        int n = readable(list) ? (int16_t)rd16(g_mem, stage + CUP_TEAMS) : 0;
        for (int i = 0; i < n; i++)
            if (rd32(g_mem, list + 6u * (uint32_t)i) == club) return i % 2 ? i / 2 : n - 1 - i / 2;
        return 1000;
    }
    Entrant e[CHAIN_CLUBS];
    int n = collect(cup, c, p, 0, e), from = -1;
    for (int i = 0; i < s->srcs; i++)
        if (s->src[i].kind == 'w') from = s->src[i].phase;
    for (int i = 0; i < n && i < (from >= 0 ? n / 2 : n); i++)
        if (e[i].club == club) return i;
    n = from >= 0 && !rt_unwinding ? collect(cup, c, from, 0, e) : 0;
    for (int i = 0; i < n; i++)
        if (e[i].club == club) return 100 + i;
    return 1000;
}

/* Rule T: the higher seed is at home in the second leg, or in the one match. */
static void home_by_seed(uint32_t cup, const SeasonChain *c, const ChainStep *s, const Entrant *e, int *pair, int n)
{
    for (int i = 0; i + 1 < n && !rt_unwinding; i += 2) {
        int a = seed_of(cup, c, s->record, e[pair[i]].club), b = seed_of(cup, c, s->record, e[pair[i + 1]].club);
        fprintf(stderr, "recomp: club chain: %s %d: seeds %.40s %d, %.40s %d\n", c->file, object_year(cup),
                club_name(e[pair[i]].club), a + 1, club_name(e[pair[i + 1]].club), b + 1);
        if ((a < b) == (s->days == 2)) {
            int x = pair[i];
            pair[i] = pair[i + 1], pair[i + 1] = x;
        }
    }
}

/* Semi-finals with own: two clubs of one nation meet (2007, 2008, 2010 to 2015). The pairs of the rule: with b the clubs
 * 1 and 2, 3 and 4 (0.8.3, F421: 2007 and 2008); else the winners of ties 1 and 4, 2 and 3. ownc (2008): two clubs of
 * CONCACAF count as one nation. */
static uint32_t own_key(const ChainStep *s, uint32_t club)
{
    static const char *const concacaf[] = {"MEX", "USA", "CRC", "HON", "CAN", "GUA", "SLV", "PAN", "NCA", "BLZ", "PUR",
                                           "TRI", "JAM", "HAI", "GUY", "DOM", "SUR"};
    uint32_t x = nation_of(club);
    for (size_t i = 0; s->own == 2 && x && i < sizeof concacaf / sizeof concacaf[0]; i++)
        if (x == season_chain_nation(concacaf[i])) return 1;
    return x;
}

static void own_meet(const ChainStep *s, Entrant *e, int n)
{
    int b1 = s->rule == 'b', p0 = b1 ? 1 : 3, q0 = b1 ? 2 : 1, q1 = b1 ? 3 : 2;   /* the pairs (0, p0) and (q0, q1) */
    if (n != 4 || own_key(s, e[0].club) == own_key(s, e[p0].club) || own_key(s, e[q0].club) == own_key(s, e[q1].club)) return;
    for (int a = 0; a < 4; a++)
        for (int b = a + 1; b < 4; b++) {
            if (own_key(s, e[a].club) != own_key(s, e[b].club)) continue;
            Entrant x[4];
            int rest[2], m = 0;
            for (int i = 0; i < 4; i++)
                if (i != a && i != b) rest[m++] = i;
            x[0] = e[a], x[p0] = e[b], x[q0] = e[rest[0]], x[q1] = e[rest[1]];
            memcpy(e, x, sizeof x);
            return;
        }
}

static int make_table(uint32_t cup, const ChainStep *s, int slot, int name, const uint32_t *clubs, int n, int days,
                      const long *day, int through, uint32_t fixed, int most);

/* A step of the AFC cups with no tie (L28): a table of one club takes its stage. */
static int no_tie(uint32_t cup, const SeasonChain *c, int ph, const ChainStep *s, const Entrant *e, int n)
{
    uint32_t club = 0, list[CHAIN_CLUBS];
    if (!afc_holes(c)) return 0;
    for (int i = 0; i < n && !club; i++) club = e[i].club;
    for (int i = 0, m = club ? 0 : club_list(cup, c, ph, list); i < m && !club; i++) club = list[i];
    long day[CHAIN_DAYS];
    step_days(cup, s, s->zone == 'E', day);
    if (!club || !make_table(cup, s, s->stage, 0, &club, 1, 1, day, 1, 0, -1)) return 0;
    wr32(g_mem, cup + CUP_STAGE_NOW, (uint32_t)s->stage);
    fprintf(stderr, "recomp: club chain: %s %d phase %d: no tie (L28)\n", c->file, object_year(cup), ph);
    return 1;
}

static int draw_knockout(uint32_t cup, const SeasonChain *c, int ph, const ChainStep *s, Entrant *e, int n)
{
    int y = season_chain_year(cup), nation[CHAIN_CLUBS], group[CHAIN_CLUBS], pair[CHAIN_CLUBS];
    char zone[CHAIN_CLUBS];
    if (n % 2) n--;
    if (n < 2) return 0;
    for (int i = 1; (s->rule == 'S' || s->rule == 'R' || s->rule == 'Y' || s->rule == 'Z') && i < n; i++)   /* the seeds: the clubs of the highest reputation */
        for (int k = i; k > 0 && rank(e[k].club) > rank(e[k - 1].club); k--) {
            Entrant t = e[k];
            e[k] = e[k - 1], e[k - 1] = t;
        }
    if (s->own) own_meet(s, e, n);
    for (int i = 0; i < n; i++)
        nation[i] = e[i].club ? (int)nation_of(e[i].club) : -1 - i, group[i] = e[i].group,
        zone[i] = e[i].zone ? e[i].zone : season_chain_zone(e[i].club, y);
    int ok = season_chain_pairs(s->rule, s->zone == 'z', s->days, n, nation, zone, group, 1, game_random, NULL, pair);
    if (!ok && !rt_unwinding) {
        fprintf(stderr, "recomp: club chain: %s %d phase %d: the pairing relaxes its group and nation rules\n", c->file,
                object_year(cup), ph);
        ok = season_chain_pairs(s->rule, s->zone == 'z', s->days, n, nation, zone, group, 0, game_random, NULL, pair);
    }
    if (!ok || rt_unwinding) return 0;
    int keep = s->rule == 'R' ? 3 : s->rule == 'S' || s->mix ? 0 : n / 2;             /* the ties that keep their number */
    if (s->rule == 'R' && !seeds_play(e, pair, n)) return 0;
    for (int i = n / 2 - 1; i > keep; i--) {                /* the places of the bracket are drawn */
        int j = keep + game_random(i + 1 - keep, NULL);
        if (j < keep) return 0;
        for (int q = 0; q < 2; q++) {
            int t = pair[2 * i + q];
            pair[2 * i + q] = pair[2 * j + q], pair[2 * j + q] = t;
        }
    }
    if (s->rule == 'h') home_by_record(cup, c, ph, s, e, pair, n);
    if (s->rule == 'T') home_by_seed(cup, c, s, e, pair, n);
    if (rt_unwinding) return 0;
    int all = n;
    n = drop_byes(cup, c, ph, e, pair, n);
    if (n < 2) return no_tie(cup, c, ph, s, e, all);
    long day[CHAIN_DAYS];
    int legs = step_days(cup, s, s->zone == 'E', day), year = object_year(cup);
    uint32_t table = game_malloc(ROUND_SIZE), list = game_malloc(4u * (uint32_t)n), seeds = game_malloc((uint32_t)n);
    uint32_t sz[1] = {0xb2};
    uint32_t obj = table && list && seeds ? call_cdecl(F_NEW, 1, sz) : 0;
    if (rt_unwinding || !readable(obj)) return 0;
    for (int i = 0; i < n; i++) {
        wr32(g_mem, list + 4u * (uint32_t)i, e[pair[i]].club);
        g_mem[seeds + (uint32_t)i] = (uint8_t)(i + 1);
    }
    int code = round_code(cup, c, ph, s);
    int flags = season_chain_step_level(c, ph, s);
    wr16(g_mem, table + 7, (uint16_t)code);
    wr16(g_mem, table + 0xd, (uint16_t)(legs == 2 ? 0x200 | (flags & 4) : 0x200 | flags));        /* fixed pairs (0x519279) */
    wr16(g_mem, table + 0xf, (uint16_t)(legs == 2 ? flags : 0));
    wr16(g_mem, table + 0x11, (uint16_t)(legs == 2 ? flags : 0));
    g_mem[table + 0x17] = (uint8_t)(code >= 120 ? 6 : 4);
    wr16(g_mem, table + 0x18, (uint16_t)n);
    wr16(g_mem, table + 0x1a, (uint16_t)(n / 2));
    wr16(g_mem, table + 0x1c, (uint16_t)n);
    g_mem[table + 0x21] = (uint8_t)legs;
    g_mem[table + 0x22] = (uint8_t)(legs == 2 ? day[1] - day[0] : 0);
    GameDay m = game_day(day[0], year), dr = game_day(day[0] - 1, year);
    uint32_t d[7] = {table, 0, (uint32_t)dr.day, (uint32_t)dr.month, (uint32_t)dr.year, 0xffffffffu, (uint32_t)year};
    call_cdecl(F_DRAW_DATE, 7, d);
    uint32_t a9[9] = {table, 0, (uint32_t)m.day, (uint32_t)m.month, (uint32_t)m.year, 0xffffffffu, 1, (uint32_t)year,
                      s->neutral ? 4u : 0u};
    if (!rt_unwinding) call_cdecl(F_MATCH_DATE, 9, a9);
    if (rt_unwinding) return 0;
    /* The arguments of season_cup_groups.c draw_knockout, with the seeds of season_bel_playoffs.c make_tie. */
    uint32_t args[15] = {cup, (uint32_t)n, list, 1, rd32(g_mem, cup + 4), table, (uint32_t)year, (uint32_t)s->stage,
                         season_nat_qual_is(cup) ? 4u : 2u, 0,          /* the kind +0x42, 4 national sides (0x5e1bfc) */
                        
                         0x14, 1, 0, 0, seeds};
    /* F384: a step of one match with @t gives each tie its own day (the tie route of season_friendly_dates.c takes
     * them in tie order while Cup::create_tie_fixtures stores the first legs), moved as the step's first day. */
    long tday[CHAIN_DAYS];
    int tn = legs == 1 && s->tdays == n / 2 ? s->tdays : 0;
    for (int i = 0; i < tn; i++) tday[i] = season_chain_abs(&s->tday[i], year) + (day[0] - season_chain_abs(&s->day[0], year));
    season_fifa_tie_days(rd32(g_mem, cup + 4), tday, tn);
    call_this(F_CUP_STAGE, obj, 15, args);
    if (rt_unwinding) {
        season_fifa_tie_days(0, NULL, 0);               /* F384 review: no tie days left for a later tie */
        return 0;
    }
    wr32(g_mem, rd32(g_mem, cup + CUP_STAGES) + 4u * (uint32_t)s->stage, obj);
    game_free(seeds);
    game_free(list);
    game_free(table);
    uint32_t r0[1] = {0};
    if (!rt_unwinding) call_this(F_SET_UP_ROUND, obj, 1, r0);
    season_fifa_tie_days(0, NULL, 0);
    if (rt_unwinding) return 0;
    wr32(g_mem, cup + CUP_STAGE_NOW, (uint32_t)s->stage);
    fprintf(stderr, "recomp: club chain: %s %d phase %d: %d ties of %d legs (round %d, %s%c, level %d) %d.%d.%d:", c->file, year, ph,
            n / 2, legs, code, s->neutral ? "neutral, " : "", s->rule ? s->rule : 'r', flags, m.day, m.month + 1, year + m.year);
    for (int i = 0; i + 1 < n; i += 2)
        fprintf(stderr, "%s %.40s v %.40s", i ? "," : "", club_name(e[pair[i]].club), club_name(e[pair[i + 1]].club));
    fprintf(stderr, "\n");
    return 1;
}

/* The round table of a group or a league stage. */
static uint32_t day_table(const long *day, int days, int year, uint32_t venue)
{
    uint32_t t = game_malloc((uint32_t)days * DAY_SIZE);
    for (int i = 0; t && i < days && !rt_unwinding; i++) {
        GameDay m = game_day(day[i], year);
        uint32_t a[9] = {t, (uint32_t)i, (uint32_t)m.day, (uint32_t)m.month, (uint32_t)m.year, 0xffffffffu, 2,
                         (uint32_t)year, venue};
        call_cdecl(F_GROUP_DATE, 9, a);
        uint32_t s[7] = {t, (uint32_t)i, 0, 0xffffffffu, 0xffffffffu, 0xffffffffu, 0};
        if (!rt_unwinding) call_cdecl(F_GROUP_SLOT, 7, s);
    }
    return rt_unwinding ? 0 : t;
}

/* One League_Stage of n clubs at a stage slot. list: the fixed match list of a league stage, 0 for a round robin. */
static int make_table(uint32_t cup, const ChainStep *s, int slot, int name, const uint32_t *clubs, int n, int days,
                      const long *day, int through, uint32_t fixed, int most)
{
    int year = object_year(cup), national = season_nat_qual_is(cup);
    uint32_t mem = game_malloc(4u * (uint32_t)n), table = mem ? day_table(day, days, year, s->neutral && national ? 4u : 0) : 0;
    uint32_t sz[1] = {0xee};                                        /* as 0x5860b3 */
    uint32_t obj = table ? call_cdecl(F_NEW, 1, sz) : 0;
    if (rt_unwinding || !readable(obj)) return 0;
    for (int i = 0; i < n; i++) wr32(g_mem, mem + 4u * (uint32_t)i, clubs[i]);
    uint32_t saved_esp = cpu.esp;
    cpu.esp -= 16;
    uint32_t order = cpu.esp, places = cpu.esp + 8;
    /* A group: 4 head to head, 1 goal difference, 2 goals (season_cup_groups.c). A league stage: no head to head
     * (season_uefa_league.c). */
    memset(g_mem + order, 0, 16);
    /* The OFC qualifying: goal difference, goals; the African and Asian qualifying: head to head (their pages). */
    int head = s->kind == 'G' && (!national || season_nat_qual_head(cup));
    g_mem[order] = head ? 4 : 1, g_mem[order + 1] = head ? 1 : 2;
    g_mem[order + 2] = head ? 2 : 0;
    g_mem[places] = (uint8_t)through;
    uint32_t a[22] = {cup, (uint32_t)n, mem, s->kind == 'L' ? 1u : (uint32_t)s->meetings, rd32(g_mem, cup + 4), table,
                      (uint32_t)days, 3, 1, 8, order, places, (uint32_t)year, (uint32_t)slot,
                      (s->rule == 'F' ? 0x41fu : 0x43du) + (uint32_t)(name % (s->rule == 'F' ? 16 : 8)), 0xf, national ? 4u : 2u, 0, 8, most > 0 ? (uint32_t)most : 0xffffffffu, 0, 2};
    if (fixed) season_uefa_league_fixed(obj, fixed);
    uint32_t host_nation = 0, host_row = national ? season_nat_qual_group_host(cup, name, &host_nation) : 0;
    call_this(F_LEAGUE_STAGE, obj, 22, a);
    season_nat_qual_group_host_end(host_row, host_nation);
    if (rt_unwinding) return 0;
    cpu.esp = saved_esp;
    if (fixed && !season_uefa_league_fixed_taken()) {
        uint32_t f[1] = {fixed - 4};
        call_cdecl(F_DELETE, 1, f);
        fprintf(stderr, "recomp: club chain: the league stage did not take its matches\n");
        if (rt_unwinding) return 0;
    }
    wr32(g_mem, rd32(g_mem, cup + CUP_STAGES) + 4u * (uint32_t)slot, obj);
    game_free(mem);
    game_free(table);
    if (!rt_unwinding && n > 1) call_this(F_GROUP_NEWS, obj, 0, NULL);
    if (rt_unwinding) return 0;
    char names[700] = "";
    size_t at = 0;
    for (int i = 0; i < n && at + 60 < sizeof names; i++)
        at += (size_t)snprintf(names + at, sizeof names - at, "%s%.40s", i ? ", " : "", club_name(clubs[i]));
    GameDay m = game_day(day[0], year);
    fprintf(stderr, "recomp: club chain: %s %d group %d of %d clubs, %d days from %d.%d.%d: %s\n",
            season_change_file(cup), year, name + 1, n, days, m.day, m.month + 1, year + m.year, names);
    return 1;
}

static void sort_reputation(uint32_t *c, int n)
{
    for (int i = 1; i < n; i++)
        for (int k = i; k > 0 && rank(c[k]) > rank(c[k - 1]); k--) {        /* a hole (0) is last */
            uint32_t t = c[k];
            c[k] = c[k - 1], c[k - 1] = t;
        }
}

/* Two clubs that one group does not hold: of one nation, with rule U also one of Mexico and one of the United States
 * (2012/13 on: "each group is guaranteed to contain a team from either the United States or Mexico"). */
static int one_nation(char rule, uint32_t a, uint32_t b)
{
    uint32_t x = nation_of(a), y = nation_of(b);
    if (x == y) return 1;
    uint32_t mex = season_chain_nation("MEX"), usa = season_chain_nation("USA");
    return rule == 'U' && (x == mex || x == usa) && (y == mex || y == usa);
}

static int draw_groups(uint32_t cup, const SeasonChain *c, int ph, const ChainStep *s, Entrant *e, int n)
{
    int y = season_chain_year(cup), through = season_nat_qual_is(cup) ? season_nat_qual_through(cup) : 1;
    for (int p = ph + 1; p < c->phases; p++)
        for (int i = 0; i < c->step[p][0].srcs; i++)
            if (c->step[p][0].src[i].kind == 'g' && c->step[p][0].src[i].phase == ph && c->step[p][0].src[i].place > through)
                through = c->step[p][0].src[i].place;
    for (int z = 0; z < 2; z++) {
        char zone = s->zone ? (z ? 'E' : 'W') : 0;
        int first = z ? s->west : 0, groups = !s->zone ? s->all : z ? s->all - s->west : s->west;
        if (s->zone == 'E') first = 0, groups = z ? s->all : 0;
        if (z && !s->zone) break;
        if (groups <= 0) continue;
        uint32_t clubs[CHAIN_CLUBS], member[CHAIN_SIZES][10];
        int m = 0, size[CHAIN_SIZES], filled[CHAIN_SIZES] = {0};
        for (int i = 0; i < n; i++)
            if (!zone || (e[i].zone ? e[i].zone : season_chain_zone(e[i].club, y)) == zone) clubs[m++] = e[i].club;
        if (groups > CHAIN_SIZES) return 0;
        for (int g = 0; g < groups; g++) size[g] = s->size_count ? s->sizes[first + g] : s->size;
        int real = s->rule == 'F' && season_nat_qual_is(cup);
        if (real) {                                         /* slice 29c: the real groups */
            int before = 0;
            for (int k = 0; k < c->steps[ph] && &c->step[ph][k] != s; k++) before += c->step[ph][k].all;
            for (int i = 0; i < m; i++) {
                int g = season_nat_qual_seat(cup, ph, before, groups, size, i);
                if (g == NATQ_NO_SEATS) real = 0;
                if (g == NATQ_NO_SEATS) break;
                if (g < 0 || filled[g] >= size[g]) return 0;
                member[g][filled[g]++] = clubs[i];
            }
        }
        if (!real && s->rule != 'P' && s->rule != 'U') sort_reputation(clubs, m);   /* the holes last */
        /* Pots of `groups` clubs: one club of each pot a group, no two clubs of one nation when a group is free. */
        for (int p = 0; !real && p * groups < m; p++) {
            int used[CHAIN_SIZES] = {0}, order[CHAIN_SIZES], on = 0;
            /* A place with no club (L28) first, so that no group takes two of them while a group has none. */
            for (int hole = 1; hole >= 0; hole--)
                for (int k = p * groups; k < (p + 1) * groups && k < m; k++)
                    if ((clubs[k] == 0) == hole) order[on++] = k;
            for (int o = 0; o < on; o++) {
                int k = order[o];
                int cand[CHAIN_SIZES], cc = 0, keep[CHAIN_SIZES], kc = 0;
                for (int g = 0; g < groups; g++)
                    if (!used[g] && filled[g] < size[g]) cand[cc++] = g;
                if (!cc)
                    for (int g = 0; g < groups; g++)
                        if (filled[g] < size[g]) cand[cc++] = g;
                if (!cc) break;
                for (int j = 0; j < cc; j++) {
                    int same = 0;
                    for (int q = 0; q < filled[cand[j]]; q++) same |= one_nation(s->rule, member[cand[j]][q], clubs[k]);
                    if (!same) keep[kc++] = cand[j];
                }
                int i = game_random(kc ? kc : cc, NULL);
                if (i < 0) return 0;
                int g = kc ? keep[i] : cand[i];
                used[g] = 1;
                member[g][filled[g]++] = clubs[k];
            }
        }
        long day[CHAIN_DAYS];
        int days = step_days(cup, s, zone == 'E', day);
        for (int g = 0; g < groups; g++) {                  /* a place with no club (L28) is not in the group */
            int held = 0;
            for (int q = 0; q < filled[g]; q++)
                if (member[g][q]) member[g][held++] = member[g][q];
            if (held < filled[g])
                fprintf(stderr, "recomp: club chain: %s %d group %d: %d of %d clubs (L28)\n", c->file, object_year(cup),
                        first + g + 1, held, filled[g]);
            filled[g] = held;
            int need = season_cup_group_days(filled[g], s->meetings);
            if (filled[g] == 1 && afc_holes(c)) need = 1;
            else if (filled[g] < 2) return 0;
            if (need > days) return 0;
            int name = first + g + (s->rule == 'F' ? s->stage - c->step[ph][0].stage : season_nat_qual_is(cup) ? s->stage : 0);
            if (!make_table(cup, s, s->stage + first + g, name, member[g], filled[g], need, day, through, 0, -1)) return 0;
            const char *stop = getenv("RECOMP_TEST_CHAIN_FAIL");       /* test only: a draw that fails half way */
            if (stop && !strcmp(stop, c->file)) return 0;
        }
    }
    wr32(g_mem, cup + CUP_STAGE_NOW, (uint32_t)(s->stage + s->stages - 1));
    return 1;
}

/* The grid of a zone's league stage: the pots by reputation, one club of each pot (two of each of two pots with three
 * columns) in a column, the clubs of one nation in one column or in columns that do not meet when a draw gives it. */
static int draw_league(uint32_t cup, const ChainStep *s, Entrant *e, int n)
{
    int y = season_chain_year(cup), year = object_year(cup), cols = s->all, total = 4 * cols;
    for (int z = 0; z < 2; z++) {
        uint32_t clubs[16] = {0}, grid[16], best[16] = {0};
        int m = 0, best_bad = 1000;
        for (int i = 0; i < n && m < total; i++)
            if (e[i].club && season_chain_zone(e[i].club, y) == (z ? 'E' : 'W')) clubs[m++] = e[i].club;
        if (m < 2) return 0;
        sort_reputation(clubs, m);
        int8_t home[8][8], away[8][8];
        int matches, rounds = 8, most = 8;
        if (m < total) {                                /* slice i1: clubs that the database lacks (L28) */
            fprintf(stderr, "recomp: club chain: %s %d league stage %s: %d of %d clubs (L28)\n", season_change_file(cup), year,
                    z ? "East" : "West", m, total);
            memcpy(best, clubs, sizeof clubs[0] * (size_t)m);
            matches = season_chain_circle(m, game_random, NULL, home, away, &rounds, &most);
            best_bad = 0;
        }
        int pot = cols == 3 ? 2 : 1;                    /* clubs of one pot in a column */
        for (int t = 0; t < 300 && m == total && best_bad > 0; t++) {
            for (int p = 0; p < 4 / pot; p++) {
                int idx[8], k = cols * pot;
                for (int i = 0; i < k; i++) idx[i] = p * k + i;
                for (int i = k - 1; i > 0; i--) {
                    int j = game_random(i + 1, NULL);
                    if (j < 0) return 0;
                    int x = idx[i];
                    idx[i] = idx[j], idx[j] = x;
                }
                for (int i = 0; i < k; i++) grid[4 * (i % cols) + p * pot + i / cols] = clubs[idx[i]];
            }
            int bad = 0;
            for (int a = 0; a < total; a++)
                for (int b = 0; b < total; b++) bad += (a / 4 + 1) % cols == b / 4 && nation_of(grid[a]) == nation_of(grid[b]);
            if (bad < best_bad) best_bad = bad, memcpy(best, grid, sizeof best);
        }
        if (m == total) matches = season_chain_league(cols, game_random, NULL, home, away);
        if (!matches || rt_unwinding) return 0;
        uint32_t a[1] = {4u + 16u * (uint32_t)rounds * (uint32_t)matches};
        uint32_t block = call_cdecl(F_NEW, 1, a);
        if (rt_unwinding || !readable(block)) return 0;
        memset(g_mem + block, 0, a[0]);
        wr32(g_mem, block, (uint32_t)rounds * (uint32_t)matches);
        for (int d = 0; d < rounds; d++)
            for (int i = 0; i < matches; i++) {
                uint32_t at = block + 4 + 16u * (uint32_t)(d * matches + i);
                wr16(g_mem, at + 2, (uint16_t)year);
                wr32(g_mem, at + 8, rd32(g_mem, best[home[d][i]]));
                wr32(g_mem, at + 0xc, rd32(g_mem, best[away[d][i]]));
            }
        long day[CHAIN_DAYS];
        step_days(cup, s, z, day);
        if (!make_table(cup, s, s->stage + z, z, best, m, rounds, day, m < 8 ? m : 8, block + 4, most)) return 0;
        fprintf(stderr, "recomp: club chain: %s %d league stage %s: %d columns, %d matches a day, %d meetings of one nation\n",
                season_change_file(cup), year, z ? "East" : "West", cols, matches, best_bad);
    }
    wr32(g_mem, cup + CUP_STAGE_NOW, (uint32_t)(s->stage + 1));
    return 1;
}

void season_chain_advance(uint32_t cup, const SeasonChain *c)
{
    int32_t now = (int32_t)rd32(g_mem, cup + CUP_STAGE_NOW);
    int ph = -1;
    for (int p = 0; p < c->phases; p++)
        if (c->step[p][0].stage == now + 1) ph = p;
    if (ph < 0) return;                                             /* every phase is drawn */
    long first = 0;
    for (int k = 0; k < c->steps[ph]; k++) {
        const ChainStep *s = &c->step[ph][k];
        long d = season_chain_abs(&s->day[0], object_year(cup));
        if (s->days_e && season_chain_abs(&s->day_e[0], object_year(cup)) < d) d = season_chain_abs(&s->day_e[0], object_year(cup));
        if (!first || d < first) first = d;
    }
    if (season_chain_today() < first - season_nat_qual_draw_before(cup, ph ? 6 : 10)) return;       /* before the draw */
    Cpu saved = cpu;
    for (int k = 0; k < c->steps[ph] && !rt_unwinding; k++) {
        const ChainStep *s = &c->step[ph][k];
        static Entrant e[CHAIN_CLUBS];
        int n = collect(cup, c, ph, k, e), want = season_chain_step_clubs(s, 0);
        if (rt_unwinding) return;
        if (n < want) {
            fprintf(stderr, "recomp: club chain: %s %d phase %d: %d clubs of %d\n", c->file, object_year(cup), ph, n, want);
            season_chain_note(cup, "short");
            season_shape_fail();
        }
        int ok = s->kind == 'K' ? draw_knockout(cup, c, ph, s, e, n)
                 : s->kind == 'G' ? draw_groups(cup, c, ph, s, e, n)
                                  : draw_league(cup, s, e, n);
        if (rt_unwinding) return;
        if (!ok) {
            failed(cup, c, "a draw");
            /* The draw made some of its stages before it failed: their fixtures go, or the first one played is the
             * box "Cup..cpp 1139" (season_orphan_fixtures.c). */
            season_orphan_fixtures_repair();
            break;
        }
    }
    if (!rt_unwinding) cpu = saved;
}

/* ---- The history of a cup with empty places ---- */

/* The knockouts of a Cup or Cup_Stage: the tie slots (+0xad, 0x35 bytes a tie, words +0 and +2: an index of the list +0xa7,
 * -1 none) whose place of the list holds no club. A place stays empty when its nation has no club (L28), and the cup's own
 * round of a chain is never played, so nothing takes it out of the tie there (Cup::map_fixture_tree 0x518790 deals every
 * place). */
static int drop_empty(uint32_t cup)
{
    uint32_t ties = rd32(g_mem, cup + 0xadu), list = rd32(g_mem, cup + CUP_TEAM_LIST), table = rd32(g_mem, cup + 0xa3u);
    int rounds = (int16_t)rd16(g_mem, cup + 0x3cu), clubs = (int16_t)rd16(g_mem, cup + CUP_TEAMS), n = 0;
    if (!readable(ties) || !readable(list) || !readable(table)) return 0;
    for (int r = 0; r < rounds; r++) {
        uint32_t tie = rd32(g_mem, ties + 4u * (uint32_t)r);
        int count = (int16_t)rd16(g_mem, table + ROUND_SIZE * (uint32_t)r + 0x1au);
        for (int i = 0; readable(tie) && i < count; i++, tie += 0x35u)
            for (int side = 0; side < 2; side++) {
                int at = (int16_t)rd16(g_mem, tie + 2u * (uint32_t)side);
                if (at < 0 || at >= clubs || readable(rd32(g_mem, list + 6u * (uint32_t)at))) continue;
                wr16(g_mem, tie + 2u * (uint32_t)side, 0xffffu);
                n++;
            }
    }
    return n;
}

/* Club_History::record_comp_season 0x442e80 (thiscall, the competition; ret 4): for a Cup it writes a row for each club of
 * the ties of the stages from the last to -1, the cup itself, and reads the club's id with no test (0x443243, 0x4432b4): a
 * place with no club gave the row of a club by the word at address 0. The season of the cup is over here. */
void o_00442e80(void);
RT_WRAP(00442e80, chain_record_comp_season)
{
    uint32_t comp = rt_arg(0);
    uint32_t rec = readable(comp) ? rd32(g_mem, comp + 4u) : 0;
    int league = 1;
    if (readable(rec) && g_mem[comp + 0x44u] == 0xff && season_comps_on()) {
        uint32_t a[1] = {rd32(g_mem, rec)};
        Cpu saved = cpu;
        /* The original's own tests: a friendly (0x442f44; the last 0x7f records, 0x5c6710) and a league (0x442f62). */
        league = (int32_t)a[0] >= (int32_t)rd32(g_mem, 0xae2378u) - 0x7f || rt_callback(0x4b0700u, 1, a) != 0;
        if (rt_unwinding) return;
        cpu = saved;
    }
    if (!league) {
        uint32_t stages = rd32(g_mem, comp + CUP_STAGES);
        int last = (int32_t)rd32(g_mem, comp + CUP_STAGE_NOW), n = 0;
        for (int i = -1; i <= last && i < 64; i++) {
            uint32_t s = i < 0 ? comp : readable(stages) ? rd32(g_mem, stages + 4u * (uint32_t)i) : 0;
            if (readable(s) && g_mem[s + 0x43u] != 2) n += drop_empty(s);   /* the test of 0x443142 */
        }
        if (n)
            fprintf(stderr, "recomp: club chain: %s %d: %d empty places have no history row\n",
                    win_str(rd32(g_mem, comp + 4u) + 4u), object_year(comp), n);
    }
    o_00442e80();
}
