/* The N key: see news_key.h. */
#include "news_key.h"

int news_key_pick(int on_news_screen, int32_t left_edge, const NewsKeyWidget *w, int n, int *x, int *y)
{
    if (!w || n < 0 || n > NEWS_KEY_MAX_WIDGETS) return 0;
    int32_t want = on_news_screen ? NEWS_KEY_NEXT_UNREAD : NEWS_KEY_YOU_HAVE_NEWS;
    for (int i = 0; i < n; i++) {
        if (w[i].id != want || !w[i].clickable) continue;
        int in_bar = w[i].x1 < left_edge;
        if (in_bar == on_news_screen) continue;      /* the news button is in the bar, Next Unread is not */
        *x = (w[i].x1 + w[i].x2) / 2;
        *y = (w[i].y1 + w[i].y2) / 2;
        return 1;
    }
    return 0;
}

int news_key_allowed(uint32_t top_build, int joined)
{
    return top_build && !joined && top_build != NEWS_KEY_ASK_BUILD_A && top_build != NEWS_KEY_ASK_BUILD_B;
}
