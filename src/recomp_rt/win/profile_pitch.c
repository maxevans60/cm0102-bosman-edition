/* The pitch on the player profile (option position_fit, issue 251): at the right of the attribute table, which
 * gets narrower for it, an upright pitch with a dot for each position and side (pitch_layout.h). A dot is green,
 * light green or yellow by the rating of picker_position_ratings; a position that the player cannot take has a grey
 * dot and a grey name. Each dot has its name under it. Screen only: nothing here writes game data (Q152).
 *
 * The pitch is one empty widget; the runtime draws the grass and the dots on the game's draw surface after the game
 * draws it, as the stars of Best XI. The names are widgets of the game, made after it. */
#include "win.h"
#include "options.h"
#include "draw.h"
#include "pitch_layout.h"
#include "profile_pitch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCREENS 0xb74450u
#define TOP_NODE (SCREENS + 0x7e4u)
#define WIDGET_CREATE 0x55f990u     /* thiscall on a Display, 18 args */
#define DISPLAYS 0xb74c4cu          /* the Display of a player slot, 0x300 bytes apart */
#define PLAYER_SLOT 0xb77c7au       /* s16 */
#define WIDGETS 0xba95eu            /* Display + this + index * 0x18c */
#define WIDGET_SIZE 0x18cu
#define NO_DRAW 0xbf5298u
#define DRAW_SURFACE 0xaebde4u
#define PALE 0xae3184u
#define GREY 0xae317eu              /* the grey of the game's texts */
#define TURF 0x01c0u                /* layout C (0.8.13): a dark pitch with faint lines */
#define TURF_STRIPE 0x0200u
#define TURF_LINE 0x1b43u
#define GREEN 0x37E6u
#define LIGHT_GREEN 0xa6ccu
#define YELLOW 0xFFE0u
#define NO_FIT 0x4a49u
#define TEXT_SIZE 8u

static struct {
    int y1, y2;                     /* the attribute table's rows, classic numbers */
    int narrowed;                   /* the area of the last profile build got narrower */
    uint32_t widget;                /* the pitch's widget, an address, or 0 */
    uint32_t box[4];                /* its rectangle, screen pixels */
    uint32_t node;                  /* the screen node at the build */
    int shown[PITCH_SPOTS];
    uint32_t text;
} pitch;

int profile_pitch_area(int y1, int x2, int y2)
{
    pitch.widget = 0;
    pitch.narrowed = options_bool(OPT_POSITION_FIT) && x2 == TABLE_RIGHT;
    pitch.y1 = y1;
    pitch.y2 = y2;
    return pitch.narrowed ? x2 - PITCH_PANEL : x2;
}

int profile_pitch_loan_x(int x) { return pitch.narrowed ? x - THIRD_LEFT + THIRD_LEFT_NARROW : x; }

int profile_pitch_loan_right(int x) { return pitch.narrowed ? x - PITCH_PANEL : x; }

uint32_t profile_pitch_weights(void)
{
    static uint32_t at;
    if (!pitch.narrowed) return 0;
    if (!at) {
        at = win_static_alloc(sizeof pitch_weights);
        memcpy(g_mem + at, pitch_weights, sizeof pitch_weights);
    }
    return at;
}

