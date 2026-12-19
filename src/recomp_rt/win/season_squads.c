/* Squad registration rules in the game (issue 312): season_squad_rules.h has the rules. Season rules, so they hold
 * for the human and the computer clubs, and never in the base game or with RECOMP_SEASON_CODE=off.
 *
 * - Every match: the eligibility check 0x8cf5e0 (thiscall [0xde1f54] (staff, fixture), 0 = can play; team sheet,
 *   computer picks, Next Match tab) answers 8, "not registered", for a player with no place. The list of a club is
 *   worked out from its squad each day, the best by current ability. Nothing is saved.
 * - UEFA: the original's list is the mark 2 at staff +0x6d (process_euro_registration 0x85a9b0), for players of 20
 *   or more (0x5832f9). A computer club's pick 0x85aae0 is changed so that home-grown players take the places that
 *   others may not; the eligibility check holds a human's list to the same limits.
 * - A club never drops under SQUAD_MATCH_FLOOR fit players: the best of those with no place then play too.
 *
 * The career of a player comes from PlayerStats::build_career_history 0x7c3e40 (this [0xb74350], staff, &count):
 * a block of 0x2b-byte rows, +0 the season's first year, +2 the club id.
 *
 * Test log: RECOMP_SQUAD_LOG=1. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_squad_rules.h"
#include "season_squads.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STAFF_PTR 0xae23bcu
#define CLUBS_PTR 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define GAME_DAY 0xae2c90u              /* s16 day of the year, then s16 year */
#define COMP_TABLE 0xadadfcu
#define PLAYER_STATS 0xb74350u
#define INJURIES 0xb63d28u
#define INJURY 0x62c400u                /* thiscall (staff), 2 = cannot play */
#define KEY_ENGLAND 0x9cf2e4u             /* the game's key nation ids, as season_nation_table.c */
#define KEY_WALES 0x9cf510u
#define NATIONS_PTR 0xae23a8u
#define NATION_SIZE 0x122u
#define CONTRACTS 0xae1050u
#define LOAN 0x4cf6d0u                  /* thiscall (staff), the loan contract or 0 */
#define CONTRACT 0x4cf5a0u              /* thiscall (staff), the contract or 0; +0x35 its type */
#define ELIGIBILITY 0x8cf5e0u
#define TRANSFERS 0xde1f54u
#define HISTORY 0x7c3e40u
#define GAME_FREE 0x9452cau

#define S_NATION 0x1au
#define S_NATION2 0x1eu
#define S_BORN 0x10u                    /* s16 day of the year, s16 year */
#define S_AGE 0x18u                     /* the age byte that 0x5832f9 tests */
#define S_CLUB 0x39u
#define S_PLAYER 0x61u
#define S_MARK 0x6du
#define P_ABILITY 0x5u
#define C_NATION 0x53u
#define C_SQUAD 0xd7u
#define SLOTS 50

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int logging(void)
{
    static int v = -1;
    if (v < 0) v = getenv("RECOMP_SQUAD_LOG") && *getenv("RECOMP_SQUAD_LOG");
    return v;
}

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

/* The season whose rules hold today, by its first year; 0 when no squad rules act. */
static int rules_season(void)
{
    if (!season_code_on() || !season_game_on()) return 0;
    if (season_start_year() == SEASON_FIRST_YEAR && !season_changing_rules()) return 0;
    if (!season_changing_rules()) return season_start_year();
    int y = (int16_t)rd16(g_mem, GAME_DAY + 2) - ((int16_t)rd16(g_mem, GAME_DAY) < 181);
    return y > season_start_year() ? y : season_start_year();
}

/* The career of each player, kept for one season (the past does not change). */
typedef struct { uint32_t staff, club; int season; uint8_t home_grown, club_trained; } Career;
#define CAREERS 8192
static Career careers[CAREERS];

typedef struct { uint32_t club, date, squad; int europe, n; uint32_t out[SLOTS]; } List;
#define LISTS 64
static List lists[LISTS];
static int list_next;
static uint32_t count_cell;

void season_squads_reset(void)
{
    memset(careers, 0, sizeof careers);
    memset(lists, 0, sizeof lists);
    list_next = 0;
    count_cell = 0;
}

