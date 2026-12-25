/* The fill of a short national side before its match (season games only). */

#include "win.h"
#include "season.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define NATION_COUNT 0xae2350u
#define STAFF 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define GAME_YEAR 0xae2c92u
#define INJURIES 0xb63d28u
#define INJURY_STATUS 0x62c400u     /* thiscall INJURIES (player), 2 = injured */
#define CLUB_SIZE 0x245u
#define CLUB_NATION 0x53u
#define CLUB_SQUAD 0xd7u
#define SQUAD 50
#define KEY_NO_SECOND 0x9cf434u     /* the key nation that the pick takes no second nationals for (0x76acea) */
#define PLAYER_FLAGS 0xae2d0cu      /* rows of 79 bytes by staff id (0x76cf03..0x76cf12) */
#define PLAYER_FLAGS_SIZE 79u
#define FILL_TO 15                  /* the squad check of 0x90d2f0 (0x90d469) */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static int injured(uint32_t player)
{
    Cpu saved = cpu;
    uint32_t a[1] = {player};
    cpu.ecx = rd32(g_mem, INJURIES);
    uint32_t r = rt_callback(INJURY_STATUS, 1, a);
    if (rt_unwinding) return 1;
    cpu = saved;
    return (r & 0xff) == 2;
}

/* A player joins or leaves a national squad as NationalTeams::select_squad 0x76c120 does it, not only in the squad
 * slots +0xd7 (0.6.2 open item 89). */
#define STORE 0xde1d08u              /* the stored selections, as picker.c names it */
#define REMOVE_SELECTION 0x896c60u   /* thiscall STORE (side, staff, flag, 1) */

static int in_squad(uint32_t club, uint32_t sp);

/* Issue 141: who counts as a player of the nation, as the original's squad pick reads it. */
static int of_nation(uint32_t sp, uint32_t nation)
{
    uint32_t first = rd32(g_mem, sp + 0x1a);
    if (first == nation) return 1;
    if (!readable(first) || rd32(g_mem, sp + 0x1e) != nation || g_mem[sp + 0x22] ||
        rd32(g_mem, nation) == rd32(g_mem, KEY_NO_SECOND)) return 0;
    uint32_t id = rd32(g_mem, sp), table = rd32(g_mem, PLAYER_FLAGS);
    if (id < rd32(g_mem, STAFF_COUNT) && readable(table) && (g_mem[table + id * PLAYER_FLAGS_SIZE + 0xc] & 2)) return 0;
    if ((int16_t)rd16(g_mem, nation + 0x8eu) > (int16_t)rd16(g_mem, first + 0x8eu)) return 1;
    uint32_t club = rd32(g_mem, sp + 0x39), home = readable(club) ? rd32(g_mem, club + CLUB_NATION) : 0;
    if (readable(home) && rd32(g_mem, nation + 0x71u) != rd32(g_mem, home + 0x71u)) return 0;
    return (int8_t)g_mem[nation + 0x85u] >= 5;
}

static int can_join(uint32_t sp, uint32_t nation)
{
    uint32_t side = rd32(g_mem, sp + 0x24);
    return !side || (g_mem[sp + 0x28] == 11 && rd32(g_mem, side + CLUB_NATION) == nation);
}

static void join_squad(uint32_t side, uint32_t j, uint32_t sp)
{
    wr32(g_mem, side + CLUB_SQUAD + 4 * j, sp);
    g_mem[sp + 0x5e] = (uint8_t)((g_mem[sp + 0x5e] & 3) | 4);
    wr32(g_mem, sp + 0x24, side);
    uint8_t job = g_mem[sp + 0x28];
    g_mem[sp + 0x28] = job == 5 || job == 12 ? 12 : 11;
}

/* The national side other than except whose squad slots hold sp, or 0. */
static uint32_t side_holding(uint32_t sp, uint32_t except)
{
    int clubs = (int)rd32(g_mem, CLUB_COUNT), nations = (int)rd32(g_mem, NATION_COUNT);
    uint32_t base = rd32(g_mem, CLUBS);
    for (int i = clubs - 2 * nations; i >= 0 && i < clubs; i++) {
        uint32_t c = base + (uint32_t)i * CLUB_SIZE;
        if (c != except && in_squad(c, sp)) return c;
    }
    return 0;
}

