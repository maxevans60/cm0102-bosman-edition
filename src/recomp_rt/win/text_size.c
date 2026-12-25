/* Bigger text in widescreen mode (0.8.0 slice 18, issue 60). */
#include "win.h"
#include "options.h"
#include "screen_text.h"

#include <stdio.h>

static int large;

void text_size_init(void)
{
    large = rt_screen_w != 800u && options_enum(OPT_TEXT_SIZE) == TEXT_LARGE;
    if (large) fprintf(stderr, "recomp: text size large\n");
}

uint32_t rt_text_size(uint32_t v)
{
    return large ? screen_text_scale(v) : v;
}
