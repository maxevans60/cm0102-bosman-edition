#include "fnt_compose.h"

#include <string.h>

static int get(FntGlyph g, int x, int y)
{
    uint8_t b = g.px[y * ((g.w + 1) / 2) + x / 2];
    return x & 1 ? b & 15 : b >> 4;
}

/* Puts g on out (width w) at column dx; where both have ink, the darker pixel stays. */
static void put(uint8_t *out, int w, FntGlyph g, int dx, int rows)
{
    for (int y = 0; y < rows; y++)
        for (int x = 0; x < g.w; x++) {
            uint8_t *b = &out[y * ((w + 1) / 2) + (x + dx) / 2];
            int shift = (x + dx) & 1 ? 0 : 4, v = get(g, x, y);
            if (v > ((*b >> shift) & 15)) *b = (uint8_t)((*b & ~(15 << shift)) | v << shift);
        }
}

/* The first and the last column with ink in rows [from, to); 0 when there is none. */
static int columns(FntGlyph g, int from, int to, int *first, int *last)
{
    *first = g.w; *last = -1;
    for (int y = from; y < to; y++)
        for (int x = 0; x < g.w; x++)
            if (get(g, x, y)) {
                if (x < *first) *first = x;
                if (x > *last) *last = x;
            }
    return *last >= 0;
}

static int top_row(FntGlyph g, int height)
{
    int first, last, y = 0;
    while (y < height && !columns(g, y, y + 1, &first, &last)) y++;
    return y;
}

static int usable(FntGlyph g, int height)
{
    return g.px && g.w > 0 && g.w <= FNT_WIDTH_MAX && height > 0 && height <= FNT_HEIGHT_MAX;
}

int fnt_is_box(FntGlyph g, int height)
{
    int a, b, c, d;
    if (!usable(g, height) || !columns(g, 0, height, &a, &b)) return 0;
    int top = top_row(g, height), bottom = height - 1;
    while (!columns(g, bottom, bottom + 1, &c, &d)) bottom--;
    if (b - a < 2 || bottom - top < 3) return 0;
    for (int x = a; x <= b; x++)
        if (!get(g, x, top) || !get(g, x, bottom)) return 0;
    for (int y = top; y <= bottom; y++)
        if (!get(g, a, y) || !get(g, b, y)) return 0;
    for (int y = top + 2; y <= bottom - 2; y++)
        if (get(g, (a + b) / 2, y)) return 0;
    return 1;
}

int fnt_mark(uint8_t *out, FntGlyph base, FntGlyph marked, FntGlyph plain, int height)
{
    if (!usable(base, height) || !usable(marked, height) || !usable(plain, height)) return 0;
    int rows = top_row(plain, height), a, b, c, d;
    if (!columns(marked, 0, rows, &a, &b) || !columns(base, 0, height, &c, &d)) return 0;
    int dx = (c + d - a - b) / 2;                   /* the mark over the middle of the base */
    if (dx < -a) dx = -a;
    int w = base.w > b + dx + 1 ? base.w : b + dx + 1;
    if (w > FNT_WIDTH_MAX) return 0;
    memset(out, 0, (size_t)((w + 1) / 2 * height));
    put(out, w, base, 0, height);
    /* Only the mark itself: its columns a to b, which dx keeps inside out. */
    for (int y = 0; y < rows; y++)
        for (int x = a; x <= b; x++) {
            uint8_t *p = &out[y * ((w + 1) / 2) + (x + dx) / 2];
            int shift = (x + dx) & 1 ? 0 : 4, v = get(marked, x, y);
            if (v > ((*p >> shift) & 15)) *p = (uint8_t)((*p & ~(15 << shift)) | v << shift);
        }
    return w;
}

static int bottom_row(FntGlyph g, int height)
{
    int first, last, y = height - 1;
    while (y >= 0 && !columns(g, y, y + 1, &first, &last)) y--;
    return y;
}

/* base on out, with the ink of mark at the rows [from, to) and columns [a, b], moved dy rows down and put with the
 * column a + dx. Widens out when the mark goes over the right edge. Returns the width, or 0. */
static int stamp(uint8_t *out, FntGlyph base, FntGlyph mark, int from, int to, int a, int b, int dx, int dy,
                 int height)
{
    if (dx < -a) dx = -a;
    int w = base.w > b + dx + 1 ? base.w : b + dx + 1;
    if (w > FNT_WIDTH_MAX) return 0;
    memset(out, 0, (size_t)((w + 1) / 2 * height));
    put(out, w, base, 0, height);
    for (int y = from; y < to; y++)
        for (int x = a; x <= b; x++) {
            int v = get(mark, x, y);
            if (!v || y + dy < 0 || y + dy >= height) continue;
            uint8_t *p = &out[(y + dy) * ((w + 1) / 2) + (x + dx) / 2];
            int shift = (x + dx) & 1 ? 0 : 4;
            if (v > ((*p >> shift) & 15)) *p = (uint8_t)((*p & ~(15 << shift)) | v << shift);
        }
    return w;
}

