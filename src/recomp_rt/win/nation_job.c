/* Test switch RECOMP_TEST_NATION_JOB=<nation>: the human manager also manages a
 * national team, so that a long test game runs the original's national team code with a human manager. */
#include "win.h"
#include "season_uefa_days.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAME_DATE 0xae2c90u          /* s16 day of the year (0 is 1 January), s16 year */
#define STAFF_TABLE 0xae23bcu
#define STAFF_COUNT 0xae2364u
#define STAFF_SIZE 0x6eu
#define STAFF_HUMAN 0x5fu
#define STAFF_NATION_TEAM 0x24u      /* the national team the staff manages (0x69ebc0) */
#define CLUB_TABLE 0xae23b4u
#define CLUB_SIZE 0x245u
#define CLUB_TOTAL 0xae235cu
#define NATIONS 0xae2350u
#define CLUB_LONG 0x4u
#define CLUB_NATION 0x53u
#define CLUB_MANAGER 0xcfu
#define NATION_VALUE 0x88u
#define MANAGER_MANAGER 0xb67a44u
#define APPOINT 0x0069ebc0u
#define REMOVE_FROM_CLUB 0x00690890u
#define STAFF_CLUB 0x39u
#define HUMANS 0xb63c98u             /* the human records, 0xa6ef bytes each (holiday_next.c) */
#define HUMAN_RECORD 0xa6efu
#define ON_HOLIDAY 0x9a01u
#define FIXTURES 0xae2a58u
#define FIXTURE_SEARCH 0x5acbe0u
#define LIST_FREE 0x68d040u          /* thiscall on the list: frees its nodes */
#define FIXTURE_HOME 0xcu
#define FIXTURE_AWAY 0x10u
#define FIXTURE_YEAR 0x28u
#define FIXTURE_DAY 0x2au
#define FIXTURE_RESULT 0x43u

static int state = -1;               /* -1 not read, 0 off, 1 to appoint, 2 appointed, 3 checked */
static uint32_t human, team;
static int check_year, check_doy, lost_doy = -1, lost_year;

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static int holds(void)
{
    return rd32(g_mem, human + STAFF_NATION_TEAM) == team && rd32(g_mem, team + CLUB_MANAGER) == human;
}

static const char *long_name(uint32_t club)
{
    static char name[64];
    snprintf(name, sizeof name, "%.50s", (const char *)(g_mem + club + CLUB_LONG));
    return name;
}

static int qualifies(uint32_t club)
{
    uint32_t nation = rd32(g_mem, club + CLUB_NATION);
    return !rd32(g_mem, club + CLUB_MANAGER) && nation && (int32_t)rd32(g_mem, nation + NATION_VALUE) > 150;
}

static uint32_t pick(const char *want)
{
    uint32_t table = rd32(g_mem, CLUB_TABLE);
    int total = (int)rd32(g_mem, CLUB_TOTAL), n = (int)rd32(g_mem, NATIONS);
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < total; i++) {
            uint32_t club = table + (uint32_t)i * CLUB_SIZE;
            int id = (int)rd32(g_mem, club);
            if (id < total - 2 * n || id >= total - n) continue;
            if (pass == 0 && strcmp(long_name(club), want)) continue;
            if (pass == 0 && !qualifies(club)) {
                fprintf(stderr, "recomp: nation job test: %s does not qualify (manager %s, nation value %d)\n", want,
                        rd32(g_mem, club + CLUB_MANAGER) ? "set" : "none",
                        rd32(g_mem, club + CLUB_NATION) ?
                            (int)rd32(g_mem, rd32(g_mem, club + CLUB_NATION) + NATION_VALUE) : 0);
                break;
            }
            if (qualifies(club)) return club;
        }
    return 0;
}

static int is_fifa_day(int year, int doy)
{
    int days[SEASON_FIFA_YEAR_MAX], n = season_fifa_year_days(year, days, SEASON_FIFA_YEAR_MAX);
    for (int i = 0; i < n; i++)
        if (days[i] == doy) return 1;
    return 0;
}

/* The first fixture of the team from day to end_day of year (played or not, as want_played), through the fixture
 * search 0x5acbe0. */
static int first_fixture(int year, int day, int end_day, int want_played, int *out_day, uint32_t *out_other)
{
    uint32_t id = rd32(g_mem, team), list = rt_alloc_zero(16), store = rd32(g_mem, FIXTURES);
    uint32_t args[9] = {(uint32_t)day, (uint32_t)year, (uint32_t)end_day, (uint32_t)year, id, list, 0xffffffffu,
                        0xfffffffeu, 0xffffffffu};
    call_this(FIXTURE_SEARCH, store, 9, args);
    int found = 0;
    for (uint32_t node = rd32(g_mem, list + 2), n = 0; node && n < 1000 && !found; node = rd32(g_mem, node + 6), n++) {
        uint32_t f = rd32(g_mem, node);
        if (!f || ((int8_t)g_mem[f + FIXTURE_RESULT] != -1) != want_played) continue;
        found = 1;
        *out_day = (int16_t)rd16(g_mem, f + FIXTURE_DAY);
        uint32_t home = rd32(g_mem, f + FIXTURE_HOME);
        *out_other = rd32(g_mem, CLUB_TABLE) + (home == id ? rd32(g_mem, f + FIXTURE_AWAY) : home) * CLUB_SIZE;
    }
    call_this(LIST_FREE, list, 0, NULL);
    rt_free(list);
    return found;
}

