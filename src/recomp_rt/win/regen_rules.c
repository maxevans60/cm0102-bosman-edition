/* The rule options for new players and retirements (0.8.0 slices 10 and 28, issues 129 and 215). */
#include "regen_rules.h"
#include "regen_rules_game.h"
#include "load_all.h"
#include "rules.h"
#include "season.h"
#include "season_names.h"
#include "youth_pool.h"
#include "win.h"
#include "../rt.h"
#include "../rt_host.h"

#include <stdio.h>
#include <stdlib.h>

#define PLAYER_TABLE 0xae23c4u      /* the player data, 0x46 bytes a player */
#define PLAYER_SIZE 0x46u
#define PLAYER_COUNT 0xae236cu
#define STAFF_TABLE 0xae23bcu       /* 0x6e bytes a staff */
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define PREFERENCES_COUNT 0xae2370u
#define NATION_TABLE 0xae23a8u      /* 0x122 bytes a nation */
#define NATION_COUNT 0xae2350u
#define NATION_SIZE 0x122u
#define KEY_BRAZIL 0x9cf260u        /* the nation row of Brazil */
#define NAME_INDEX 0xae2338u        /* 0x24 bytes a nation */
#define COMMON_NAMES 0xae23f8u      /* 0x3c bytes a name, the nation at +0x37 */
#define COMMON_COUNT 0xae23a0u
#define NAME_SIZE 0x3cu
#define F_RANDOM 0x0090cfc0u        /* utils_random, cdecl (n): 0 to n - 1 */

int regen_game_random(int n)
{
    uint32_t a[1] = {(uint32_t)n};
    Cpu saved = cpu;
    uint32_t k = rt_callback(F_RANDOM, 1, a);
    if (rt_unwinding) return 0;
    cpu = saved;
    return (int)k;
}

static uint32_t pool_player(uint32_t pool) { return rd32(g_mem, PLAYER_TABLE) + rd32(g_mem, pool) * PLAYER_SIZE; }

uint32_t rt_regen_club_limit(void) { return rule_on(RULE_REGEN_FIXES) ? 45u : 50u; }
uint32_t rt_regen_older_limit(void) { return rule_on(RULE_REGEN_FIXES) ? 0u : 0x15eu; }

uint32_t rt_any_age(uint32_t original, uint32_t wide) { return rule_on(RULE_ANY_AGE) ? wide : original; }
uint32_t rt_manager_retires(uint32_t original, uint32_t later)
{
    return rule_on(RULE_MANAGERS_RETIRE_LATER) ? later : original;
}
uint32_t rt_b_team_squad(void) { return rule_on(RULE_B_TEAM_50) ? 50u : 48u; }
int rt_no_position_complaints(void) { return rule_on(RULE_NO_POSITION_COMPLAINTS); }

uint32_t rt_new_game_regens(uint32_t original, uint32_t kept, uint32_t players_kept, uint32_t preferences_kept)
{
    int more = (int)rt_load_all_rows(0);       /* the rows that the load of every player adds to both tables */
    return (uint32_t)regen_new_game_count(rule_value(RULE_MORE_REGENS), (int)original, (int)rd32(g_mem, STAFF_COUNT),
                                          (int)kept, (int)rd32(g_mem, PLAYER_COUNT) + more, (int)players_kept,
                                          (int)rd32(g_mem, PREFERENCES_COUNT) + more, (int)preferences_kept);
}

extern const uint32_t rt_site_regen_common_name, rt_site_retire_new, rt_site_retire_first;

static uint32_t age_nation;         /* the old nation of a new player that a strong nation gets, in the call */

uint32_t rt_regen_age_nation(uint32_t nation) { return age_nation ? age_nation : nation; }
void regen_set_age_nation(uint32_t nation) { age_nation = nation; }

int regen_strong_nation(uint32_t pool, uint32_t nation)
{
    if (!rule_on(RULE_REGEN_STRONG_NATIONS) || (int16_t)rd16(g_mem, pool_player(pool) + 7) < REGEN_TALENT ||
        regen_strong((int16_t)rd16(g_mem, nation + 0x8e)) ||
        !youth_pool_older_rule(g_mem[nation + 0x11c], (int)rd32(g_mem, nation + 0x88)))
        return -1;
    uint32_t table = rd32(g_mem, NATION_TABLE);
    int count = (int)rd32(g_mem, NATION_COUNT), strong = 0, pick;
    for (int n = 0; n < count; n++) {
        uint32_t r = table + (uint32_t)n * NATION_SIZE;
        strong += rd32(g_mem, r + 0x71) && regen_strong((int16_t)rd16(g_mem, r + 0x8e));
    }
    if (!strong) return -1;
    pick = regen_game_random(strong);
    if (rt_unwinding) return -1;
    for (int n = 0; n < count; n++) {
        uint32_t r = table + (uint32_t)n * NATION_SIZE;
        if (rd32(g_mem, r + 0x71) && regen_strong((int16_t)rd16(g_mem, r + 0x8e)) && !pick--) return n;
    }
    return -1;
}

