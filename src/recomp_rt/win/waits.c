/* The wait step of RECOMP_SCRIPT (user32.c): "wait <state> [timeout ms]" holds the later steps until the game reaches
 * a named state. */
#include "win.h"
#include "season_screen.h"
#include "editor_parts.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STACK 0xb74450u
#define TOP_NODE (STACK + 0x7d4u + 0x0eu)
#define GAME_MADE 0xdd711cu
#define GAME_DATE 0xae2c90u

#define START_BUILD 0x81bab0u
#define LEAGUES_BUILD 0x81d010u
#define NEWS_BUILD 0x7881e0u
#define MATCH_BUILD 0x718e90u   /* the match screen of the player's club, before and during the match */

enum { W_SETUP, W_LEAGUES, W_LOADED, W_FIRST_NEWS, W_NEWS, W_POPUP, W_TYPING, W_MATCH, W_CONTINUE, W_BOX, W_DAY,
       W_SCREEN, W_LABEL };

static const char *const names[] = {"setup", "leagues", "loaded", "first-news", "news", "popup", "typing", "match",
                                    "continue", "box"};

static uint32_t polls;            /* input polls so far */
static uint32_t polled_node;      /* the top node at the last input poll */
static uint32_t first_news_date;  /* date and slice of the first news screen of this run, 0: none yet */
static int in_box;                /* 1 while the message box 0x5e8290 runs */
static char labels[32][32];       /* the texts of the label waits; the value of a label wait is its index */
static int label_count;

static uint32_t top_node(void) { return rd32(g_mem, TOP_NODE); }
static uint32_t top_build(void) { uint32_t n = top_node(); return n ? rd32(g_mem, n) : 0; }

/* The game date and the part of the day (0xae2c88: 0 morning, 1 afternoon, 2 evening), never 0. */
static uint32_t date_slice(void) { return (rd32(g_mem, GAME_DATE) ^ rd32(g_mem, 0xae2c88u) << 24) | 0x80000000u; }

