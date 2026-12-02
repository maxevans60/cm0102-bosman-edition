/* Key attributes and position colours (0.8.0 slice 20, issues 75 and 108; docs/research/2026-12-02-assistant-positions-0.8.0.md).
 * Display only: the runtime changes the text colour argument of a label and nothing else.
 *
 * Key attributes (option key_attributes, issue 108): the profile build 0x87a510 makes the name of each attribute
 * with the label create 0x804100 at 0x87aa09 (site profile_name, text "  <name>"). When the name is one of the
 * key attributes of the player's main position (position_keys.h: the same lists as the Assistant's pick and the
 * Best XI cards, Q138 to Q140), the name gets the game's light cyan [0xaebde8] in place of the pale grey. The
 * profile screen is the screen node whose slot 0 is the staff record (0x87a510 reads it with 0x7ff010(0)). The
 * main position is the position rating that is highest (pk_main_role). The names come from the game's own
 * 0x5428a0, so the language of the game does not matter. A hidden attribute is not shown any more than before:
 * the name was always shown, only its colour changes.
 *
 * Position colours (option position_colours, issue 75): the squad list 0x456900 makes the positions text of a
 * row with the label create at 0x45c00e (site squad_pos_a, the Position view) and at 0x45c3ed (site
 * squad_pos_b, the Positions column). For a player of the first eleven of the player's own club, selected in
 * the original's selection (0x8972c0, as the list's own Pos column asks it at 0x45af13), the text gets the
 * colour of his fit for the slot he plays (position_keys.h pk_fit_colour): green 15 or more, amber 10 to 14,
 * red below 10. A player who is not in the eleven, and every other club's squad, keeps the original colour. The
 * slot's mask is the mask of the manager's active tactic, as the picker reads it (tactics_list). The staff
 * record is the caller's edi at both calls (0x45bfd8 and 0x45c398 read the player data through it). */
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
#define NAME_SIZE 64u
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

/* The attribute (1 to 31) whose name is text, with its leading spaces dropped, or 0. */
static int attribute_of(const char *text)
{
    while (*text == ' ') text++;
    if (!*text) return 0;
    if (!names_ready) load_names();
    for (int k = 1; k <= ATTRIBUTES; k++)
        if (!strcmp(names[k], text)) return k;
    return 0;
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

/* The active tactic of the manager who has the turn, read once for each list build (row 0 starts a build). */
static struct { uint32_t club, team, manager; Tactic tactic; int valid; } cache;

static int tactic_of(uint32_t club, uint32_t team, uint32_t manager, int row)
{
    if (row <= 0 || !cache.valid || cache.club != club || cache.team != team || cache.manager != manager) {
        cache.valid = tactics_list(manager, &cache.tactic, 1) >= 1;
        cache.club = club, cache.team = team, cache.manager = manager;
    }
    return cache.valid;
}

static void squad_position(int row)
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
    if (!manager || !tactic_of(club, team, manager, row)) return;
    uint32_t a[3] = {club, staff, team};
    uint32_t slot = call_this(SELECTION, rd32(g_mem, SELECTION_THIS), 3, a);
    if (slot == 0xffffff00u || (slot & 0xff) > 10) return;      /* not in the eleven, or no tactic found */
    set_text_colour(pk_fit_colour(pk_fit(r, cache.tactic.masks[slot & 0xff], NULL)));
}

/* Called by the label create wrap (columns.c) before the colours, after groups_label_before. */
void position_views_label_before(void)
{
    uint32_t ret = rd32(g_mem, cpu.esp);
    if (ret == rt_site_profile_name) key_attribute_name();
    else if (ret == rt_site_squad_pos_a || ret == rt_site_squad_pos_b) squad_position((int32_t)rt_arg(2));
}
