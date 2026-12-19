/* The letters of code page 1252 that the Traditional fonts (font mode -1, the .fnt files) do not have. These
 * fonts have one glyph for each byte. Their files hold an empty box for Z and z with caron, and the two headline
 * fonts (6 and 7) have no OE and oe: the loader 0x5e4ba0 gives them AE and ae there. After the loader, these
 * glyphs are made from the other letters of the same font (fnt_compose.c). No font file changes. A glyph that a
 * font has stays. The default fonts get their letters in font_cache.c. */
#include "win.h"
#include "fnt_compose.h"
#include "rt_host.h"

#include <string.h>

#define FONT_TABLES 0x00ae1dacu     /* a table for each font number: int height, then 256 records of 20 bytes */
#define FONT_TABLE_BYTES 0x1404u
#define RECORD(table, c) ((table) + 4u + 20u * (uint32_t)(c))     /* int width, row bytes, left, right, pixels */

static FntGlyph glyph(uint32_t table, int c)
{
    uint32_t r = RECORD(table, c), px = rd32(g_mem, r + 16);
    int w = (int)rd32(g_mem, r), row = (int)rd32(g_mem, r + 4);
    return (FntGlyph){w, px && row == (w + 1) / 2 ? g_mem + px : 0};
}

static int same_glyph(uint32_t table, int a, int b, int height)
{
    FntGlyph x = glyph(table, a), y = glyph(table, b);
    return x.px && y.px && x.w == y.w && !memcmp(x.px, y.px, (size_t)((x.w + 1) / 2 * height));
}

static int zone_always(void) { return 1; }

/* Writes a made glyph to the record of character c, with the side bearings of the letters left and right. The
 * pixels go into the block of the old glyph when they fit, else into a block of the zone (heap.c): the game's
 * own heap stays as it is, so the same save plays the same game. The game's free takes either block. */
static void set_glyph(uint32_t table, int c, const uint8_t *px, int w, int height, int left, int right)
{
    uint32_t r = RECORD(table, c), size = (uint32_t)((w + 1) / 2 * height), at = rd32(g_mem, r + 16);
    if (!at || rd32(g_mem, r + 4) * (uint32_t)height < size) {
        int (*before)(void) = rt_heap_zone;
        rt_heap_zone = zone_always;
        at = rt_alloc(size);
        rt_heap_zone = before;
    }
    memcpy(g_mem + at, px, size);
    wr32(g_mem, r, (uint32_t)w);
    wr32(g_mem, r + 4, (uint32_t)(w + 1) / 2);
    wr32(g_mem, r + 8, rd32(g_mem, RECORD(table, left) + 8));
    wr32(g_mem, r + 12, rd32(g_mem, RECORD(table, right) + 12));
    wr32(g_mem, r + 16, at);
}

static void add_letters(uint32_t table)
{
    static uint8_t out[(FNT_WIDTH_MAX + 1) / 2 * FNT_HEIGHT_MAX];
    int height = (int)rd32(g_mem, table), w;
    if (height <= 0 || height > FNT_HEIGHT_MAX) return;
    /* Z and z with caron: byte, the letter, the letter with caron that the font has, and that letter plain. */
    static const uint8_t caron[2][4] = {{0x8e, 'Z', 0x8a, 'S'}, {0x9e, 'z', 0x9a, 's'}};
    for (int i = 0; i < 2; i++) {
        const uint8_t *k = caron[i];
        if (!fnt_is_box(glyph(table, k[0]), height) || fnt_is_box(glyph(table, k[2]), height)) continue;
        w = fnt_mark(out, glyph(table, k[1]), glyph(table, k[2]), glyph(table, k[3]), height);
        if (w) set_glyph(table, k[0], out, w, height, k[1], k[1]);
    }
    /* OE and oe: byte, the two letters, and what the loader put there in the headline fonts (AE, ae). */
    static const uint8_t join[2][4] = {{0x8c, 'O', 'E', 0xc6}, {0x9c, 'o', 'e', 0xe6}};
    for (int i = 0; i < 2; i++) {
        const uint8_t *j = join[i];
        if (!fnt_is_box(glyph(table, j[0]), height) && !same_glyph(table, j[0], j[3], height)) continue;
        w = fnt_join(out, glyph(table, j[1]), glyph(table, j[2]), height);
        if (w) set_glyph(table, j[0], out, w, height, j[1], j[2]);
    }
}

void o_005e4ba0(void);              /* the original font loader (RT_WRAP): (short font, path), 1 for success */

RT_WRAP(005e4ba0, font_load)
{
    uint32_t font = rt_arg(0) & 0xffffu;
    o_005e4ba0();
    if (!rt_unwinding && cpu.eax == 1 && font < 8) add_letters(FONT_TABLES + FONT_TABLE_BYTES * font);
}
