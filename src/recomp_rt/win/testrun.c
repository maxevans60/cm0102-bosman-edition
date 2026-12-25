/* Test runs: a save at a fixed game date, for the same-save check (tests/smoke/smoke_run.py --same-save). */
#include "league_table_check.h"
#include "win.h"
#include "state_dump.h"
#include "season.h"
#include "season_dates.h"
#include "season_history.h"
#include "season_rules.h"

void history_trim_screen_check(void);

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GAME_DATE 0xae2c90u        /* s16 day of the year, s16 year */
#define GAME_OPTIONS 0xae3138u     /* pointer to the game options; +0xf is the save folder */
#define SAVE_GAME 0x0082e430u      /* cdecl (path, flags). */

static int save_after = -2;        /* -2: not read yet, -1: off */
static int first_day = -1;

static int game_day(void)
{
    int day = (int16_t)rd16(g_mem, GAME_DATE), year = (int16_t)rd16(g_mem, GAME_DATE + 2);
    return year * 366 + day;       /* only differences of a few months are used */
}

/* A save at the first human turn `days` game days from today (RECOMP_SAVE_AFTER_SPLIT, season_split.c): the same save
 * and end as RECOMP_SAVE_AFTER_DAYS. Test runs only. */
void testrun_save_in(int days)
{
    save_after = days;
    first_day = game_day();
}

void o_005cde40(void);
void progress_log_end(void);
void fork_turn(void);              /* RECOMP_FORK, RECOMP_RESEED (fork.c) */

/* RECOMP_SCREEN_LOG: a line with the game date at a human turn 7 or more game days after the last such line. */
static void date_log_turn(void)
{
    static int on = -1, last = -1000000;
    if (on < 0) on = getenv("RECOMP_SCREEN_LOG") != NULL;
    int today = game_day();
    if (!on || today - last < 7) return;
    last = today;
    fprintf(stderr, "recomp: game date %d/%d at a human turn\n", (int16_t)rd16(g_mem, GAME_DATE),
            (int16_t)rd16(g_mem, GAME_DATE + 2));
}

/* The human turn, cdecl (short *last date): 1 while the turn goes on. */
RT_WRAP(005cde40, human_turn)
{
    progress_log_end();            /* RECOMP_PROGRESS_LOG (display.c): the time of the last progress text */
    date_log_turn();
    checks_turn();                 /* RECOMP_CHECKS (checks.c, track H4): read only */
    holiday_next_turn();
    net_session_turn();
    season_log_turn();
    league_table_check_turn();     /* 0.8.10: only reads (league_table_check.c) */
    season_dates_log_turn();
    season_history_log_turn();
    state_dump_turn();             /* RECOMP_STATE_DUMP (state_dump.c): before the report, which may end the run */
    season_report_turn();
    screen_sweep_turn();           /* RECOMP_SCREEN_SWEEP (screen_sweep.c, slice 30a) */
    monkey_turn();                 /* RECOMP_MONKEY (monkey.c, speed track H5) */
    nation_job_turn();             /* RECOMP_TEST_NATION_JOB */
    squad_numbers_test_turn();     /* RECOMP_TEST_SQUAD_NUMBERS (squad_numbers.c, issue 140) */
    release_test_turn();           /* RECOMP_TEST_RELEASE (original_faults.c, issue 132) */
    finding_group_test_turn();     /* RECOMP_TEST_SHORTLIST_GROUP (finding.c, issue 195) */
    if (picker_check_turn()) {     /* RECOMP_PICK_CHECK: the dump is written */
        if (rt_on_fatal) rt_on_fatal();
        SDL_Quit();
        exit(0);
    }
    fork_turn();                   /* before the save, so a child saves its own game */
    if (save_after == -2) {
        const char *v = getenv("RECOMP_SAVE_AFTER_DAYS");
        save_after = v && *v ? atoi(v) : -1;
    }
    if (save_after >= 0) {
        int today = game_day();
        if (first_day < 0) first_day = today;
        if (today - first_day >= save_after) {
            char path[512];
            uint32_t options = rd32(g_mem, GAME_OPTIONS);
            snprintf(path, sizeof path, "%ssamesave.sav", (const char *)(g_mem + options + 0xf));
            uint32_t args[2] = {rt_alloc_str(path), 0x16};
            uint32_t r = rt_callback(SAVE_GAME, 2, args);
            fprintf(stderr, "recomp: saved %s after %d game days (result %u)\n", path, today - first_day, r);
            history_trim_screen_check();    /* RECOMP_TEST_CLUB_HISTORY=1 only (history_trim.c) */
            if (rt_on_fatal) rt_on_fatal();
            SDL_Quit();
            exit(0);
        }
    }
    o_005cde40();
    monkey_turn_end();             /* RECOMP_MONKEY (monkey.c): off holiday until the next turn */
}

void o_00932e10(void);
extern const uint32_t rt_site_index_pad;

/* The write of a part of a save, cdecl (data, size, count, file). */
RT_WRAP(00932e10, save_write)
{
    if (save_after >= 0 && rd32(g_mem, cpu.esp) == rt_site_index_pad && rt_arg(1) == 0x1cc)
        memset(g_mem + rt_arg(0), 0, 0x1cc);
    o_00932e10();
}

void o_009326e0(void);

/* The open of a part of a save, cdecl (folder, name, write, ...): the save object. */
RT_WRAP(009326e0, save_open)
{
    uint32_t write = rt_arg(2);
    o_009326e0();
    if (rt_unwinding || save_after < 0 || write != 1 || !cpu.eax) return;
    uint32_t count = rd32(g_mem, cpu.eax + 0x21), table = cpu.eax + 0x25;
    for (uint32_t row = 0; row < 1000; row++) {
        uint32_t r = table + row * 0x10c;
        if (row < count) {
            size_t name = strnlen(win_str(r + 8), 0x100);   /* the bytes after the name */
            memset(g_mem + r + 8 + name, 0, 0x100 - name);
            wr32(g_mem, r + 0x108, 0);
        } else {
            memset(g_mem + r, 0, 0x10c);
        }
    }
}

void o_00591f80(void);

/* build_save_game_summary 0x591f80, cdecl. */
RT_WRAP(00591f80, save_summary)
{
    if (save_after >= 0) memset(g_mem + rt_arg(0), 0, 0xf74);
    o_00591f80();
}
