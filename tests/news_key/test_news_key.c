/* Test of the pure logic of the N key (src/recomp_rt/win/news_key.c, issue 209). Usage: news_key_test */
#include "news_key.h"

#include <stdio.h>

static int failures;

#define CHECK(cond) do { if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } } while (0)

#define EDGE 90

/* A left bar with Continue Game, the news cell and a Back arrow. */
static const NewsKeyWidget bar_news = {NEWS_KEY_YOU_HAVE_NEWS, 1, 10, 550, 80, 590};

int main(void)
{
    int x = -1, y = -1;
    NewsKeyWidget other_screen[] = {
        {-2, 1, 10, 500, 80, 520},
        {0x3e8, 1, 10, 520, 80, 548},
        bar_news,
        {7, 1, 200, 100, 300, 120},
    };
    /* Another screen: the news cell. */
    CHECK(news_key_pick(0, EDGE, other_screen, 4, &x, &y) == 1 && x == 45 && y == 570);
    /* No news cell (nothing unread): no key. */
    CHECK(news_key_pick(0, EDGE, other_screen, 2, &x, &y) == 0);
    CHECK(news_key_pick(0, EDGE, other_screen, 0, &x, &y) == 0);
    CHECK(news_key_pick(0, EDGE, NULL, 3, &x, &y) == 0);
    CHECK(news_key_pick(0, EDGE, other_screen, -1, &x, &y) == 0);
    CHECK(news_key_pick(0, EDGE, other_screen, NEWS_KEY_MAX_WIDGETS + 1, &x, &y) == 0);
    /* A news cell that takes no click (a label, or in a closed area). */
    NewsKeyWidget dead = bar_news;
    dead.clickable = 0;
    CHECK(news_key_pick(0, EDGE, &dead, 1, &x, &y) == 0);
    /* A widget with the id of the news cell outside the left bar is not the cell. */
    NewsKeyWidget outside = {NEWS_KEY_YOU_HAVE_NEWS, 1, 400, 100, 500, 120};
    CHECK(news_key_pick(0, EDGE, &outside, 1, &x, &y) == 0);

    /* The news screen: Next Unread (x 655 to 780, 20 high), the left bar also shows the news cell. */
    NewsKeyWidget news_screen[] = {
        bar_news,
        {1, 1, 100, 100, 300, 120},
        {NEWS_KEY_NEXT_UNREAD, 1, 655, 480, 780, 500},
        {3, 1, 100, 300, 120, 320},
    };
    CHECK(news_key_pick(1, EDGE, news_screen, 4, &x, &y) == 1 && x == 717 && y == 490);
    /* Nothing unread: the screen draws a text (not clickable), so no key, and the news cell is not pressed. */
    news_screen[2].clickable = 0;
    x = y = -1;
    CHECK(news_key_pick(1, EDGE, news_screen, 4, &x, &y) == 0 && x == -1 && y == -1);
    /* Next Unread in the left bar is not the button. */
    NewsKeyWidget bar_five = {NEWS_KEY_NEXT_UNREAD, 1, 10, 100, 80, 120};
    CHECK(news_key_pick(1, EDGE, &bar_five, 1, &x, &y) == 0);
    /* Next Unread is ignored away from the news screen. */
    NewsKeyWidget next = {NEWS_KEY_NEXT_UNREAD, 1, 655, 480, 780, 500};
    CHECK(news_key_pick(0, EDGE, &next, 1, &x, &y) == 0);
    /* Widescreen: the left edge and the rectangle scale. */
    NewsKeyWidget wide = {NEWS_KEY_NEXT_UNREAD, 1, 1200, 480, 1400, 500};
    CHECK(news_key_pick(1, 160, &wide, 1, &x, &y) == 1 && x == 1300 && y == 490);
    /* The first clickable one wins. */
    NewsKeyWidget two[] = {{NEWS_KEY_NEXT_UNREAD, 0, 655, 480, 780, 500}, {NEWS_KEY_NEXT_UNREAD, 1, 655, 510, 780, 530}};
    CHECK(news_key_pick(1, EDGE, two, 2, &x, &y) == 1 && y == 520);

    /* Yes/no screens, no polled screen and a joiner give no key. */
    CHECK(news_key_allowed(NEWS_KEY_NEWS_BUILD, 0) == 1 && news_key_allowed(0x6b2d80, 0) == 1);
    CHECK(news_key_allowed(0x58f7c0, 0) == 0 && news_key_allowed(0x591b70, 0) == 0);
    CHECK(news_key_allowed(0, 0) == 0 && news_key_allowed(NEWS_KEY_NEWS_BUILD, 1) == 0);

    if (failures) { printf("%d failures\n", failures); return 1; }
    printf("news key: all checks passed\n");
    return 0;
}
