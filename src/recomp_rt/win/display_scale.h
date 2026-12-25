#ifndef RECOMP_DISPLAY_SCALE_H
#define RECOMP_DISPLAY_SCALE_H

#include <stdint.h>

/* The coordinate scale of widescreen mode (display.c), with no game memory, so ctest net_scale tests it alone.
 * ds_screen: a coordinate for 800x600 on a screen `screen` pixels across (or down). */
uint32_t ds_screen(uint32_t v, uint32_t screen, uint32_t classic, int far_edge);
uint32_t ds_classic(uint32_t v, uint32_t screen, uint32_t classic, int far_edge);

#endif
