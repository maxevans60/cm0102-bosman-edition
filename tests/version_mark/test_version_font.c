/* Test of the pixel font of the version line on the main screen (issue 252, version_font.c). Build and run
 * version_font_test, or ctest -R version_font. */
#include "version_font.h"

#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #c); failures++; } } while (0)

#define W 120
#define H 24
static uint16_t buffer[H][W];
static DrawTarget target = {(uint8_t *)buffer, W * 2, W, H};

static void clear(void) { memset(buffer, 0, sizeof buffer); }

/* The box of the pixels of colour: 0 when there is none. */
static int box(uint16_t colour, int *x1, int *y1, int *x2, int *y2)
{
    *x1 = W, *y1 = H, *x2 = -1, *y2 = -1;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            if (buffer[y][x] == colour) {
                if (x < *x1) *x1 = x;
                if (x > *x2) *x2 = x;
                if (y < *y1) *y1 = y;
                if (y > *y2) *y2 = y;
            }
    return *x2 >= 0;
}

static int colours(void)
{
    int n = 0;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) n += buffer[y][x] != 0 && buffer[y][x] != 0x1234;
    return n;
}

int main(void)
{
    int x1, y1, x2, y2;
    /* "Bosman 0.8.4": 6 letters and 3 digits of 5, a space of 3, two points of 2, 11 gaps of 1. */
    CHECK(version_font_width("Bosman 0.8.4", 1) == 9 * 5 + 3 + 2 * 2 + 11);
    CHECK(version_font_width("Bosman 0.8.4", 2) == 2 * version_font_width("Bosman 0.8.4", 1));
    CHECK(version_font_width("", 1) == 0);

    clear();
    int set = version_font_draw(&target, 4, 3, 1, "Bosman 0.8.4", 0x1234);
    CHECK(set > 0);
    CHECK(box(0x1234, &x1, &y1, &x2, &y2));
    CHECK(x1 == 4 && x2 == 4 + version_font_width("Bosman 0.8.4", 1) - 1);
    CHECK(y1 == 3 && y2 == 3 + VERSION_FONT_H - 1);
    CHECK(colours() == 0);              /* one colour only: no blend */

    /* Every character of a version has a glyph: none draws as an empty space. */
    const char *chars = "0123456789.-Bosmandev";
    for (const char *p = chars; *p; p++) {
        char one[2] = {*p, 0};
        clear();
        CHECK(version_font_draw(&target, 0, 0, 1, one, 0x1234) > 0);
    }

    /* Scale 2 sets four times the pixels. */
    clear();
    int set2 = version_font_draw(&target, 0, 0, 2, "0.8.4", 0x1234);
    clear();
    CHECK(set2 == 4 * version_font_draw(&target, 0, 0, 1, "0.8.4", 0x1234));

    /* Clipped at the edges: no write outside the buffer. */
    clear();
    CHECK(version_font_draw(&target, W - 6, H - 3, 1, "88", 0x1234) < version_font_draw(&target, 0, 0, 1, "88", 0x1234));
    clear();
    CHECK(version_font_draw(&target, -200, -200, 1, "Bosman", 0x1234) == 0);

    if (failures) fprintf(stderr, "%d check(s) failed\n", failures);
    else printf("version_font: all checks passed\n");
    return failures != 0;
}
