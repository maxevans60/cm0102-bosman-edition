/* The keys of the options space_to_continue and shortcuts: where on the screen of the game a key presses. */
#include "win.h"
#include "news_key.h"
#include "options.h"

#include <stdio.h>
#include <string.h>

#define CONTINUE_ID 0x3e8
#define BACK_ID (-2)

uint32_t keys_display;

static uint32_t screen_manager(void) { return keys_display; }

static uint32_t widget_at(uint32_t d, int i) { return d + 0xba95eu + (uint32_t)i * 0x18cu; }
static uint32_t area_at(uint32_t d, int i) { return d + (uint32_t)i * 0xbf1u; }
static int widget_count(uint32_t d) { return (int16_t)rd16(g_mem, d + 0x12e9a0u); }
static int area_count(uint32_t d) { return (int16_t)rd16(g_mem, d + 0x12e99eu); }

/* 1 when the widget can take a click now: flag 2, and free or in an open top-level area. */
static int clickable(uint32_t d, uint32_t w)
{
    if (!(rd32(g_mem, w + 0x0c) & 2)) return 0;
    int owner = (int16_t)rd16(g_mem, w + 0x7a);
    if (owner < 0) return 1;
    if (owner >= area_count(d)) return 0;
    uint32_t a = area_at(d, owner);
    return rd32(g_mem, a + 0xbed) && (int16_t)rd16(g_mem, a + 0x212) == -1;
}

/* The left bar is the part of the screen left of x 90 of the classic screen. */
static int in_left_bar(uint32_t w)
{
    return (int32_t)rd32(g_mem, w + 0x18) < (int32_t)(90u * rt_screen_w / 800u);
}

/* The centre of a clickable widget of the left bar with this action id, in *x and *y. */
static int find_left_bar_button(int id, int *x, int *y)
{
    uint32_t d = screen_manager();
    if (!d || rd32(g_mem, d) != 0) return 0;          /* no screen, or a popup is open */
    int n = widget_count(d);
    if (n < 0 || n > 0x4b0) return 0;
    for (int i = 0; i < n; i++) {
        uint32_t w = widget_at(d, i);
        if ((int32_t)rd32(g_mem, w + 0x08) != id || !in_left_bar(w) || !clickable(d, w)) continue;
        *x = ((int32_t)rd32(g_mem, w + 0x10) + (int32_t)rd32(g_mem, w + 0x18)) / 2;
        *y = ((int32_t)rd32(g_mem, w + 0x14) + (int32_t)rd32(g_mem, w + 0x1c)) / 2;
        return 1;
    }
    return 0;
}

/* 1 while a text entry takes keys: a widget with flag 8 and a cursor. */
int keys_typing(void)
{
    uint32_t d = screen_manager();
    if (!d) return 0;
    int n = widget_count(d);
    if (n < 0 || n > 0x4b0) return 0;
    for (int i = 0; i < n; i++) {
        uint32_t w = widget_at(d, i);
        if ((rd32(g_mem, w + 0x0c) & 8) && (int32_t)rd32(g_mem, w + 0x44) >= 0) return 1;
    }
    return 0;
}

int keys_continue_game(int *x, int *y) { return !keys_typing() && find_left_bar_button(CONTINUE_ID, x, y); }

int keys_back(int *x, int *y) { return !keys_typing() && find_left_bar_button(BACK_ID, x, y); }

/* The text of a widget, at +0x80, with a 0 at the end. */
static const char *label(uint32_t w) { return (const char *)(g_mem + w + 0x80); }

/* 1 when a clickable button of the left bar has a text that starts with this prefix. */
int keys_left_bar_label(const char *prefix)
{
    uint32_t d = screen_manager();
    if (!d || rd32(g_mem, d) != 0) return 0;
    int n = widget_count(d);
    if (n < 0 || n > 0x4b0) return 0;
    for (int i = 0; i < n; i++) {
        uint32_t w = widget_at(d, i);
        if (in_left_bar(w) && clickable(d, w) && !strncmp(label(w), prefix, strlen(prefix))) return 1;
    }
    return 0;
}

/* The texts of the clickable buttons of the left bar, for RECOMP_SCREEN_LOG. */
void keys_left_bar_labels(char *out, size_t size)
{
    uint32_t d = screen_manager();
    size_t used = 0;
    out[0] = 0;
    if (!d || rd32(g_mem, d) != 0) return;
    int n = widget_count(d);
    if (n < 0 || n > 0x4b0) return;
    for (int i = 0; i < n && used + 20 < size; i++) {
        uint32_t w = widget_at(d, i);
        if (!in_left_bar(w) || !clickable(d, w) || !label(w)[0]) continue;
        size_t at = used + (used ? 1 : 0);
        used += (size_t)snprintf(out + used, size - used, "%s%.16s", used ? "|" : "", label(w));
        for (size_t k = at; k < used; k++)
            if (out[k] == '\n') out[k] = ' ';
    }
}

/* A place outside every open popup, while a popup is open. In this mode a click that hits no row
 * of a popup closes it (0x560c30). */
