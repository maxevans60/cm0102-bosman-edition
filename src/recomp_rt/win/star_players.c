/* Star players (0.8.0 slice 15, issue 123; docs/research/2026-12-02-colours-stars-0.8.0.md). */
#include "win.h"
#include "draw.h"
#include "options.h"
#include "views.h"
#include "star_rank.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const uint32_t rt_site_squad_name;

#define SCREENS 0xb74450u           /* the screen stack: this of 0x7ff010 */
#define NODE_SLOT 0x7ff010u         /* thiscall (slot) */
#define DISPLAYS 0xb74c4cu          /* the Display of a player slot, 0x300 bytes apart */
#define PLAYER_SLOT 0xb77c7au       /* s16: the player slot that has the turn */
#define PLAYER_MANAGER 0xb74c26u    /* per player slot, 0x300 bytes apart: the manager */
#define WIDGETS 0xba95eu            /* Display + this: widget 0; 0x18c bytes each */
#define WIDGET_SIZE 0x18cu
#define WIDGET_ID 8u                /* in a widget: s16 id */
#define WIDGET_DATA 0x48u           /* in a widget: the data (assistant.c: id + 0x40) */
#define NO_DRAW 0xaebe0cu           /* not 0: the draw functions of the original draw nothing */
#define DRAW_SURFACE 0xaebde4u      /* the surface that the draw functions of the original draw on */
#define YELLOW 0xaebdecu            /* u16: the yellow of the original's texts */
#define CLUBS 0xae23b4u             /* pointer to the club records */
#define CLUB_SIZE 0x245u
#define IS_HUMAN_CLUB 0x600a50u     /* cdecl (club, ignore holiday, quick, manager, any): no writes */
#define NAME_COLOUR 0xae3184u       /* u16: the grey of a name */
#define WHITE 0xae31a2u             /* u16: the white of the original's best three names */
#define PROFILE_ID 0x7d7u           /* a name button: a staff profile (foreign.c) */
#define PROFILE_ID_2 0x7dcu
#define SQUAD_BUILD 0x454900u       /* the build of the club screen node (pushed at 0x453e2c, 0x454444): [top node] */
#define SQUAD_TAB 1                 /* node slot 4: tab 1 is the squad list (assistant.c) */
#define TOP_NODE (SCREENS + 0x7d4u + 0x0eu)

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t node_slot(int n)
{
    uint32_t a[1] = {(uint32_t)n};
    return call_this(NODE_SLOT, SCREENS, 1, a);
}

static uint32_t player_slot_offset(void) { return (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u; }

/* The club at address a, or 0 when a is not a club record. */
static uint32_t club_at(uint32_t a)
{
    uint32_t base = rd32(g_mem, CLUBS);
    if (!base || a < base || (a - base) % CLUB_SIZE) return 0;
    return rd32(g_mem, a) == (a - base) / CLUB_SIZE ? a : 0;
}

static struct {
    uint32_t club;
    uint32_t star[STAR_COUNT];
    int valid;
} cache;

static StarMarks marks;
static int next_ink;                /* the mark of the name being made: STAR_MARK_YELLOW or the colour of its "*" */

/* The squad list's own test of a club that gets no "*" from the original (0x45b822). */
static int human_club(uint32_t club)
{
    uint32_t a[5] = {club, 0, 1, 0, 0};
    Cpu saved = cpu;
    uint32_t r = rt_callback(IS_HUMAN_CLUB, 5, a);
    cpu = saved;
    return r != 0;
}

/* White in place of the grey of the name that the cell button is about to make, as the original gives its own three
 * best names (0x45ba4c to 0x45ba66). */
static uint16_t white_name(void)
{
    uint16_t colour = (uint16_t)rt_arg(7);
    if (colour != rd16(g_mem, NAME_COLOUR)) return colour;
    colour = rd16(g_mem, WHITE);
    wr32(g_mem, cpu.esp + 4 + 7 * 4, colour);
    return colour;
}

/* The three best players of the club's squad for the manager who has the turn: 0 where none. */
static void rank(uint32_t club, uint32_t out[STAR_COUNT])
{
    Tactic current;
    for (int i = 0; i < STAR_COUNT; i++) out[i] = 0;
    uint32_t manager = rd32(g_mem, PLAYER_MANAGER + player_slot_offset());
    if (tactics_list(manager, &current, 1) < 1) return;
    uint32_t ids[50];
    int rating[50];
    int n = picker_ratings(club, current.masks, manager, ids, rating, 50);
    star_rank(ids, rating, n, out);
}

static int is_star(uint32_t person)
{
    for (int i = 0; i < STAR_COUNT; i++)
        if (cache.star[i] && cache.star[i] == person) return 1;
    return 0;
}

/* The display reset 0x55f7c0 on display d (names.c): the screen is built again. */
void star_players_forget(uint32_t display)
{
    star_marks_forget(&marks, display);
    cache.valid = 0;
}

/* Called by the cell button wrap (assistant.c) before the original: (area, column, row, style, colour, text_flags,
 * font, text_colour, text, id, data). */
uint32_t star_players_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_squad_name || !options_bool(OPT_STAR_PLAYERS)) return 0;
    uint32_t id = rt_arg(9), person = rt_arg(10);
    if ((id != PROFILE_ID && id != PROFILE_ID_2) || !person) return 0;
    uint32_t club = club_at(rd32(g_mem, cpu.esp + 4 + 11 * 4 + 0x14));
    if (!club) return 0;
    if (!cache.valid || cache.club != club) {
        rank(club, cache.star);
        cache.club = club, cache.valid = 1;
        if (getenv("RECOMP_STAR_LOG"))
            fprintf(stderr, "recomp: star players club %u staff %u %u %u\n", rd32(g_mem, club),
                    cache.star[0] ? rd32(g_mem, cache.star[0]) : 0, cache.star[1] ? rd32(g_mem, cache.star[1]) : 0,
                    cache.star[2] ? rd32(g_mem, cache.star[2]) : 0);
    }
    if (!is_star(person)) return 0;
    next_ink = STAR_MARK_YELLOW;
    if (options_enum(OPT_STAR_STYLE) == STAR_STYLE_ASTERISK) {
        if (!human_club(club)) return 0;
        next_ink = white_name();
        if (getenv("RECOMP_STAR_LOG") && rt_arg(8))
            fprintf(stderr, "recomp: star asterisk staff %u %s\n", rd32(g_mem, person), (const char *)g_mem + rt_arg(8));
    }
    return person;
}