void nation_job_turn(void)
{
    if (state < 0) {
        const char *v = getenv("RECOMP_TEST_NATION_JOB");
        state = v && *v ? 1 : 0;
    }
    if (!state || state == 3) return;
    int doy = (int16_t)rd16(g_mem, GAME_DATE), year = (int16_t)rd16(g_mem, GAME_DATE + 2);
    if (state == 1) {
        uint32_t staff_table = rd32(g_mem, STAFF_TABLE);
        int count = (int)rd32(g_mem, STAFF_COUNT), slot = -1;
        for (int i = count - 16; i < count && !human; i++)
            if (i >= 0 && g_mem[staff_table + (uint32_t)i * STAFF_SIZE + STAFF_HUMAN]) {
                human = staff_table + (uint32_t)i * STAFF_SIZE;
                slot = i - count + 16;
            }
        if (!human) {
            state = 3;
            fprintf(stderr, "recomp: nation job test: no human manager\n");
            return;
        }
        uint32_t record = rd32(g_mem, rd32(g_mem, HUMANS)) + (uint32_t)slot * HUMAN_RECORD;
        const char *now_switch = getenv("RECOMP_TEST_NATION_JOB_NOW");
        if (!(now_switch && *now_switch) && !rd32(g_mem, record + ON_HOLIDAY)) {
            human = 0;                                      /* not on holiday yet: look again at the next turn */
            return;
        }
        state = 3;
        uint32_t held = rd32(g_mem, human + STAFF_NATION_TEAM);
        if (held) {
            fprintf(stderr, "recomp: nation job test: the human manages %s already\n", long_name(held));
            return;
        }
        team = pick(getenv("RECOMP_TEST_NATION_JOB"));
        if (!team) {
            fprintf(stderr, "recomp: nation job test: no national team without a manager and a value over 150\n");
            return;
        }
        uint32_t args[2] = {team, human};
        Cpu saved = cpu;
        cpu.ecx = rd32(g_mem, MANAGER_MANAGER);
        rt_callback(APPOINT, 2, args);
        cpu = saved;
        int now = holds();
        fprintf(stderr, "recomp: nation job test: the human manages %s from day %d of %d (%s)\n", long_name(team),
                doy + 1, year, now ? "appointed" : "the call did not appoint him");
        if (!now) return;
        const char *only = getenv("RECOMP_TEST_NATION_JOB_ONLY");
        uint32_t club = rd32(g_mem, human + STAFF_CLUB);
        if (only && *only && club) {
            uint32_t leave[2] = {human, club};
            call_this(REMOVE_FROM_CLUB, rd32(g_mem, MANAGER_MANAGER), 2, leave);
            fprintf(stderr, "recomp: nation job test: the human left his club (club job %s)\n",
                    rd32(g_mem, human + STAFF_CLUB) ? "still set" : "empty");
        }
        int last = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0 ? 365 : 364;
        uint32_t other;
        if (doy >= last || !first_fixture(year, doy + 1, last, 0, &check_doy, &other)) {
            fprintf(stderr, "recomp: nation job test: %s has no match after day %d of %d in that year\n",
                    long_name(team), doy + 1, year);
            return;
        }
        check_year = year;
        char against[64];
        snprintf(against, sizeof against, "%s", long_name(other));
        fprintf(stderr, "recomp: nation job test: the next match of %s is on day %d of %d against %s (%s)\n",
                long_name(team), check_doy + 1, year, against,
                is_fifa_day(year, check_doy) ? "a FIFA day" : "not a FIFA day");
        state = 2;
        return;
    }
    if (year < check_year || (year == check_year && doy <= check_doy)) {
        if (lost_doy < 0 && !holds()) {
            lost_doy = doy;
            lost_year = year;
        }
        return;
    }
    state = 3;
    int still = holds() && lost_doy < 0;
    fprintf(stderr, "recomp: nation job test: on day %d of %d (after the match of day %d) the human %s %s\n",
            doy + 1, year, check_doy + 1, still ? "still manages" : "no longer manages", long_name(team));
    if (lost_doy >= 0)
        fprintf(stderr, "recomp: nation job test: the human did not manage %s at the turn of day %d of %d\n",
                long_name(team), lost_doy + 1, lost_year);
    int day;
    uint32_t other;
    if (first_fixture(check_year, check_doy, check_doy, 1, &day, &other)) {
        char against[64];
        snprintf(against, sizeof against, "%s", long_name(other));
        fprintf(stderr, "recomp: nation job test: %s played the match of day %d of %d against %s\n", long_name(team),
                day + 1, check_year, against);
    } else {
        fprintf(stderr, "recomp: nation job test: %s did not play the match of day %d of %d\n", long_name(team),
                check_doy + 1, check_year);
    }
}
