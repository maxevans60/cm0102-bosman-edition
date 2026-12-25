/* The manager rule options of 0.8.0 slice 8 (GitHub issues 125, 126, 127), all off by default. */
#include "win.h"
#include "native.h"
#include "rules.h"
#include "manager_options.h"
#include "style_fix.h"

#define STAFF_TABLE 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define HUMAN_ROWS 16u              /* the last rows of the staff table */
#define STAFF_NATION 0x1au
#define STAFF_CLUB 0x39u
#define STAFF_HUMAN 0x5fu           /* 1: a human manager, 5: being made */
#define STAFF_NON_PLAYER 0x69u
#define NP_ABILITY 0x4u
#define NP_POTENTIAL 0x6u
#define CLUB_TOTAL 0xae235cu
#define NATIONS 0xae2350u
#define CLUB_NATION 0x53u
#define CLUB_MANAGER 0xcfu
#define NATION_FLAGS 0x11cu         /* bit 1 background, bit 2 foreground */
#define FRIENDLY 0xae2c74u          /* g_friendly: +4 the friendly competition */
#define COMP_COUNT 0xae2378u        /* the last 127 are friendly tournaments (0x5c6710) */
#define QUICK_REFILL 0xa15704u       /* 1: 0x6b66a0 adds the continents of the foreground nations */
#define JOB_MANAGER 5u
#define START_ABILITY 10u
#define GAME_RANDOM 0x0090cfc0u     /* cdecl (n): 0 to n - 1 */

extern const uint32_t rt_site_job_apply, rt_site_job_pick, rt_site_job_rumour;   /* tools/recomp/callsites.py */
extern const uint32_t rt_site_button_apply, rt_site_button_control, rt_site_job_list, rt_site_job_missing;

void o_0069d1b0(void);
void o_00544820(void);
void o_0069ebc0(void);
void o_00826f20(void);
void o_00695240(void);

static int human_row(uint32_t staff)
{
    uint32_t table = rd32(g_mem, STAFF_TABLE), count = rd32(g_mem, STAFF_COUNT);
    return staff >= table + (count - HUMAN_ROWS) * STAFF_SIZE && staff < table + count * STAFF_SIZE;
}

static int human(uint32_t staff) { return human_row(staff) && g_mem[staff + STAFF_HUMAN] == 1; }

/* A club that is no national team (0x53b900: the last 2 rows per nation of the club table). */
static int plain_club(uint32_t club)
{
    return (int32_t)rd32(g_mem, club) < (int32_t)(rd32(g_mem, CLUB_TOTAL) - 2 * rd32(g_mem, NATIONS));
}

/* ---- Easier jobs abroad ---- */

static int vacancy_depth;
static uint32_t vacancy_nation[HUMAN_ROWS];     /* the nation of each human while a vacancy swaps it, else 0 */

static uint32_t row(uint32_t i)
{
    return rd32(g_mem, STAFF_TABLE) + (rd32(g_mem, STAFF_COUNT) - HUMAN_ROWS + i) * STAFF_SIZE;
}

void manager_vacancy_begin(uint32_t club)
{
    if (vacancy_depth++ || !rule_on(RULE_JOBS_ABROAD) || !plain_club(club)) return;
    uint32_t nation = rd32(g_mem, club + CLUB_NATION);
    if (!nation) return;
    for (uint32_t i = 0; i < HUMAN_ROWS; i++) {
        uint32_t staff = row(i), own = rd32(g_mem, staff + STAFF_NATION);
        if (!human(staff) || !own || own == nation) continue;
        vacancy_nation[i] = own;
        wr32(g_mem, staff + STAFF_NATION, nation);
    }
}

void manager_vacancy_end(void)
{
    if (--vacancy_depth > 0) return;
    vacancy_depth = 0;
    for (uint32_t i = 0; i < HUMAN_ROWS; i++)
        if (vacancy_nation[i]) {
            wr32(g_mem, row(i) + STAFF_NATION, vacancy_nation[i]);
            vacancy_nation[i] = 0;
        }
}

static int32_t score_as(uint32_t staff, uint32_t nation)
{
    Cpu in = cpu;
    uint32_t esp = cpu.esp, args[4], held = rd32(g_mem, staff + STAFF_NATION);
    for (uint32_t i = 0; i < 4; i++) args[i] = rd32(g_mem, esp + 4 + 4 * i);
    wr32(g_mem, staff + STAFF_NATION, nation);
    o_0069d1b0();
    int32_t score = (int32_t)cpu.eax;
    wr32(g_mem, staff + STAFF_NATION, held);
    if (rt_unwinding) return score;
    cpu = in;
    for (uint32_t i = 0; i < 4; i++) wr32(g_mem, esp + 4 + 4 * i, args[i]);   /* the function writes its argument 3 */
    return score;
}

/* score_staff_for_job 0x69d1b0, (staff, club, viewer, job), ret 0x10. */
RT_WRAP(0069d1b0, manager_job_score)
{
    uint32_t ret = rd32(g_mem, cpu.esp), staff = rt_arg(0), club = rt_arg(1);
    if (rule_on(RULE_JOBS_ABROAD) && (ret == rt_site_job_apply || ret == rt_site_job_pick || ret == rt_site_job_rumour) &&
        (rt_arg(3) & 0xffu) == JOB_MANAGER && human(staff) && plain_club(club)) {
        uint32_t nation = rd32(g_mem, club + CLUB_NATION), own = rd32(g_mem, staff + STAFF_NATION);
        uint32_t i = (staff - row(0)) / STAFF_SIZE;
        if (vacancy_nation[i]) own = vacancy_nation[i];
        if (nation && own && nation != own) {
            int32_t home = score_as(staff, nation);
            if (rt_unwinding) return;
            int32_t abroad = score_as(staff, own);
            if (rt_unwinding) return;
            NATIVE_OR(0069d1b0);
            if (!rt_unwinding) cpu.eax = (uint32_t)(home > abroad ? home : abroad);
            return;
        }
    }
    NATIVE_OR(0069d1b0);
}

