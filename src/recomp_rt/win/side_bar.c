/* Bigger text for the items of the side bar (0.8.0 slice 18, issue 60).
 *
 * The side bar build 0x75db00 (Menubar.cpp, and its helpers 0x761260 and 0x7612c0 up to 0x7615d0) makes the date, the manager's
 * name, Continue Game, Competitions, Nations & Clubs, Find, Game Options and the other items as labels
 * (0x804100), buttons (0x8040a0) and widgets (0x55f990) in font 1 (the small font, 9 pixels). With
 * side_bar_text = large the runtime gives each of them font 3 (the medium font, 14 pixels) by changing the
 * font argument before the original runs. It only changes how the text is drawn: no game memory is written.
 * The popup items of the bar's drop-downs (the widget style 0x10) keep their font, as do all other screens.
 * The side bar area is 144 pixels wide in widescreen mode, and the widest item text ("Nations & Clubs")
 * takes about 105 pixels at this size. A manager's name that does not fit is cut by the label.
 * Evidence: docs/research/2026-12-02-screen-fixes-0.8.0.md. */
#include "win.h"
#include "options.h"

#define BAR_FIRST 0x75db00u
#define BAR_END 0x7615d0u       /* the end of menubar_add_change_player_menu 0x7612c0; 0x7615d0 is the input */
#define FONT_SMALL 1u
#define FONT_BAR 3u
#define STYLE_POPUP_ITEM 0x10u  /* the widget style of a drop-down item */

static int from_bar(void)
{
    if (rt_screen_w == 800u) return 0;    /* widescreen only: the classic bar is 90 pixels wide */
    uint32_t ret = rd32(g_mem, cpu.esp);
    return ret >= BAR_FIRST && ret < BAR_END;
}

/* Label create 0x804100 and cell button create 0x8040a0, thiscall: (area, column, row, style, colour,
 * text_flags, font, text_colour, text, ...). Called at the start of their wraps. */
void side_bar_cell_before(void)
{
    if (!from_bar() || options_enum(OPT_SIDE_BAR_TEXT) != TEXT_LARGE) return;
    if (rt_arg(6) == FONT_SMALL) wr32(g_mem, cpu.esp + 4 + 4 * 6, FONT_BAR);
}

/* Widget create 0x55f990, thiscall, 18 arguments: (flags, x1, y1, x2, y2, column, row, style, colour,
 * highlight, ?, font, ...). The font of the build's text items is argument 11: the calls in the dossier of
 * 0x75db00 have 0x2c or 0xc, then 1, in arguments 10 and 11. */
void side_bar_widget_before(void)
{
    if (!from_bar() || options_enum(OPT_SIDE_BAR_TEXT) != TEXT_LARGE) return;
    if (rt_arg(7) == STYLE_POPUP_ITEM || rt_arg(7) == 0x1000010u) return;
    if (rt_arg(11) == FONT_SMALL) wr32(g_mem, cpu.esp + 4 + 4 * 11, FONT_BAR);
}
