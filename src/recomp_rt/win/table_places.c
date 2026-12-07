/* League table colours and lines for the European, promotion and relegation places (issue 230, option
 * table_colours, off by default). Evidence: docs/research/2026-12-07-table-colours.md.
 *
 * The original. The table tab of the competition screen is built by comp_screens_draw_league_table_tab 0x491380.
 * Its row loop (0x491e7b..0x49233f, index ebx from 0, widget row edi) first draws a line widget (widget create
 * 0x55f990 at 0x491f79, then inc edi) above the row of index i when i is the end of the promotion places (+0xbe),
 * of the promotion play-off places (+0xbf), or the start of the relegation play-off (+0xc0) or relegation (+0xc1)
 * places, or 1 when +0xbe is 0 and bit 1 of +0xd9 is set (0x491e82..0x491f18). Then it makes the cell of the
 * position: a cell button 0x8040a0 at 0x491fd5 (when +0x3c is not 0) or a label 0x804100 at 0x49200b, style 0x30
 * with the background colour [0xaebe04] (argument 4). In a season game those four places come from the rules table
 * row of the season (season_sizes.h, season_sizes_rules after each set_up_rules); the base game keeps the class's.
 *
 * With table_colours = on, in the Overall view (frame +0x14 = 0) only, the runtime gives the position cell of each
 * row the colour of its zone (table_places.h): the Champions League, Europa League (UEFA Cup) and Conference League
 * places of a top division in Europe, the promotion and play-off places of a lower division, and the relegation
 * play-off and relegation places of any division. It adds a light grey line where a European zone ends and the original
 * draws none: a widget made as the original's line at 0x491f26..0x491f79, then the row of the cell and edi one
 * lower. A table of 8 clubs or fewer gets no new line (its area has exactly one row per club and line,
 * 0x491b12..0x491b9e). It reads the game and writes only the arguments of the cell call and edi. With the option
 * off nothing runs.
 *
 * The European places of a top division are those of the next seeding, as the game gives them at the end of the
 * season (season_uefa_league_split: the access list of the rules table by the nation's rank, from 2009/10 in a season
 * game). Without an access list they are the league table marks of the original: League::update_positions_and_status
 * 0x684cd0 asks UefaSeeding::get_nation_places 0x905c60 (at 0x6853f5) for the nation's entry +0xc (Champions
 * League) and +0xd (UEFA Cup, the cup winner's place first), both 1 when the nation has no entry, and marks places
 * 1..cl for the Champions League and cl+1..cl+uefa-1 for the UEFA Cup (0x6853fa..0x68544c). It does so only for a
 * league with no division above (+0x1c -1) whose nation (record +0x5d) is not the id [0x9cf45c] and lies on the
 * continent [0x9cfa10] (nation +0x71, 0x685388..0x6853df). */
#include "win.h"
#include "options.h"
#include "season_league.h"
#include "season_rules.h"
#include "season_uefa.h"
#include "table_places.h"

#include <string.h>

const char *season_change_file(uint32_t obj);
extern const uint32_t rt_site_table_position_button, rt_site_table_position_label;

#define WIDGET_CREATE 0x55f990u     /* thiscall on a Display, 18 args */
#define DISPLAYS 0xb74c4cu          /* the Displays, 0x300 bytes each, index the word at DISPLAY_INDEX */
#define DISPLAY_INDEX 0xb77c7au
#define LINE_COLOUR 0xc618u         /* light grey (192, 192, 192): the original uses yellow and orange (0x491e9a, 0x491ec9) */
#define SEEDING 0xde1f58u           /* the Uefa_Seeding object */
#define NO_NATION 0x9cf45cu         /* the nation id that gets no marks (0x6853c0) */
#define EUROPE 0x9cfa10u            /* the continent id of the marks (0x6853d7) */
#define SMALL_TABLE 8               /* 0x491b12 */
#define FRAME_VISIBLE 0x10u         /* the frame's byte of the rows the area shows (0x491b40, 0x491bce) */
#define FRAME_VIEW 0x14u            /* 0 Overall, 1 Home, 2 Away (0x491e66) */
#define FRAME_LEAGUE 0x121cu        /* the league object (0x491e7b) */

/* RGB565 backgrounds of the position cell, dark enough for its white number. */
static const uint16_t zone_colour[TABLE_ZONE_COUNT] = {
    [TABLE_ZONE_CL] = 0x2b5cu,      /* blue (40, 105, 225) */
    [TABLE_ZONE_EL] = 0xe380u,      /* orange (225, 115, 0) */
    [TABLE_ZONE_ECL] = 0x0490u,     /* teal (0, 145, 135) */
    [TABLE_ZONE_UP] = 0x1ca5u,      /* green (30, 150, 40) */
    [TABLE_ZONE_PO_UP] = 0x6523u,   /* light green (100, 165, 30) */
    [TABLE_ZONE_PO_DOWN] = 0xd4a0u, /* amber (215, 150, 0) */
    [TABLE_ZONE_DOWN] = 0xb8e3u,    /* red (185, 30, 30) */
};

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