int keys_outside_popup(int *x, int *y)
{
    uint32_t d = screen_manager();
    if (!d || rd32(g_mem, d) != 1) return 0;
    int n = area_count(d);
    if (n < 0 || n > 0xfa) return 0;
    const int cx[4] = {(int)rt_screen_w - 1, (int)rt_screen_w - 1, (int)rt_screen_w / 2, 0};
    const int cy[4] = {(int)rt_screen_h - 1, 0, (int)rt_screen_h - 1, (int)rt_screen_h - 1};
    for (int k = 0; k < 4; k++) {
        int inside = 0;
        for (int i = 0; i < n && !inside; i++) {
            uint32_t a = area_at(d, i);
            if (!rd32(g_mem, a + 0xbed) || (int16_t)rd16(g_mem, a + 0x212) == -1) continue;
            inside = cx[k] >= (int32_t)rd32(g_mem, a + 4) && cx[k] <= (int32_t)rd32(g_mem, a + 0xc) &&
                     cy[k] >= (int32_t)rd32(g_mem, a + 8) && cy[k] <= (int32_t)rd32(g_mem, a + 0x10);
        }
        if (!inside) { *x = cx[k]; *y = cy[k]; return 1; }
    }
    return 0;
}

/* The N key (issue 209). */
int keys_news(int *x, int *y)
{
    static NewsKeyWidget list[NEWS_KEY_MAX_WIDGETS];
    uint32_t d = screen_manager();
    if (!d || rd32(g_mem, d) != 0 || keys_typing() || waits_box_open()) return 0;
    /* The yes/no screens 0x58f7c0 and 0x591b70 answer on N (0x590240, 0x591e0d). */
    if (!news_key_allowed(waits_polled_build(), net_session_joined())) return 0;
    int n = widget_count(d);
    if (n < 0 || n > NEWS_KEY_MAX_WIDGETS) return 0;
    for (int i = 0; i < n; i++) {
        uint32_t w = widget_at(d, i);
        list[i].id = (int32_t)rd32(g_mem, w + 0x08);
        list[i].clickable = clickable(d, w);
        list[i].x1 = (int32_t)rd32(g_mem, w + 0x10);
        list[i].y1 = (int32_t)rd32(g_mem, w + 0x14);
        list[i].x2 = (int32_t)rd32(g_mem, w + 0x18);
        list[i].y2 = (int32_t)rd32(g_mem, w + 0x1c);
    }
    return news_key_pick(waits_polled_build() == NEWS_KEY_NEWS_BUILD, (int32_t)(90u * rt_screen_w / 800u), list, n, x, y);
}

/* A right-click on a name (issue 263): the staff record (the data of the link, 0x764b2a) of a link to a staff profile
 * at this place, or 0. */
uint32_t keys_name_at(int x, int y)
{
    uint32_t d = screen_manager();
    if (!options_bool(OPT_RIGHT_CLICK_MENU) || !d || rd32(g_mem, d) != 0 || keys_typing() || waits_box_open()) return 0;
    int n = widget_count(d);
    for (int i = n - 1; i >= 0; i--) {
        uint32_t w = widget_at(d, i);
        if (rd16(g_mem, w + 0x08) == 0x7d7u && rd32(g_mem, w + 0x48) && clickable(d, w) &&
            x >= (int32_t)rd32(g_mem, w + 0x10) && x <= (int32_t)rd32(g_mem, w + 0x18) &&
            y >= (int32_t)rd32(g_mem, w + 0x14) && y <= (int32_t)rd32(g_mem, w + 0x1c))
            return rd32(g_mem, w + 0x48);
    }
    return 0;
}

/* The staff of the screen that the Display d shows. */
static uint32_t shown_staff(uint32_t d)
{
    for (uint32_t i = 0; i < 16; i++) {
        if (rd32(g_mem, 0xb74c4cu + i * 0x300u) != d) continue;
        uint32_t node = rd32(g_mem, 0xb74450u + 0x7e2u + i * 0x300u);
        return node ? rd32(g_mem, node + 0x14u) : 0;
    }
    return 0;
}

/* The Action button of the profile that the right-click opened, at. */
int keys_action_button(uint32_t staff, int *x, int *y)
{
    uint32_t d = screen_manager();
    if (!staff || !d || waits_polled_build() != 0x870700u) return 0;
    int ax = (int)(720u * rt_screen_w / 800u), ay = (int)(14u * rt_screen_h / 600u), found = 0;
    for (int i = widget_count(d) - 1; i >= 0 && !found; i--) {
        uint32_t w = widget_at(d, i);
        found = (int16_t)rd16(g_mem, w + 0x7c) != -1 && clickable(d, w) &&
                ax >= (int32_t)rd32(g_mem, w + 0x10) && ax <= (int32_t)rd32(g_mem, w + 0x18) &&
                ay >= (int32_t)rd32(g_mem, w + 0x14) && ay <= (int32_t)rd32(g_mem, w + 0x1c);
    }
    if (!found || shown_staff(d) != staff) return 0;
    *x = ax;
    *y = ay;
    return 1;
}
