/* The update notice (game updates spec U2, Q653, Q655, Q659 to Q661, Q665, Q668).
 *
 * At start (update_notice_start, from main.c after the settings are read) the runtime starts the update check
 * (update_check.c) on its own thread, when the option check_updates is on. A scripted test run (RECOMP_SCRIPT) checks
 * only with the test address RECOMP_UPDATE_URL, so no test contacts the project site.
 *
 * The notice is a box of the game's widgets over the start screen (Setup Game, database.c), in the style of the
 * Bosman Edition Options box (options_screen.c): a band across the middle of the screen with "Bosman Edition X is
 * out", the summary and the changes of update.json, the Bosman Editor line with its own button, and the buttons
 * Update now (only when update_now_available, U3 and U4), Download (the release page), Later and Skip this version.
 * Setup Game's input pushes it (update_notice_want) at its first poll with no click after the check passed, once a
 * run. It never shows in a game or a network game: not once a game was made or loaded in this run, not while this
 * computer hosts or joins.
 *
 * Skip this version writes skip_version, and the notice names only a newer version after that. The Bosman Editor
 * line shows once per editor release: the notice writes editor_seen when it opens. Download and the editor button
 * open the release page in the browser (SDL_OpenURL), only an address of update_check.h's two release pages; a
 * scripted run logs the address and opens nothing.
 *
 * Same game (Q152): the check reads no game memory and runs on its own thread. The box takes its game memory from
 * the zone (heap.c), as the Options box does, and its texts sit in runtime memory (win_static_alloc). A game started
 * after the notice closed is the game of a start with no notice: smoke_run.py runs updates-on and updates-off. */
#include "win.h"
#include "options.h"
#include "season.h"
#include "update_check.h"
#include "update_now.h"
#include "update_sig.h"

#include <SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef CM0102_VERSION
#define CM0102_VERSION "dev"
#endif

#define SCREENS 0xb74450u           /* the screen stack S */
#define TOP_NODE (SCREENS + 0x7d4u + 0x0eu)
#define PUSH 0x7fe600u              /* thiscall on S (build, input, flag, leave, exit), ret 0x14 */
#define BACKGROUND_OFF 0x41c0d0u    /* cdecl (0): as the Game Settings build (0x823a57) */
#define COLOUR 0x5e4800u            /* cdecl (0, green, 0, 0): an RGB565 colour (0x823ac0) */
#define BOX_TEXT 0x803fd0u          /* thiscall on S, 11 args: a text widget with its own rect */
#define AREA_CREATE 0x55fba0u       /* thiscall on a Display, 11 args */
#define CELL_BUTTON 0x8040a0u       /* thiscall on S, 11 args: a button in a cell of an area */
#define DISPLAYS 0xb74c4cu          /* the Display of a player slot, 0x300 bytes apart */
#define PLAYER_SLOT 0xb77c7au
#define WIDGETS 0xba95eu            /* Display + this: widget 0; 0x18c bytes each */
#define WIDGET_SIZE 0x18cu
#define TEXT_TITLE 0xaebdeau        /* u16 colours of the Game Settings box */
#define TEXT_LIGHT 0xae3154u
#define TEXT_YELLOW 0xaebdecu
#define BUTTON_COLOUR 0xae317eu
#define BUTTON_TEXT 0xae3184u
#define CLOSE 0xfffffff7u           /* -9: close the box (0x8259a0) */
#define SETUP_BUILD 0x81bab0u       /* the build of Setup Game, the start screen (database.c) */
#define STEADY_POLLS 20

/* Ids that the original does not use. */
#define NOW_ID 0x7d90u
#define DOWNLOAD_ID 0x7d91u
#define LATER_ID 0x7d92u
#define SKIP_ID 0x7d93u
#define EDITOR_ID 0x7d94u

#define TEXT_SIZE 0x200u
#define LINE_CHARS 92               /* characters of font 1 on a line of the band (about 5.5 pixels each) */
#define LINE_H 17
#define MAX_LINES 11                /* summary and changes together */
#define BOX_X1 120
#define BOX_X2 679
#define BOX_Y2 470                  /* the bottom of the band: the buttons at y 428 to 458 */