/* The nation of a top division that the original marks, or 0. */
static uint32_t european_nation(uint32_t obj)
{
    uint32_t rec = rd32(g_mem, obj + 4), nation = readable(rec) ? rd32(g_mem, rec + 0x5d) : 0;
    if (!readable(nation) || rd32(g_mem, nation) == rd32(g_mem, NO_NATION)) return 0;
    uint32_t continent = rd32(g_mem, nation + 0x71);
    return readable(continent) && rd32(g_mem, continent) == rd32(g_mem, EUROPE) ? nation : 0;
}

static void european_places(uint32_t nation, TablePlaces *p)
{
    if (season_uefa_league_split(nation, NULL, &p->cl, &p->el, &p->ecl) >= 0) return;
    /* UefaSeeding::get_nation_places 0x905c60: 1 and 1, then the last entry of the nation. */
    uint32_t self = rd32(g_mem, SEEDING);
    int cl = 1, uefa = 1;
    if (readable(self))
        for (int i = 0, n = (int8_t)g_mem[self + 0x438]; i < n; i++)
            if (rd32(g_mem, self + 0x12u * (uint32_t)i + 4) == nation) {
                cl = (int8_t)g_mem[self + 0x12u * (uint32_t)i + 0xc];
                uefa = (int8_t)g_mem[self + 0x12u * (uint32_t)i + 0xd];
            }
    p->cl = cl > 0 ? cl : 0;
    p->el = uefa > 1 ? uefa - 1 : 0;
    p->ecl = 0;
}

static void places_of(uint32_t obj, TablePlaces *p)
{
    memset(p, 0, sizeof *p);
    p->clubs = (int16_t)rd16(g_mem, obj + 0x3e);
    p->up = (int8_t)g_mem[obj + 0xbe];
    p->po_up = (int8_t)g_mem[obj + 0xbf];
    p->po_down = (int8_t)g_mem[obj + 0xc0];
    p->down = (int8_t)g_mem[obj + 0xc1];
    p->champion_line = g_mem[obj + 0xd9] & 1;
    /* The tier of the rules table row of the league's edition, else the original's test of no division above. */
    const char *file = season_change_file(obj);
    const SeasonRule *r = file && strcmp(file, "?") ? season_league_edition_row(file, (int16_t)rd16(g_mem, obj + 0x40)) : NULL;
    p->top = r && r->tier > 0 ? r->tier == 1 : (int32_t)rd32(g_mem, obj + 0x1c) == -1;
    uint32_t nation = p->top ? european_nation(obj) : 0;
    if (nation) european_places(nation, p);
}

/* A line above widget row `row` of the table area, as the original's at 0x491f26..0x491f79. */
static void make_line(uint32_t area, uint32_t row, int clubs, int visible)
{
    uint32_t x2 = clubs <= visible ? 0x30au : 0x30au - 0x16u;
    uint32_t a[18] = {1, 0x70, 0, x2, 0, 0, row, 0x6400, LINE_COLOUR, 0, 0, 0, 0, 0, 0, 0, 0, area};
    Cpu saved = cpu;
    cpu.ecx = rd32(g_mem, DISPLAYS + (uint32_t)((int32_t)(int16_t)rd16(g_mem, DISPLAY_INDEX) * 0x300));
    rt_callback(WIDGET_CREATE, 18, a);
    if (rt_unwinding) return;
    cpu = saved;
}

/* From the wraps of the label create 0x804100 (9 args) and the cell button create 0x8040a0 (11 args), before the
 * original: the position cell of a row of the table tab. */
void table_places_cell_before(int nargs)
{
    uint32_t ret = rd32(g_mem, cpu.esp);
    if (ret != rt_site_table_position_button && ret != rt_site_table_position_label) return;
    if (!options_bool(OPT_TABLE_COLOURS)) return;
    uint32_t frame = cpu.esp + 4 + 4 * (uint32_t)nargs;
    if (rd32(g_mem, frame + FRAME_VIEW) != 0) return;
    uint32_t obj = rd32(g_mem, frame + FRAME_LEAGUE);
    if (!readable(obj)) return;
    TablePlaces p;
    places_of(obj, &p);
    int i = (int)cpu.ebx - 1;               /* the index, incremented at 0x491fa4 and 0x491fdc */
    if (p.clubs > SMALL_TABLE && table_places_new_line(&p, i)) {
        make_line(rt_arg(0), cpu.edi, p.clubs, g_mem[frame + FRAME_VISIBLE]);
        if (rt_unwinding) return;
        cpu.edi++;
        wr32(g_mem, cpu.esp + 4 + 4 * 2, cpu.edi);
    }
    int zone = table_places_zone(&p, i);
    if (zone) wr32(g_mem, cpu.esp + 4 + 4 * 4, zone_colour[zone]);
}
