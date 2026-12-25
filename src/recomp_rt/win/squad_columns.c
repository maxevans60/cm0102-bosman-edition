/* The squad list in three columns (0.8.0 slice 18, issue 118). */
#include "win.h"
#include "options.h"
#include "screen_text.h"

#include <string.h>

extern const uint32_t rt_site_squad_area;

#define SCREENS 0xb74450u
#define NODE_SLOT 0x7ff010u
#define VIEW_SLOT 7u
#define VIEW_POSITIONS 1u
#define SCRATCH (0xde1f64u + 1600u)     /* as columns.c: the end of the game's text buffer */
#define SCRATCH_SIZE 256u

static int widened;             /* the last area create of the list got 12 columns */
static int pending;             /* area_before changed the call: area_after must put the scratch back */
static uint8_t scratch_saved[SCRATCH_SIZE];

static uint32_t view_flags(void)
{
    Cpu saved = cpu;
    cpu.ecx = SCREENS;
    uint32_t a[1] = {VIEW_SLOT};
    uint32_t r = rt_callback(NODE_SLOT, 1, a);
    cpu = saved;
    return r;
}

/* From the area create wrap (display.c), before the original. */
void squad_columns_area_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_squad_area) return;
    widened = 0;
    pending = 0;
    if (rt_screen_w == 800u || options_enum(OPT_SQUAD_COLUMNS) != SQUAD_THREE_COLUMNS) return;
    if (rt_arg(4) != 8u || !(view_flags() & VIEW_POSITIONS)) return;
    uint32_t weights = rt_arg(5);
    if (!weights) return;
    uint8_t in[8], out[12];
    memcpy(in, g_mem + weights, 8);
    screen_squad_weights(in, out);
    memcpy(scratch_saved, g_mem + SCRATCH, SCRATCH_SIZE);
    memcpy(g_mem + SCRATCH, out, 12);
    wr32(g_mem, cpu.esp + 4 + 4 * 4, 12u);
    wr32(g_mem, cpu.esp + 4 + 4 * 5, SCRATCH);
    pending = 1;
}

/* From the area create wrap, after the original. */
void squad_columns_area_after(int area, int unwound)
{
    (void)area;
    if (!pending) return;
    pending = 0;
    memcpy(g_mem + SCRATCH, scratch_saved, SCRATCH_SIZE);
    widened = !unwound;
}

/* The compare value of the squad list build at 0x45c016: 8 after a widened area create, else 4. */
uint32_t rt_squad_edge(void)
{
    return widened ? 8u : 4u;
}