static uint32_t display(void)
{
    return rd32(g_mem, DISPLAYS + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
}

static int item(int x1, int y1, int x2, int y2, uint32_t colour, const char *text)
{
    win_put_str(pitch.text, text, TEXT_SIZE);
    uint32_t w[18] = {1, (uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, 0, 0, 0, 0, 0, 0xc, 1, colour,
                      pitch.text, 0, 0, 0, 0xffffffffu};
    Cpu saved = cpu;
    cpu.ecx = display();
    uint32_t r = rt_callback(WIDGET_CREATE, 18, w);
    cpu = saved;
    return (int16_t)r;
}

void profile_pitch_build(uint32_t staff)
{
    if (!pitch.narrowed) return;
    if (!pitch.text) pitch.text = win_static_alloc(TEXT_SIZE);
    picker_position_ratings(staff, pitch.shown);
    int x1 = TABLE_RIGHT - PITCH_PANEL + 4, x2 = TABLE_RIGHT - 2, y1 = pitch.y1, y2 = pitch.y2;
    int index = item(x1, y1, x2, y2, 0, "");
    if (index < 0) return;
    pitch.widget = display() + WIDGETS + (uint32_t)index * WIDGET_SIZE;
    for (int i = 0; i < 4; i++) pitch.box[i] = rd32(g_mem, pitch.widget + 0x10 + 4 * (uint32_t)i);
    pitch.node = rd32(g_mem, TOP_NODE);
    int log = getenv("RECOMP_COLOUR_LOG") != NULL;
    if (log) fprintf(stderr, "recomp: position fit pitch %d %d %d %d\n", x1, y1, x2, y2);
    for (int i = 0; i < PITCH_SPOTS; i++) {
        int x, y;
        pitch_dot(&pitch_spots[i], x1, y1, x2, y2, &x, &y);
        item(x - 24, y + 6, x + 24, y + 19, rd16(g_mem, pitch_class(pitch.shown[i]) ? PALE : GREY), pitch_spots[i].name);
        if (log && pitch_class(pitch.shown[i])) fprintf(stderr, "recomp: position fit dot %s rating %d class %d\n", pitch_spots[i].name,
                         pitch.shown[i], pitch_class(pitch.shown[i]));
    }
}

/* A filled dot of radius r, as a polygon of 16 corners. */
static void dot(const DrawTarget *t, int cx, int cy, int r, uint16_t colour, int alpha)
{
    static const int unit[16][2] = {{100, 0}, {92, 38}, {71, 71}, {38, 92}, {0, 100}, {-38, 92}, {-71, 71},
        {-92, 38}, {-100, 0}, {-92, -38}, {-71, -71}, {-38, -92}, {0, -100}, {38, -92}, {71, -71}, {92, -38}};
    int xy[32];
    for (int i = 0; i < 16; i++) {
        xy[2 * i] = cx + (unit[i][0] * (2 * r + 1)) / 200;
        xy[2 * i + 1] = cy + (unit[i][1] * (2 * r + 1)) / 200;
    }
    draw_polygon(t, xy, 16, colour, alpha);
}

void profile_pitch_widget_drawn(uint32_t w)
{
    if (w != pitch.widget || !w) return;
    if (rd32(g_mem, NO_DRAW)) return;
    uint32_t node = rd32(g_mem, TOP_NODE), surface = rd32(g_mem, DRAW_SURFACE);
    /* Another tab or screen can use the same widget for something else: the node and the rectangle must be the
     * ones of the build. */
    if (node != pitch.node || !surface) return;
    for (int i = 0; i < 4; i++)
        if (rd32(g_mem, w + 0x10 + 4 * (uint32_t)i) != pitch.box[i]) return;
    DrawTarget t = {g_mem + rd32(g_mem, surface + 0x14), rd32(g_mem, surface + 0x10),
                    (int)rd32(g_mem, surface + 8), (int)rd32(g_mem, surface + 0xc)};
    int x1 = (int32_t)pitch.box[0], y1 = (int32_t)pitch.box[1];
    int x2 = (int32_t)pitch.box[2], y2 = (int32_t)pitch.box[3];
    draw_pitch_coloured(&t, x1, y1, x2, y2, TURF, TURF_STRIPE, TURF_LINE);
    int r = (x2 - x1) / 30;
    for (int i = 0; i < PITCH_SPOTS; i++) {
        int x, y, c = pitch_class(pitch.shown[i]);
        pitch_dot(&pitch_spots[i], x1, y1, x2, y2, &x, &y);
        static const uint16_t colours[4] = {NO_FIT, YELLOW, LIGHT_GREEN, GREEN};
        dot(&t, x, y, r + 1, 0x0000u, 256);
        dot(&t, x, y, r, colours[c], 256);
    }
}
