/* The screen sweep (0.6.0 slice 30a, check 4 of docs/research/brief-0.6.0/slice-30a.md). */
#include "win.h"
#include "season_change.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OPEN_COMP 0x0048f4a0u       /* cdecl (record, int, int, keep) */
#define OPEN_HISTORY 0x00498780u    /* cdecl (record, keep) */
#define SCREENS 0x00b74450u         /* the screen stack */
#define SET_SLOT 0x007ff270u        /* thiscall on SCREENS (slot, value, copy) */
#define COMP_OBJECTS 0x00adadfcu    /* the object of each competition record id */
#define COMP_SLOTS 0x00adadf8u
#define RESET 0x0055f7c0u          /* thiscall on a screen manager (1): before a build */
#define DRAW 0x0055f300u           /* thiscall on a screen manager (-1, -1, -1, -1): the screen draw */
#define CHANNEL 0x382au            /* S + this: s16, the channel of the turn */
#define RECORD_SIZE 0x300u         /* S + channel x this: its record */
#define REC_PLAYER 0x7d4u          /* s16: the player; 0 is the local one */
#define REC_NODE 0x7e2u            /* the current node; its first dword is the build function */
#define REC_DISPLAY 0x7fcu         /* the screen manager (Display) of the record */
#define NO_DRAW_FLAG 0x12f53du     /* Display + this: 1 while a build runs */
#define BUILD_TIME 0x12f4fau
#define VIEWS 5                     /* views 1 to 4 and the history screen */
#define MAX_OBJECTS 1024

