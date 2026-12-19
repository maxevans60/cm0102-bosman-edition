/* Test of the pure logic of the screen fixes of 0.8.0 slice 18 (src/recomp_rt/win/screen_text.c).
 * Usage: screen_text_test */
#include "screen_text.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(cond) do { if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } } while (0)

static void check_scale(void)
{
    static const uint32_t in[] = {3, 4, 9, 10, 11, 14, 15, 16, 18, 20, 21, 22, 24, 27, 39, 45};
    static const uint32_t out[] = {4, 5, 11, 12, 13, 17, 18, 19, 22, 24, 25, 26, 29, 32, 47, 54};
    for (size_t i = 0; i < sizeof in / sizeof in[0]; i++) CHECK(screen_text_scale(in[i]) == out[i]);
    CHECK(screen_text_scale(0) == 0);
}

static void check_bands(void)
{
    CHECK(screen_rating_band(-3) == 0 && screen_rating_band(0) == 0);
    CHECK(screen_rating_band(1) == 1 && screen_rating_band(4) == 1);
    CHECK(screen_rating_band(5) == 2 && screen_rating_band(6) == 2);
    CHECK(screen_rating_band(7) == 3);
    CHECK(screen_rating_band(8) == 4 && screen_rating_band(10) == 4 && screen_rating_band(255) == 4);
}

static void check_rating_decimal(void)
{
    char b[8];
    /* points, text: the whole rating of the original is (points + 500) / 1000, clamped to 1 to 10 (0x6ce4fb). */
    static const struct { int points; const char *text; } t[] = {
        {6449, "6.4"}, {6450, "6.4"}, {6499, "6.4"}, {6500, "6.5"}, {6549, "6.5"}, {6550, "6.6"}, {7000, "7.0"},
        {5450, "5.4"}, {5500, "5.5"}, {9449, "9.4"}, {9499, "9.4"}, {9500, "9.5"}, {9950, "10"}, {12000, "10"},
        {1000, "1.0"}, {0, "1.0"}, {-200, "1.0"}, {1449, "1.4"}, {1499, "1.4"}, {1500, "1.5"},
    };
    for (size_t i = 0; i < sizeof t / sizeof t[0]; i++) {
        screen_rating_decimal(t[i].points, b, sizeof b);
        if (strcmp(b, t[i].text)) printf("points %d: \"%s\", want \"%s\"\n", t[i].points, b, t[i].text);
        CHECK(!strcmp(b, t[i].text));
    }
    /* Every text rounds back to the whole rating of the original, so its colour band agrees. */
    for (int p = -500; p <= 11000; p++) {
        int whole = (p + 500) / 1000;
        whole = whole > 10 ? 10 : whole < 1 ? 1 : whole;
        screen_rating_decimal(p, b, sizeof b);
        double v = atof(b);
        int back = (int)(v + 0.5);
        if (back != whole) { printf("points %d: \"%s\" for the rating %d\n", p, b, whole); failures++; break; }
    }
}

static void check_texts(void)
{
    char b[16];
    CHECK(screen_assist_text(0, b, sizeof b) == 0 && !b[0]);
    CHECK(screen_assist_text(1, b, sizeof b) == 1 && !strcmp(b, "A"));
    CHECK(screen_assist_text(3, b, sizeof b) == 3 && !strcmp(b, "AAA"));
    CHECK(screen_assist_text(4, b, sizeof b) == 3 && !strcmp(b, "Ax4"));
    CHECK(screen_assist_text(12, b, sizeof b) == 4 && !strcmp(b, "Ax12"));
    CHECK(screen_assist_text(2, b, 2) == 1 && !strcmp(b, "A"));        /* cut to the room */
    CHECK(screen_assist_text(2, b, 0) == 0);
    CHECK(screen_gd_text(30, 18, b, sizeof b) == 3 && !strcmp(b, "+12"));
    CHECK(screen_gd_text(10, 10, b, sizeof b) == 1 && !strcmp(b, "0"));
    CHECK(screen_gd_text(3, 8, b, sizeof b) == 2 && !strcmp(b, "-5"));
    CHECK(screen_gd_text(100, 0, b, sizeof b) == 4 && !strcmp(b, "+100"));
    int v = -1;
    CHECK(screen_count_text("18", &v) && v == 18);
    CHECK(screen_count_text("  7 ", &v) && v == 7);
    CHECK(screen_count_text("0", &v) && v == 0);
    CHECK(!screen_count_text("", &v) && !screen_count_text("88%", &v) && !screen_count_text("-3", &v));
    CHECK(!screen_count_text("1 2", &v) && !screen_count_text("A", &v) && !screen_count_text("1234567", &v));
}