static uint32_t club_by_id(int32_t id)
{
    uint32_t base = rd32(g_mem, CLUBS_PTR);
    int32_t n = (int32_t)rd32(g_mem, CLUB_COUNT);
    if (!readable(base) || id < 0 || id >= n) return 0;
    uint32_t c = base + (uint32_t)id * CLUB_SIZE;
    return (int32_t)rd32(g_mem, c) == id ? c : 0;
}

/* The nations whose clubs train a home-grown player of this club: its own, and for the Premier League England and
 * Wales. */
static int in_association(uint32_t nation, uint32_t own, int europe)
{
    if (!nation) return 0;
    if (europe) return nation == own;
    uint32_t base = rd32(g_mem, NATIONS_PTR);
    return nation == base + rd32(g_mem, KEY_ENGLAND) * NATION_SIZE ||
           nation == base + rd32(g_mem, KEY_WALES) * NATION_SIZE;
}

static void career_of(uint32_t staff, uint32_t club, int europe, int season, int *home_grown, int *club_trained)
{
    Career *c = &careers[(staff / 0x6eu * 2u + (uint32_t)europe) % CAREERS];
    if (c->staff == staff && c->club == club && c->season == season * 2 + europe) {
        *home_grown = c->home_grown;
        *club_trained = c->club_trained;
        return;
    }
    int born_day = (int16_t)rd16(g_mem, staff + S_BORN), born = (int16_t)rd16(g_mem, staff + S_BORN + 2);
    uint32_t own = rd32(g_mem, club + C_NATION), stats = rd32(g_mem, PLAYER_STATS);
    SquadYouth t = {0, 0, 0};
    if (!count_cell) count_cell = rt_alloc_zero(4);
    if (count_cell && readable(stats)) {
        wr32(g_mem, count_cell, 0);
        uint32_t a[2] = {staff, count_cell};
        uint32_t rows = call_this(HISTORY, stats, 2, a);
        if (rt_unwinding) return;
        int n = (int32_t)rd32(g_mem, count_cell);
        for (int i = 0; readable(rows) && i < n && i < 500; i++) {
            uint32_t r = rows + 0x2bu * (uint32_t)i;
            uint32_t at = club_by_id((int32_t)rd32(g_mem, r + 2));
            if (!at) continue;
            squad_youth_add(&t, (int16_t)rd16(g_mem, r), born, born_day,
                            in_association(rd32(g_mem, at + C_NATION), own, europe), at == club);
        }
        if (readable(rows)) {
            Cpu saved = cpu;
            uint32_t f[1] = {rows};
            rt_callback(GAME_FREE, 1, f);
            if (rt_unwinding) return;
            cpu = saved;
        }
    }
    int national = in_association(rd32(g_mem, staff + S_NATION), own, europe) ||
                   in_association(rd32(g_mem, staff + S_NATION2), own, europe);
    *home_grown = squad_home_grown(&t, national);
    *club_trained = squad_club_trained(&t);
    *c = (Career){staff, club, season * 2 + europe, (uint8_t)*home_grown, (uint8_t)*club_trained};
}

static int inside_list;                 /* the check below asks the original's eligibility only */

/* 1 when the player is fit and the original's check (bans and the rest) lets him play. */
static int fit(uint32_t staff, uint32_t fixture)
{
    uint32_t a[1] = {staff}, b[2] = {staff, fixture};
    if ((call_this(INJURY, rd32(g_mem, INJURIES), 1, a) & 0xff) == 2 || rt_unwinding) return 0;
    inside_list = 1;
    int ok = (call_this(ELIGIBILITY, TRANSFERS, 2, b) & 0xff) == 0;
    inside_list = 0;
    return ok;
}

static int loaned_out(uint32_t staff, uint32_t club)
{
    uint32_t a[1] = {staff};
    return rd32(g_mem, staff + S_CLUB) == club && call_this(LOAN, rd32(g_mem, CONTRACTS), 1, a);
}

static int ability(uint32_t staff)
{
    uint32_t p = rd32(g_mem, staff + S_PLAYER);
    return readable(p) ? (int16_t)rd16(g_mem, p + P_ABILITY) : 0;
}