static void leave_squad(uint32_t side, uint32_t j, uint32_t sp)
{
    Cpu saved = cpu;
    for (uint32_t k = 0; k < 2 && !rt_unwinding; k++) {
        uint32_t a[4] = {side, sp, 1 - k, 1};
        cpu.ecx = rd32(g_mem, STORE);
        rt_callback(REMOVE_SELECTION, 4, a);
    }
    if (rt_unwinding) return;
    cpu = saved;
    wr32(g_mem, side + CLUB_SQUAD + 4 * j, 0);
    if (rd32(g_mem, sp + 0x24) != side) return;
    uint32_t other = side_holding(sp, side);
    if (other) {
        wr32(g_mem, sp + 0x24, other);
        return;
    }
    wr32(g_mem, sp + 0x24, 0);
    g_mem[sp + 0x28] = g_mem[sp + 0x28] == 12 ? 5 : 0;
    g_mem[sp + 0x5e] &= 3;
}

static int by_address(const void *a, const void *b)
{
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return x < y ? -1 : x > y;
}

/* The players in the squad of another national side. */
static int called_up(uint32_t club, uint32_t **out)
{
    int clubs = (int)rd32(g_mem, CLUB_COUNT), nations = (int)rd32(g_mem, NATION_COUNT), n = 0;
    uint32_t base = rd32(g_mem, CLUBS);
    uint32_t *v = malloc(sizeof *v * (size_t)(2 * nations * SQUAD + 1));
    if (!v) rt_fatal("national fill: no memory");
    for (int i = clubs - 2 * nations; i >= 0 && i < clubs; i++) {
        uint32_t c = base + (uint32_t)i * CLUB_SIZE;
        if (c == club) continue;
        for (uint32_t j = 0; j < SQUAD; j++) {
            uint32_t sp = rd32(g_mem, c + CLUB_SQUAD + 4 * j);
            if (sp) v[n++] = sp;
        }
    }
    qsort(v, (size_t)n, sizeof *v, by_address);
    *out = v;
    return n;
}

static void fill_side(uint32_t club)
{
    if (!readable(club)) return;
    int id = (int)rd32(g_mem, club), clubs = (int)rd32(g_mem, CLUB_COUNT), nations = (int)rd32(g_mem, NATION_COUNT);
    if (id < clubs - 2 * nations || id >= clubs) return;
    int u21 = id >= clubs - nations, n = 0;
    uint32_t nation = rd32(g_mem, club + CLUB_NATION);
    if (!readable(nation)) return;
    uint32_t *busy = NULL;
    int nbusy = called_up(club, &busy);
    for (uint32_t j = 0; j < SQUAD && !rt_unwinding; j++) {     /* the players it can field */
        uint32_t sp = rd32(g_mem, club + CLUB_SQUAD + 4 * j);
        n += sp && !bsearch(&sp, busy, (size_t)nbusy, sizeof *busy, by_address) && !injured(sp);
    }
    if (n >= FILL_TO || rt_unwinding) {
        free(busy);
        return;
    }
    int before = n, born_from = (int)rd16(g_mem, GAME_YEAR) - 21;
    uint32_t staff = rd32(g_mem, STAFF), count = rd32(g_mem, STAFF_COUNT);
    while (n < FILL_TO && !rt_unwinding) {
        uint32_t best = 0;
        int best_ca = -1;
        for (uint32_t i = 0; readable(staff) && i < count; i++) {
            uint32_t sp = staff + i * STAFF_SIZE, pr = rd32(g_mem, sp + 0x61);
            if (!readable(pr) || !of_nation(sp, nation)) continue;
            if (u21 && (int16_t)rd16(g_mem, sp + 0x12) < born_from) continue;
            int ca = (int16_t)rd16(g_mem, pr + 5);
            if (ca <= best_ca || !can_join(sp, nation)) continue;
            int in = 0;
            for (uint32_t j = 0; j < SQUAD && !in; j++) in = rd32(g_mem, club + CLUB_SQUAD + 4 * j) == sp;
            if (in || bsearch(&sp, busy, (size_t)nbusy, sizeof *busy, by_address) || injured(sp)) continue;
            best = sp, best_ca = ca;
        }
        if (!best) break;
        uint32_t j = 0;
        while (j < SQUAD && rd32(g_mem, club + CLUB_SQUAD + 4 * j)) j++;
        if (j == SQUAD) break;
        join_squad(club, j, best);
        n++;
    }
    char name[52];
    memcpy(name, g_mem + club + 4, 51);
    name[51] = 0;
    /* Why short. */
    int slots = 0, data = 0, elsewhere = 0;
    for (uint32_t j = 0; j < SQUAD; j++) slots += rd32(g_mem, club + CLUB_SQUAD + 4 * j) != 0;
    for (uint32_t i = 0; readable(staff) && i < count; i++) {
        uint32_t sp = staff + i * STAFF_SIZE;
        if (!readable(rd32(g_mem, sp + 0x61)) || !of_nation(sp, nation)) continue;
        if (u21 && (int16_t)rd16(g_mem, sp + 0x12) < born_from) continue;
        data++;
        elsewhere += bsearch(&sp, busy, (size_t)nbusy, sizeof *busy, by_address) != NULL;
    }
    fprintf(stderr, "recomp: national fill: %s%s had %d players it can field, now %d (squad slots %d, players of the nation "
                    "in the data %d, in another national squad %d, nation +0x88 %d)\n", name, u21 ? " (under-21)" : "",
            before, n, slots, data, elsewhere, (int)rd32(g_mem, nation + 0x88));
    free(busy);
}