static int sum(const uint8_t *w, int n)
{
    int s = 0;
    for (int i = 0; i < n; i++) s += w[i];
    return s;
}

static void check_ratings_layout(void)
{
    RatingsLayout l;
    /* No extra: the original's eight columns and weights 14, 1, 5, 1, 70, 21, 7, 7. */
    screen_ratings_layout(0, 0, 0, &l);
    static const uint8_t orig[8] = {14, 1, 5, 1, 70, 21, 7, 7};
    CHECK(l.stride == 8 && l.assist == -1 && l.condition == -1 && l.rating == 6);
    CHECK(!memcmp(l.weights, orig, 8));
    for (int c = 0; c < 8; c++) CHECK(l.move[c] == c);
    /* The condition before the rating: the layout of match_columns, 14 1 5 1 60 21 12 7 7. */
    screen_ratings_layout(1, 0, 0, &l);
    static const uint8_t cond[9] = {14, 1, 5, 1, 60, 21, 12, 7, 7};
    CHECK(l.stride == 9 && l.condition == 6 && l.assist == -1 && l.rating == 7);
    CHECK(!memcmp(l.weights, cond, 9));
    static const uint8_t cond_move[8] = {0, 1, 2, 3, 4, 5, 7, 8};
    CHECK(!memcmp(l.move, cond_move, 8));
    /* The assist column after the name. */
    screen_ratings_layout(0, 1, 0, &l);
    static const uint8_t assist[9] = {14, 1, 5, 1, 62, 8, 21, 7, 7};
    CHECK(l.stride == 9 && l.assist == 5 && l.condition == -1 && l.rating == 7);
    CHECK(!memcmp(l.weights, assist, 9));
    static const uint8_t assist_move[8] = {0, 1, 2, 3, 4, 6, 7, 8};
    CHECK(!memcmp(l.move, assist_move, 8));
    /* Both, with small cards: the card box and the gap after it take 3 and 3. */
    screen_ratings_layout(1, 1, 1, &l);
    static const uint8_t all[10] = {14, 1, 3, 3, 52, 8, 21, 12, 7, 7};
    CHECK(l.stride == 10 && l.assist == 5 && l.condition == 7 && l.rating == 8);
    CHECK(!memcmp(l.weights, all, 10));
    static const uint8_t all_move[8] = {0, 1, 2, 3, 4, 6, 8, 9};
    CHECK(!memcmp(l.move, all_move, 8));
    /* Small cards keep the width of the first six columns' card box and gap together. */
    RatingsLayout a, b;
    screen_ratings_layout(0, 0, 0, &a);
    screen_ratings_layout(0, 0, 1, &b);
    CHECK(a.weights[2] + a.weights[3] == b.weights[2] + b.weights[3] && b.weights[2] == 3);
    CHECK(sum(a.weights, 8) == sum(b.weights, 8));
    /* Every extra weight comes out of the name: the new columns never leave the name below 40. */
    for (int m = 0; m < 8; m++) {
        screen_ratings_layout(m & 1, (m >> 1) & 1, (m >> 2) & 1, &l);
        CHECK(l.weights[l.move[4]] >= 40);
        for (int c = 1; c < 8; c++) CHECK(l.move[c] > l.move[c - 1] && l.move[c] < l.stride);
    }
}

