/* The tactics screen's own changes of 0.8.7. Research: docs/research/2026-12-15-squad-tactics-screens.md.
 *
 * Saved teams (issue 67, saved_teams.c): with saved_teams = on, the Tactics menu (its popup area, 0x55fba0 at 0x89a244)
 * gets Save team... and a Load item for each saved team of the screen's club and team.
 *
 * Pick on the tactics screen (issue 66, option tactics_pick):
 * - A click on a row's number box (the position cell, id 0x19, data the row; rows 0 to 10 only, 0x89ced1) or on a shirt
 *   on the pitch (id 0x1d; outside a match its data is the formation slot, which is the slot of the eleven, 0x8aa9d0)
 *   opens the Pick Player box for that place. The Tactics menu gets Pick players..., which opens the box at place 1;
 *   its < and > reach every place, the substitutes and empty places too. A click on a name still opens the profile:
 *   the game takes that link before the screen's input (0x7643d0 at 0x764b2a).
 * - The box lists the squad with each player's positions, condition and rating for the place (picker_squad: the
 *   Best XI rating, the attributes that your manager sees), best first, and the place he holds now. < and > go to the
 *   other places. A click on a player puts him in the place; Empty place takes the player out; Cancel changes nothing.
 * - A drag of a name in the list onto another row (its name, number box or instructions button, id 0x16 under the
 *   name) swaps the two players' places. The names can be dragged (flag 0x40, as the squad screen's selection cells
 *   0x45afbd) only with the option on.
 * The original's drag of a position (id 0x19) or a shirt onto the pitch still moves positions in the formation.
 *
 * Every change uses the calls of a hand pick on the squad screen (input 0x4671f0, research section 1): put a player in
 * a place 0x896c60 (club, staff, team, 0) then 0x896a90 (club, slot, staff, team) (0x4684e2, 0x4684f1); a player who
 * holds another place swaps with the place's player, 0x8973e0 (club, slot a, slot b, team) (0x468362); empty a place
 * 0x896e90 (club, slot, team) (0x468311). So the same picks give the same record as on the squad screen. They change
 * the store at once: Cancel of the tactics screen does not undo them, as for a pick through its Penalty Takers item.
 *
 * Only outside a match, on a screen that can change the team: the Tactics_Screen object (screen slot 0) has no match
 * (+4 = 0), shows the live club (+0x10 = -1) and is not read-only (+0xe40 = 0). Same game (Q152): the box takes its
 * game memory from the zone (tactics_pick_zone_time), its texts are in runtime memory. */
#include "win.h"
#include "turkish.h"
#include "options.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const uint32_t rt_site_tactics_menu, rt_site_tactics_name;

#define SCREENS 0xb74450u
#define PUSH 0x7fe600u
#define NODE_SLOT 0x7ff010u
#define TOP_NODE (SCREENS + 0x7d4u + 0x0eu)
#define WIDGET_ID_OF 0x468b40u      /* thiscall on S (s16 widget): the id */
#define WIDGET_DATA_OF 0x468b90u    /* thiscall on S (s16 widget): the data */
#define DROP_TARGET 0x468bd0u       /* thiscall on S (s16 widget): the widget it was dropped on, or -1 */
#define BACKGROUND_OFF 0x41c0d0u
#define COLOUR 0x5e4800u
#define BOX_TEXT 0x803fd0u
#define AREA_CREATE 0x55fba0u
#define WIDGET_CREATE 0x55f990u
#define CELL_BUTTON 0x8040a0u
#define DISPLAYS 0xb74c4cu
#define PLAYER_SLOT 0xb77c7au
#define TEXT_TITLE 0xaebdeau
#define TEXT_LIGHT 0xae3154u
#define YELLOW 0xaebdecu
#define GREY 0xae317eu
#define BUTTON_COLOUR 0xae317eu
#define BUTTON_TEXT 0xae3184u
#define POPUP_COLOUR 0xae31aau
#define ITEM_HIGHLIGHT 0xaebdecu
#define ITEM_TEXT 0xaebdeau

