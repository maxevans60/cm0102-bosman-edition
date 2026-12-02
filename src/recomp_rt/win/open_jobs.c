/* All open jobs in one list (0.8.0 slice 30, issue 219; docs/research/2026-12-02-screen-extras-0.8.0.md).
 *
 * The Job Information screen (open 0x6b0a10, build 0x6b0b10, input 0x6b1790, leave 0x6b1980) lists the clubs of
 * one nation, or the national teams, with a View list of nations. Its slots: 0 the nation (-1 International), 1 the
 * rows (10 bytes: club, manager, s16 job security), 2 their count, 3 the page, 7 find the own club. The build makes
 * the rows only when slot 1 is 0. A row with no manager shows "Available".
 *
 * The View list gets "All open jobs" and, in a nation, "Open jobs in <nation>" (or "All jobs in <nation>"
 * again). The runtime keeps the choice in slot 8, which the original does not use on this screen: 0 the original's
 * list, 1 the open jobs of every nation and of the national teams, 2 those of the nation in slot 0. For 1 and 2 it
 * makes the rows before the build, with the original's own tests of a club (0x6b0fff..0x6b10b9), in a block of
 * the same allocator, so that the leave function frees it. Display only: the clubs are read. */
#include "win.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const uint32_t rt_site_jobs_international, rt_site_jobs_heading;

#define SCREENS 0xb74450u
#define SET_SLOT 0x7ff270u          /* thiscall on SCREENS (slot, value, copy) */
#define NODE_SLOT 0x7ff010u         /* thiscall on SCREENS (slot) */
#define BUILD 0x6b0b10u
#define LEAVE 0x6b1980u             /* cdecl (): frees the rows, page 1 */
#define REALLOC 0x945667u           /* cdecl (block, size) */
#define MANAGEABLE 0x544820u        /* cdecl (club): al */
#define NATIONAL 0x53b900u          /* cdecl (club) */
#define UNDER_21 0x5409b0u          /* cdecl (club), as 0x6b107a asks it */
#define LINKED_B 0x540a50u          /* cdecl (club, out is senior, 1) */
#define WIDGET_CREATE 0x55f990u
#define TEXT_LINES 0x5ed070u        /* cdecl, 11 args: the text of an empty list (0x6b174e) */
#define FONT_HEIGHT 0x5e5cd0u       /* cdecl (font) */
#define TOP_NODE 0xb74c32u          /* per player slot: the node of the top screen; +0 its build function */
#define DISPLAYS 0xb74c4cu
#define PLAYER_SLOT 0xb77c7au
#define WIDGET_ID 0xba966u
#define WIDGET_DATA 0xba9a6u
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define NATIONS 0xae23a8u
#define NATION_SIZE 0x122u
#define RUNNING 0xadadfcu           /* pointer: per competition, not 0 when it runs in the game */
#define TEXT 0xde1f64u
#define SCRATCH (TEXT + 1960u)      /* the out value of 0x540a50 */
#define POPUP_COLOUR 0xae31aau
#define ITEM_HIGHLIGHT 0xaebdecu
#define ITEM_TEXT 0xaebdeau
#define PALE 0xae3184u

#define MODE_SLOT 8u
#define JOBS_ID 0x7d68u             /* data: the mode. An id that the original does not use. */
#define REBUILD 0xfffffff5u
#define ROW 10u

