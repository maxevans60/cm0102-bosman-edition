/* The pixel font of the version mark (issue 252). See version_font.h. */
#include "version_font.h"

#include <string.h>

typedef struct {
    char c;
    unsigned char w;                    /* columns */
    unsigned char row[VERSION_FONT_H];  /* top row first; bit w-1 is the left column */
} Glyph;

static const Glyph glyphs[] = {
    {' ', 3, {0, 0, 0, 0, 0, 0, 0}},
    {'.', 2, {0, 0, 0, 0, 0, 3, 3}},
    {'-', 4, {0, 0, 0, 15, 0, 0, 0}},
    {'0', 5, {14, 17, 19, 21, 25, 17, 14}},
    {'1', 3, {2, 6, 2, 2, 2, 2, 7}},
    {'2', 5, {14, 17, 1, 2, 4, 8, 31}},
    {'3', 5, {31, 2, 4, 2, 1, 17, 14}},
    {'4', 5, {2, 6, 10, 18, 31, 2, 2}},
    {'5', 5, {31, 16, 30, 1, 1, 17, 14}},
    {'6', 5, {6, 8, 16, 30, 17, 17, 14}},
    {'7', 5, {31, 1, 2, 4, 8, 8, 8}},
    {'8', 5, {14, 17, 17, 14, 17, 17, 14}},
    {'9', 5, {14, 17, 17, 15, 1, 2, 12}},
    {'B', 5, {30, 17, 17, 30, 17, 17, 30}},
    {'a', 5, {0, 0, 14, 1, 15, 17, 15}},
    {'d', 5, {1, 1, 13, 19, 17, 17, 15}},
    {'e', 5, {0, 0, 14, 17, 31, 16, 14}},
    {'m', 5, {0, 0, 26, 21, 21, 21, 21}},
    {'n', 5, {0, 0, 22, 25, 17, 17, 17}},
    {'o', 5, {0, 0, 14, 17, 17, 17, 14}},
    {'s', 5, {0, 0, 15, 16, 14, 1, 30}},
    {'v', 5, {0, 0, 17, 17, 17, 10, 4}},
};

static const Glyph *glyph(char c)
{
    for (size_t i = 0; i < sizeof glyphs / sizeof glyphs[0]; i++)
        if (glyphs[i].c == c) return &glyphs[i];
    return &glyphs[0];
}

int version_font_width(const char *text, int scale)
{
    int w = 0;
    for (const char *p = text; *p; p++) w += (glyph(*p)->w + (p[1] ? 1 : 0)) * scale;
    return w;
}

int version_font_draw(const DrawTarget *t, int x, int y, int scale, const char *text, uint16_t colour)
{
    int set = 0;
    for (const char *p = text; *p; p++) {
        const Glyph *g = glyph(*p);
        for (int r = 0; r < VERSION_FONT_H; r++)
            for (int c = 0; c < g->w; c++) {
                if (!(g->row[r] >> (g->w - 1 - c) & 1)) continue;
                for (int dy = 0; dy < scale; dy++)
                    for (int dx = 0; dx < scale; dx++) {
                        int px = x + c * scale + dx, py = y + r * scale + dy;
                        if (px < 0 || py < 0 || px >= t->w || py >= t->h) continue;
                        memcpy(t->pixels + (size_t)py * t->pitch + (size_t)px * 2, &colour, 2);
                        set++;
                    }
            }
        x += (g->w + 1) * scale;
    }
    return set;
}