#define STORE 0xde1d08u
#define RECORD_INDEX 0x8982b0u
#define RECORDS 0x601u
#define RECORD_SIZE 0x91u
#define PUT_REMOVE 0x896c60u        /* (club, staff, team, 0): the player out of every slot */
#define PUT_SET 0x896a90u           /* (club, slot, staff, team) */
#define SWAP 0x8973e0u              /* (club, slot a, slot b, team) */
#define EMPTY 0x896e90u             /* (club, slot, team) */
#define PLAYER_DATA 0x61u

#define NAME_ID 0x7d7u              /* the list's names (0x89e1ed); 0x7dc a second name cell */
#define NAME_ID2 0x7dcu
#define SHIRT_ID 0x1du              /* a shirt on the pitch, data = formation slot */
#define PITCH_ID 0x1cu              /* the pitch area (0x89e4ec) */
#define POSITION_ID 0x19u           /* a row's number box, data = the row (0x89ced1), draggable: positions */
#define INSTRUCTIONS_ID 0x16u       /* a row's instructions button, data = the row (0x89cf54), under the name */
#define PICK_KIND 0x7d96u           /* TEAMS_ID data for Pick players... is a separate id */
#define ROW_ID 0x7d97u              /* the box: data = the index of the row */
#define PREV_ID 0x7d98u
#define NEXT_ID 0x7d99u
#define EMPTY_ID 0x7d9au
#define CANCEL_ID 0x7d9bu

#define REBUILD 0xfffffff5u
#define NEW_SCREEN 0xfffffffcu
#define CLOSE 0xfffffff7u
#define SLOTS 20
#define ROWS 20                     /* rows a column of the box */
#define SHOWN (2 * ROWS)

static uint32_t scratch, item_text;
static uint32_t build_addr;
static int busy, menu_area = -1;
static int store_calls;             /* the store calls of a pick run on the game heap, as a hand pick */
static uint32_t box_club, box_team, box_screen;   /* box_screen: the tactics screen under the box */

/* The tactics screen keeps a copy of the penalty order (+0x4a54, 11 slot numbers, taken at open 0x8a7c1e) and its Ok
 * writes it back (0x8a81f3). A swap 0x8973e0 renumbers the order in the record, so the same renumbering goes into
 * the copy, or Ok would undo it. Then Ok gives the order of the same swap on the squad screen. */
#define PENALTY_COPY 0x4a54u