/* After the original: widget is the number of the name widget that star_players_before marked. */
void star_players_made(int widget, uint32_t person)
{
    if (!person || widget < 0) return;
    star_marks_add(&marks, rd32(g_mem, DISPLAYS + player_slot_offset()), widget, person, next_ink);
}

/* Before the hash of widget w (names.c, after the game draws it): the star of a marked name. */
void star_players_widget_drawn(uint32_t w)
{
    if (!marks.n || rd32(g_mem, NO_DRAW) || !options_bool(OPT_STAR_PLAYERS)) return;
    uint32_t node = rd32(g_mem, TOP_NODE);
    if (!node || rd32(g_mem, node) != SQUAD_BUILD || node_slot(4) != SQUAD_TAB) return;
    const StarMark *mark = 0;
    for (int i = 0; i < marks.n && !mark; i++) {
        uint32_t first = marks.m[i].display + WIDGETS;
        if (w < first || (w - first) % WIDGET_SIZE || (int)((w - first) / WIDGET_SIZE) != marks.m[i].widget) continue;
        int id = (int16_t)rd16(g_mem, w + WIDGET_ID);
        if (id == (int)PROFILE_ID || id == (int)PROFILE_ID_2)
            mark = star_marks_find(&marks, marks.m[i].display, marks.m[i].widget, rd32(g_mem, w + WIDGET_DATA));
    }
    if (!mark) return;
    uint32_t surface = rd32(g_mem, DRAW_SURFACE);
    if (!surface) return;
    DrawTarget t = {g_mem + rd32(g_mem, surface + 0x14), rd32(g_mem, surface + 0x10), (int)rd32(g_mem, surface + 8),
                    (int)rd32(g_mem, surface + 0xc)};
    int x1 = (int32_t)rd32(g_mem, w + 0x10), y1 = (int32_t)rd32(g_mem, w + 0x14);
    int x2 = (int32_t)rd32(g_mem, w + 0x18), y2 = (int32_t)rd32(g_mem, w + 0x1c);
    if (mark->ink != STAR_MARK_YELLOW) {          /* the style that the list was built with */
        draw_asterisk_after(&t, x1, y1, x2, y2, (uint16_t)mark->ink);
        return;
    }
    int h = y2 - y1 + 1, r = (h - 2) / 2;
    if (r < 3 || x2 - x1 < 4 * r) return;
    draw_star(&t, x2 - r - 2, y1 + h / 2, r, 2, rd16(g_mem, YELLOW), rd16(g_mem, YELLOW));
}
