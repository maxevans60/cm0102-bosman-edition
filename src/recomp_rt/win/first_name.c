/* A new manager with a first name only (0.8.0 slice 30, issue 221; docs/research/2026-12-02-screen-extras-0.8.0.md).
 *
 * The Enter Name screen (build 0x820f50, input 0x821520) refuses Next (id -3) while a name is blank. With a first
 * name only, the runtime lets Next through and keeps the one name as the second name, with the first name blank:
 * the name text 0x53dba0 gives a lone second name in each of its forms, but an empty text for a lone first name
 * in the short ones. When the player goes back, the name is in the first box again. A blank first name still
 * gives the original's box. A name is a writable text of the human manager's own name record: staff +4 the first
 * name, +8 the second, 0x33 bytes each (the save keeps the records, 0x52dad0, and blank ones are normal). */
#include "win.h"

#define DISPLAYS 0xb74c4cu
#define PLAYER_SLOT 0xb77c7au
#define PLAYER_MANAGER 0xb74c26u    /* per player slot, 0x300 bytes apart: the manager */
#define TOP_NODE 0xb74c32u          /* per player slot: the node of the top screen; +0 its build function */
#define WIDGET_ID 0xba966u          /* Display + this: the id of widget 0; 0x18c bytes each */
#define INJECTED_ID 0xdd6bdeu       /* s16: the id of a key, for a widget without one */
#define NEXT_ID (-3)
#define NEXT_SCREEN 0x821900u       /* the build of the screen after Enter Name */
#define NAME_ROOM 0x33u

static uint32_t moved[16];          /* per player slot: the manager whose name was moved */

void o_00820f50(void);
void o_00821520(void);

static int slot(void)
{
    int s = (int16_t)rd16(g_mem, PLAYER_SLOT);
    return s >= 0 && s < 16 ? s : -1;
}

static uint32_t manager(int s) { return rd32(g_mem, PLAYER_MANAGER + (uint32_t)s * 0x300u); }

/* The two names of the manager: 0 when there is none. */
static int names(uint32_t m, uint32_t *first, uint32_t *second)
{
    if (!m) return 0;
    *first = rd32(g_mem, m + 4), *second = rd32(g_mem, m + 8);
    return *first && *second;
}

RT_WRAP(00820f50, enter_name_build)
{
    int s = slot();
    uint32_t first, second;
    if (s >= 0 && moved[s]) {
        if (moved[s] == manager(s) && names(moved[s], &first, &second) && !g_mem[first] && g_mem[second]) {
            memmove(g_mem + first, g_mem + second, NAME_ROOM);
            g_mem[first + NAME_ROOM - 1] = 0;
            g_mem[second] = 0;
        }
        moved[s] = 0;
    }
    o_00820f50();
}

/* The input, cdecl (s16 widget). */
RT_WRAP(00821520, enter_name_input)
{
    int16_t w = (int16_t)rt_arg(0);
    int s = slot();
    uint32_t first, second;
    if (w >= 0 && s >= 0 && names(manager(s), &first, &second) && g_mem[first] && !g_mem[second]) {
        int16_t id = (int16_t)rd32(g_mem, rd32(g_mem, DISPLAYS + (uint32_t)s * 0x300u) + WIDGET_ID + (uint32_t)w * 0x18cu);
        if (!id) id = (int16_t)rd16(g_mem, INJECTED_ID);
        if (id == NEXT_ID) {
            uint32_t m = manager(s);
            memmove(g_mem + second, g_mem + first, NAME_ROOM);
            g_mem[second + NAME_ROOM - 1] = 0;
            o_00821520();
            if (rt_unwinding) return;
            uint32_t top = rd32(g_mem, TOP_NODE + (uint32_t)s * 0x300u);
            if (top && rd32(g_mem, top) == NEXT_SCREEN) {
                g_mem[first] = 0;
                moved[s] = m;
            } else g_mem[second] = 0;       /* the passwords differ: the screen stays */
            return;
        }
    }
    o_00821520();
}
