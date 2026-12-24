/* Unit check of src/recomp_rt/win/fnt_compose.c on small made-up glyphs. */
#include "fnt_compose.h"

#include <stdio.h>
#include <string.h>

#define H 5

static int failed;

/* A glyph from H rows of '#' and '.', all of the same length. */
static FntGlyph make(uint8_t *px, const char *const rows[H])
{
    int w = (int)strlen(rows[0]);
    memset(px, 0, (size_t)((w + 1) / 2 * H));
    for (int y = 0; y < H; y++)
        for (int x = 0; x < w; x++)
            if (rows[y][x] == '#') px[y * ((w + 1) / 2) + x / 2] |= (uint8_t)(x & 1 ? 15 : 0xf0);
    return (FntGlyph){w, px};
}

static void check(const char *what, const uint8_t *out, int w, const char *const want[H])
{
    uint8_t px[64 * H];
    FntGlyph g = make(px, want);
    if (w != g.w || memcmp(out, px, (size_t)((w + 1) / 2 * H))) {
        printf("FAIL %s: width %d\n", what, w);
        failed = 1;
    }
}

int main(void)
{
    static const char *const base[H] = {"....", "....", "####", ".##.", "####"};
    static const char *const plain[H] = {"....", "....", ".###", "##..", "###."};
    static const char *const marked[H] = {"#.#.", ".#..", ".###", "##..", "###."};
    static const char *const want_mark[H] = {"#.#.", ".#..", "####", ".##.", "####"};
    static const char *const o[H] = {"....", "####", "#..#", "#..#", "####"};
    static const char *const e[H] = {"...", "###", "##.", "#..", "###"};
    static const char *const want_join[H] = {"......", "######", "#..##.", "#..#..", "######"};
    static const char *const box[H] = {"###.", "#.#.", "#.#.", "#.#.", "###."};
    uint8_t a[64 * H], b[64 * H], c[64 * H], out[32 * FNT_HEIGHT_MAX];

    int w = fnt_mark(out, make(a, base), make(b, marked), make(c, plain), H);
    check("mark", out, w, want_mark);
    w = fnt_join(out, make(a, o), make(b, e), H);
    check("join", out, w, want_join);
    if (fnt_mark(out, make(a, base), make(b, plain), make(c, plain), H)) { printf("FAIL no mark\n"); failed = 1; }
    if (fnt_join(out, (FntGlyph){0, 0}, make(b, e), H)) { printf("FAIL no glyph\n"); failed = 1; }
    if (!fnt_is_box(make(a, box), H)) { printf("FAIL box\n"); failed = 1; }
    if (fnt_is_box(make(a, base), H) || fnt_is_box(make(a, e), H)) { printf("FAIL not a box\n"); failed = 1; }
    /* The Turkish marks, on glyphs of five rows. */
    static const char *const bar[H] = {"....", "....", ".##.", ".##.", ".##."};
    static const char *const two_dots[H] = {"#..#", "....", ".##.", ".##.", ".##."};
    static const char *const want_dot[H] = {".#..", "....", ".##.", ".##.", ".##."};
    static const char *const dotted[H] = {".#.", "...", ".#.", ".#.", ".#."};
    static const char *const want_dotless[H] = {"...", "...", ".#.", ".#.", ".#."};
    w = fnt_dot(out, make(a, bar), make(b, two_dots), make(c, bar), H);
    check("dot", out, w, want_dot);
    static const char *const small_x[H] = {"...", "...", "#.#", ".#.", "#.#"};
    w = fnt_dotless(out, make(a, dotted), make(b, small_x), H);
    check("dotless", out, w, want_dotless);
    static const char *const letter[H] = {"....", ".##.", ".##.", ".##.", "...."};
    static const char *const tailed[H] = {"....", ".##.", ".##.", ".##.", "..#."};
    w = fnt_cedilla(out, make(a, letter), make(b, tailed), make(c, letter), H);
    check("cedilla", out, w, tailed);
    static const char *const ringed[H] = {"###.", "###.", "....", "###.", "###."};
    static const char *const low[H] = {"....", "....", "....", "###.", "###."};
    static const char *const hat[H] = {".#..", "#.#.", "....", "###.", "###."};
    static const char *const want_breve[H] = {"....", "###.", "....", "###.", "###."};
    uint8_t d[64 * H], e2[64 * H];
    w = fnt_breve(out, make(a, low), make(b, ringed), make(c, low), make(d, hat), make(e2, low), H);
    check("breve", out, w, want_breve);
    if (fnt_dotless(out, make(a, bar), make(b, bar), H)) { printf("FAIL no dot\n"); failed = 1; }
    return failed;
}
