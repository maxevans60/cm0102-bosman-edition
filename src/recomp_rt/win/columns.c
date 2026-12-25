/* Attribute colours (#19), match columns (#23) and condition and morale colours (#29). */
#include "win.h"
#include "native.h"
#include "options.h"
#include "screen_text.h"
#include "attr_scheme.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const uint32_t rt_site_profile_value;
extern const uint32_t rt_site_profile_name;
extern const uint32_t rt_site_squad_attribute;
extern const uint32_t rt_site_tactics_area;
extern const uint32_t rt_site_tactics_area_heading;
extern const uint32_t rt_site_tactics_status;
extern const uint32_t rt_site_ratings_area;

/* The colours of the bands, RGB565, light enough for the dark backgrounds of the game. */
#define COLOUR_LOW 0xFA8Au       /* 1 to 5: red (255, 80, 80) */
#define COLOUR_MID 0xFD84u       /* 6 to 10: amber (255, 176, 32) */
#define COLOUR_GOOD 0xA70Cu      /* 11 to 15: light green (160, 224, 96) */
#define COLOUR_TOP 0x37E6u       /* 16 to 20: bright green (48, 255, 48) */

/* The condition and morale bands use red, amber and bright green. */
static uint32_t condition_colour(int percent)
{
    return percent < 75 ? COLOUR_LOW : percent < 90 ? COLOUR_MID : COLOUR_TOP;
}

#define SCREENS 0xb74450u        /* the screen stack, this of 0x804100, 0x801c70, 0x7ff010 */
#define LABEL_CREATE 0x804100u   /* thiscall (area, column, row, style, colour, text_flags, font, text_colour,
                                  * text): the widget number in ax */
#define SET_TEXT 0x801c70u       /* thiscall (widget, text) */
#define NODE_SLOT 0x7ff010u      /* thiscall (slot): the value of a slot of the current screen node */
#define WIDGETS 0xb77c94u + 0xba95eu   /* the widgets of screen manager 0 (names.c) */
#define WIDGET_SIZE 0x18cu
#define MAX_WIDGETS 1200
#define YELLOW 0xaebdecu         /* the colour globals of the original */
#define GREY 0xae317eu
#define PERSONS 0xae23bcu        /* pointer to the person records, 0x6e bytes each */
#define MATCH 0xb67a64u          /* pointer to the match being played: the object at +4 of the tactics object
                                  * (0x8aafd0). */

/* Scratch text and the column weights: the end of the game's text buffer 0xde1f64 (2000 bytes or more, 0x53ee50 gets
 * 2000 as its size). */
#define SCRATCH (0xde1f64u + 1600u)
#define SCRATCH_SIZE 256u

/* The attribute colour of a text that is a whole number 1 to 20, or 0 for any other text. */
static uint32_t attribute_colour(const char *s)
{
    int v = 0, n = 0;
    while (*s == ' ') s++;
    for (; *s >= '0' && *s <= '9' && n < 3; s++, n++) v = v * 10 + (*s - '0');
    while (*s == ' ') s++;
    if (!n || *s) return 0;
    return columns_attribute_colour(v);
}

/* The attribute colour of a value 1 to 20, or 0 for any other value, in the scheme of the option attribute_colours
 * (attr_scheme.h; 0 with Off). */
uint32_t columns_attribute_colour(int v)
{
    return attr_scheme_colour(options_enum(OPT_ATTRIBUTE_COLOURS), v);
}