int regen_rules_keeps_playing(uint32_t entry, uint32_t site)
{
    int value = rule_value(RULE_RETIREMENTS), any_age = rule_on(RULE_ANY_AGE);
    if (!value && !any_age) return 0;
    uint32_t s = rd32(g_mem, STAFF_TABLE) + rd32(g_mem, entry) * STAFF_SIZE, p = rd32(g_mem, s + 0x61);
    if (any_age && (site == rt_site_retire_new || site == rt_site_retire_first) &&
        regen_any_age_stays(p != 0, g_mem[entry + 0x18], (int8_t)g_mem[s + 0x18]))
        return 1;
    return regen_keeps_playing(value, p != 0, g_mem[entry + 0x18], (int8_t)g_mem[s + 0x18],
                               p && (int8_t)g_mem[p + 0xf] >= 15);
}

/* database_get_empty_common_name 0x53a5b0, cdecl, reads no argument. */
void o_0053a5b0(void);
RT_WRAP(0053a5b0, regen_common_name)
{
    uint32_t site = rd32(g_mem, cpu.esp), nation = rt_arg(0);
    if (site != rt_site_regen_common_name || !rule_on(RULE_BRAZIL_COMMON_NAMES) || !nation ||
        rd32(g_mem, nation) != rd32(g_mem, KEY_BRAZIL)) {
        o_0053a5b0();
        return;
    }
    uint32_t e = rd32(g_mem, NAME_INDEX) + rd32(g_mem, nation) * 0x24u, names = rd32(g_mem, COMMON_NAMES);
    int first = (int)rd32(g_mem, e + 8), count = (int)rd32(g_mem, e + 0x20);
    if (first >= 0 && count > 0 && first + count <= (int)rd32(g_mem, COMMON_COUNT)) {
        int k = regen_game_random(count);
        if (rt_unwinding) return;
        for (int i = 0; i < count; i++) {           /* the next row with a name: a nation can have blank ones */
            uint32_t name = names + (uint32_t)(first + (k + i) % count) * NAME_SIZE;
            if (!g_mem[name] || rd32(g_mem, name + 0x37) != rd32(g_mem, nation)) continue;
            rt_ret_cdecl(name);
            return;
        }
    }
    o_0053a5b0();
}

void regen_new_player(uint32_t slot, uint32_t player)
{
    uint32_t p = rd32(g_mem, PLAYER_TABLE) + player * PLAYER_SIZE;
    int positioning = rule_on(RULE_REGEN_FIXES) || rule_on(RULE_LONG_GAME_REPAIR), fresh = rule_on(RULE_REGEN_FRESH_SKILLS);
    if ((!positioning && !fresh) || rd32(g_mem, slot + 0x61) != p)
        return;                                                                   /* 0x7abac0 made no new player */
    if (positioning) {
        int v = regen_positioning((int8_t)g_mem[p + 0xf], (int8_t)g_mem[p + 0x10], (int8_t)g_mem[p + 0x11],
                                  (int8_t)g_mem[p + 0x12], regen_game_random);
        if (rt_unwinding) return;
        g_mem[p + 0x39] = (uint8_t)v;
    }
    if (fresh) {                                    /* the age of 0x53ab90 at 0x7ac761 (real_players.c) */
        FreshSkills f = regen_fresh_skills((int8_t)g_mem[p + 0xf], (int16_t)rd16(g_mem, slot + 0x18),
                                          rule_on(RULE_KEEPERS), regen_game_random);
        if (rt_unwinding) return;
        g_mem[p + 0x1e] = (uint8_t)f.anticipation;
        g_mem[p + 0x24] = (uint8_t)f.decisions;
        if (f.keeper) {
            g_mem[p + 0x3a] = (uint8_t)f.reflexes;
            g_mem[p + 0x2a] = (uint8_t)f.handling;
        }
    }
}