static int on = -1;
static uint32_t objects[MAX_OBJECTS];
static int count, next_item = -1, pass_season = -1, pushed, built_comp, built_history;
static int waiting;                 /* 1: a competition screen, 2: a history screen, pushed and not built yet */

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t call(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

/* Builds and draws the current screen now, as one pass of ScreenManager. */
void screen_sweep_build_now(void)
{
    int ch = (int16_t)rd16(g_mem, SCREENS + CHANNEL);
    uint32_t rec = SCREENS + RECORD_SIZE * (uint32_t)ch;
    uint32_t disp = rd32(g_mem, rec + REC_DISPLAY), node = rd32(g_mem, rec + REC_NODE);
    if (ch < 0 || ch > 15 || !readable(disp) || !readable(node)) return;
    uint32_t build = rd32(g_mem, node), one[1] = {1};
    if (!readable(build)) return;
    call_this(RESET, disp, 1, one);
    if (rt_unwinding) return;
    wr32(g_mem, disp + NO_DRAW_FLAG, 1);
    call(build, 0, NULL);
    if (rt_unwinding) return;
    wr32(g_mem, disp + NO_DRAW_FLAG, 0);
    wr32(g_mem, disp + BUILD_TIME, 0);
    if ((int16_t)rd16(g_mem, rec + REC_PLAYER) == 0) {
        uint32_t m[4] = {0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffu};
        call_this(DRAW, disp, 4, m);
    }
}

static int sweep_on(void)
{
    if (on < 0) {
        const char *v = getenv("RECOMP_SCREEN_SWEEP");
        on = v && *v == '1';
    }
    return on;
}

/* 1 when the screens of the object can open: its record's slot of [0xadadfc] holds it. */
static int openable(uint32_t obj)
{
    uint32_t rec = readable(obj) ? rd32(g_mem, obj + 4) : 0, table = rd32(g_mem, COMP_OBJECTS);
    if (!readable(rec) || !readable(table)) return 0;
    int32_t id = (int32_t)rd32(g_mem, rec), slots = (int32_t)rd32(g_mem, COMP_SLOTS);
    return id >= 0 && id < slots && rd32(g_mem, table + 4u * (uint32_t)id) == obj;
}

static void start_pass(int season)
{
    uint32_t all[MAX_OBJECTS];
    int n = season_change_comps(all, MAX_OBJECTS);
    count = 0;
    for (int i = 0; i < n; i++)
        if (openable(all[i]) && strcmp(season_change_file(all[i]), "record_utils")) objects[count++] = all[i];
    next_item = 0;
    pass_season = season;
    pushed = built_comp = built_history = 0;
    fprintf(stderr, "recomp: screen sweep: %d/%02d pass of %d competitions (%d objects)\n", season,
            (season + 1) % 100, count, n);
}

void screen_sweep_turn(void)
{
    if (!sweep_on()) return;
    int y = 0, m = 0, d = 0;
    if (!win_game_date(&y, &m, &d)) return;
    int season = m >= 7 ? y : y - 1;
    if (next_item < 0 && (pass_season < 0 || (season != pass_season && m >= 9))) start_pass(season);
    if (next_item < 0) return;
    if (next_item >= count * VIEWS) {
        fprintf(stderr, "recomp: screen sweep: %d/%02d done: %d screens, %d competition screen builds, %d history "
                        "builds\n", pass_season, (pass_season + 1) % 100, pushed, built_comp, built_history);
        next_item = -1;
        return;
    }
    uint32_t obj = objects[next_item / VIEWS];
    int view = next_item % VIEWS + 1;
    next_item++;
    if (!openable(obj)) return;                 /* gone since the pass started */
    uint32_t rec = rd32(g_mem, obj + 4);
    fprintf(stderr, "recomp: screen sweep: %d/%02d on %02d.%02d.%04d: %s (%.51s) view %d\n", pass_season,
            (pass_season + 1) % 100, d, m, y, season_change_file(obj), win_str(rec + 4), view);
    pushed++;
    waiting = view <= 4 ? 1 : 2;
    if (view <= 4) {
        uint32_t a[4] = {rec, 0xfffffffeu, 0xfffffffeu, 0};
        call(OPEN_COMP, 4, a);
        if (rt_unwinding) return;
        if (view > 1) {
            uint32_t s[3] = {1, (uint32_t)view, 0};
            call_this(SET_SLOT, SCREENS, 3, s);
            if (rt_unwinding) return;
        }
    } else {
        uint32_t a[2] = {rec, 0};
        call(OPEN_HISTORY, 2, a);
        if (rt_unwinding) return;
    }
    screen_sweep_build_now();
    const char *dump = view == 5 && !rt_unwinding ? getenv("RECOMP_SCREEN_SWEEP_DUMP") : NULL;
    if (dump && *dump) {
        char path[1024];
        snprintf(path, sizeof path, "%s/history-%d.bmp", dump, (int)rd32(g_mem, rec));
        win_dump_screen(path);
    }
}

/* RECOMP_COMP_MENU_TEST=1. */
static int menu_test_on;
static char menu_items[1024];

void screen_sweep_menu_item(uint32_t text)
{
    size_t n = strlen(menu_items);
    if (menu_test_on && n < sizeof menu_items - 1)
        snprintf(menu_items + n, sizeof menu_items - n, "%s%.51s", n ? "|" : "", win_str(text));
}

void rt_comp_menu_test(void)
{
    static int done;
    if (done || !getenv("RECOMP_COMP_MENU_TEST")) return;
    done = 1;
    uint32_t all[MAX_OBJECTS];
    int n = season_change_comps(all, MAX_OBJECTS);
    menu_test_on = 1;
    for (int i = 0; i < n && !rt_unwinding; i++) {
        if (!openable(all[i]) || !strcmp(season_change_file(all[i]), "record_utils")) continue;
        uint32_t rec = rd32(g_mem, all[i] + 4), a[2] = {rec, 0};
        menu_items[0] = 0;
        call(OPEN_HISTORY, 2, a);
        if (rt_unwinding) break;
        screen_sweep_build_now();
        if (rt_unwinding) break;
        fprintf(stderr, "recomp: comp menu: %.51s [%.51s]: %s\n", win_str(rec + 4), win_str(rec + 0x38), menu_items);
    }
    menu_test_on = 0;
    fprintf(stderr, "recomp: comp menu: done\n");
}

void o_0048fcd0(void);
void o_00498a30(void);

/* The builds of the two screens: counted while the sweep runs, else the original as it is. */
static void built(int kind)
{
    if (!sweep_on() || next_item < 0) return;
    if (kind == 1) built_comp++;
    else built_history++;
    if (waiting == kind) {                      /* the first build of the screen pushed last */
        fprintf(stderr, "recomp: screen sweep: built\n");
        waiting = 0;
    }
}

RT_WRAP(0048fcd0, sweep_comp_build)
{
    built(1);
    o_0048fcd0();
}

RT_WRAP(00498a30, sweep_history_build)
{
    built(2);
    o_00498a30();
}
