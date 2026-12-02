/* Good and weak players in the player search (0.8.0 slice 30, issue 220;
 * docs/research/2026-12-02-screen-extras-0.8.0.md).
 *
 * The search screen 0x808690 makes the name of a row at 0x80d9a4 (the cell button 0x8040a0, id 0x7d7, data the staff
 * record). A name in the normal pale grey gets a brighter colour for a good player and a greyer one for a weak
 * player. The other colours of the original (locked rows, grey rows, cyan) stay. The rating is the best XI
 * rating of the player's best position, from the attributes that the viewer's screens show only (picker.c). A
 * player with no visible key attribute has no mark. With attribute colours off there are no marks.
 *
 * Only the colour argument changes. The getters of the attributes read the game's data (picker.c). */
#include "win.h"
#include "options.h"
#include "search_mark.h"

extern const uint32_t rt_site_search_name;

#define NAME_COLOUR 0xae3184u       /* u16: the normal pale grey */
#define PLAYER_MANAGER 0xb74c26u    /* per player slot, 0x300 bytes apart: the manager */
#define PLAYER_SLOT 0xb77c7au
#define PROFILE_ID 0x7d7u

int picker_best_rating(uint32_t viewer, uint32_t staff);

/* Called by the cell button wrap (assistant.c) before the original: (area, column, row, style, colour,
 * text_flags, font, text_colour, text, id, data). */
void search_marks_cell_button(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_search_name || options_enum(OPT_ATTRIBUTE_COLOURS) == ATTRIBUTE_COLOURS_OFF) return;
    uint32_t normal = rd16(g_mem, NAME_COLOUR), staff = rt_arg(10);
    if (rt_arg(9) != PROFILE_ID || !staff || (rt_arg(7) & 0xffffu) != normal) return;
    uint32_t viewer = rd32(g_mem, PLAYER_MANAGER + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
    if (!viewer) return;
    uint32_t c = search_mark_colour(normal, picker_best_rating(viewer, staff));
    if (c != normal) wr32(g_mem, cpu.esp + 4 + 4 * 7, c);
}