/* The top-up's reputation rule (0.6.2 fault 65). */
static int in_squad(uint32_t club, uint32_t sp);
static int u21_rule_on(void);

static int u21_short(uint32_t club, int *have)
{
    if (!readable(club)) return 0;
    int id = (int)rd32(g_mem, club), clubs = (int)rd32(g_mem, CLUB_COUNT), nations = (int)rd32(g_mem, NATION_COUNT);
    uint32_t nation = rd32(g_mem, club + CLUB_NATION);
    if (id < clubs - nations || id >= clubs || !readable(nation)) return 0;
    uint32_t *busy = NULL;
    int nbusy = called_up(club, &busy), n = 0, born_from = (int)rd16(g_mem, GAME_YEAR) - 21;
    for (uint32_t j = 0; j < SQUAD; j++) {
        uint32_t sp = rd32(g_mem, club + CLUB_SQUAD + 4 * j);
        n += sp && !bsearch(&sp, busy, (size_t)nbusy, sizeof *busy, by_address);
    }
    uint32_t staff = rd32(g_mem, STAFF), count = rd32(g_mem, STAFF_COUNT);
    for (uint32_t i = 0; n < FILL_TO && readable(staff) && i < count; i++) {
        uint32_t sp = staff + i * STAFF_SIZE;
        if (!readable(rd32(g_mem, sp + 0x61)) || !of_nation(sp, nation)) continue;
        if ((int16_t)rd16(g_mem, sp + 0x12) < born_from || in_squad(club, sp) || !can_join(sp, nation)) continue;
        n += !bsearch(&sp, busy, (size_t)nbusy, sizeof *busy, by_address);
    }
    free(busy);
    *have = n;
    return n < FILL_TO;
}

uint32_t rt_u21_keeps_virtual(uint32_t club)
{
    int n;
    if (!u21_rule_on() || !u21_short(club, &n)) return 0;
    fprintf(stderr, "recomp: national fill: %.50s (under-21) has %d players it can field with those of its nation, "
                    "keeps its virtual players (nation +0x88 %d)\n", (char *)(g_mem + club + 4), n,
            (int)rd32(g_mem, rd32(g_mem, club + CLUB_NATION) + 0x88));
    return 1;
}

void season_national_prefill(uint32_t fixture)
{
    if (!readable(fixture) || !u21_rule_on()) return;
    for (uint32_t k = 0; k < 2 && !rt_unwinding; k++) {
        uint32_t club = rd32(g_mem, fixture + 0x1c + 4 * k);
        int n;
        if (u21_short(club, &n)) fill_side(club);
    }
}

/* Before the top-up. */
#define NATIONAL_TEAMS 0xb74318u

