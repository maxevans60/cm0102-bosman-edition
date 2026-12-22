/* The description line of the Options box (forum request, Max 15 Dec 2026: the options must explain themselves in
 * the game).
 *
 * While the box is the top screen and the mouse is over the row of an option, the place under the rows and above
 * Close (option_help_layout.h) shows the description of that option (options_description, the text of settings.txt
 * and the site too). options_screen_help_at (options_screen.c) says which row is under the mouse.
 *
 * Display only, as the name underline (names.c): the line goes on the frame that the runtime shows and on the screen
 * dumps, never into the game's screen or memory. It draws with the runtime's own pixel font (help_font.c), not with the
 * game's text: text that the game draws fills its glyph cache and changes the game (the * of star_style, obs 077), and
 * the description changes with the mouse. So the same clicks give the same game whatever the mouse passes over.
 *
 * Test switch: RECOMP_OPTION_HELP=off draws nothing, for picture runs that compare with reference pictures (obs 080).
 * RECOMP_OPTION_HELP_LOG=1 prints each change of the line. */
#include "win.h"
#include "options.h"
#include "help_font.h"
#include "option_help_layout.h"
#include "turkish.h"
#include "turkish_data.h"

#include <SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MOUSE_X 0xb67a20u               /* as names.c */
#define MOUSE_Y 0xb67a14u

extern int win_screen_dirty;
int options_screen_help_at(int x, int y, uint16_t *ink, uint16_t *back);
int options_screen_on_top(void);

static struct {
    int id;                             /* the option shown, -1 for none */
    uint16_t ink, back;
} shown = {-1, 0, 0};

static int help_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *e = getenv("RECOMP_OPTION_HELP");
        on = !(e && !strcmp(e, "off"));
    }
    return on;
}

void option_help_after_poll(void)
{
    uint16_t ink = 0, back = 0;
    int id = -1;
    if (help_on()) {
        int x = (int)rt_net_classic_x(rd32(g_mem, MOUSE_X), 0), y = (int)rt_net_classic_y(rd32(g_mem, MOUSE_Y), 0);
        id = options_screen_help_at(x, y, &ink, &back);
    }
    if (id == shown.id && (id < 0 || (ink == shown.ink && back == shown.back))) return;
    shown.id = id;
    shown.ink = ink;
    shown.back = back;
    win_screen_dirty = 1;
    if (getenv("RECOMP_OPTION_HELP_LOG"))
        fprintf(stderr, "recomp: option help %s\n", id < 0 ? "off" : options_name((OptionId)id));
}

static void rgb(uint16_t c, uint8_t *r, uint8_t *g, uint8_t *b)
{
    *r = (uint8_t)((c >> 11) * 255 / 31);
    *g = (uint8_t)(((c >> 5) & 0x3f) * 255 / 63);
    *b = (uint8_t)((c & 0x1f) * 255 / 31);
}

/* The description of the shown option, in Turkish in a Turkish game (data/turkish/texts.tsv; the help font has the Turkish letters). */
static const char *description(void)
{
    static char text[512];
    const char *english = options_description((OptionId)shown.id);
    if (turkish_screen_shown() && tr_screen_text(&turkish_screen_table, english, text, sizeof text, 0)) return text;
    return english;
}

/* The rect of the line on the screen, and its text cut into lines. Returns the number of lines, 0 with nothing to draw. */
typedef struct { int x1, y1, x2, y2, top, lines, starts[OPTION_HELP_LINES], lengths[OPTION_HELP_LINES]; } Place;

static int place(Place *p)
{
    /* The box can close, or give way to a confirm, between the input poll and this frame: then no line. */
    if (shown.id < 0 || !options_screen_on_top()) return 0;
    p->x1 = (int)rt_net_screen_x(OPTION_HELP_X1, 0);
    p->x2 = (int)rt_net_screen_x(OPTION_HELP_X2, 1);
    p->y1 = (int)rt_net_screen_y(OPTION_HELP_Y1, 0);
    p->y2 = (int)rt_net_screen_y(OPTION_HELP_Y2, 1);
    int n = help_font_wrap(description(), p->x2 - p->x1 + 1, OPTION_HELP_LINES, p->starts,
                           p->lengths);
    if (n > OPTION_HELP_LINES) n = OPTION_HELP_LINES;   /* ctest options_doc keeps every description to two lines */
    if (n <= 0) return 0;
    int gap = p->y2 - p->y1 + 1 - OPTION_HELP_LINES * HELP_FONT_H;   /* free rows: 1 in classic mode, more in widescreen */
    int pitch = HELP_FONT_H + (gap > 2 ? 2 : gap > 0 ? gap : 0);
    p->top = p->y1 + (p->y2 - p->y1 + 1 - (HELP_FONT_H + (n - 1) * pitch)) / 2;
    p->lines = n;
    return pitch;
}

/* The pixels of the text go into a list of points, drawn at once. */
typedef struct { SDL_Point pt[4096]; int n; SDL_Renderer *renderer; SDL_Surface *surface; uint32_t colour; } Pixels;

static void pixel(void *ctx, int x, int y)
{
    Pixels *px = ctx;
    if (px->surface) {
        SDL_Rect r = {x, y, 1, 1};
        SDL_FillRect(px->surface, &r, px->colour);
        return;
    }
    px->pt[px->n].x = x;
    px->pt[px->n].y = y;
    if (++px->n == (int)(sizeof px->pt / sizeof px->pt[0])) {
        SDL_RenderDrawPoints(px->renderer, px->pt, px->n);
        px->n = 0;
    }
}

static void draw(SDL_Renderer *renderer, SDL_Surface *surface)
{
    Place p;
    int pitch = place(&p);
    if (!pitch) return;
    const char *text = description();
    static Pixels px;
    uint8_t r, g, b;
    SDL_Rect area = {p.x1 - 2, p.y1, p.x2 - p.x1 + 3, p.y2 - p.y1 + 1};    /* the box colour under the text */
    rgb(shown.back, &r, &g, &b);
    if (surface) SDL_FillRect(surface, &area, SDL_MapRGB(surface->format, r, g, b));
    else {
        SDL_SetRenderDrawColor(renderer, r, g, b, 255);
        SDL_RenderFillRect(renderer, &area);
    }
    rgb(shown.ink, &r, &g, &b);
    px.n = 0;
    px.renderer = renderer;
    px.surface = surface;
    if (surface) px.colour = SDL_MapRGB(surface->format, r, g, b);
    else SDL_SetRenderDrawColor(renderer, r, g, b, 255);
    for (int i = 0; i < p.lines; i++)
        help_font_draw(p.x1, p.top + i * pitch, text + p.starts[i], p.lengths[i], pixel, &px);
    if (!surface && px.n) SDL_RenderDrawPoints(renderer, px.pt, px.n);
}

void option_help_draw(SDL_Renderer *renderer) { draw(renderer, NULL); }

void option_help_draw_surface(SDL_Surface *s)
{
    if (s) draw(NULL, s);
}