static void swap_in_copy(uint32_t screen, int a, int b)
{
    for (uint32_t k = 0; screen && k < 11; k++) {
        uint8_t v = rd8(g_mem, screen + PENALTY_COPY + k);
        if (v == a) wr8(g_mem, screen + PENALTY_COPY + k, (uint8_t)b);
        else if (v == b) wr8(g_mem, screen + PENALTY_COPY + k, (uint8_t)a);
    }
}
static int box_slot;
static PickRow rows[50];
static int row_count;

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t call(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t display(void)
{
    return rd32(g_mem, DISPLAYS + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
}

static uint32_t node_slot(int n)
{
    uint32_t a[1] = {(uint32_t)n};
    return call_this(NODE_SLOT, SCREENS, 1, a);
}

static uint32_t text(const char *s)
{
    if (!scratch) scratch = win_static_alloc(0x100);
    win_put_str(scratch, s, 0x100);
    return scratch;
}

/* The Tactics_Screen object of the screen being built or clicked, when it can change the team, else 0. */
static uint32_t screen_object(void)
{
    uint32_t t = node_slot(0);
    if (!t || rd32(g_mem, t + 4) || (int32_t)rd32(g_mem, t + 0x10) != -1 || rd8(g_mem, t + 0xe40)) return 0;
    return rd32(g_mem, t) ? t : 0;
}

static int32_t slot_id(uint32_t club, uint32_t team, int slot)
{
    uint32_t store = rd32(g_mem, STORE), a[2] = {club, team};
    int32_t index = store ? (int16_t)call_this(RECORD_INDEX, store, 2, a) : -1;
    if (index < 0) return -1;
    return (int32_t)rd32(g_mem, rd32(g_mem, store + RECORDS) + (uint32_t)index * RECORD_SIZE + 2 + 4 * (uint32_t)slot);
}

/* The slot of a staff record in the selection, or -1. */
static int slot_of(uint32_t club, uint32_t team, uint32_t staff)
{
    if (!staff) return -1;
    for (int s = 0; s < SLOTS; s++)
        if (slot_id(club, team, s) == (int32_t)rd32(g_mem, staff)) return s;
    return -1;
}

/* Puts staff in slot s, as the squad screen's hand pick does (see the head of this file). */
static void put(uint32_t club, uint32_t team, int s, uint32_t staff)
{
    uint32_t store = rd32(g_mem, STORE);
    int from = slot_of(club, team, staff);
    if (from == s) return;
    store_calls++;
    if (from >= 0) {
        uint32_t a[4] = {club, (uint32_t)s, (uint32_t)from, team};
        call_this(SWAP, store, 4, a);
        store_calls--;
        swap_in_copy(box_screen, s, from);
        fprintf(stderr, "recomp: tactics pick: places %d and %d swapped\n", s + 1, from + 1);
        return;
    }
    uint32_t r[4] = {club, staff, team, 0}, a[4] = {club, (uint32_t)s, staff, team};
    call_this(PUT_REMOVE, store, 4, r);
    call_this(PUT_SET, store, 4, a);
    store_calls--;
    fprintf(stderr, "recomp: tactics pick: staff %u in place %d\n", rd32(g_mem, staff), s + 1);
}

/* --- The Tactics menu. --- */

void tactics_pick_area_after(uint32_t site, int area)
{
    if (site == rt_site_tactics_menu) menu_area = area;
}

static void popup_item(uint32_t popup, uint32_t t, uint32_t id, uint32_t data)
{
    uint32_t w[18] = {2, 0, 0, 0, 0, 0, 0, 0x10, rd16(g_mem, POPUP_COLOUR), rd16(g_mem, ITEM_HIGHLIGHT), 1, 1,
                      rd16(g_mem, ITEM_TEXT), t, 0, id, data, popup};
    call_this(WIDGET_CREATE, display(), 18, w);
}

/* After the build of the tactics screen (columns.c): the items of the Tactics menu. */
void tactics_pick_built(void)
{
    int popup = menu_area;
    menu_area = -1;
    if (popup < 0 || (!options_bool(OPT_TACTICS_PICK) && !options_bool(OPT_SAVED_TEAMS))) return;
    uint32_t t = screen_object();
    if (!t) return;
    if (options_bool(OPT_TACTICS_PICK)) {
        if (!item_text) item_text = win_static_alloc(32);
        win_put_str(item_text, "Pick players...", 32);
        popup_item((uint32_t)popup, item_text, PICK_KIND, 0);
    }
    saved_teams_items((uint32_t)popup, rd32(g_mem, t), rd32(g_mem, t + 8));
}

/* The widget create (display.c), before the original: with the option on, the list's names can be dragged. */
void tactics_pick_widget_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_tactics_name || !options_bool(OPT_TACTICS_PICK)) return;
    uint32_t id = rt_arg(15);
    if (id != NAME_ID && id != NAME_ID2) return;
    uint32_t tactics = rd32(g_mem, cpu.esp + 4 + 18 * 4 + 0x1c);     /* as foreign.c */
    if (!tactics || rd32(g_mem, tactics + 4) || (int32_t)rd32(g_mem, tactics + 0x10) != -1 ||
        rd8(g_mem, tactics + 0xe40))
        return;
    wr32(g_mem, cpu.esp + 4, rt_arg(0) | 0x40);
}

/* --- The Pick Player box. --- */

