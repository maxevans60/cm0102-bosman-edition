/* The N key (0.8.0 issue 209): the pure part, which widget of the screen the key presses. */
#ifndef NEWS_KEY_H
#define NEWS_KEY_H

#include <stdint.h>

#define NEWS_KEY_YOU_HAVE_NEWS 0x3e9   /* left bar cell "You Have News" (menubar_build 0x75db00: 0x760d62, 0x761db1) */
#define NEWS_KEY_NEXT_UNREAD 5         /* "Next Unread" of the news screen (build 0x7881e0, call 0x788eae) */
#define NEWS_KEY_MAX_WIDGETS 0x4b0
#define NEWS_KEY_NEWS_BUILD 0x7881e0u     /* the news screen */
#define NEWS_KEY_ASK_BUILD_A 0x58f7c0u    /* yes/no screens: input 0x58ff80 reads the character 0xb67a24 at 0x590240 */
#define NEWS_KEY_ASK_BUILD_B 0x591b70u    /* input 0x591dc0 reads it at 0x591e0d: Y, y, Enter answer yes, N, n, Esc no */

/* 1 when the key may act: the top screen is known (build not 0: it took an input poll), it is no yes/no screen, and
 * this program is not the joiner of a network game (its stack may lack the host's node). */
int news_key_allowed(uint32_t top_build, int joined);

typedef struct {
    int32_t id;                        /* action id, widget + 0x08 */
    int clickable;                     /* 1: flag 2 and in an open top-level area (keys.c) */
    int32_t x1, y1, x2, y2;            /* inclusive rectangle */
} NewsKeyWidget;

/* The place to click for N, in *x and *y. */
int news_key_pick(int on_news_screen, int32_t left_edge, const NewsKeyWidget *w, int n, int *x, int *y);

#endif
