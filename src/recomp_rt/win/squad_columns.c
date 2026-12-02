/* The squad list in three columns (0.8.0 slice 18, issue 118).
 *
 * The squad list builder 0x456900 (club_screens.cpp, squad tab) shows its Position(s) view (the view flag
 * bit 1 in node slot 7) as one area of 8 columns, two halves of 4, and the cells of a player are made in
 * the columns ebx to ebx + 3. After each player the build adds 4 to ebx (0x45c013). It goes on in the same
 * row while ebx is 4 or less (cmp ebx, 4 at 0x45c016, jle 0x45cae7), else it goes to the next row with ebx
 * at 0 (0x45c01f). The area is made at 0x45ae41, a call that the single-area views of the list share (the other
 * views pass other column counts, so the runtime tests the count 8 and the view bit), with
 * the 8 columns, the weights array local_30c and the rows that fit.
 *
 * With squad_columns = three, in widescreen mode, the area create of the Position(s) view gets 12 columns
 * (the weights of the second half repeated for the third), and tools/recomp/squad_columns.py makes the
 * compare value rt_squad_edge() = 8, so the build puts a third player in each row. With the option off, in
 * classic mode and in every other view, nothing changes. The area scrolls by rows as before. Display only:
 * the list order and the click ids are the original's.
 * Evidence: docs/research/2026-12-02-screen-fixes-0.8.0.md. */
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