static uint32_t size_at(uint32_t table, uint32_t nation_id, int k)
{
    return table + 110u * nation_id + 20u * (uint32_t)(k / 2) + 0x42u + (uint32_t)(k % 2);
}

static int has_sizes(uint32_t table, uint32_t nation_id)
{
    for (int k = 0; k < 6; k++)
        if (g_mem[size_at(table, nation_id, k)]) return 1;
    return 0;
}

static uint32_t nation_id_of(uint32_t club)
{
    uint32_t nat = readable(club) ? rd32(g_mem, club + CLUB_NATION) : 0;
    return readable(nat) ? rd32(g_mem, nat) : 0xffffffffu;
}

static void give_sizes(uint32_t club, uint32_t other)
{
    int id = readable(club) ? (int)rd32(g_mem, club) : -1;
    int clubs = (int)rd32(g_mem, CLUB_COUNT), nations = (int)rd32(g_mem, NATION_COUNT);
    if (id < clubs - 2 * nations || id >= clubs) return;
    uint32_t nt = rd32(g_mem, NATIONAL_TEAMS), table = readable(nt) ? rd32(g_mem, nt + 4) : 0;
    uint32_t nid = nation_id_of(club), from = nation_id_of(other);
    if (!readable(table) || nid >= (uint32_t)nations || has_sizes(table, nid)) return;
    if (from >= (uint32_t)nations || !has_sizes(table, from))
        for (from = 0; from < (uint32_t)nations && !has_sizes(table, from); from++) {}
    if (from >= (uint32_t)nations) return;
    for (int k = 0; k < 6; k++) g_mem[size_at(table, nid, k)] = g_mem[size_at(table, from, k)];
    char name[52];
    memcpy(name, g_mem + club + 4, 51);
    name[51] = 0;
    fprintf(stderr, "recomp: national fill: %s had no squad sizes, takes those of nation %u\n", name, from);
}

void season_national_sizes(uint32_t fixture)
{
    if (!readable(fixture)) return;
    uint32_t home = rd32(g_mem, fixture + 0x1c), away = rd32(g_mem, fixture + 0x20);
    give_sizes(home, away);
    give_sizes(away, home);
}

void season_national_fill(uint32_t fixture)
{
    if (!readable(fixture)) return;
    fill_side(rd32(g_mem, fixture + 0x1c));
    if (!rt_unwinding) fill_side(rd32(g_mem, fixture + 0x20));
}

/* ---- The under-21 squad keeps out the senior squad. */

static uint32_t side_of(uint32_t nation, int u21)
{
    int clubs = (int)rd32(g_mem, CLUB_COUNT), nations = (int)rd32(g_mem, NATION_COUNT);
    uint32_t base = rd32(g_mem, CLUBS);
    int from = u21 ? clubs - nations : clubs - 2 * nations, to = u21 ? clubs : clubs - nations;
    for (int i = from; i >= 0 && i < to; i++) {
        uint32_t c = base + (uint32_t)i * CLUB_SIZE;
        if (rd32(g_mem, c + CLUB_NATION) == nation) return c;
    }
    return 0;
}

static int in_squad(uint32_t club, uint32_t sp)
{
    for (uint32_t j = 0; j < SQUAD; j++)
        if (rd32(g_mem, club + CLUB_SQUAD + 4 * j) == sp) return 1;
    return 0;
}

/* The rule O304 acts in a season game. */
static int u21_rule_on(void)
{
    if (!season_code_on()) return 0;
    if (season_start_year() != SEASON_FIRST_YEAR) return 1;
    if (!season_changing_rules()) return 0;
    int day = (int16_t)rd16(g_mem, GAME_YEAR - 2u), year = (int16_t)rd16(g_mem, GAME_YEAR);
    return (day >= 181 ? year : year - 1) > SEASON_FIRST_YEAR;   /* day 181 is 1 July */
}

#define U21_SQUAD 22                /* the second limit of get_squad_limits 0x76d430 for slot 2 (0x76d4e2) */

