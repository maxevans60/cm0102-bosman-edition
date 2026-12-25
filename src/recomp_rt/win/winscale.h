/* The scaling of the picture to the window (user32.c, 0.6.0 picture fill, spec
 * the research notes). */
#ifndef WINSCALE_H
#define WINSCALE_H

/* The fit of a pic_w x pic_h picture to an out_w x out_h window (real pixels): the scale that keeps the shape and
 * fills the window in one direction. */
static inline double winscale_fit(int out_w, int out_h, int pic_w, int pic_h)
{
    if (out_w <= 0 || out_h <= 0 || pic_w <= 0 || pic_h <= 0) return 1;
    double fit = (double)out_w / pic_w;
    if ((double)out_h / pic_h < fit) fit = (double)out_h / pic_h;
    return fit;
}

/* The whole number for the work texture: 1 means no work texture. max_w x max_h: the largest texture of the renderer
 * (0: no limit). */
static inline int winscale_work(int out_w, int out_h, int pic_w, int pic_h, int max_w, int max_h)
{
    double fit = winscale_fit(out_w, out_h, pic_w, pic_h);
    int k = (int)fit;
    if (fit - k > 0.001) k++;
    if (k < 1) k = 1;
    while (k > 1 && ((max_w > 0 && pic_w * k > max_w) || (max_h > 0 && pic_h * k > max_h))) k--;
    return k;
}

/* Full screen with a change of the screen to 800x600, as the original does: only in classic mode, and only when the
 * screen lists an 800x600 mode. */
static inline int winscale_mode_change(int pic_w, int pic_h, int has_800x600)
{
    return pic_w == 800 && pic_h == 600 && has_800x600;
}

/* Full screen at the start of the game. */
static inline int winscale_start_full(int pref_full, int prefs_saved, int remember_on, int remembered_known,
                                      int remembered_full)
{
    if (remember_on && remembered_known) return remembered_full != 0;
    return prefs_saved && pref_full != 0;
}

/* The hint for widescreen on a short screen: the picture is 1280x800 and the screen is less than 800 real
 * pixels high. */
#define WINSCALE_SHORT_SCREEN 800
static inline int winscale_short_screen(int pic_w, int screen_h)
{
    return pic_w > 800 && screen_h > 0 && screen_h < WINSCALE_SHORT_SCREEN;
}

#endif