/* Calls of the game's functions. Each keeps the registers of the caller. */
static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t call_cdecl(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t node_slot(int n)
{
    uint32_t a[1] = {(uint32_t)n};
    return call_this(NODE_SLOT, SCREENS, 1, a);
}

static int label(int area, int column, int row, uint32_t text_flags, uint32_t font, uint32_t colour, const char *text)
{
    win_put_str(SCRATCH, text, SCRATCH_SIZE);
    uint32_t a[9] = {(uint32_t)area, (uint32_t)column, (uint32_t)row, 1, 0, text_flags, font, colour, SCRATCH};
    return (int16_t)call_this(LABEL_CREATE, SCREENS, 9, a);
}

static int columns_wanted(void)
{
    static int classic = -1;
    if (classic < 0) {
        const char *v = getenv("RECOMP_COLUMNS_CLASSIC");
        classic = v && *v == '1';
    }
    return options_bool(OPT_MATCH_COLUMNS) && (rt_screen_w > 800u || classic);
}

/* --- Column moves: while a screen builds, the widgets of one area get new column numbers. --- */

static struct {
    int pending;             /* the next area create of the site gets the new columns */
    int area;                /* the area, or -1 */
    int columns;             /* the original's column count */
    const uint8_t *move;     /* new column of each original column */
    const uint8_t *weights;  /* the new weights */
    int new_columns;
} cols = {0, -1, 0, NULL, NULL, 0};

static uint8_t scratch_saved[SCRATCH_SIZE];
static void scratch_keep(void) { memcpy(scratch_saved, g_mem + SCRATCH, SCRATCH_SIZE); }
static void scratch_restore(void) { memcpy(g_mem + SCRATCH, scratch_saved, SCRATCH_SIZE); }

/* Tactics list, 9 columns: number, three boxes, name, the instruction or substitution column, status, rating, goals.
 * */
static const uint8_t tactics_move[9] = {0, 1, 2, 3, 4, 5, 6, 9, 10};
static const uint8_t tactics_weights[11] = {14, 1, 5, 1, 52, 10, 14, 26, 13, 8, 7};
enum { TACTICS_POSITIONS = 7, TACTICS_CONDITION = 8 };

/* Tactics positions (#48): the Condition view (node slot 10 = 2), in and out of a match, in every mode. */
static const uint8_t condition_move[9] = {0, 1, 2, 3, 4, 5, 6, 8, 9};
static const uint8_t condition_weights[10] = {14, 1, 5, 1, 52, 10, 14, 26, 13, 7};
static const uint8_t condition_weights_classic[10] = {12, 1, 4, 0, 45, 11, 17, 22, 13, 1};

static int tactics_condition_view(void)
{
    if (!options_bool(OPT_MATCH_COLUMNS) || (int8_t)node_slot(10) != 2) return 0;
    cols.pending = 1;
    cols.columns = 9;
    cols.move = condition_move;
    cols.weights = rt_screen_w > 800u ? condition_weights : condition_weights_classic;
    cols.new_columns = 10;
    return 1;
}

/* Player Ratings, 8 columns per team: number, box, card box, gap, name, event, rating, goals. */
static uint8_t ratings_move[16];
static uint8_t ratings_weights[20];
static RatingsLayout ratings_layout;

/* Called by the area create wrap (display.c) before the original: the call sites of the two lists get
 * the new column count and weights. */
void columns_area_before(void)
{
    uint32_t ret = rd32(g_mem, cpu.esp);
    if (!cols.pending || (ret != rt_site_tactics_area && ret != rt_site_tactics_area_heading &&
                          ret != rt_site_ratings_area)) return;
    if ((int)rt_arg(4) != cols.columns) { cols.pending = 0; return; }
    scratch_keep();
    for (int i = 0; i < cols.new_columns; i++) wr8(g_mem, SCRATCH + (uint32_t)i, cols.weights[i]);
    wr32(g_mem, cpu.esp + 4 + 4 * 4, (uint32_t)cols.new_columns);
    wr32(g_mem, cpu.esp + 4 + 4 * 5, SCRATCH);
    cols.pending = 2;
}

/* Called by the area create wrap after the original, with the new area. */
void columns_area_after(int area, int unwound)
{
    if (cols.pending != 2) return;
    scratch_restore();
    cols.pending = 0;
    if (!unwound) cols.area = area;
}

/* Called by the widget create wrap (display.c) before the original: a widget of the moved area gets its new column.
 * */
void columns_widget_before(void)
{
    if (cols.area < 0 || (int16_t)rt_arg(17) != cols.area) return;
    uint32_t c = rt_arg(5);
    if (c < (uint32_t)cols.columns) wr32(g_mem, cpu.esp + 4 + 4 * 5, cols.move[c]);
}

static void columns_off(void) { cols.pending = 0; cols.area = -1; }

/* --- The tactics screen. --- */

typedef struct { int row, index; uint32_t tactics; } TacticsRow;
static TacticsRow tactics_rows[24];
static int tactics_count, tactics_building;

void o_008aadb0(void);

/* The status text of a player, thiscall on the tactics object (index, text, size, colour out, live). */
RT_WRAP(008aadb0, tactics_status)
{
    if (tactics_building && cols.area >= 0 && rd32(g_mem, cpu.esp) == rt_site_tactics_status &&
        tactics_count < 24) {
        TacticsRow *r = &tactics_rows[tactics_count++];
        r->row = (int)cpu.ebp;
        r->index = (int8_t)cpu.esi;
        r->tactics = cpu.ecx;
    }
    o_008aadb0();
}

/* The new labels already have their new columns: the column moves end before them. */
static void tactics_add_labels(int area, int with_condition)
{
    scratch_keep();
    for (int i = 0; i < tactics_count; i++) {
        TacticsRow *r = &tactics_rows[i];
        uint32_t a2[2] = {(uint32_t)r->index, 0}, a3[3] = {(uint32_t)r->index, 0, 0};
        uint32_t on_pitch = call_this(0x8aa9d0u, r->tactics, 3, a3);
        uint32_t colour = rd16(g_mem, on_pitch ? YELLOW : GREY);
        uint32_t player = call_this(0x8ab480u, r->tactics, 2, a2);
        if (player && rd32(g_mem, player + 0x61)) {
            wr8(g_mem, SCRATCH, 0);
            uint32_t p[4] = {rd32(g_mem, player + 0x61), SCRATCH, SCRATCH_SIZE, 1};
            call_cdecl(0x53ee50u, 4, p);
            char text[64];
            snprintf(text, sizeof text, "%s", win_str(SCRATCH));
            label(area, TACTICS_POSITIONS, r->row, 1, 1, colour, text);
        }
        int condition = with_condition ? (int8_t)call_this(0x8aafd0u, r->tactics, 2, a2) : 0;
        if (condition) {
            char text[16];
            if (condition < 1) snprintf(text, sizeof text, "Inj");
            else snprintf(text, sizeof text, "%d%%", condition);
            label(area, TACTICS_CONDITION, r->row, 0xc, 1, colour, text);
        }
    }
    scratch_restore();
}

void o_00899ea0(void);

/* The tactics screen build, a screen node function. */
RT_WRAP(00899ea0, tactics_build)
{
    columns_off();
    tactics_count = 0;
    int condition_view = tactics_condition_view();
    if (!condition_view && columns_wanted() && (int8_t)node_slot(10) == 6) {
        cols.pending = 1;
        cols.columns = 9;
        cols.move = tactics_move;
        cols.weights = tactics_weights;
        cols.new_columns = 11;
    }
    tactics_building = 1;
    o_00899ea0();
    tactics_building = 0;
    int area = cols.area;
    columns_off();
    if (!rt_unwinding && area >= 0) tactics_add_labels(area, !condition_view);
    if (!rt_unwinding) tactics_pick_built();      /* saved teams in the Tactics menu (tactics_pick.c) */
}

/* --- The Player Ratings view. --- */

static struct {
    int area;
    int widget[2][20];          /* the condition labels */
    int assist[2][20];          /* the assist labels */
    uint32_t summary;
    RatingsLayout layout;
} ratings = {-1, {{0}}, {{0}}, 0, {0}};

/* The condition of the player in a row of the view, in per cent, or -1. */
static int ratings_condition(int team, int row)
{
    uint32_t rec = ratings.summary + 0x190u + (uint32_t)team * 0x625u + (uint32_t)row * 0x49u;
    if (rd8(g_mem, rec + 0x1d) == 0xfb) return -1;
    int32_t id = (int32_t)rd32(g_mem, rec);
    if (id < 0) return -1;      /* players of clubs outside the chosen leagues have a number past the person count
                                 * (0x7231bb), so there is no upper limit here. */
    uint32_t person = rd32(g_mem, PERSONS) + (uint32_t)id * 0x6eu;
    uint32_t match = rd32(g_mem, MATCH);
    if (!match) return -1;
    for (uint32_t k = 0; k < 40; k++) {
        uint32_t m = match + 0x4796u + k * 0x1beu;
        if (rd8(g_mem, m + 0x19) == 0xfb || rd32(g_mem, m + 0x69) != person) continue;
        uint32_t bits = rd32(g_mem, m + 0x4d);
        float f;
        memcpy(&f, &bits, 4);
        double v = f * 0.01;
        return v < 0 ? 0 : (int)v;   /* the original truncates (__ftol) */
    }
    return -1;
}

/* The text of a rating from the rating points: screen_rating_decimal (screen_text.c). */
static void decimal_text(int points, char *out, size_t room) { screen_rating_decimal(points, out, room); }

/* rating_decimals: the rating points of the player in a row of the view, or -1. */
static int ratings_points(int team, int row)
{
    uint32_t rec = ratings.summary + 0x190u + (uint32_t)team * 0x625u + (uint32_t)row * 0x49u;
    int32_t id = (int32_t)rd32(g_mem, rec);
    uint32_t match = rd32(g_mem, MATCH);
    if (rd8(g_mem, rec + 0x1d) == 0xfb || id < 0 || !match) return -1;
    uint32_t person = rd32(g_mem, PERSONS) + (uint32_t)id * 0x6eu;
    for (uint32_t k = 0; k < 40; k++) {
        uint32_t m = match + 0x4796u + k * 0x1beu;
        if (rd8(g_mem, m + 0x19) == 0xfb || rd32(g_mem, m + 0x69) != person) continue;
        return g_mem[m + 0x1b] == rd8(g_mem, rec + 0x35) ? (int16_t)rd16(g_mem, m + 0x35) : -1;
    }
    return -1;
}

static int widget_ok(int w, int column, int row)
{
    if (w < 0 || w >= MAX_WIDGETS) return 0;
    uint32_t a = WIDGETS + WIDGET_SIZE * (uint32_t)w;
    return (int16_t)rd16(g_mem, a + 0x7a) == ratings.area && (int32_t)rd32(g_mem, a + 0x20) == column &&
           (int32_t)rd32(g_mem, a + 0x24) == row;
}

#define SUMMARY_ROW(team, row) (ratings.summary + 0x190u + (uint32_t)(team) * 0x625u + (uint32_t)(row) * 0x49u)
#define RATING_BASE_SLOT 0xdu       /* the widget number of the first row's number label (0x722ed0 calls 0x7ff270 at 0x7230c5) */
#define LIGHT_CYAN 0xaebde8u

/* The colour of a match rating, or 0 for none. */
static uint32_t rating_colour(int rating)
{
    switch (screen_rating_band(rating)) {
    case 1: return COLOUR_LOW;
    case 2: return COLOUR_MID;
    case 3: return COLOUR_GOOD;
    case 4: return COLOUR_TOP;
    default: return 0;
    }
}

static void set_text(int w, const char *text)
{
    win_put_str(SCRATCH, text, SCRATCH_SIZE);
    uint32_t a[2] = {(uint32_t)w, SCRATCH};
    call_this(SET_TEXT, SCREENS, 2, a);
}

/* Rating colours. */
static void ratings_colour(int team, int row, int colours, int decimals)
{
    uint32_t rec = SUMMARY_ROW(team, row);
    if (rd8(g_mem, rec + 0x1d) == 0xfb) return;
    if (row >= 11 && rd8(g_mem, rec + 0x32) >= 0x80) return;
    int rating = rd8(g_mem, rec + 0x35);
    uint32_t colour = colours ? rating_colour(rating) : 0;
    int points = decimals ? ratings_points(team, row) : -1;
    if (!colour && points < 0) return;
    uint32_t base = node_slot(RATING_BASE_SLOT);
    int w = (int)base + (team * 20 + row) * 7 + 5;
    if (!widget_ok(w, team * ratings.layout.stride + ratings.layout.rating, row)) return;
    if (colour) wr16(g_mem, WIDGETS + WIDGET_SIZE * (uint32_t)w + 0x78, (uint16_t)colour);
    char text[8];
    if (points >= 0) decimal_text(points, text, sizeof text);
    else snprintf(text, sizeof text, "%d", rating);
    set_text(w, text);
}

/* Assist icons (issue 103): the assists of a player in the match are the byte at record + 0x27. */
static int ratings_assists(int team, int row)
{
    uint32_t rec = SUMMARY_ROW(team, row);
    if (rd8(g_mem, rec + 0x1d) == 0xfb) return 0;
    return rd8(g_mem, rec + 0x27);
}

static void ratings_refresh(void)
{
    if (ratings.area < 0) return;
    const RatingsLayout *l = &ratings.layout;
    scratch_keep();
    for (int team = 0; team < 2; team++)
        for (int row = 0; row < 20; row++) {
            if (l->condition >= 0) {
                int w = ratings.widget[team][row];
                if (!widget_ok(w, team * l->stride + l->condition, row)) {
                    ratings.area = -1;
                    scratch_restore();
                    return;
                }
                int c = ratings_condition(team, row);
                char text[16] = "";
                if (c >= 0) snprintf(text, sizeof text, "%d%%", c);
                if (c >= 0 && options_bool(OPT_CONDITION_COLOURS))
                    wr16(g_mem, WIDGETS + WIDGET_SIZE * (uint32_t)w + 0x78, (uint16_t)condition_colour(c));
                set_text(w, text);
            }
            if (l->assist >= 0) {
                int w = ratings.assist[team][row];
                if (!widget_ok(w, team * l->stride + l->assist, row)) {
                    ratings.area = -1;
                    scratch_restore();
                    return;
                }
                char text[16];
                screen_assist_text(ratings_assists(team, row), text, sizeof text);
                set_text(w, text);
            }
            int colours = options_bool(OPT_RATING_COLOURS), decimals = options_bool(OPT_RATING_DECIMALS);
            if (colours || decimals) ratings_colour(team, row, colours, decimals);
        }
    scratch_restore();
}

void o_00722ed0(void);
void o_00723350(void);

/* The Player Ratings view build, cdecl (two pointers to the area rect). */
RT_WRAP(00722ed0, ratings_build)
{
    columns_off();
    ratings.area = -1;
    int condition = columns_wanted();
    int assists = options_bool(OPT_ASSIST_ICONS);
    int small_cards = options_enum(OPT_CARD_ICONS) == CARDS_SMALL;
    int colours = options_bool(OPT_RATING_COLOURS) || options_bool(OPT_RATING_DECIMALS);
    if (condition || assists || small_cards || colours) {
        screen_ratings_layout(condition, assists, small_cards, &ratings_layout);
        const RatingsLayout *l = &ratings_layout;
        for (int team = 0; team < 2; team++) {
            for (int c = 0; c < 8; c++) ratings_move[team * 8 + c] = (uint8_t)(team * l->stride + l->move[c]);
            memcpy(ratings_weights + team * l->stride, l->weights, (size_t)l->stride);
        }
        cols.pending = 1;
        cols.columns = 16;
        cols.move = ratings_move;
        cols.weights = ratings_weights;
        cols.new_columns = 2 * l->stride;
    }
    o_00722ed0();
    int area = cols.area;
    columns_off();
    if (rt_unwinding || area < 0) return;
    uint32_t slot0 = node_slot(0);
    ratings.summary = slot0 ? rd32(g_mem, slot0 + 0x5f) : node_slot(0x20);
    ratings.layout = ratings_layout;
    const RatingsLayout *l = &ratings.layout;
    scratch_keep();
    for (int team = 0; team < 2; team++)
        for (int row = 0; row < 20; row++) {
            if (l->assist >= 0)
                ratings.assist[team][row] = label(area, team * l->stride + l->assist, row, 0xc, 2, rd16(g_mem, LIGHT_CYAN), "");
            if (l->condition >= 0)
                ratings.widget[team][row] = label(area, team * l->stride + l->condition, row, 0xc, 2, rd16(g_mem, YELLOW), "");
        }
    scratch_restore();
    ratings.area = area;
    ratings_refresh();
}

/* The Player Ratings update: the runtime updates the extra columns after it. */
RT_WRAP(00723350, ratings_update)
{
    o_00723350();
    if (!rt_unwinding) ratings_refresh();
}

/* --- Condition and morale colours. --- */

static struct {
    int condition;           /* the last condition from a getter, or -1 */
    uint32_t morale_colour;  /* the colour of the last morale word, or 0 */
    char morale[32];         /* the last morale word */
} last = {-1, 0, ""};

void o_0062c590(void);
void o_008aafd0(void);
void o_004cc2e0(void);

/* The condition of a player outside a match, thiscall (player, kind): kind 1 gives the percentage, as the
 * profile and the squad list print it. */
RT_WRAP(0062c590, condition_get)
{
    uint32_t kind = rt_arg(1);
    NATIVE_OR(0062c590);
    if (!rt_unwinding && kind == 1) last.condition = (int16_t)cpu.eax;
}

/* The condition of a player in a match, thiscall on the tactics object (index, live): the percentage. */
RT_WRAP(008aafd0, match_condition_get)
{
    o_008aafd0();
    if (!rt_unwinding) last.condition = (int8_t)cpu.eax;
}

/* The match rating of a player in the tactics screen, thiscall on the tactics object. */
static int last_rating = -1;
static int last_points = -1;   /* rating_decimals: the rating points of the same record, or -1 */

void o_008ab150(void);
RT_WRAP(008ab150, match_rating_get)
{
    /* The record that the getter reads (0x8ab17a..0x8ab1cf): the match's for a live row, else the tactics copy. */
    uint32_t tactics = cpu.ecx, live = rt_arg(1);
    int row = (int8_t)rt_arg(0);
    o_008ab150();
    if (rt_unwinding) return;
    last_rating = (uint8_t)cpu.eax;
    last_points = -1;
    if (!options_bool(OPT_RATING_DECIMALS) || row < 0 || row > 19) return;
    uint32_t match = rd32(g_mem, tactics + 4);
    uint32_t rec = !live ? tactics + 0x2735u + (uint32_t)row * 0x1beu
                 : match ? match + 0x4796u + (uint32_t)((int8_t)g_mem[tactics + 0xdea] * 20 + row) * 0x1beu : 0;
    if (rec && g_mem[rec + 0x1b] == last_rating) last_points = (int16_t)rd16(g_mem, rec + 0x35);
}

/* The morale word of a player, thiscall (player, text, size). */
RT_WRAP(004cc2e0, morale_word)
{
    uint32_t player = rt_arg(0), text = rt_arg(1);
    o_004cc2e0();
    if (rt_unwinding || !player || !text) return;
    uint32_t p = rd32(g_mem, player + 0x61);
    int morale = p ? (int8_t)rd8(g_mem, p + 0x45) : 0;
    last.morale_colour = morale < 8 ? COLOUR_LOW : morale < 15 ? COLOUR_MID : COLOUR_TOP;
    snprintf(last.morale, sizeof last.morale, "%s", win_str(text));
}

/* The band colour for a label text that is the last condition or morale word, or 0. */
static uint32_t condition_label_colour(const char *s)
{
    if (last.morale_colour && *s && !strcmp(s, last.morale)) return last.morale_colour;
    if (last.condition < 0) return 0;
    int v = 0, n = 0;
    for (; *s >= '0' && *s <= '9' && n < 4; s++, n++) v = v * 10 + (*s - '0');
    return n && !strcmp(s, "%") && v == last.condition ? condition_colour(v) : 0;
}

void o_00804100(void);
int groups_label_before(void);
void side_bar_cell_before(void);
void table_gd_label_before(void);
void table_gd_label_after(void);
void position_views_label_before(void);
void table_places_cell_before(int nargs);

/* The label create 0x804100. */
RT_WRAP(00804100, label_create)
{
    table_places_cell_before(9);        /* the position cell of a league table (table_places.c) */
    side_bar_cell_before();
    table_gd_label_before();
    /* RECOMP_COLOUR_LOG=1 also logs each name label of the profile's attribute table, the button of the hidden
     * attributes as "[button] text" (issue 227: tests/smoke/attribute_groups_run.py checks the layout). */
    uint32_t name_label = rd32(g_mem, cpu.esp) == rt_site_profile_name && getenv("RECOMP_COLOUR_LOG") ? rt_arg(8) : 0;
    if (groups_label_before()) {        /* the button of the hidden attributes took the label's place */
        /* A cell with no labels (groups.c) keeps its mark bytes and is no button. */
        if (name_label && !strchr(win_str(name_label), 1))
            fprintf(stderr, "recomp: profile name \"[button] %s\"\n", win_str(name_label));
        if (!rt_unwinding) table_gd_label_after();
        return;
    }
    if (name_label) fprintf(stderr, "recomp: profile name \"%s\"\n", win_str(name_label));
    position_views_label_before();      /* key attributes and position colours (position_views.c) */
    uint32_t ret = rd32(g_mem, cpu.esp);
    /* Staff too (issue 259): the labels of the attributes and views of the staff Profile tab, 0x87ae54..0x87b8c2. */
    if ((ret == rt_site_profile_value || ret == rt_site_squad_attribute || (ret >= 0x87ae54u && ret < 0x87b8c2u)) && options_enum(OPT_ATTRIBUTE_COLOURS) != ATTRIBUTE_COLOURS_OFF) {
        uint32_t text = rt_arg(8);
        uint32_t colour = text ? attribute_colour(win_str(text)) : 0;
        if (colour) wr32(g_mem, cpu.esp + 4 + 4 * 7, colour);
    }
    if ((last.condition >= 0 || last.morale_colour) && options_bool(OPT_CONDITION_COLOURS)) {
        uint32_t text = rt_arg(8);
        uint32_t colour = text ? condition_label_colour(win_str(text)) : 0;
        if (colour) wr32(g_mem, cpu.esp + 4 + 4 * 7, colour);
    }
    if (last_rating > 0 && tactics_building && options_bool(OPT_RATING_COLOURS) && rt_arg(6) == 2) {
        int v;
        uint32_t text = rt_arg(8);
        if (text && screen_count_text(win_str(text), &v) && v == last_rating) {
            uint32_t colour = rating_colour(v);
            if (colour) wr32(g_mem, cpu.esp + 4 + 4 * 7, colour);
        }
    }
    if (last_rating > 0 && last_points >= 0 && tactics_building && rt_arg(6) == 2) {
        int v;
        uint32_t text = rt_arg(8);
        if (text && screen_count_text(win_str(text), &v) && v == last_rating) {
            static uint32_t at;
            if (!at) at = win_static_alloc(8);
            char s[8];
            decimal_text(last_points, s, sizeof s);
            win_put_str(at, s, 8);
            wr32(g_mem, cpu.esp + 4 + 4 * 8, at);
        }
    }
    last_rating = -1;
    last_points = -1;
    last.condition = -1;   /* a value colours only the next label */
    last.morale_colour = 0;
    /* RECOMP_COLOUR_LOG=1: the text and the colour of each value label of the profile, for the check that each
     * attribute colour matches its value (tests/smoke/attribute_groups_run.py). */
    if (ret == rt_site_profile_value && getenv("RECOMP_COLOUR_LOG") && rt_arg(8))
        fprintf(stderr, "recomp: profile value \"%s\" colour %#x\n", win_str(rt_arg(8)), rt_arg(7) & 0xffff);
    o_00804100();
    if (!rt_unwinding) table_gd_label_after();
}