/* Long game repair. */
int regen_long_game_repair(void)
{
    uint32_t table = rd32(g_mem, PLAYER_TABLE), staff = rd32(g_mem, STAFF_TABLE);
    int count = (int)rd32(g_mem, PLAYER_COUNT), staff_count = (int)rd32(g_mem, STAFF_COUNT);
    if (!table || !staff || count <= 0) return 0;
    RepairRow *rows = malloc((size_t)count * sizeof *rows);
    uint8_t *held = calloc((size_t)count, 1);
    if (!rows || !held) {
        free(rows);
        free(held);
        return 0;
    }
    for (int i = 0; i < staff_count; i++) {
        uint32_t p = rd32(g_mem, staff + (uint32_t)i * STAFF_SIZE + 0x61);
        if (p >= table && p < table + (uint32_t)count * PLAYER_SIZE && (p - table) % PLAYER_SIZE == 0)
            held[(p - table) / PLAYER_SIZE] = 1;
    }
    int done = 0;
    for (int group = 0; group < 3; group++) {
        int n = 0;
        for (int i = 0; i < count; i++) {
            uint32_t p = table + (uint32_t)i * PLAYER_SIZE;
            if (!held[i] || regen_positioning_group((int8_t)g_mem[p + 0xf], (int8_t)g_mem[p + 0x10],
                                                    (int8_t)g_mem[p + 0x11], (int8_t)g_mem[p + 0x12]) != group)
                continue;
            int8_t v[REPAIR_REFERENCE];
            for (int k = 0; k < REPAIR_REFERENCE; k++) v[k] = (int8_t)g_mem[p + repair_reference[k]];
            rows[n].ref = (int16_t)positioning_reference(v);
            rows[n].d = (int16_t)((int8_t)g_mem[p + 0x39] - rows[n].ref);
            rows[n].row = i;
            n++;
        }
        positioning_repair_rows(group, rows, n);
        for (int k = 0; k < n; k++) g_mem[table + (uint32_t)rows[k].row * PLAYER_SIZE + 0x39] = (uint8_t)rows[k].value;
        done += n;
    }
    free(rows);
    free(held);
    fprintf(stderr, "recomp: long game repair: Positioning of %d players to the spread of a new game\n", done);
    return done;
}

/* Old referees of the other nations (issue 318). */
#define OFFICIAL_TABLE 0xae23e8u     /* 0x2b bytes an official: names +4 and +8, birth date +0xc, nation +0x16 */
#define OFFICIAL_COUNT 0xae2390u
#define OFFICIAL_SIZE 0x2bu
#define OFFICIALS_MANAGER 0xb74340u

static uint32_t cdecl_or_this(uint32_t target, uint32_t self, uint32_t arg)
{
    Cpu saved = cpu;
    if (self) cpu.ecx = self;
    uint32_t v = rt_callback(target, 1, &arg);
    if (!rt_unwinding) cpu = saved;
    return v;
}

void officials_renew_day(void)
{
    int day = (int16_t)rd16(g_mem, 0xae2c90u), year = (int16_t)rd16(g_mem, 0xae2c92u);
    if (!season_game_changes() || rt_unwinding || day != 170) return;
    uint32_t table = rd32(g_mem, OFFICIAL_TABLE), n = rd32(g_mem, OFFICIAL_COUNT), mgr = rd32(g_mem, OFFICIALS_MANAGER);
    if (!table || !mgr) return;
    int renewed = 0;
    for (uint32_t i = 0; i < n && !rt_unwinding; i++) {
        uint32_t o = table + i * OFFICIAL_SIZE, nation = rd32(g_mem, o + 0x16);
        int age = year - (int16_t)rd16(g_mem, o + 0xe) - ((int16_t)rd16(g_mem, o + 0xc) > day);
        /* A nation with a league in the game (+0x11c): 0x79cee0 renews its referees, as in the original. */
        if (age <= 45 || !nation || g_mem[nation + 0x11cu]) continue;
        wr32(g_mem, o + 4, cdecl_or_this(0x539c60u, 0, nation));
        wr32(g_mem, o + 8, cdecl_or_this(0x539c60u, 0, nation));
        int ability = regen_game_random(10) ? regen_game_random(16) + 5 : regen_game_random(11) + regen_game_random(11);
        g_mem[o + 0x25] = (uint8_t)ability;
        wr16(g_mem, o + 0xe, (uint32_t)(year - 27 + regen_game_random(5)));
        wr16(g_mem, o + 0xc, (uint32_t)regen_game_random(340));
        cdecl_or_this(0x79d190u, mgr, o);      /* OfficialsManager::reset_official_stats, ret 4 */
        renewed++;
    }
    if (renewed) fprintf(stderr, "recomp: officials: %d: %d referees over 45 replaced\n", year, renewed);
}
