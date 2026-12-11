/* The Bosman Edition version on the main screen (0.8.4, issue 252).
 *
 * The menu bar build 0x75db00 (menubar_build), in its mode 1 (the start screen and the boxes over it), makes
 * the label "Version 3.9.68" at the top of the side bar: sprintf 0x66f4e0 with "Version\n<%s - version>"
 * (0xa5a7b4) and the version 0x90d130 into 0xde1f64, then add_area_text 0x804100 at 0x75dcee with style
 * 0x1061. The widget create 0x55f990 copies the text to widget +0x80 and the style to +0x38
 * (docs/research/2026-10-13-display-and-scrman-inventory.md).
 *
 * Display only, as the star players (star_players.c): after the game draws that label, the runtime draws
 * "Bosman <version>" under its text on the game's draw surface, with the pixel font of version_font.c, in the
 * label's own text colour, so the picture gets no new colour. It makes no widget, calls no function of the
 * game and changes no text of the game, so the game stays the same (rule Q152). names.c calls it before it
 * takes the hash of the widget, so the line is part of the label's picture.
 *
 * Test switch: RECOMP_VERSION_MARK=off draws nothing (the same-save run version-mark-off). */
#include "win.h"
#include "version_font.h"

#include <stdlib.h>
#include <string.h>

#ifndef CM0102_VERSION
#define CM0102_VERSION "dev"
#endif

#define NO_DRAW 0xaebe0cu           /* not 0: the draw functions of the original draw nothing */
#define DRAW_SURFACE 0xaebde4u      /* the surface that the draw functions of the original draw on */
#define W_STYLE 0x38u               /* widget: style */
#define W_TEXT_COLOUR 0x78u         /* widget: u16 text colour */
#define W_TEXT 0x80u                /* widget: the text, copied in */
#define VERSION_STYLE 0x1061u       /* the style of the version label (0x75dce1) */
#define VERSION_TEXT "Version\n"    /* 0xa5a7b4 up to its line break */

static int mark_on = -1;

static int on(void)
{
    if (mark_on < 0) {
        const char *e = getenv("RECOMP_VERSION_MARK");
        mark_on = !(e && !strcmp(e, "off"));
    }
    return mark_on;
}

/* Before the hash of widget w (names.c, after the game draws it). */
void version_mark_widget_drawn(uint32_t w)
{
    if (!w || rd32(g_mem, NO_DRAW) || rd32(g_mem, w + W_STYLE) != VERSION_STYLE) return;
    if (memcmp(g_mem + w + W_TEXT, VERSION_TEXT, sizeof VERSION_TEXT - 1) || !on()) return;
    uint32_t surface = rd32(g_mem, DRAW_SURFACE);
    if (!surface) return;
    DrawTarget t = {g_mem + rd32(g_mem, surface + 0x14), rd32(g_mem, surface + 0x10), (int)rd32(g_mem, surface + 8),
                    (int)rd32(g_mem, surface + 0xc)};
    int x1 = (int32_t)rd32(g_mem, w + 0x10), y1 = (int32_t)rd32(g_mem, w + 0x14);
    int x2 = (int32_t)rd32(g_mem, w + 0x18), y2 = (int32_t)rd32(g_mem, w + 0x1c);
    if (x1 < 0 || y1 < 0 || x2 >= t.w || y2 >= t.h || x2 <= x1 || y2 <= y1) return;
    /* The pixels of the label's text: those in its text colour. */
    uint16_t colour = rd16(g_mem, w + W_TEXT_COLOUR);
    int left = x2 + 1, right = -1, bottom = -1;
    for (int y = y1; y <= y2; y++)
        for (int x = x1; x <= x2; x++) {
            uint16_t c;
            memcpy(&c, t.pixels + (size_t)y * t.pitch + (size_t)x * 2, 2);
            if (c != colour) continue;
            if (x < left) left = x;
            if (x > right) right = x;
            bottom = y;
        }
    if (bottom < 0) return;
    int scale = t.h >= 1000 ? 2 : 1;
    const char *text = "Bosman " CM0102_VERSION;
    int tw = version_font_width(text, scale);
    version_font_draw(&t, (left + right + 1 - tw) / 2, bottom + 4 * scale, scale, text, colour);
}