void o_006b0a10(void);
void o_006b0b10(void);
void o_006b1790(void);

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t call_cdecl(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t get_slot(uint32_t n) { return call_this(NODE_SLOT, SCREENS, 1, &n); }

static void set_slot(uint32_t n, uint32_t v)
{
    uint32_t a[3] = {n, v, 0};
    call_this(SET_SLOT, SCREENS, 3, a);
}

static uint32_t player_slot(void) { return (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u; }

static const char *nation_name(uint32_t index) { return win_str(rd32(g_mem, NATIONS) + index * NATION_SIZE + 0x38u); }

static uint32_t test(uint32_t fn, uint32_t club) { return call_cdecl(fn, 1, &club); }

/* 1 for a club with an open job that the original would list in a nation (or, with no manager, under
 * International). nation: the only nation, or -1 for all. */
static int open_job(uint32_t club, uint32_t nation)
{
    if (rd32(g_mem, club + 0xcf) || !(test(MANAGEABLE, club) & 0xff)) return 0;
    uint32_t n = rd32(g_mem, club + 0x53);
    if (!n || !rd32(g_mem, n + 0x71)) return 0;
    if (test(NATIONAL, club)) {
        if (nation != 0xffffffffu) return 0;
        if ((int32_t)rd32(g_mem, n + 0x88) < (test(UNDER_21, club) ? 1000 : 100)) return 0;
    } else {
        uint32_t division = rd32(g_mem, club + 0x57);
        if (!division || !rd32(g_mem, rd32(g_mem, RUNNING) + 4 * rd32(g_mem, division))) return 0;
        if (nation != 0xffffffffu && rd32(g_mem, n) != nation) return 0;
    }
    uint32_t old = rd32(g_mem, SCRATCH), a[3] = {club, SCRATCH, 1};
    uint32_t linked = call_cdecl(LINKED_B, 3, a), senior = rd32(g_mem, SCRATCH);
    wr32(g_mem, SCRATCH, old);
    return !linked || senior;
}

/* By nation, then by the club's name, then by the club. */
static int by_nation(const void *pa, const void *pb)
{
    uint32_t a = *(const uint32_t *)pa, b = *(const uint32_t *)pb;
    int c = strcmp(win_str(rd32(g_mem, a + 0x53) + 0x38u), win_str(rd32(g_mem, b + 0x53) + 0x38u));
    if (!c) c = strcmp(win_str(a + 0x38u), win_str(b + 0x38u));
    return c ? c : a < b ? -1 : a > b;
}

static int make_rows(uint32_t nation)
{
    int count = (int32_t)rd32(g_mem, CLUB_COUNT), n = 0;
    uint32_t *list = malloc(sizeof *list * (size_t)(count > 0 ? count : 1));
    if (!list) return -1;
    for (int i = 0; i < count; i++) {
        uint32_t club = rd32(g_mem, CLUBS) + (uint32_t)i * CLUB_SIZE;
        if (open_job(club, nation)) list[n++] = club;
    }
    qsort(list, (size_t)n, sizeof *list, by_nation);
    /* Steps of 50 rows, as the original; an empty list has a block too, so that the build makes no list. */
    uint32_t a[2] = {0, ((uint32_t)n / 50u + 1u) * 50u * ROW};
    uint32_t block = call_cdecl(REALLOC, 2, a);
    if (block) {
        for (int i = 0; i < n; i++) {
            wr32(g_mem, block + (uint32_t)i * ROW, list[i]);
            wr32(g_mem, block + (uint32_t)i * ROW + 4, 0);
            wr16(g_mem, block + (uint32_t)i * ROW + 8, 0);
        }
        set_slot(1, block);
        set_slot(2, (uint32_t)n);
    }
    free(list);
    return block ? n : -1;
}

static int building;                /* the mode of the list that the build draws */

RT_WRAP(006b0a10, jobs_open)
{
    o_006b0a10();
    if (rt_unwinding) return;
    uint32_t top = rd32(g_mem, TOP_NODE + player_slot());
    if (top && rd32(g_mem, top) == BUILD) set_slot(MODE_SLOT, 0);
}

RT_WRAP(006b0b10, jobs_build)
{
    building = (int)get_slot(MODE_SLOT);
    if (building == 2 && get_slot(0) == 0xffffffffu) building = 0;
    int n = -1;
    if (building) n = get_slot(1) ? (int)get_slot(2) : make_rows(building == 1 ? 0xffffffffu : get_slot(0));
    if (n < 0) building = 0;
    o_006b0b10();
    building = 0;
    if (n != 0 || rt_unwinding) return;
    uint32_t three = 3, h = call_cdecl(FONT_HEIGHT, 1, &three);
    win_put_str(TEXT, "There are no open jobs.", 200);
    uint32_t a[11] = {0x6e, 0xaa, 0x30c, 0x217, 2, 0, h ? 0x15du / h : 20u, 3, rd16(g_mem, PALE), TEXT, 0};
    call_cdecl(TEXT_LINES, 11, a);
}

/* The sub-heading wrap (database.c), before: the heading of the list, in the text buffer (arg 0). */
void open_jobs_heading(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_jobs_heading || !building) return;
    char t[128];
    if (building == 1) snprintf(t, sizeof t, "All open jobs");
    else snprintf(t, sizeof t, "Open jobs in %.80s", nation_name(get_slot(0)));
    win_put_str(rt_arg(0), t, 200);
}

static void item(const char *text, uint32_t mode, uint32_t popup)
{
    win_put_str(TEXT, text, 200);
    /* The list that shows now has no id and the flag 0x2000, as the original's item of the nation. */
    int current = building && (uint32_t)building == mode;
    uint32_t w[18] = {current ? 0x2002u : 2u, 0, 0, 0, 0, 0, 0, 0x10, rd16(g_mem, POPUP_COLOUR), rd16(g_mem, ITEM_HIGHLIGHT),
                      1, 1, rd16(g_mem, ITEM_TEXT), TEXT, 0, current ? 0u : JOBS_ID, mode, popup};
    call_this(WIDGET_CREATE, rd32(g_mem, DISPLAYS + player_slot()), 18, w);
}

/* The widget create wrap (display.c): before and after the International item (0x6b0d70). */
static uint32_t popup;

int open_jobs_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_jobs_international) return 0;
    popup = rt_arg(17);
    if (building == 1) {            /* slot 0 is -1: make the item a choice again */
        wr32(g_mem, cpu.esp + 4, 2);
        wr32(g_mem, cpu.esp + 4 + 4 * 15, 1);
        wr32(g_mem, cpu.esp + 4 + 4 * 16, 0xffffffffu);
    }
    return 1;
}

void open_jobs_after(void)
{
    if (rt_unwinding) return;
    uint32_t p = popup, nation = get_slot(0);
    char t[128];
    item("All open jobs", 1, p);
    if (nation == 0xffffffffu) return;
    snprintf(t, sizeof t, building == 2 ? "All jobs in %.80s" : "Open jobs in %.80s", nation_name(nation));
    item(t, building == 2 ? 0 : 2, p);
}

/* The input, cdecl (s16 widget). */
RT_WRAP(006b1790, jobs_input)
{
    int16_t w = (int16_t)rt_arg(0);
    if (w >= 0) {
        uint32_t at = rd32(g_mem, DISPLAYS + player_slot()) + (uint32_t)w * 0x18cu;
        uint32_t id = rd32(g_mem, at + WIDGET_ID) & 0xffffu;
        if (id == JOBS_ID) {
            uint32_t mode = rd32(g_mem, at + WIDGET_DATA);
            call_cdecl(LEAVE, 0, NULL);
            if (mode == 1) set_slot(0, 0xffffffffu);
            set_slot(3, 1);
            set_slot(5, 0);
            set_slot(MODE_SLOT, mode);
            rt_ret_cdecl(REBUILD);
            return;
        }
        if (id == 1) set_slot(MODE_SLOT, 0);
    }
    o_006b1790();
}