/* Changes with the players of the club and their UEFA marks, so a list of the same day does not go stale. */
static uint32_t squad_state(uint32_t club)
{
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < SLOTS; i++) {
        uint32_t s = rd32(g_mem, club + C_SQUAD + 4 * i);
        h = (h ^ s) * 16777619u;
        if (readable(s)) h = (h ^ g_mem[s + S_MARK]) * 16777619u;
    }
    return h;
}

/* The players of the club who have no place today. */
static const List *list_of(uint32_t club, uint32_t fixture, int europe, int season)
{
    uint32_t date = rd32(g_mem, GAME_DAY), state = squad_state(club);
    for (int i = 0; i < LISTS; i++)
        if (lists[i].club == club && lists[i].date == date && lists[i].squad == state && lists[i].europe == europe)
            return &lists[i];
    int club_min = 0, min = squad_uefa_minimum(season, &club_min);
    SquadMan m[SLOTS];
    uint32_t who[SLOTS];
    int n = 0, playing = 0;                     /* playing: fit players who need no place */
    for (uint32_t i = 0; i < SLOTS && !rt_unwinding; i++) {
        uint32_t s = rd32(g_mem, club + C_SQUAD + 4 * i);
        if (!readable(s) || !readable(rd32(g_mem, s + S_PLAYER)) || loaned_out(s, club)) continue;
        int born = (int16_t)rd16(g_mem, s + S_BORN + 2), hg = 0, trained = 0;
        int needs = europe ? (int8_t)g_mem[s + S_AGE] >= 20 && g_mem[s + S_MARK] == 2
                           : !squad_under_21(born, season);
        if (!needs) {
            if ((!europe || (int8_t)g_mem[s + S_AGE] < 20) && fit(s, fixture)) playing++;
            continue;
        }
        career_of(s, club, europe, season, &hg, &trained);
        who[n] = s;
        m[n] = (SquadMan){(uint32_t)n, ability(s), 0, (uint8_t)hg, (uint8_t)(europe ? trained : 1), 0};
        n++;
    }
    squad_list(m, n, SQUAD_LIST, europe ? SQUAD_LIST - min : SQUAD_PL_NOT_HOME_GROWN,
               europe ? SQUAD_LIST - club_min : SQUAD_LIST);
    List *l = &lists[list_next];
    list_next = (list_next + 1) % LISTS;
    *l = (List){club, date, state, europe, 0, {0}};
    for (int i = 0; i < n; i++)
        if (m[i].listed && fit(who[m[i].id], fixture)) playing++;
    for (int i = 0; i < n; i++) {
        if (m[i].listed) continue;
        if (playing < SQUAD_MATCH_FLOOR && fit(who[m[i].id], fixture)) {
            playing++;
            continue;
        }
        l->out[l->n++] = who[m[i].id];
    }
    int home = 0, trained = 0;
    for (int i = 0; i < n; i++) home += m[i].home_grown, trained += europe && m[i].club_trained;
    if (logging())
        fprintf(stderr, "recomp: squads: %s of %.40s, season %d: %d of %d with no place, %d home-grown, %d "
                "club-trained\n", europe ? "UEFA list" : "Premier League list", win_str(club + 4), season, l->n, n,
                home, trained);
    return l;
}

static int in_squad(uint32_t club, uint32_t staff)
{
    for (uint32_t i = 0; readable(club) && i < SLOTS; i++)
        if (rd32(g_mem, club + C_SQUAD + 4 * i) == staff) return 1;
    return 0;
}

/* 0 no squad rules, 1 Premier League match, 2 UEFA match of the season. */
static int match_kind(uint32_t fixture, int season)
{
    uint32_t rec = rd32(g_mem, fixture + 0x14);
    if (!readable(rec)) return 0;
    uint32_t id = rd32(g_mem, rec);
    if (season >= SQUAD_UEFA_FIRST &&
        (id == rd32(g_mem, 0x9cf6f8u) || id == rd32(g_mem, 0x9cf6f0u) || id == rd32(g_mem, 0x9cf6e8u)))
        return 2;
    uint32_t table = rd32(g_mem, COMP_TABLE);
    if (season < SQUAD_PL_FIRST || id >= 0x10000u || !readable(table)) return 0;
    uint32_t obj = rd32(g_mem, table + 4u * id);
    return readable(obj) && !strcmp(season_change_file(obj), "eng_prm");
}

