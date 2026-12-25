/* The option full_player_search (0.5.0, #57). */
#include "options.h"
#include "win.h"
#include "../rt.h"
#include "../rt_host.h"

#include <stdlib.h>
#include <string.h>

#define LIST_COUNT 0x1f6        /* [search screen + 0x1f6]: the players in the list */
#define LIST_MAX 30000          /* the extra players stop here: room for the later adds */
#define SHOWN_MAX 32767         /* the screen keeps its count in 16 bits (inc word at 0x68d191) */

static uint32_t extras[LIST_MAX];   /* the list rows that hold extra players, in the order they joined */
static uint32_t n_extras;
static int pending;                 /* the player under test joins as an extra player */
static int replaced;                /* the row of the player under test replaces an extra player */
static uint32_t pending_player;     /* the staff record of the player under test */

#define STAFF_BASE 0xae23bcu        /* [ ]: the staff records, 110 bytes each */
#define STAFF_COUNT 0xae2364u       /* [ ]: the count of staff records */
#define STAFF_SIZE 110u
static uint8_t *marks;              /* 1 for each staff record that is an extra player of the list */
static uint32_t marks_cap;
static int searching;               /* 0x7af160 or 0x808690 runs */

static int64_t staff_index(uint32_t staff)
{
    uint32_t base = rd32(g_mem, STAFF_BASE), count = rd32(g_mem, STAFF_COUNT);
    if (staff < base || (staff - base) % STAFF_SIZE) return -1;
    uint32_t i = (staff - base) / STAFF_SIZE;
    return i < count ? (int64_t)i : -1;
}

static void mark(uint32_t staff)
{
    int64_t i = staff_index(staff);
    if (i < 0) return;
    if ((uint32_t)i >= marks_cap) {
        uint32_t cap = rd32(g_mem, STAFF_COUNT);
        uint8_t *m = realloc(marks, cap);
        if (!m) return;
        memset(m + marks_cap, 0, cap - marks_cap);
        marks = m;
        marks_cap = cap;
    }
    marks[i] = 1;
}

static int search_time(void);

/* 1 when the daily update of this staff record waits: the search runs and the player is an extra player. */
int playersearch_holds_update(uint32_t staff)
{
    if (!marks_cap || !search_time()) return 0;
    int64_t i = staff_index(staff);
    return i >= 0 && (uint32_t)i < marks_cap && marks[i];
}

/* 1 when a player that the original rejects joins the list: the option is on and the list has room. */
uint32_t rt_full_player_search(uint32_t screen, uint32_t staff)
{
    if (!options_bool(OPT_FULL_PLAYER_SEARCH)) return 0u;
    if (rd32(g_mem, screen + LIST_COUNT) >= LIST_MAX) return 0u;
    pending = 1;
    pending_player = staff;
    return 1u;
}

/* The builder empties the list (0x7afbb3). */
void rt_full_player_search_reset(void)
{
    n_extras = 0;
    pending = 0;
    replaced = 0;
    if (marks_cap) memset(marks, 0, marks_cap);
}

/* The player under test does not join (0x7afe6b, the end of the loop body). */
void rt_full_player_search_skip(void)
{
    pending = 0;
}

/* The row for the player that joins (0x7afdda reads the count here). */
uint32_t rt_full_player_search_slot(uint32_t screen)
{
    uint32_t count = rd32(g_mem, screen + LIST_COUNT);
    replaced = 0;
    if (pending) {
        pending = 0;
        mark(pending_player);
        if (n_extras < LIST_MAX) extras[n_extras++] = count;
        return count;
    }
    if (n_extras && count >= LIST_MAX && options_bool(OPT_FULL_PLAYER_SEARCH)) {
        replaced = 1;
        return extras[--n_extras];
    }
    return count;
}

/* 1 when the row of the player replaced an extra player: the count stays (0x7afe5e). */
uint32_t rt_full_player_search_replaced(void)
{
    uint32_t r = (uint32_t)replaced;
    replaced = 0;
    return r;
}

/* The players that 0x7af160 adds to the screen list (ebx at 0x7af467). */
uint32_t rt_full_player_search_shown(uint32_t passed)
{
    if (passed > SHOWN_MAX && options_bool(OPT_FULL_PLAYER_SEARCH)) return SHOWN_MAX;
    return passed;
}

void o_007af160(void);
void o_00808690(void);
void finding_search_screen(void);

#define SCREEN_BUILD 0x808690u                  /* the player search screen (its build function) */
#define TOP_NODE (0xb74450u + 0x7d4u + 0x0eu)   /* the top node of the screen stack S; [node] is its build */

/* 1 while the search runs: its build or fill runs, or it is the top screen. */
static int search_time(void)
{
    if (searching) return 1;
    uint32_t node = rd32(g_mem, TOP_NODE);
    return node && rd32(g_mem, node) == SCREEN_BUILD;
}

/* The zone time of the heap (heap.c): the player search, the Bosman Edition Options box (options_screen.c) or the
 * update notice (update_notice.c). */
int win_heap_zone_time(void)
{
    return search_time() || options_screen_zone_time() || update_notice_zone_time() || saved_teams_zone_time() ||
           tactics_pick_zone_time();
}

/* The list fill (thiscall on the search screen): it builds the list and asks each player's status. */
RT_WRAP(007af160, search_fill)
{
    rt_heap_zone = win_heap_zone_time;
    searching++;
    o_007af160();
    searching--;
}

/* The player search screen: its rows ask each shown player's status (0x80e70d). */
RT_WRAP(00808690, search_screen)
{
    rt_heap_zone = win_heap_zone_time;
    searching++;
    o_00808690();
    if (!rt_unwinding) finding_search_screen();
    searching--;
}