/* ---- Potential grows ---- */

/* appoint_human_manager_to_club 0x826f20, cdecl (staff, club): the first club of a new manager. */
RT_WRAP(00826f20, manager_first_club)
{
    uint32_t staff = rt_arg(0);
    if (rule_on(RULE_POTENTIAL_GROWS) && staff && rt_arg(1) && human_row(staff)) {
        uint32_t np = rd32(g_mem, staff + STAFF_NON_PLAYER);
        if (np) {
            wr16(g_mem, np + NP_ABILITY, START_ABILITY);
            wr16(g_mem, np + NP_POTENTIAL, START_ABILITY);
        }
    }
    o_00826f20();
}

/* Reserve, 'B' international and under-21 matches (three of the six ids of 0x7e6f20; the French and Spanish lower
 * divisions do count), friendlies and friendly tournaments (0x5c6710) do not count. */
static int competitive(uint32_t comp)
{
    if (!comp) return 0;
    uint32_t id = rd32(g_mem, comp), friendly = rd32(g_mem, FRIENDLY);
    if (id == rd32(g_mem, 0x9cf684) || id == rd32(g_mem, 0x9cf794) || id == rd32(g_mem, 0x9cf798)) return 0;
    if (friendly && comp == rd32(g_mem, friendly + 4)) return 0;
    return (int32_t)id < (int32_t)rd32(g_mem, COMP_COUNT) - 0x7f;
}

/* MANAGER_MANAGER::update_board_after_match 0x695240, thiscall (club, fixture, match, home), ret 0x10, for each club
 * with a manager after a played match. */
RT_WRAP(00695240, manager_after_match)
{
    uint32_t club = rt_arg(0), fixture = rt_arg(1), home = rt_arg(3), np = 0;
    int won = 0;
    if (rule_on(RULE_POTENTIAL_GROWS)) {
        uint32_t staff = rd32(g_mem, club + CLUB_MANAGER);
        if (staff && human(staff) && competitive(rd32(g_mem, fixture + 0x14))) {
            int late = (int8_t)g_mem[fixture + 0x47] > -1;
            int h = (int8_t)g_mem[fixture + (late ? 0x47 : 0x43)], a = (int8_t)g_mem[fixture + (late ? 0x48 : 0x44)];
            if (h >= 0 && a >= 0 && (int8_t)g_mem[fixture + 0x47] != -3) np = rd32(g_mem, staff + STAFF_NON_PLAYER);
            won = home ? h > a : a > h;
        }
    }
    o_00695240();
    if (!np || rt_unwinding) return;
    uint32_t potential = rd16(g_mem, np + NP_POTENTIAL);
    if (potential >= 200) return;
    uint32_t range[1] = {won ? 3u : 10u};
    Cpu saved = cpu;
    uint32_t draw = rt_callback(GAME_RANDOM, 1, range);
    if (rt_unwinding) return;
    cpu = saved;
    if (draw) return;
    wr16(g_mem, np + NP_POTENTIAL, potential + 1);
    uint32_t ability = rd16(g_mem, np + NP_ABILITY);
    if (ability <= potential) wr16(g_mem, np + NP_ABILITY, ability + 1);
}

/* ---- Manage any team ---- */

/* club_can_be_managed 0x544820, cdecl (club), al 0 or 1. */
RT_WRAP(00544820, manager_club_open)
{
    uint32_t ret = rd32(g_mem, cpu.esp), club = rt_arg(0);
    if (rule_on(RULE_MANAGE_ANY_TEAM) && club && plain_club(club)) {
        uint32_t nation = rd32(g_mem, club + CLUB_NATION);
        uint32_t flags = nation ? g_mem[nation + NATION_FLAGS] : 2;
        int screen = ret == rt_site_button_apply || ret == rt_site_button_control || ret == rt_site_job_list;
        int unloaded = !(flags & 3) && (ret == rt_site_job_missing || human(rd32(g_mem, club + CLUB_MANAGER)));
        if (!(flags & 2) && (screen || unloaded)) {
            g_mem[nation + NATION_FLAGS] = (uint8_t)(flags | 2);
            o_00544820();
            g_mem[nation + NATION_FLAGS] = (uint8_t)flags;
            return;
        }
    }
    o_00544820();
}

/* MANAGER_MANAGER::appoint_manager_to_club 0x69ebc0, thiscall (club, staff), ret 8. */
RT_WRAP(0069ebc0, manager_appointed)
{
    uint32_t staff = rt_arg(1), nation = 0;
    int human_staff = rule_on(RULE_MANAGE_ANY_TEAM) && human_row(staff);
    uint8_t flags = 0;
    if (human_staff) {
        uint32_t old = rd32(g_mem, staff + STAFF_CLUB);
        nation = old ? rd32(g_mem, old + CLUB_NATION) : 0;
        if (nation) flags = g_mem[nation + NATION_FLAGS];
    }
    uint32_t club = rt_arg(0), old = club ? rd32(g_mem, club + CLUB_MANAGER) : 0;
    o_0069ebc0();
    if (nation && !(flags & 3)) g_mem[nation + NATION_FLAGS] = flags;
    if (human_staff && !rt_unwinding) wr32(g_mem, QUICK_REFILL, 1);
    style_fix_seen(club, old, "appoint manager");     /* issue 289 (style_fix.c) */
}
