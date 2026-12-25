/* Network screens in Widescreen mode (0.7.0 item 212). */
#include "win.h"
#include "../rt.h"
#include "display_scale.h"

#define CLASSIC_W 800u
#define CLASSIC_H 600u

uint32_t rt_net_classic_x(uint32_t v, int far_edge) { return ds_classic(v, rt_screen_w, CLASSIC_W, far_edge); }
uint32_t rt_net_classic_y(uint32_t v, int far_edge) { return ds_classic(v, rt_screen_h, CLASSIC_H, far_edge); }
uint32_t rt_net_screen_x(uint32_t v, int far_edge) { return ds_screen(v, rt_screen_w, CLASSIC_W, far_edge); }
uint32_t rt_net_screen_y(uint32_t v, int far_edge) { return ds_screen(v, rt_screen_h, CLASSIC_H, far_edge); }

static void widen16(uint32_t at, int y, int far_edge)
{
    uint32_t v = (uint32_t)(int32_t)(int16_t)rd16(g_mem, at);
    v = y ? ds_screen(v, rt_screen_h, CLASSIC_H, far_edge) : ds_screen(v, rt_screen_w, CLASSIC_W, far_edge);
    wr16(g_mem, at, (uint16_t)v);
}

/* 0x567157, opcode 8 sub-op 1: the four words of the move, classic on the network. */
void rt_net_rect_in16(uint32_t x1_at, uint32_t y1_at, uint32_t x2_at, uint32_t y2_at)
{
    widen16(x1_at, 0, 0);
    widen16(y1_at, 1, 0);
    widen16(x2_at, 0, 1);
    widen16(y2_at, 1, 1);
}

void o_005ee4a0(void);
void o_005ee150(void);

/* Guio::get_fields, thiscall (19 out pointers: flags, x1, y1, x2, y2, ...), ret 0x4c. */
RT_WRAP(005ee4a0, net_get_fields)
{
    uint32_t from = rd32(g_mem, cpu.esp), p[4];
    for (int i = 0; i < 4; i++) p[i] = rd32(g_mem, cpu.esp + 8 + 4 * (uint32_t)i);
    o_005ee4a0();
    if (rt_unwinding || rt_screen_w == CLASSIC_W) return;
    if (from != 0x5628edu && from != 0x5629e5u && from != 0x568718u && from != 0x56922bu && from != 0x564efdu) return;
    wr32(g_mem, p[0], rt_net_classic_x(rd32(g_mem, p[0]), 0));
    wr32(g_mem, p[1], rt_net_classic_y(rd32(g_mem, p[1]), 0));
    wr32(g_mem, p[2], rt_net_classic_x(rd32(g_mem, p[2]), 1));
    wr32(g_mem, p[3], rt_net_classic_y(rd32(g_mem, p[3]), 1));
}

/* Guio::init, thiscall (display, widgets, index, flags, x1, y1, x2, y2, ...), ret 0x54. */
RT_WRAP(005ee150, net_widget_init)
{
    uint32_t from = rd32(g_mem, cpu.esp);
    if (rt_screen_w != CLASSIC_W && (from == 0x5669c3u || from == 0x566fb0u)) {
        uint32_t a = cpu.esp + 4 + 4 * 4;
        wr32(g_mem, a, ds_screen(rd32(g_mem, a), rt_screen_w, CLASSIC_W, 0));
        wr32(g_mem, a + 4, ds_screen(rd32(g_mem, a + 4), rt_screen_h, CLASSIC_H, 0));
        wr32(g_mem, a + 8, ds_screen(rd32(g_mem, a + 8), rt_screen_w, CLASSIC_W, 1));
        wr32(g_mem, a + 12, ds_screen(rd32(g_mem, a + 12), rt_screen_h, CLASSIC_H, 1));
    }
    o_005ee150();
}