static uint32_t scratch;            /* runtime memory for one text and the column weights */
static int busy;                    /* the box is pushed, built or takes an input */
static uint32_t build_addr;         /* the build function of the box in game memory, 0 before the first push */
static int shown;                   /* the notice opened in this run */
static int game_seen;               /* a game was made or loaded in this run */
static int show_game, show_editor;
static UpdateInfo info;
static uint32_t handled_press = 0xffffffffu;

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t call(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t display(void)
{
    return rd32(g_mem, DISPLAYS + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
}

static uint32_t text(const char *s)
{
    win_put_str(scratch, s, TEXT_SIZE);
    return scratch;
}

static uint32_t colour16(uint32_t at) { return rd16(g_mem, at); }

static int area(int x1, int y1, int x2, int y2, int columns, const uint8_t *weights, uint32_t flags, uint32_t colour)
{
    uint32_t w = 0;
    if (weights) {
        w = scratch + TEXT_SIZE;
        memcpy(g_mem + w, weights, (size_t)columns);
    }
    uint32_t a[11] = {(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, (uint32_t)columns, w, 1, 0, flags,
                      colour, 0xffffffffu};
    return (int16_t)call_this(AREA_CREATE, display(), 11, a);
}

static void box_text(int x1, int y1, int x2, int y2, uint32_t style, uint32_t colour, uint32_t flags, uint32_t font,
                     uint32_t text_colour, const char *s)
{
    uint32_t a[11] = {(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, style, colour, flags, font,
                      text_colour, text(s), 1};
    call_this(BOX_TEXT, SCREENS, 11, a);
}

/* A button in the style of the Options box's Close (options_screen.c). */
static void button(int a, int column, const char *s, uint32_t id)
{
    uint32_t b[11] = {(uint32_t)a, (uint32_t)column, 0, 0x30, colour16(BUTTON_COLOUR), 0xc, 3, colour16(BUTTON_TEXT),
                      text(s), id, 0};
    call_this(CELL_BUTTON, SCREENS, 11, b);
}

/* The lines of the band: the summary, then each change after "- ", wrapped; at most MAX_LINES. */
static int band_lines(char lines[MAX_LINES][120])
{
    int n = 0;
    if (show_game) {
        if (info.summary[0]) n += update_wrap(info.summary, LINE_CHARS, lines + n, MAX_LINES - n);
        for (int i = 0; i < info.change_count && n < MAX_LINES; i++) {
            char c[sizeof info.changes[0] + 4];
            snprintf(c, sizeof c, "- %s", info.changes[i]);
            int k = update_wrap(c, LINE_CHARS, lines + n, MAX_LINES - n);
            for (int j = 1; j < k; j++) {                       /* the lines after the first line up under its text */
                char t[120];
                snprintf(t, sizeof t, "  %s", lines[n + j]);
                memcpy(lines[n + j], t, sizeof t);
            }
            n += k;
        }
    }
    return n;
}

/* The build of the notice: cdecl, no arguments. */
static void notice_build(void)
{
    busy++;
    char lines[MAX_LINES][120];
    int n = band_lines(lines);
    int h = 50 + (n ? n * LINE_H + 12 : 0) + (show_editor ? 36 : 0) + 50;
    int y2 = BOX_Y2, y1 = y2 - h;                               /* the buttons stay in one place */
    area(0, 0, 0x31f, 0x257, 1, NULL, 2, 0);                    /* the dark cover, as the Options box */
    uint32_t off[1] = {0};
    call(BACKGROUND_OFF, 1, off);
    uint32_t c[4] = {0, 0x38, 0, 0};
    uint32_t box_colour = call(COLOUR, 4, c) & 0xffff, light = colour16(TEXT_LIGHT);
    area(BOX_X1, y1, BOX_X2, y2, 1, NULL, 0x30, box_colour);
    char title[64];
    if (show_game) snprintf(title, sizeof title, "Bosman Edition %s is out", info.version);
    else snprintf(title, sizeof title, "Bosman Editor %s is out", info.editor_version);
    box_text(BOX_X1 + 10, y1 + 8, BOX_X2 - 10, y1 + 42, 0x30, colour16(TEXT_TITLE), 0xc, 4, colour16(BUTTON_TEXT),
             title);
    int y = y1 + 50;
    for (int i = 0; i < n; i++, y += LINE_H)
        box_text(BOX_X1 + 16, y, BOX_X2 - 16, y + LINE_H - 1, 1, 0, 1, 1, light, lines[i]);
    if (n) y += 12;
    if (show_editor) {
        static const uint8_t weights_editor[] = {68, 32};
        char line[80];
        snprintf(line, sizeof line, show_game ? "Bosman Editor %s is out too." : "The scout and edit app for "
                 "your databases.", info.editor_version);
        int a = area(BOX_X1 + 16, y, BOX_X2 - 16, y + 28, 2, weights_editor, 1, 0);
        uint32_t l[9] = {(uint32_t)a, 0, 0, 1, 0, 1, 1, colour16(TEXT_YELLOW), text(line)};
        call_this(0x804100u, SCREENS, 9, l);                     /* CELL_LABEL: a plain text in a cell */
        button(a, 1, "Bosman Editor", EDITOR_ID);
        y += 36;
    }
    /* The buttons. Update now is the hook of U3 and U4 (update_now.h). */
    const char *names[4];
    uint32_t ids[4];
    int k = 0;
    if (show_game) {
        if (update_now_available(&info)) names[k] = "Update now", ids[k++] = NOW_ID;
        names[k] = "Download", ids[k++] = DOWNLOAD_ID;
        names[k] = "Later", ids[k++] = LATER_ID;
        names[k] = "Skip this version", ids[k++] = SKIP_ID;
    } else {
        names[k] = "Close", ids[k++] = LATER_ID;
    }
    static const uint8_t weights_buttons[4][4] = {{1}, {1, 1}, {26, 20, 34}, {24, 24, 18, 34}};
    int b = area(BOX_X1 + 16, y2 - 42, BOX_X2 - 16, y2 - 12, k, weights_buttons[k - 1], 1, 0);
    for (int i = 0; i < k; i++) button(b, i, names[i], ids[i]);
    fprintf(stderr, "recomp: update: notice built, %d lines, buttons y %d to %d\n", n, y2 - 42, y2 - 12);
    busy--;
    rt_ret_cdecl(0);
}

static void open_page(const char *url)
{
    /* Only the two release pages of update_check.h (update_parse checked them). */
    if (strncmp(url, UPDATE_GAME_PAGE, strlen(UPDATE_GAME_PAGE)) &&
        strncmp(url, UPDATE_EDITOR_PAGE, strlen(UPDATE_EDITOR_PAGE)))
        return;
    int opened = !getenv("RECOMP_SCRIPT") && SDL_OpenURL(url) == 0;
    fprintf(stderr, "recomp: update: open %s%s\n", url, opened ? "" : " (not opened)");
}

/* The input of the notice: cdecl (clicked widget or -1). */
static void notice_input(void)
{
    busy++;
    int16_t w = (int16_t)rt_arg(0);
    uint32_t r = 0;
    if (w >= 0 && win_press_count() == handled_press) w = -1;  /* one click for each press (options_screen.c) */
    if (w >= 0 && w < 1200) {
        uint32_t id = rd16(g_mem, display() + WIDGETS + 8 + (uint32_t)w * WIDGET_SIZE);
        handled_press = win_press_count();
        if (id == NOW_ID) {
            fprintf(stderr, "recomp: update: Update now\n");
            if (update_now_start(&info)) r = CLOSE;
        } else if (id == DOWNLOAD_ID) {
            fprintf(stderr, "recomp: update: Download\n");
            open_page(info.page);
            r = CLOSE;
        } else if (id == LATER_ID) {
            fprintf(stderr, "recomp: update: Later\n");
            r = CLOSE;
        } else if (id == SKIP_ID) {
            int ok = options_set(OPT_SKIP_VERSION, info.version);
            fprintf(stderr, "recomp: update: Skip this version %s%s\n", info.version, ok == 1 ? "" : " (not saved)");
            r = CLOSE;
        } else if (id == EDITOR_ID) {
            fprintf(stderr, "recomp: update: Bosman Editor\n");
            open_page(info.editor_page);
        }
    }
    busy--;
    rt_ret_cdecl(r);
}

uint32_t update_notice_build_fn(void) { return build_addr = rt_host_fn("update_notice_build", notice_build); }

/* The zone time of the heap (playersearch.c, win_heap_zone_time): the push, build and input of the box and each
 * frame while it is on top. RECOMP_BOX_ZONE=0 turns it off, as for the Options box. */
int update_notice_zone_time(void)
{
    const char *v = getenv("RECOMP_BOX_ZONE");
    if ((v && !strcmp(v, "0")) || !build_addr) return 0;
    if (busy) return 1;
    uint32_t node = rd32(g_mem, TOP_NODE);
    return node && rd32(g_mem, node) == build_addr;
}

void update_notice_start(void)
{
    const char *test = getenv("RECOMP_UPDATE_URL");
    if (!options_bool(OPT_CHECK_UPDATES)) {
        fprintf(stderr, "recomp: update: check_updates is off\n");
        return;
    }
    const char *site = UPDATE_SITE;
    uint8_t key[32];
    int have_key = update_key_builtin(key) == UPDATE_SIG_OK;
    if (test && *test) {
        /* Q668: a local address only, and only then a test key. */
        if (!update_url_local(test)) {
            fprintf(stderr, "recomp: update: RECOMP_UPDATE_URL %s is not a local address: no check\n", test);
            return;
        }
        site = test;
        const char *k = getenv("RECOMP_UPDATE_KEY");
        if (k && *k) have_key = update_key_decode(k, key) == UPDATE_SIG_OK;
    } else if (getenv("RECOMP_SCRIPT")) {
        fprintf(stderr, "recomp: update: no check in a test run\n");
        return;
    }
    if (!have_key) {
        fprintf(stderr, "recomp: update: no update key in this build: no check\n");
        return;
    }
    char folder[1100];
    snprintf(folder, sizeof folder, "%s/update", win_user_dir);
    fprintf(stderr, "recomp: update: check %s (version %s)\n", site, CM0102_VERSION);
    update_check_begin(site, key, folder, (int64_t)time(NULL));
}

int update_notice_want(void)
{
    /* Setup Game must be on top and take its input for STEADY_POLLS polls in a row: on a first start its input runs
     * once after the intro, just before the game pushes its settings screen (0x823950) over it. */
    static uint32_t last_poll, steady;
    uint32_t poll = waits_poll_count(), node = rd32(g_mem, TOP_NODE);
    steady = poll == last_poll + 1 && node && rd32(g_mem, node) == SETUP_BUILD ? steady + 1 : 0;
    last_poll = poll;
    if (season_game_on()) game_seen = 1;
    if (shown || game_seen || steady < STEADY_POLLS || net_session_hosting() || net_session_joined()) return 0;
    if (update_check_poll(&info) != UC_OK) return 0;
    shown = 1;                                    /* one decision a run, whatever it is */
    update_decide(&info, CM0102_VERSION, options_string(OPT_SKIP_VERSION), options_string(OPT_EDITOR_SEEN), &show_game,
                  &show_editor);
    fprintf(stderr, "recomp: update: game %s (this %s, skipped %s): %s; editor %s: %s\n", info.version, CM0102_VERSION,
            options_string(OPT_SKIP_VERSION)[0] ? options_string(OPT_SKIP_VERSION) : "none",
            show_game ? "notice" : "no notice", info.editor_version[0] ? info.editor_version : "none",
            show_editor ? "notice" : "no notice");
    if (!show_game && !show_editor) return 0;
    if (!scratch) scratch = win_static_alloc(TEXT_SIZE + 16);
    uint32_t p[5] = {update_notice_build_fn(), rt_host_fn("update_notice_input", notice_input), 1, 0, 0};
    rt_heap_zone = win_heap_zone_time;
    busy++;
    uint32_t pushed = call_this(PUSH, SCREENS, 5, p);
    busy--;
    if (!pushed) {
        fprintf(stderr, "recomp: update: notice not opened\n");
        return 0;
    }
    if (show_editor) options_set(OPT_EDITOR_SEEN, info.editor_version);
    handled_press = win_press_count();
    fprintf(stderr, "recomp: update: notice opened\n");
    return 1;
}