/* The day of the year from 0, as the game keeps it. */
static int day_of_year(int d, int m, int y)
{
    static const int before[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    int leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    return before[m - 1] + (m > 2 && leap) + d - 1;
}

int waits_parse(const char *name, int *kind, uint32_t *value)
{
    for (int i = 0; i < (int)(sizeof names / sizeof *names); i++)
        if (!strcmp(name, names[i])) { *kind = i; *value = 0; return 1; }
    int d, m, y;
    if (sscanf(name, "day:%d.%d.%d", &d, &m, &y) == 3 && d >= 1 && d <= 31 && m >= 1 && m <= 12) {
        if (y < 100) y += 2000;
        *kind = W_DAY;
        *value = (uint32_t)(y * 366 + day_of_year(d, m, y));
        return 1;
    }
    unsigned long a;
    if (sscanf(name, "screen:%lx", &a) == 1 && a) { *kind = W_SCREEN; *value = (uint32_t)a; return 1; }
    if (!strcmp(name, "options")) { *kind = W_SCREEN; *value = options_screen_build_fn(); return 1; }
    if (!strcmp(name, "seasons")) { *kind = W_SCREEN; *value = season_screen_build_fn(); return 1; }
    if (!strcmp(name, "extras")) { *kind = W_SCREEN; *value = setup_extras_build_fn(); return 1; }
    if (!strcmp(name, "update")) { *kind = W_SCREEN; *value = update_notice_build_fn(); return 1; }
    if (!strncmp(name, "label:", 6) && name[6] && strlen(name + 6) < sizeof labels[0] &&
        label_count < (int)(sizeof labels / sizeof *labels)) {
        snprintf(labels[label_count], sizeof labels[0], "%s", name + 6);
        /* %XX is a byte, so that a script can name a label with a Turkish letter or a new line (Turkish game). */
        char *to = labels[label_count];
        for (const char *from = to; *from; from++) {
            unsigned byte;
            if (from[0] == '%' && from[1] && from[2] && sscanf(from + 1, "%2x", &byte) == 1) { *to++ = (char)byte; from += 2; }
            else *to++ = *from;
        }
        *to = 0;
        *kind = W_LABEL;
        *value = (uint32_t)label_count++;
        return 1;
    }
    return 0;
}

uint32_t waits_poll_count(void) { return polls; }

/* After the input poll ran on the screen of the top node: the screen is built and takes input. */
static int screen_up(uint32_t build)
{
    return build && polled_node && polled_node == top_node() && top_build() == build;
}

/* The build of the top screen, 0 until an input poll ran on it (the keys must not act on a stale screen manager). */
uint32_t waits_polled_build(void) { return polled_node && polled_node == top_node() ? top_build() : 0; }
int waits_box_open(void) { return in_box > 0; }

/* 1 when the state is reached. since: the poll count when the wait started. */
int waits_reached(int kind, uint32_t value, uint32_t since)
{
    if (kind == W_BOX) return in_box;
    if (polls == since) return 0;                 /* no input poll since the wait started */
    uint32_t d = keys_display;
    int x, y;
    switch (kind) {
    case W_SETUP: return screen_up(START_BUILD);
    case W_LEAGUES: return screen_up(LEAGUES_BUILD);
    case W_LOADED: return rd32(g_mem, GAME_MADE) != 0;
    case W_FIRST_NEWS: return screen_up(NEWS_BUILD) && date_slice() == first_news_date;
    case W_NEWS: return screen_up(NEWS_BUILD);
    case W_POPUP: return d && rd32(g_mem, d) == 1;
    case W_TYPING: return keys_typing();
    case W_MATCH: return screen_up(MATCH_BUILD);
    case W_CONTINUE: return keys_continue_game(&x, &y);
    case W_DAY: {
        int day = (int16_t)rd16(g_mem, GAME_DATE), year = (int16_t)rd16(g_mem, GAME_DATE + 2);
        return rd32(g_mem, GAME_MADE) && (uint32_t)(year * 366 + day) >= value;
    }
    case W_SCREEN: return screen_up(value);
    case W_LABEL: return polled_node == top_node() && keys_left_bar_label(labels[value]);
    }
    return 0;
}

/* The state now, in words, for the log and for the message of a wait that timed out. */
void waits_describe(char *out, size_t size)
{
    uint32_t d = keys_display, node = top_node();
    int x, y;
    char texts[96];
    keys_left_bar_labels(texts, sizeof texts);
    snprintf(out, size, "screen %#x, date %d/%d, made %u, popup %d, box %d, typing %d, continue %d, back %d, "
             "left bar %s", node ? rd32(g_mem, node) : 0, (int16_t)rd16(g_mem, GAME_DATE),
             (int16_t)rd16(g_mem, GAME_DATE + 2), rd32(g_mem, GAME_MADE), d ? (int)rd32(g_mem, d) : -1, in_box,
             keys_typing(), keys_continue_game(&x, &y), keys_back(&x, &y), texts);
}

/* At each input poll (user32.c), before the original runs. */
void waits_poll(void)
{
    static int log = -1;
    static char last[256];
    polls++;
    polled_node = top_node();
    if (top_build() == NEWS_BUILD && !first_news_date) first_news_date = date_slice();
    if (log < 0) log = getenv("RECOMP_SCREEN_LOG") != NULL;
    if (!log) return;
    char now[256], texts[96];
    uint32_t d = keys_display;
    int x, y;
    keys_left_bar_labels(texts, sizeof texts);
    snprintf(now, sizeof now, "screen %#x, popup %d, typing %d, continue %d, made %u, left bar %s", top_build(),
             d ? (int)rd32(g_mem, d) : -1, keys_typing(), keys_continue_game(&x, &y), rd32(g_mem, GAME_MADE), texts);
    if (strcmp(now, last)) {
        fprintf(stderr, "recomp: state at %llu ms, date %d/%d: %s\n", (unsigned long long)SDL_GetTicks64(),
                (int16_t)rd16(g_mem, GAME_DATE), (int16_t)rd16(g_mem, GAME_DATE + 2), now);
        snprintf(last, sizeof last, "%s", now);
    }
}

void o_005e8290(void);
extern const uint32_t rt_site_cd_box_new, rt_site_cd_box_load, rt_site_lng_count_box;

/* The box "CD Not Required" at the end of a new game (call 0x82a98b) and of a load (call 0x82e400). */
static int cd_box(void)
{
    uint32_t back = rd32(g_mem, cpu.esp);
    return back == rt_site_cd_box_new || back == rt_site_cd_box_load;
}

/* The box "Database..cpp 7784" (call 0x5358b7 in database_load_language_names 0x5339a0). */
static int lng_count_box(void) { return rd32(g_mem, cpu.esp) == rt_site_lng_count_box && rt_arg(8) == 0x1e68; }

/* The error box of the original's checks. */
#define ERROR_TITLE 0x009870e0u
#define ERROR_BOX_ROOM 600u
#define ERROR_BOX_DEPTH 4u         /* a box inside a box gets its own text, up to this depth */
#define MESSAGE_BOX 0x005e8290u

/* The stack place of the text argument that now points to the marked text, or 0. */
static uint32_t edited_box_text(void)
{
    const EditorEdited *e = editor_parts_edited();
    uint32_t text = rt_arg(1);
    if (!e->edited || rt_arg(0) != ERROR_TITLE || !text) return 0;
    static uint32_t texts[ERROR_BOX_DEPTH];
    uint32_t depth = in_box < (int)ERROR_BOX_DEPTH ? (uint32_t)in_box : ERROR_BOX_DEPTH - 1;
    if (!texts[depth]) texts[depth] = win_static_alloc(ERROR_BOX_ROOM);
    uint32_t marked = texts[depth];
    /* Every 32-bit address lies inside g_mem (rt_init maps 4 GB and a page): the copy stops at 400 bytes. */
    char original[401];
    snprintf(original, sizeof original, "%.400s", (const char *)(g_mem + text));
    editor_box_text(original, e, (char *)g_mem + marked, ERROR_BOX_ROOM);
    fprintf(stderr, "recomp: error box of an edited save: %s\n", (const char *)(g_mem + marked));
    uint32_t slot = cpu.esp + 8;
    wr32(g_mem, slot, marked);
    return slot;
}

/* Test switch RECOMP_TEST_EDITOR_BOX=1 (tests/schema/editor_parts_check.py): after a load, one error box with the
 * title of the original's checks, so a test sees the box text of an edited and of a plain save. */
void editor_box_test(void)
{
    static int on = -1;
    if (on < 0) on = getenv("RECOMP_TEST_EDITOR_BOX") && !strcmp(getenv("RECOMP_TEST_EDITOR_BOX"), "1");
    if (!on) return;
    static uint32_t text;
    if (!text) {
        text = win_static_alloc(64);
        win_put_str(text, "v3.9.68 editor_test.cpp 1", 64);
    }
    uint32_t args[3] = {ERROR_TITLE, text, 0};
    rt_callback(MESSAGE_BOX, 3, args);
}

/* The message box of the game: its own loop draws it and waits for Ok. */
RT_WRAP(005e8290, message_box)
{
    match_par_worker_stop("an error box");   /* a worker of match_par.c stops the run (never returns there) */
    if (cd_box()) {
        fprintf(stderr, "recomp: skipped the box CD Not Required\n");
        rt_ret_cdecl(0);
        return;
    }
    if (lng_count_box()) {
        fprintf(stderr, "recomp: skipped the box Database..cpp 7784 (the .lng counts differ from the database)\n");
        rt_ret_cdecl(0);
        return;
    }
    uint32_t caller_text = rt_arg(1), slot = edited_box_text();
    if (getenv("RECOMP_SCREEN_LOG")) {     /* the box waits for a click: say which box (test runs) */
        /* Every 32-bit address lies inside g_mem (rt_init maps 4 GB and a page), so the reads stay inside; the
         * precision stops at 200 bytes when a text has no end. */
        uint32_t title = rt_arg(0), text = rt_arg(1);
        fprintf(stderr, "recomp: message box from %#x: %.200s: %.200s\n", rd32(g_mem, cpu.esp),
                title ? (const char *)(g_mem + title) : "", text ? (const char *)(g_mem + text) : "");
        /* The values on the stack that look like return addresses of the game's code, so that a test log names the
         * callers of an error box. */
        fprintf(stderr, "recomp: message box stack:");
        for (uint32_t k = 0; k < 400; k++) {
            uint32_t v = rd32(g_mem, cpu.esp + 4 * k);
            if (v >= 0x401000u && v < 0x944000u) fprintf(stderr, " %#x", v);
        }
        fprintf(stderr, "\n");
    }
    in_box++;
    o_005e8290();
    in_box--;
    if (slot && !rt_unwinding) wr32(g_mem, slot, caller_text);     /* the argument as the caller wrote it */
}
