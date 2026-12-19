/* The pure logic of the screen fixes of slice 18 (screen_text.h). */
#include "screen_text.h"

#include <stdio.h>
#include <string.h>

uint32_t screen_text_scale(uint32_t v)
{
    return (v * 12u + 5u) / 10u;
}

int screen_rating_band(int rating)
{
    if (rating < 1) return 0;
    if (rating <= 4) return 1;
    if (rating <= 6) return 2;
    return rating == 7 ? 3 : 4;
}

size_t screen_rating_decimal(int points, char *buf, size_t size)
{
    if (!size) return 0;
    int whole = (points + 500) / 1000;                 /* 0x6ce4fb..0x6ce510: add 0x1f4, signed divide by 1000 */
    if (whole > 10) whole = 10;                        /* 0x6ce512..0x6ce519 */
    if (whole < 1) whole = 1;                          /* 0x6ce51c..0x6ce521 */
    int tenths = (points + 50) / 100, lo = whole * 10 - 5, hi = whole * 10 + 4;
    if (tenths < lo) tenths = lo;
    if (tenths > hi) tenths = hi;
    if (tenths < 10) tenths = 10;
    if (tenths >= 100) snprintf(buf, size, "10");
    else snprintf(buf, size, "%d.%d", tenths / 10, tenths % 10);
    return strlen(buf);
}

size_t screen_assist_text(int n, char *buf, size_t size)
{
    if (!size) return 0;
    if (n < 1) buf[0] = 0;
    else if (n <= 3) snprintf(buf, size, "%.*s", n, "AAA");
    else snprintf(buf, size, "Ax%d", n);
    return strlen(buf);
}

size_t screen_gd_text(int goals_for, int goals_against, char *buf, size_t size)
{
    if (!size) return 0;
    int d = goals_for - goals_against;
    if (d > 0) snprintf(buf, size, "+%d", d);
    else snprintf(buf, size, "%d", d);
    return strlen(buf);
}

int screen_count_text(const char *s, int *v)
{
    int n = 0, x = 0;
    while (*s == ' ') s++;
    for (; *s >= '0' && *s <= '9' && n < 6; s++, n++) x = x * 10 + (*s - '0');
    while (*s == ' ') s++;
    if (!n || *s) return 0;
    *v = x;
    return 1;
}

void screen_ratings_layout(int condition, int assists, int small_cards, RatingsLayout *l)
{
    int name = 70 - (condition ? 10 : 0) - (assists ? 8 : 0);
    int next = 0;
    memset(l, 0, sizeof *l);
    l->assist = l->condition = -1;
    uint8_t *w = l->weights;
    for (int c = 0; c < 8; c++) {
        if (c == 5 && assists) { l->assist = next; w[next++] = 8; }
        if (c == 6 && condition) { l->condition = next; w[next++] = 12; }
        l->move[c] = (uint8_t)next;
        static const uint8_t plain[8] = {14, 1, 5, 1, 0, 21, 7, 7};
        int weight = plain[c];
        if (c == 2 && small_cards) weight = 3;
        if (c == 3 && small_cards) weight = 3;
        if (c == 4) weight = name;
        w[next++] = (uint8_t)weight;
    }
    l->stride = next;
    l->rating = l->move[6];
}

void screen_table_weights(const uint8_t *in, uint8_t *out)
{
    memcpy(out, in, TABLE_GD_COLUMN);
    out[TABLE_GD_COLUMN] = in[TABLE_GD_COLUMN];
    out[TABLE_GD_COLUMN + 1] = in[TABLE_GD_COLUMN];
}

int screen_table_column(int column)
{
    return column >= TABLE_GD_COLUMN ? column + 1 : column;
}

void screen_gd_begin(TableGdLife *g) { g->area = -1; }

void screen_gd_area(TableGdLife *g, int area, int unwound) { g->area = unwound ? -1 : area; }

void screen_gd_end(TableGdLife *g) { g->area = -1; }

int screen_gd_widget_column(const TableGdLife *g, int widget_area, int column, int own_widget)
{
    if (g->area < 0 || own_widget || widget_area != g->area || column < 0 || column >= TABLE_COLUMNS) return column;
    return screen_table_column(column);
}

void screen_squad_weights(const uint8_t *in, uint8_t *out)
{
    memcpy(out, in, 8);
    memcpy(out + 8, in + 4, 4);
}

/* The lines of a text wrapped at the spaces (and at "\n") to the width, 99 when a word is wider than it. */
static int wrapped_lines(const char *text, int font, int width, int (*measure)(int font, const char *text))
{
    char line[128] = "";
    int lines = 0;
    while (*text) {
        size_t n = strcspn(text, " \n");
        char word[128], joined[260];
        snprintf(word, sizeof word, "%.*s", (int)(n < sizeof word ? n : sizeof word - 1), text);
        snprintf(joined, sizeof joined, "%s%s%s", line, line[0] ? " " : "", word);
        if (n && measure(font, word) > width) return 99;
        if (!line[0] || measure(font, joined) > width) {
            lines++;
            snprintf(line, sizeof line, "%s", word);
        } else snprintf(line, sizeof line, "%s", joined);
        text += n;
        if (*text == '\n') line[0] = 0;
        if (*text) text++;
    }
    return lines;
}

int screen_bar_font(const char *text, int width, int (*measure)(int font, const char *text))
{
    for (int font = 3; font > 1; font--)
        if (wrapped_lines(text, font, width, measure) <= 2) return font;
    return 1;
}
