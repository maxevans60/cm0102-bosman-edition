/* The N key (0.8.0 issue 209): the pure part, which widget of the screen the key presses. The game's news
 * button and its "Next Unread" button are found by action id, so the key only clicks what a click would.
 * docs/research/2026-12-03-news-key-0.8.0.md. */
#ifndef NEWS_KEY_H
#define NEWS_KEY_H

#include <stdint.h>

#define NEWS_KEY_YOU_HAVE_NEWS 0x3e9   /* left bar cell "You Have News" (menubar_build 0x75db00: 0x760d62, 0x761db1) */
#define NEWS_KEY_NEXT_UNREAD 5         /* "Next Unread" of the news screen (build 0x7881e0, call 0x788eae) */
#define NEWS_KEY_MAX_WIDGETS 0x4b0

typedef struct {
    int32_t id;                        /* action id, widget + 0x08 */
    int clickable;                     /* 1: flag 2 and in an open top-level area (keys.c) */
    int32_t x1, y1, x2, y2;            /* inclusive rectangle */
} NewsKeyWidget;

/* The place to click for N, in *x and *y. Returns 1 when a button takes it, else 0.
 * On the news screen it is "Next Unread", which the screen draws as a plain text, not a button, when no item is
 * unread. On any other screen it is the "You Have News" cell, which the left bar draws only when an item is unread.
 * left_edge: the first x that is not in the left bar. */
int news_key_pick(int on_news_screen, int32_t left_edge, const NewsKeyWidget *w, int n, int *x, int *y);

#endif
