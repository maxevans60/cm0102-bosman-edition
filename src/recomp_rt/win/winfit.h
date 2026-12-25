/* The size of a new window on a small screen (0.4.0 slice 10). */
#ifndef WINFIT_H
#define WINFIT_H

static inline void winfit_size(int w, int h, int max_w, int max_h, int *out_w, int *out_h)
{
    *out_w = w;
    *out_h = h;
    if (max_w <= 0 || max_h <= 0 || (w <= max_w && h <= max_h)) return;
    if ((long long)w * max_h > (long long)h * max_w) {      /* the width limits */
        *out_w = max_w;
        *out_h = (int)((long long)h * max_w / w);
    } else {                                                /* the height limits */
        *out_h = max_h;
        *out_w = (int)((long long)w * max_h / h);
    }
}

/* Windows display scaling. */
static inline int winfit_points(int px, int pixels, int points)
{
    if (pixels <= 0 || points <= 0) return px;
    return (int)(((long long)px * points + pixels - 1) / pixels);
}

#endif
