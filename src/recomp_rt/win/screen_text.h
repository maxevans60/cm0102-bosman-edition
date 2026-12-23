/* Pure logic of the screen fixes of 0.8.0 slice 18, without game memory, so that tests/screens can test it:
 * the text size rule, the rating bands, the texts of the assist and goal difference columns, and the
 * column layouts of the Player Ratings view, the league table and the squad list. columns.c, table_gd.c,
 * squad_columns.c and text_size.c apply them. */
#ifndef RECOMP_SCREEN_TEXT_H
#define RECOMP_SCREEN_TEXT_H

#include <stddef.h>
#include <stdint.h>

/* v times 1.2, rounded half up: the text sizes 9, 10, 14, 16, 18, 20 and 22 give 11, 12, 17, 19, 22, 24
 * and 26, the baselines 3, 4, 9 and 11 give 4, 5, 11 and 13. */
uint32_t screen_text_scale(uint32_t v);

/* The colour band of a match rating: 0 for no rating (below 1), 1 for 1 to 4, 2 for 5 and 6, 3 for 7,
 * 4 for 8 and more. */
int screen_rating_band(int rating);

/* rating_decimals: the text of a match rating from its points (+0x35 of a match record, the rating times 1000),
 * "6.4" or "10". The original rounds the points to the whole rating at 0x6ce4f7..0x6ce521: (points + 500) / 1000,
 * clamped to 1 to 10. The tenths are (points + 50) / 100, kept inside the tenths of that whole rating (whole - 0.5
 * to whole + 0.4), so 6450 to 6499 points show 6.4 for a rating of 6, and the text agrees with the whole rating and
 * its colour. Never below 1.0. Returns the length. */
size_t screen_rating_decimal(int points, char *buf, size_t size);

/* The text of the assist column for n assists: empty for none, "A" for each assist up to three, "Ax" and
 * the count above three. Returns the length. */
size_t screen_assist_text(int n, char *buf, size_t size);

/* The text of the GD column: "+12", "0" or "-5". Returns the length. */
size_t screen_gd_text(int goals_for, int goals_against, char *buf, size_t size);

/* Reads a text that holds one whole number (spaces round it are allowed, no sign). Returns 1 and sets *v
 * for such a text, else 0. */
int screen_count_text(const char *s, int *v);

/* Player Ratings view (0x722ed0): the original has 8 columns for each team: number, box, card box, gap,
 * name, event, rating and goals, with the weights 14, 1, 5, 1, 70, 21, 7, 7. The layout inserts an assist
 * column after the name and a condition column before the rating, and the small cards take 3 of the
 * 6 weight of the card box and the gap after it. */
typedef struct {
    int stride;              /* columns of one team */
    int assist, condition;   /* the column of each extra, or -1 */
    int rating;              /* the column of the rating */
    uint8_t move[8];         /* the new column of each original column of a team */
    uint8_t weights[10];     /* the weights of one team */
} RatingsLayout;

void screen_ratings_layout(int condition, int assists, int small_cards, RatingsLayout *l);

/* The league table (0x491380) has 11 columns, the club count in the weights array 4, 2, 16, 0 or 4, then
 * 4 for each of the seven number columns (played, won, drawn, lost, for, against, points). With the GD
 * column the points move from column 10 to column 11, and the new column gets the weight of the points. */
enum { TABLE_COLUMNS = 11, TABLE_GD_COLUMN = 10 };
void screen_table_weights(const uint8_t *in, uint8_t *out);   /* in: 11 weights, out: 12 */
int screen_table_column(int column);                          /* the new column of an original column */

/* The life of the table area of the GD column. The area is known from its create to the end of the table tab
 * build 0x491380, and not after it: a widget of another screen that gets the same area number must keep its
 * column. The build wrap calls screen_gd_end whether the build returned or unwound. */
typedef struct { int area; } TableGdLife;
void screen_gd_begin(TableGdLife *g);                          /* a new area create at the table site */
void screen_gd_area(TableGdLife *g, int area, int unwound);   /* its result */
void screen_gd_end(TableGdLife *g);                            /* the end of the build */
/* The column of a widget: the new column for a widget of the table area, else the column as it is. */
int screen_gd_widget_column(const TableGdLife *g, int widget_area, int column, int own_widget);

/* The squad list in the Position(s) view (0x456900): 8 columns, two halves of 4. The third half copies the
 * second. */
void screen_squad_weights(const uint8_t *in, uint8_t *out);   /* in: 8 weights, out: 12 */

/* The side bar's font for a text (side_bar.c): the largest of the fonts 3, 2 and 1 in which the text takes at most
 * two lines of width pixels, else 1. The game draws nothing of a word that is wider than its box, and cuts a third
 * line. measure gives the width of a text in a font. */
int screen_bar_font(const char *text, int width, int (*measure)(int font, const char *text));

#endif