void o_008cf5e0(void);

RT_WRAP(008cf5e0, squad_eligibility)
{
    uint32_t staff = rd32(g_mem, cpu.esp + 4u), fixture = rd32(g_mem, cpu.esp + 8u);
    o_008cf5e0();
    if (rt_unwinding || inside_list || (cpu.eax & 0xff) || !readable(staff) || !readable(fixture)) return;
    int season = rules_season();
    if (season < SQUAD_UEFA_FIRST) return;
    int kind = match_kind(fixture, season);
    if (!kind) return;
    uint32_t club = rd32(g_mem, fixture + 0x1c);
    Cpu saved = cpu;
    /* A player on loan is in both squads: he plays for the club that has him. */
    if (!in_squad(club, staff) || loaned_out(staff, club)) club = rd32(g_mem, fixture + 0x20);
    if (rt_unwinding || !in_squad(club, staff)) return;
    const List *l = list_of(club, fixture, kind == 2, season);
    if (rt_unwinding) return;
    cpu = saved;
    for (int i = 0; i < l->n; i++)
        if (l->out[i] == staff) {
            cpu.eax = (cpu.eax & 0xffffff00u) | 8u;
            return;
        }
}

/* A computer club's UEFA list: the players it picked keep their places as far as the home-grown limits allow, and
 * home-grown players of its squad take the places left. */
static void fill_home_grown(uint32_t club, int season)
{
    int club_min = 0, min = squad_uefa_minimum(season, &club_min);
    SquadMan m[SLOTS];
    uint32_t who[SLOTS];
    int n = 0, marked = 0;
    for (uint32_t i = 0; i < SLOTS && !rt_unwinding; i++) {
        uint32_t s = rd32(g_mem, club + C_SQUAD + 4 * i);
        if (!readable(s) || !readable(rd32(g_mem, s + S_PLAYER)) || (int8_t)g_mem[s + S_AGE] < 20) continue;
        int mark = g_mem[s + S_MARK], hg = 0, trained = 0;
        if (mark != 2) {                        /* as 0x85aae0 leaves players out (0x85ab71..0x85aba5) */
            uint32_t a[1] = {s};
            uint32_t deal = call_this(CONTRACT, rd32(g_mem, CONTRACTS), 1, a);
            if ((mark & 0x18) || (readable(deal) && (g_mem[deal + 0x35] & 0x3f) == 5) || loaned_out(s, club))
                continue;
        }
        career_of(s, club, 1, season, &hg, &trained);
        who[n] = s;
        m[n] = (SquadMan){(uint32_t)n, ability(s), mark == 2, (uint8_t)hg, (uint8_t)trained, 0};
        marked += mark == 2;
        n++;
    }
    if (rt_unwinding) return;
    squad_list(m, n, marked, SQUAD_LIST - min, SQUAD_LIST - club_min);
    int changed = 0;
    for (int i = 0; i < n; i++) {
        uint32_t s = who[m[i].id];
        if (m[i].first == m[i].listed) continue;
        g_mem[s + S_MARK] = m[i].listed ? 2 : 0;
        changed++;
    }
    if (logging())
        fprintf(stderr, "recomp: squads: UEFA pick of %.40s, season %d: %d registered, %d places changed\n",
                win_str(club + 4), season, marked, changed);
}

/* SQUAD_MANAGER::select_euro_registered_players 0x85aae0, thiscall (club, stage, flag), ret 0xc. */
void o_0085aae0(void);

RT_WRAP(0085aae0, squad_euro_pick)
{
    uint32_t club = rd32(g_mem, cpu.esp + 4u), stage = rd32(g_mem, cpu.esp + 8u) & 0xff;
    uint32_t flag = rd32(g_mem, cpu.esp + 12u);
    o_0085aae0();
    int season = rules_season();
    /* The winter registration changes two places at most (0x85acec): it stays the original's. */
    if (rt_unwinding || flag || stage == 3 || season < SQUAD_UEFA_FIRST || !readable(club)) return;
    Cpu saved = cpu;
    memset(lists, 0, sizeof lists);             /* the marks change */
    fill_home_grown(club, season);
    if (!rt_unwinding) cpu = saved;
}