/* The under-21 squad of the nation. */
static void u21_without_seniors(uint32_t nation)
{
    uint32_t senior = side_of(nation, 0), u21 = side_of(nation, 1);
    if (!readable(senior) || !readable(u21)) return;
    uint32_t *busy = NULL;
    int nbusy = called_up(u21, &busy), in = 0, born_from = (int)rd16(g_mem, GAME_YEAR) - 21;
    int out = 0, out_other = 0, have = 0;
    for (uint32_t j = 0; j < SQUAD && !rt_unwinding; j++) {
        uint32_t sp = rd32(g_mem, u21 + CLUB_SQUAD + 4 * j);
        if (!sp) continue;
        if (in_squad(senior, sp) || bsearch(&sp, busy, (size_t)nbusy, sizeof *busy, by_address)) {
            leave_squad(u21, j, sp);
            if (rt_unwinding) break;
            if (in_squad(senior, sp)) out++;
            else out_other++;
        } else if (!injured(sp))
            have++;
    }
    if (have >= U21_SQUAD || rt_unwinding) {
        free(busy);
        if (out || out_other)
            fprintf(stderr, "recomp: national fill: %.50s under-21 squad: %d players of the senior squad and %d of "
                            "other national squads leave (%d can play)\n", (char *)(g_mem + u21 + 4), out, out_other,
                    have);
        return;
    }
    uint32_t staff = rd32(g_mem, STAFF), count = rd32(g_mem, STAFF_COUNT);
    while (have + in < U21_SQUAD && !rt_unwinding) {
        uint32_t best = 0;
        int best_ca = -1;
        for (uint32_t i = 0; readable(staff) && i < count; i++) {
            uint32_t sp = staff + i * STAFF_SIZE, pr = rd32(g_mem, sp + 0x61);
            if (!readable(pr) || !of_nation(sp, nation)) continue;
            if ((int16_t)rd16(g_mem, sp + 0x12) < born_from) continue;
            int ca = (int16_t)rd16(g_mem, pr + 5);
            if (ca <= best_ca || in_squad(u21, sp) || !can_join(sp, nation)) continue;
            if (bsearch(&sp, busy, (size_t)nbusy, sizeof *busy, by_address) || injured(sp)) continue;
            best = sp, best_ca = ca;
        }
        if (!best) break;
        uint32_t j = 0;
        while (j < SQUAD && rd32(g_mem, u21 + CLUB_SQUAD + 4 * j)) j++;
        if (j == SQUAD) break;
        join_squad(u21, j, best);
        in++;
    }
    free(busy);
    if (out || out_other || in)
        fprintf(stderr, "recomp: national fill: %.50s under-21 squad: %d players of the senior squad and %d of other "
                        "national squads leave, %d others join (now %d can play)\n", (char *)(g_mem + u21 + 4), out,
                out_other, in, have + in);
}

/* Called by the wrap of NationalTeams::select_squad 0x76c120 (season_intl_euro.c) after the original. */
void season_national_after_pick(uint32_t nation, int slot)
{
    if (rt_unwinding || (slot != 0 && slot != 2) || !readable(nation) || !u21_rule_on()) return;
    Cpu saved = cpu;
    u21_without_seniors(nation);
    if (!rt_unwinding) cpu = saved;
}

/* NationalTeams. */
void o_0076bab0(void);
void squad_log_fixture(uint32_t fixture, uint32_t teams);

RT_WRAP(0076bab0, u21_squads_for_fixture)
{
    uint32_t fixture = rt_arg(0);
    squad_log_fixture(fixture, cpu.ecx);    /* squad_log.c (test log, item 143) */
    o_0076bab0();
    if (rt_unwinding || !readable(fixture) || !u21_rule_on()) return;
    Cpu saved = cpu;
    int clubs = (int)rd32(g_mem, CLUB_COUNT), nations = (int)rd32(g_mem, NATION_COUNT);
    for (uint32_t k = 0; k < 2 && !rt_unwinding; k++) {
        uint32_t club = rd32(g_mem, fixture + 0x1c + 4 * k);
        int id = readable(club) ? (int)rd32(g_mem, club) : -1;
        if (id >= clubs - 2 * nations && id < clubs) u21_without_seniors(rd32(g_mem, club + CLUB_NATION));
    }
    if (!rt_unwinding) cpu = saved;
}
