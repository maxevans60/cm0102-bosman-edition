/* The manager rule options of 0.8.0 slice 8 (GitHub issues 125, 126, 127), all off by default.
 * Research: docs/research/2026-12-02-manager-options-0.8.0.md.
 *
 * Easier jobs abroad (RULE_JOBS_ABROAD). score_staff_for_job 0x69d1b0 scores a manager for a job at a club. The score
 * of a manager whose nation (staff +0x1a) is another one falls with his world reputation (0x69e9f0..0x69ea2b, 0x69e9b0),
 * with the football level of the nations (0x69e634..0x69e6cb), the language (0x7c6830 at 0x69ea46) and the state of
 * development (+0x7e, 0x69ea79..0x69eae4). add_job_vacancy 0x69ba50 does not even score a foreign manager with a current
 * reputation under 0xea6 (0x69bdb9), or one of another region (+0x75, 0x69bdc8), and is_staff_suitable_for_job 0x69f810
 * has more tests of the nation. With the option on, a club of another nation judges a human manager as a manager of its
 * own nation, or as the original does when that score is higher. This acts on a vacancy (0x69be55, 0x69bfc4) and on an
 * application (0x69cced). Computer managers, national teams and the sack (0x69aba0) stay as they are.
 *
 * Potential grows (RULE_POTENTIAL_GROWS). 0x537f75..0x538005 gives a human manager a random ability (non-player +0x04,
 * 1 to 100) and a random potential (+0x06, up to 200) at the load of the database, and nothing changes them later
 * (game_daily_staff_update 0x5d341b leaves out managers). 0x69d317..0x69d33a adds 25 times the ability and, over a world
 * reputation of 0xcb2, 5 times the potential to his score at a club with a reputation over 0x109a. With the option on,
 * both start at 10 when the manager takes his first club (0x826f20), and both can rise by one, to 200, after a
 * competitive match of his team (0x695240): chance 1 in 3 after a win and 1 in 10 after a draw or defeat.
 *
 * Manage any team (RULE_MANAGE_ANY_TEAM). club_can_be_managed 0x544820 says yes for a club whose division runs and whose
 * nation was chosen as a foreground league (nation +0x11c bit 2, 0x5448a4). The other tests hold for a background league
 * (bit 1) too. With the option on, the Apply for Job (0x482cac) and Take Control (0x482a6a) buttons and the Job
 * Information list (0x6b0fff) leave out that last test. A club whose division runs may have a nation that was not
 * loaded (no bit). It opens too. Its nation never gets bit 2 (0x69f513), so 0x544820 also says yes for such a club at
 * every call while a human manages it (the board, the sack), and at fix_missing_jobs (0x69d09b), which opens the
 * vacancy that the original leaves out when the manager has gone (0x69ec44). Job Information lists clubs of loaded
 * nations only.
 * appoint_manager_to_club 0x69ebc0 moves the background nation of a human's new club to the foreground and the nation
 * that he leaves to the background when no other human manages there (0x69f508..0x69f5ac; the demotion at 0x69f573).
 * Background leagues have all their fixtures (0x669180 makes the competitions of each nation with +0x11c not 0), and the
 * match of a human's club is never a quick one (0x6b66a0, 0x6b66fc..0x6b6797, before the league tests). 0x6b66a0 keeps
 * the continents of the foreground nations at 0xb67a58, filled once when 0xa15704 is 1 (written at 0x81cff2 only). The
 * wrap of 0x69ebc0 sets 0xa15704 after a human's appointment, so that the next test adds the new continent. */
#include "win.h"
#include "native.h"
#include "rules.h"
#include "manager_options.h"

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

/* score_staff_for_job 0x69d1b0, (staff, club, viewer, job), ret 0x10. It draws no random number and writes only its
 * stack, so a second run changes nothing else. */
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
 * with a manager after a played match. The goals are fixture +0x43 and +0x44 (home, away), or +0x47 and +0x48 when
 * +0x47 is over -1 (0x695764..0x6957d4). +0x47 of -3 marks a match with no result (0x6b6021). */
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

/* club_can_be_managed 0x544820, cdecl (club), al 0 or 1. The original runs with the nation in the foreground, so its
 * other tests hold, the running division among them. */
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

/* MANAGER_MANAGER::appoint_manager_to_club 0x69ebc0, thiscall (club, staff), ret 8. Its demotion 0x69f573..0x69f592
 * would give the background bit to the nation of the old club (staff +0x39) when that nation was not loaded. */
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
    o_0069ebc0();
    if (nation && !(flags & 3)) g_mem[nation + NATION_FLAGS] = flags;
    if (human_staff && !rt_unwinding) wr32(g_mem, QUICK_REFILL, 1);
}
