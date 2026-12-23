/* The commentary of a Turkish game. The engine decides on the ENGLISH lines, the Turkish line is put in only for
 * the drawn text.
 *
 * The game keeps the lines of events_eng.cfg in a table at 0xb68790 (18 bytes for each event, 0x110 bytes for each
 * block: +0x108 the G line, +0x10c the R line). The commentary 0x6d7b00 measures the part of the line that it shows
 * (0x5e5ad0 at 0x6d7d8c and 0x6d7f07) and gives the test "narrower than 300 pixels" (0x12c) to the name formatter
 * 0x6db2d0, which draws a number from the game's random pool when the flag says so. A Turkish line has another
 * width, so another branch and a different number of draws, and every later number shifts: a Turkish game played
 * another match than an English game with the same seed.
 *
 * So the game loads the English file as in an English game (the same blocks of the heap), and these calls change
 * only what the draw reads:
 * - while 0x6d7b00 runs, the G pointer of the block it shows points to our Turkish line, and the R pointer for the
 *   report 0x6d8d10, so the line is formed, wrapped and drawn in Turkish (the wrap at 0x6d88e2 and 0x6d89a4 measures
 *   the formed text: that is the drawing);
 * - the two width calls that decide measure the English part of the line (turkish_event_width_text, called by the
 *   width wrap in display.c).
 * Everything else reads the English table: the part count and the length tests of 0x6d78xx, the table free of 0x6d5b50.
 * Our lines are strings of the zone, so the blocks of the game heap stay as they are in an English game. */
#include "win.h"
#include "turkish.h"
#include "turkish_data.h"
#include "turkish_text.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EVENT_TABLE 0x00b68790u         /* 18 bytes for each event: +0 the blocks, +4 their number (word) */
#define EVENT_BASE 0x1f40u              /* the id in the event record is the cfg id plus 8000 */
#define EVENT_COUNT 0x2a5u
#define BLOCK_BYTES 0x110u
#define LINE_G 0x108u
#define LINE_R 0x10cu
#define SITE_WIDTH_A 0x006d7d91u        /* the returns of the two width calls that decide (0x6d7d8c, 0x6d7f07) */
#define SITE_WIDTH_B 0x006d7f0cu
#define PART_ROOM 1024

struct Block { uint32_t g, r; };        /* our lines in game memory, 0 where we have none */

static struct Block *ours[EVENT_COUNT];
static int ours_count[EVENT_COUNT];
static uint32_t part_room;              /* the English part for the width call */

static struct {
    int active;
    uint32_t block;                     /* the block in the game's table */
    uint32_t english_g, english_r;      /* what the table held */
    int part;                           /* the part of the G line that the commentary shows */
} swap;

static int zone_always(void) { return 1; }

/* Our lines go into game memory once, from the zone. A line ends in CR as every line of the file does that the game
 * reads (the loader at 0x6da7a4 keeps the CR of a CRLF line), so the Turkish line draws as it did from events_tur.cfg. */
static void build(void)
{
    if (part_room) return;
    int (*before)(void) = rt_heap_zone;
    rt_heap_zone = zone_always;
    part_room = rt_alloc(PART_ROOM);
    for (size_t i = 0; i < turkish_event_count; i++) {
        const struct TurkishEvent *e = &turkish_events[i];
        if (e->event < 0 || (unsigned)e->event >= EVENT_COUNT || e->block < 0 || (e->kind != 'G' && e->kind != 'R')) continue;
        if (e->block >= ours_count[e->event]) {
            struct Block *grown = realloc(ours[e->event], sizeof *grown * (size_t)(e->block + 1));
            if (!grown) continue;
            memset(grown + ours_count[e->event], 0, sizeof *grown * (size_t)(e->block + 1 - ours_count[e->event]));
            ours[e->event] = grown;
            ours_count[e->event] = e->block + 1;
        }
        char line[4200];
        size_t n = strlen(e->text);
        if (n + 2 > sizeof line) continue;
        memcpy(line, e->text, n);
        line[n] = '\r';
        line[n + 1] = 0;
        uint32_t text = rt_alloc_str(line);
        if (e->kind == 'G') ours[e->event][e->block].g = text;
        else ours[e->event][e->block].r = text;
    }
    rt_heap_zone = before;
}

static void leave(void)
{
    if (!swap.active) return;
    wr32(g_mem, swap.block + LINE_G, swap.english_g);
    wr32(g_mem, swap.block + LINE_R, swap.english_r);
    swap.active = 0;
}

/* The block of an event record (ushort id, short block, ..., byte part at +0xd) in the table, or 0. */
static uint32_t block_of(uint32_t event, unsigned *type, int *block)
{
    unsigned id = (unsigned)rd16(g_mem, event) & 0x7fffu;
    if (id < EVENT_BASE || id - EVENT_BASE >= EVENT_COUNT) return 0;
    *type = id - EVENT_BASE;
    *block = (int16_t)rd16(g_mem, event + 2);
    uint32_t table = EVENT_TABLE + 18u * *type, base = rd32(g_mem, table);
    if (!base || *block < 0 || *block >= (int16_t)rd16(g_mem, table + 4)) return 0;
    return base + (uint32_t)*block * BLOCK_BYTES;
}

/* The commentary and the report run on our lines for one call: enter before the call of the original, leave after. */
void turkish_event_enter(uint32_t event)
{
    leave();
    if (!turkish_on() || !event) return;
    build();
    unsigned type;
    int block;
    uint32_t at = block_of(event, &type, &block);
    if (!at || block >= ours_count[type]) return;
    const struct Block *line = &ours[type][block];
    swap.block = at;
    swap.english_g = rd32(g_mem, at + LINE_G);
    swap.english_r = rd32(g_mem, at + LINE_R);
    swap.part = (int8_t)rd8(g_mem, event + 0xd);
    swap.active = 1;
    static unsigned swaps;
    if (++swaps == 1 || swaps == 10 || swaps == 100 || swaps == 1000) fprintf(stderr, "recomp: turkish events %u\n", swaps);
    if (line->g && swap.english_g) wr32(g_mem, at + LINE_G, line->g);
    if (line->r && swap.english_r) wr32(g_mem, at + LINE_R, line->r);
}

void turkish_event_leave(void) { leave(); }

/* The English part of the line for the width call at a deciding site: the text that the engine of an English game
 * measures. The commentary takes the part after as many bars as the part number, and ends it at the next bar
 * (0x6d7cb9 to 0x6d7cd6, 0x6d7d46). 0 when the call is not one of the two, or no Turkish line is on. */
uint32_t turkish_event_width_text(uint32_t ret)
{
    if (!swap.active || (ret != SITE_WIDTH_A && ret != SITE_WIDTH_B) || !swap.english_g || !part_room) return 0;
    uint32_t p = swap.english_g;
    int part = swap.part;
    if (part > 0) {
        for (uint8_t c; (c = rd8(g_mem, p)) != 0; p++) {
            if (c == '|' && --part <= 0) { p++; break; }
        }
    }
    uint32_t n = 0;
    for (uint8_t c; n + 1 < PART_ROOM && (c = rd8(g_mem, p + n)) != 0 && c != '|'; n++) wr8(g_mem, part_room + n, c);
    wr8(g_mem, part_room + n, 0);
    return part_room;
}

/* The report text 0x6d8d10, thiscall (this, event, club pair, name mode, part): on our R line. */
void o_006d8d10(void);
RT_WRAP(006d8d10, build_report_text)
{
    turkish_event_enter(rt_arg(0));
    o_006d8d10();
    turkish_event_leave();
}