static void check_table(void)
{
    const uint8_t in[TABLE_COLUMNS] = {4, 2, 16, 0, 4, 4, 4, 4, 4, 4, 4};
    uint8_t out[TABLE_COLUMNS + 1];
    screen_table_weights(in, out);
    static const uint8_t want[TABLE_COLUMNS + 1] = {4, 2, 16, 0, 4, 4, 4, 4, 4, 4, 4, 4};
    CHECK(!memcmp(out, want, sizeof want));
    const uint8_t in2[TABLE_COLUMNS] = {4, 2, 12, 4, 4, 5, 4, 4, 4, 6, 9};
    screen_table_weights(in2, out);
    CHECK(!memcmp(out, in2, 10) && out[10] == 9 && out[11] == 9);
    for (int c = 0; c < TABLE_GD_COLUMN; c++) CHECK(screen_table_column(c) == c);
    CHECK(screen_table_column(10) == 11);
}

static void check_gd_life(void)
{
    TableGdLife g;
    screen_gd_begin(&g);
    CHECK(screen_gd_widget_column(&g, 5, 10, 0) == 10);              /* no area yet: nothing moves */
    screen_gd_area(&g, 5, 0);
    CHECK(screen_gd_widget_column(&g, 5, 9, 0) == 9);                 /* before the GD column */
    CHECK(screen_gd_widget_column(&g, 5, 10, 0) == 11);               /* Pts moves */
    CHECK(screen_gd_widget_column(&g, 6, 10, 0) == 10);               /* another area keeps its column */
    CHECK(screen_gd_widget_column(&g, 5, 10, 1) == 10);               /* the runtime's own widget stays */
    CHECK(screen_gd_widget_column(&g, 5, 11, 0) == 11);               /* past the table: untouched */
    screen_gd_end(&g);                                                /* the build ended */
    CHECK(g.area == -1 && screen_gd_widget_column(&g, 5, 10, 0) == 10);
    screen_gd_area(&g, 7, 1);                                         /* an unwound create leaves no area */
    CHECK(g.area == -1 && screen_gd_widget_column(&g, 7, 10, 0) == 10);
    screen_gd_area(&g, 7, 0);                                         /* a new build starts again */
    screen_gd_begin(&g);
    CHECK(g.area == -1);
}

static void check_squad(void)
{
    const uint8_t in[8] = {8, 30, 12, 10, 6, 28, 12, 9};
    uint8_t out[12];
    screen_squad_weights(in, out);
    static const uint8_t want[12] = {8, 30, 12, 10, 6, 28, 12, 9, 6, 28, 12, 9};
    CHECK(!memcmp(out, want, 12));
}

static int fixed_width(int font, const char *s) { return (int)strlen(s) * (font == 3 ? 10 : font == 2 ? 7 : 6); }

/* The side bar's font: the largest in which a text fits in two lines. */
static void check_bar_font(void)
{
    CHECK(screen_bar_font("Find", 127, fixed_width) == 3);
    CHECK(screen_bar_font("Continue Game", 127, fixed_width) == 3);          /* two lines */
    CHECK(screen_bar_font("Competitions & x", 127, fixed_width) == 3);        /* two lines */
    CHECK(screen_bar_font("International", 127, fixed_width) == 2);          /* 130 pixels in font 3: drew nothing */
    CHECK(screen_bar_font("Competitionsxxxxxxxxxx", 127, fixed_width) == 1);   /* fits in no font */
    CHECK(screen_bar_font("Saturday\n14.7.01 AM", 127, fixed_width) == 3);
    CHECK(screen_bar_font("Saturday\nWed 14.12.01 EVE", 127, fixed_width) == 2); /* three lines in font 3 */
    CHECK(screen_bar_font("", 127, fixed_width) == 3);
}

int main(void)
{
    check_scale();
    check_bands();
    check_rating_decimal();
    check_texts();
    check_ratings_layout();
    check_table();
    check_gd_life();
    check_squad();
    check_bar_font();
    if (failures) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("screen_text_test: all checks passed\n");
    return 0;
}