int fnt_dot(uint8_t *out, FntGlyph base, FntGlyph dotted, FntGlyph plain, int height)
{
    if (!usable(base, height) || !usable(dotted, height) || !usable(plain, height)) return 0;
    int rows = top_row(plain, height), top = top_row(dotted, height), a, b, c, d;
    if (top >= rows || !columns(dotted, top, rows, &a, &b) || !columns(base, 0, height, &c, &d)) return 0;
    /* The left dot: the first run of columns with ink. */
    int end = a, x, y;
    while (end < b) {
        for (x = end + 1, y = top; y < rows && !get(dotted, x, y); y++) {}
        if (y == rows) break;
        end = x;
    }
    /* In the narrow fonts the two dots touch: a dot is not wider than the letter under it. */
    int e, f;
    if (!columns(plain, 0, height, &e, &f)) return 0;
    if (end - a > f - e) end = a + f - e;
    return stamp(out, base, dotted, top, rows, a, end, (c + d - a - end) / 2, 0, height);
}

int fnt_dotless(uint8_t *out, FntGlyph g, FntGlyph x, int height)
{
    if (!usable(g, height) || !usable(x, height)) return 0;
    /* The dot ends above the small letters. A small font has no blank row under it, so x gives the height. */
    int y = top_row(x, height);
    if (y >= height || top_row(g, height) >= y || bottom_row(g, height) < y) return 0;
    memset(out, 0, (size_t)((g.w + 1) / 2 * height));
    memcpy(out + y * ((g.w + 1) / 2), g.px + y * ((g.w + 1) / 2), (size_t)((g.w + 1) / 2 * (height - y)));
    return g.w;
}

int fnt_breve(uint8_t *out, FntGlyph base, FntGlyph ringed, FntGlyph plain, FntGlyph accented, FntGlyph unaccented,
              int height)
{
    if (!usable(base, height) || !usable(ringed, height) || !usable(plain, height) || !usable(accented, height) ||
        !usable(unaccented, height))
        return 0;
    int rows = top_row(plain, height), top = top_row(ringed, height), over = top_row(unaccented, height), a, b, c, d;
    if (top >= rows || top_row(accented, height) >= over) return 0;
    /* The last row of the ring and of the accent above their letters, with the blank rows between left out. */
    int end = rows, accent_end = over;
    while (end > top && !columns(ringed, end - 1, end, &a, &b)) end--;
    while (accent_end > 0 && !columns(accented, accent_end - 1, accent_end, &a, &b)) accent_end--;
    int from = top + (end - top) / 2;                           /* the lower half */
    if (!columns(ringed, from, end, &a, &b) || !columns(base, 0, height, &c, &d)) return 0;
    return stamp(out, base, ringed, from, end, a, b, (c + d - a - b) / 2, accent_end - end, height);
}

int fnt_cedilla(uint8_t *out, FntGlyph base, FntGlyph marked, FntGlyph plain, int height)
{
    if (!usable(base, height) || !usable(marked, height) || !usable(plain, height)) return 0;
    int from = bottom_row(plain, height) + 1, to = bottom_row(marked, height) + 1, a, b, c, d, e, f;
    if (from >= to || !columns(marked, from, to, &a, &b) || !columns(plain, 0, height, &c, &d) ||
        !columns(base, 0, height, &e, &f))
        return 0;
    return stamp(out, base, marked, from, to, a, b, (e + f - c - d) / 2, bottom_row(base, height) - (from - 1), height);
}

int fnt_join(uint8_t *out, FntGlyph left, FntGlyph right, int height)
{
    if (!usable(left, height) || !usable(right, height)) return 0;
    int a, b, c, d;
    if (!columns(left, 0, height, &a, &b) || !columns(right, 0, height, &c, &d)) return 0;
    /* The stem: the first run of ink in the middle row of the left letter. */
    int y = (top_row(left, height) + height) / 2, stem = 0;
    while (y > 0 && !columns(left, y, y + 1, &c, &d)) y--;
    columns(left, y, y + 1, &c, &d);
    while (c + stem < left.w && get(left, c + stem, y) >= 8) stem++;
    columns(right, 0, height, &c, &d);
    int dx = b + 1 - (stem ? stem : 1) - c;
    if (dx < 0) dx = 0;
    int w = dx + right.w > left.w ? dx + right.w : left.w;
    if (w > FNT_WIDTH_MAX) return 0;
    memset(out, 0, (size_t)((w + 1) / 2 * height));
    put(out, w, left, 0, height);
    put(out, w, right, dx, height);
    return w;
}