static void box_text(int x1, int y1, int x2, int y2, uint32_t style, uint32_t colour, uint32_t flags, uint32_t font,
                     uint32_t text_colour, const char *s)
{
    uint32_t a[11] = {(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, style, colour, flags, font,
                      text_colour, text(s), 1};
    call_this(BOX_TEXT, SCREENS, 11, a);
}

static int area(int x1, int y1, int x2, int y2, int columns, uint32_t flags, uint32_t colour)
{
    uint32_t a[11] = {(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, (uint32_t)columns, 0, 1, 0, flags,
                      colour, 0xffffffffu};
    return (int16_t)call_this(AREA_CREATE, display(), 11, a);
}

static void button(int a, int column, uint32_t style, uint32_t font, uint32_t text_colour, uint32_t flags,
                   const char *s, uint32_t id, uint32_t data)
{
    uint32_t b[11] = {(uint32_t)a, (uint32_t)column, 0, style, rd16(g_mem, BUTTON_COLOUR), flags, font, text_colour,
                      text(s), id, data};
    call_this(CELL_BUTTON, SCREENS, 11, b);
}

static void place_text(uint32_t club, int slot, char *out, size_t size)
{
    if (slot >= 11) {
        snprintf(out, size, turkish_bench_format(), slot - 10);
        return;
    }
    uint32_t manager = rd32(g_mem, club + 0xcf), m[1] = {manager};
    uint32_t tactic = manager ? call_this(0x5fbd00u, rd32(g_mem, 0xb63c98u), 1, m) : 0;
    uint16_t mask = tactic ? rd16(g_mem, tactic + 0x12d + 2 * (uint32_t)slot) : 0;
    const char *pos = mask & 1 ? "GK" : mask & 2 ? "SW" : mask & 4 ? "D" : mask & 8 ? "DM" : mask & 0x10 ? "M"
                    : mask & 0x20 ? "AM" : mask & 0x40 ? "F" : "";
    const char *side = mask & 1 ? "" : mask & 0x80 ? "L" : mask & 0x800 ? "R" : mask & 0x700 ? "C" : "";
    snprintf(out, size, "%s%s", turkish_position(pos), turkish_position(side));
}

static void staff_name(uint32_t staff, char *out, size_t size)
{
    out[0] = 0;
    uint32_t common = rd32(g_mem, staff + 0xc), first = rd32(g_mem, staff + 4), second = rd32(g_mem, staff + 8);
    if (common && rd8(g_mem, common)) snprintf(out, size, "%s", win_str(common));
    else if (first && second) snprintf(out, size, "%.1s. %s", win_str(first), win_str(second));
    else if (second) snprintf(out, size, "%s", win_str(second));
}

/* The positions text of a player (0x53ee50 into runtime memory, as columns.c). */
static void positions_text(uint32_t staff, char *out, size_t size)
{
    out[0] = 0;
    uint32_t data = rd32(g_mem, staff + PLAYER_DATA);
    if (!data) return;
    text("");
    uint32_t p[4] = {data, scratch, 0x100, 1};
    call(0x53ee50u, 4, p);
    snprintf(out, size, "%s", win_str(scratch));
}

static void box_build(void)
{
    busy++;
    area(0, 0, 0x31f, 0x257, 1, 2, 0);
    uint32_t off[1] = {0};
    call(BACKGROUND_OFF, 1, off);
    uint32_t c[4] = {0, 0x38, 0, 0};
    uint32_t box_colour = call(COLOUR, 4, c) & 0xffff;
    uint32_t white = rd16(g_mem, BUTTON_TEXT), light = rd16(g_mem, TEXT_LIGHT);
    area(100, 30, 789, 569, 1, 0x30, box_colour);
    char title[64], place[16], holder[48];
    snprintf(holder, sizeof holder, "%s", turkish_screen_shown() ? "bo\xa4" : "empty");
    place_text(box_club, box_slot, place, sizeof place);
    int32_t now = slot_id(box_club, box_team, box_slot);
    row_count = picker_squad(box_club, box_team, box_slot, rows, 50);
    for (int i = 0; i < row_count; i++)
        if (now >= 0 && rd32(g_mem, rows[i].staff) == (uint32_t)now) staff_name(rows[i].staff, holder, sizeof holder);
    snprintf(title, sizeof title, "Place %d: %s", box_slot + 1, place);
    int t = area(110, 40, 779, 76, 3, 1, 0);
    button(t, 0, 0x30, 3, white, 0xc, "<", PREV_ID, 0);
    box_text(260, 40, 629, 76, 0x30, rd16(g_mem, TEXT_TITLE), 0xc, 4, white, title);
    int t2 = area(639, 40, 779, 76, 1, 1, 0);
    button(t2, 0, 0x30, 3, white, 0xc, ">", NEXT_ID, 0);
    (void)t;
    char sub[96];
    snprintf(sub, sizeof sub, "Now: %s. Each player: positions, condition, rating here, place now.", holder);
    box_text(110, 80, 779, 100, 1, 0, 0xc, 2, light, sub);
    /* Available players first, each group by rating (picker_squad's order). */
    int order[50], k = 0;
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < row_count; i++)
            if ((rows[i].cannot != 0) == pass) order[k++] = i;
    for (int j = 0; j < k && j < SHOWN; j++) {
        const PickRow *r = &rows[order[j]];
        int x = j < ROWS ? 110 : 450, y = 106 + 21 * (j % ROWS);
        char name[40], pos[32], line[96], held[8] = "";
        staff_name(r->staff, name, sizeof name);
        positions_text(r->staff, pos, sizeof pos);
        int s = slot_of(box_club, box_team, r->staff);
        if (s >= 0) snprintf(held, sizeof held, s < 11 ? "%d" : turkish_bench_format(), s < 11 ? s + 1 : s - 10);
        int shown = pick_shown(r->value);
        char rating[8];
        if (r->value < 0 && r->value != PICK_UNSCORED) snprintf(rating, sizeof rating, "x");
        else if (!shown) snprintf(rating, sizeof rating, "-");
        else snprintf(rating, sizeof rating, "%d", shown);
        const char *cond = r->cannot == 1 ? turkish_word("Inj") : r->cannot == 2 ? turkish_word("Int")
                         : r->cannot == 3 ? turkish_word("Out") : NULL;
        if (cond) snprintf(line, sizeof line, "%s  %s  %s", cond, rating, held);
        else snprintf(line, sizeof line, "%d%%  %s  %s", r->condition, rating, held);
        uint32_t colour = rd16(g_mem, r->cannot ? GREY : s >= 0 ? YELLOW : BUTTON_TEXT);
        int a = area(x, y, x + 140, y + 19, 1, 1, 0);
        button(a, 0, 1, 2, colour, 0x4, name, ROW_ID, (uint32_t)order[j]);
        box_text(x + 144, y, x + 236, y + 19, 1, 0, 0x4, 2, colour, pos);
        box_text(x + 240, y, x + 329, y + 19, 1, 0, 0x4, 2, colour, line);
    }
    int b = area(110, 530, 779, 560, 2, 1, 0);
    button(b, 0, 0x30, 3, white, 0xc, "Empty place", EMPTY_ID, 0);
    button(b, 1, 0x30, 3, white, 0xc, "Cancel", CANCEL_ID, 0);
    busy--;
    rt_ret_cdecl(0);
}

static uint32_t widget_id(int16_t w)
{
    uint32_t a[1] = {(uint32_t)(int32_t)w};
    return (uint16_t)call_this(WIDGET_ID_OF, SCREENS, 1, a);
}

static uint32_t widget_data(int16_t w)
{
    uint32_t a[1] = {(uint32_t)(int32_t)w};
    return call_this(WIDGET_DATA_OF, SCREENS, 1, a);
}

static void box_input(void)
{
    int16_t w = (int16_t)rt_arg(0);
    uint32_t r = 0;
    if (w >= 0) {
        uint32_t id = widget_id(w), data = widget_data(w);
        if (id == CANCEL_ID) r = CLOSE;
        else if (id == PREV_ID || id == NEXT_ID) {
            box_slot = (box_slot + (id == NEXT_ID ? 1 : SLOTS - 1)) % SLOTS;
            r = REBUILD;
        } else if (id == EMPTY_ID) {
            if (slot_id(box_club, box_team, box_slot) >= 0) {
                uint32_t a[3] = {box_club, (uint32_t)box_slot, box_team};
                store_calls++;
                call_this(EMPTY, rd32(g_mem, STORE), 3, a);
                store_calls--;
                fprintf(stderr, "recomp: tactics pick: place %d emptied\n", box_slot + 1);
            }
            r = CLOSE;
        } else if (id == ROW_ID && (int)data < row_count) {
            put(box_club, box_team, box_slot, rows[data].staff);
            r = CLOSE;
        }
    }
    rt_ret_cdecl(r);
}

static int box_open(uint32_t club, uint32_t team, int slot)
{
    box_club = club;
    box_team = team;
    box_slot = slot < 0 || slot >= SLOTS ? 0 : slot;
    uint32_t p[5] = {build_addr = rt_host_fn("tactics_pick_build", box_build),
                     rt_host_fn("tactics_pick_input", box_input), 1, 0, 0};
    rt_heap_zone = win_heap_zone_time;
    busy++;
    uint32_t pushed = call_this(PUSH, SCREENS, 5, p);
    busy--;
    fprintf(stderr, "recomp: tactics pick: box %s for place %d\n", pushed ? "opened" : "not opened", box_slot + 1);
    return pushed != 0;
}

int tactics_pick_zone_time(void)
{
    static int off = -1;
    if (off < 0) {
        const char *v = getenv("RECOMP_BOX_ZONE");
        off = v && !strcmp(v, "0");
    }
    if (off || store_calls) return 0;
    if (busy) return 1;
    if (!build_addr) return 0;
    uint32_t node = rd32(g_mem, TOP_NODE);
    return node && rd32(g_mem, node) == build_addr;
}

/* --- The input of the tactics screen. --- */

void o_0089f710(void);

/* tactics_screen_handle_event, cdecl (s16 widget). The runtime's items and gestures first, then the original's. */
RT_WRAP(0089f710, tactics_input)
{
    int16_t w = (int16_t)rt_arg(0);
    int teams_on = options_bool(OPT_SAVED_TEAMS), pick_on = options_bool(OPT_TACTICS_PICK);
    uint32_t t = w >= 0 && (teams_on || pick_on) ? screen_object() : 0;
    if (!t) {
        o_0089f710();
        return;
    }
    uint32_t club = rd32(g_mem, t), team = rd32(g_mem, t + 8);
    uint32_t id = widget_id(w), data = widget_data(w);
    if (id == TEAMS_ID && teams_on) {
        uint32_t r = saved_teams_clicked(data, club, team, t);
        if (!rt_unwinding) rt_ret_cdecl(r);
        return;
    }
    if (pick_on) {
        uint32_t a[1] = {(uint32_t)(int32_t)w};
        int16_t target = (int16_t)call_this(DROP_TARGET, SCREENS, 1, a);
        uint32_t target_id = target >= 0 ? widget_id(target) : 0;
        if (id == PICK_KIND) {
            uint32_t r = (box_screen = t, box_open(club, team, 0)) ? NEW_SCREEN : 0;
            if (!rt_unwinding) rt_ret_cdecl(r);
            return;
        }
        if (id == POSITION_ID && target == w && data < SLOTS) {     /* a click on a row's number box */
            uint32_t r = (box_screen = t, box_open(club, team, (int)data)) ? NEW_SCREEN : 0;
            if (!rt_unwinding) rt_ret_cdecl(r);
            return;
        }
        if ((id == NAME_ID || id == NAME_ID2) && target >= 0 && target != w) {
            int a1 = slot_of(club, team, data), b1 = -1;
            if (target_id == NAME_ID || target_id == NAME_ID2) b1 = slot_of(club, team, widget_data(target));
            else if ((target_id == POSITION_ID || target_id == INSTRUCTIONS_ID) && widget_data(target) < SLOTS)
                b1 = (int)widget_data(target);
            if (a1 >= 0 && b1 >= 0 && a1 != b1) {
                uint32_t s4[4] = {club, (uint32_t)a1, (uint32_t)b1, team};
                call_this(SWAP, rd32(g_mem, STORE), 4, s4);
                swap_in_copy(t, a1, b1);
                fprintf(stderr, "recomp: tactics pick: places %d and %d swapped by a drag\n", a1 + 1, b1 + 1);
                if (!rt_unwinding) rt_ret_cdecl(REBUILD);
                return;
            }
        }
        /* A shirt clicked: the game reports it dropped on the pitch (id 0x1c) where it was. Not while this computer
         * hosts a network game: the click may be a joiner's, whose mouse the runtime does not see. */
        if (id == SHIRT_ID && (target == w || target_id == PITCH_ID) && data < 11 && win_press_still() &&
            !net_session_hosting()) {
            uint32_t r = (box_screen = t, box_open(club, team, (int)data)) ? NEW_SCREEN : 0;
            if (!rt_unwinding) rt_ret_cdecl(r);
            return;
        }
    }
    o_0089f710();
}
