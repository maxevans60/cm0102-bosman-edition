/* Key attributes and position colours (0.8.0 slice 20, issues 75 and 108;
 * the research notes). */
#include "win.h"
#include "options.h"
#include "views.h"
#include "position_keys.h"

#include <stdio.h>
#include <string.h>

extern const uint32_t rt_site_profile_name, rt_site_squad_pos_a, rt_site_squad_pos_b;

#define SCREENS 0xb74450u           /* the screen stack: this of 0x7ff010 */
#define NODE_SLOT 0x7ff010u         /* thiscall (slot) */
#define ATTRIBUTE_NAME 0x5428a0u    /* cdecl (attribute 1..31, text, size, 0): the attribute's name */
#define SELECTION 0x8972c0u         /* thiscall on [0xde1d08] (club, staff, team): the slot, al 0xff for none */
#define SELECTION_THIS 0xde1d08u
#define HUMAN_CLUB 0x600c90u        /* cdecl (club, 0, 1): not 0 when the club is the player's own */
#define PLAYER_SLOT 0xb77c7au       /* s16: the player slot that has the turn */
#define PLAYER_MANAGER 0xb74c26u    /* per player slot, 0x300 bytes apart: the manager */
#define LIST_TEXT 0xaebde8u         /* light cyan: the text colour of the squad list's cells */
#define PLAYER_DATA 0x61u           /* staff: the player data */
#define RATINGS 0x0fu               /* player data: the position and side ratings, 11 bytes */
#define SQUAD 0xd7u                 /* club: 50 staff pointers */
#define SCRATCH (0xde1f64u + 1900u) /* the end of the game's text buffer, as columns.c and groups.c use it */
#define NAME_SIZE 100u        /* 0x5428a0 refuses a size below 0x64 (groups.c attribute_cell) */
#define TEXT_COLOUR_ARG 7           /* the label create: (area, column, row, style, colour, flags, font, text colour, text) */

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

static uint32_t node_slot(int n)
{
    uint32_t a[1] = {(uint32_t)n};
    return call_this(NODE_SLOT, SCREENS, 1, a);
}

static void set_text_colour(uint32_t colour) { wr32(g_mem, cpu.esp + 4 + 4 * TEXT_COLOUR_ARG, colour); }

/* The ratings of a staff record's player data, 0 when he has none. */
static int ratings_of(uint32_t staff, uint8_t r[PK_RATINGS])
{
    uint32_t data = staff ? rd32(g_mem, staff + PLAYER_DATA) : 0;
    if (!data) return 0;
    for (int i = 0; i < PK_RATINGS; i++) r[i] = rd8(g_mem, data + RATINGS + (uint32_t)i);
    return 1;
}

/* The game's names of the 31 attributes, read once. */
static char names[ATTRIBUTES + 1][NAME_SIZE];
_Static_assert(NAME_SIZE == 100, "pk_attribute_of takes names of 100 bytes");
static int names_ready;

static void load_names(void)
{
    uint8_t keep[NAME_SIZE];
    memcpy(keep, g_mem + SCRATCH, sizeof keep);
    for (uint32_t k = 1; k <= ATTRIBUTES; k++) {
        uint32_t a[4] = {k, SCRATCH, NAME_SIZE, 0};
        call_cdecl(ATTRIBUTE_NAME, 4, a);
        snprintf(names[k], NAME_SIZE, "%s", win_str(SCRATCH));
    }
    memcpy(g_mem + SCRATCH, keep, sizeof keep);
    names_ready = 1;
}

/* The attribute (1 to 31) whose name is text, or 0. */
static int attribute_of(const char *text)
{
    if (!names_ready) load_names();
    return pk_attribute_of((const char (*)[100])names, text);
}

static void key_attribute_name(void)
{
    uint32_t text = rt_arg(8);
    if (!text || !options_bool(OPT_KEY_ATTRIBUTES)) return;
    uint8_t r[PK_RATINGS];
    if (!ratings_of(node_slot(0), r)) return;
    int role = pk_main_role(r);
    if (role < 0) return;
    int k = attribute_of(win_str(text));
    if (k && pk_is_key(role, k)) set_text_colour(rd16(g_mem, LIST_TEXT));
}

static void squad_position(void)
{
    if (!options_bool(OPT_POSITION_COLOURS)) return;
    uint32_t staff = cpu.edi, club = node_slot(0), team = node_slot(1);
    if (!club || !staff) return;
    int in_squad = 0;
    for (uint32_t i = 0; i < 50 && !in_squad; i++) in_squad = rd32(g_mem, club + SQUAD + 4 * i) == staff;
    uint8_t r[PK_RATINGS];
    if (!in_squad || !ratings_of(staff, r)) return;
    uint32_t own[3] = {club, 0, 1};
    if (!call_cdecl(HUMAN_CLUB, 3, own)) return;
    uint32_t manager = rd32(g_mem, PLAYER_MANAGER + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
    Tactic tactic;
    if (!manager || tactics_list(manager, &tactic, 1) < 1) return;     /* read at each call: no stale tactic */
    uint32_t a[3] = {club, staff, team};
    uint32_t slot = call_this(SELECTION, rd32(g_mem, SELECTION_THIS), 3, a);
    if (slot == 0xffffff00u || (slot & 0xff) > 10) return;      /* not in the eleven, or no tactic found */
    set_text_colour(pk_fit_colour(pk_fit(r, tactic.masks[slot & 0xff], NULL)));
}

/* Called by the label create wrap (columns.c) before the colours, after groups_label_before. */
void position_views_label_before(void)
{
    uint32_t ret = rd32(g_mem, cpu.esp);
    if (ret == rt_site_profile_name) key_attribute_name();
    /* 0x45c00e is the tail that makes the cells of other views too (a form, statistics): the positions text is the
     * one with text_flags 1 (the others push 0xc, 0x45bfd4). */
    else if ((ret == rt_site_squad_pos_a || ret == rt_site_squad_pos_b) && rt_arg(5) == 1) squad_position();
}
