/* Bigger text for the items of the side bar (0.8.0 slice 18, issue 60). */
#include "win.h"
#include "options.h"
#include "screen_text.h"

#define BAR_FIRST 0x75db00u
#define BAR_END 0x7615d0u       /* the end of menubar_add_change_player_menu 0x7612c0; 0x7615d0 is the input */
#define FONT_SMALL 1u
#define TEXT_WIDTH 0x5e5ad0u    /* cdecl (font, text); screen pixels for a call of the runtime */
#define BAR_WIDTH 81u           /* the item area of the bar, x 5 to 0x55 (0x75db00), in classic pixels */
#define STYLE_POPUP_ITEM 0x10u  /* the widget style of a drop-down item */

static int from_bar(void)
{
    if (rt_screen_w == 800u) return 0;    /* widescreen only: the classic bar is 90 pixels wide */
    uint32_t ret = rd32(g_mem, cpu.esp);
    return ret >= BAR_FIRST && ret < BAR_END;
}

static int measure(int font, const char *s)
{
    static uint32_t at;
    if (!at) at = win_static_alloc(128);
    win_put_str(at, s, 128);
    uint32_t a[2] = {(uint32_t)font, at};
    return (int32_t)rt_callback(TEXT_WIDTH, 2, a);
}

/* The font of an item with the text at `text`; classic_width 0 is the bar's own cell. */
static uint32_t bar_font(uint32_t text, uint32_t classic_width)
{
    if (!text) return FONT_SMALL;
    uint32_t width = (classic_width ? classic_width : BAR_WIDTH) * rt_screen_w / 800u - 2u;
    return (uint32_t)screen_bar_font(win_str(text), (int)width, measure);
}

/* Label create 0x804100 and cell button create 0x8040a0, thiscall: (area, column, row, style, colour, text_flags,
 * font, text_colour, text, ...). */
void side_bar_cell_before(void)
{
    if (!from_bar() || options_enum(OPT_SIDE_BAR_TEXT) != TEXT_LARGE) return;
    if (rt_arg(6) == FONT_SMALL) wr32(g_mem, cpu.esp + 4 + 4 * 6, bar_font(rt_arg(8), 0));
}

/* Widget create 0x55f990, thiscall, 18 arguments: (flags, x1, y1, x2, y2, column, row, style, colour, highlight, ?,
 * font, ...). */
void side_bar_widget_before(void)
{
    if (!from_bar() || options_enum(OPT_SIDE_BAR_TEXT) != TEXT_LARGE) return;
    if (rt_arg(7) == STYLE_POPUP_ITEM || rt_arg(7) == 0x1000010u) return;
    uint32_t x1 = rt_arg(1), x2 = rt_arg(3);
    if (rt_arg(11) == FONT_SMALL)
        wr32(g_mem, cpu.esp + 4 + 4 * 11, bar_font(rt_arg(13), x2 > x1 ? x2 - x1 + 1 : 0));
}
