/* The attribute colour schemes (0.8.0 slice 15, issue 109), without game memory, so that tests/attrscheme
 * can test them (columns.c). Option attribute_colours: Off, Bosman, Classic.
 *
 * Bosman is the scheme of 0.2.0 to 0.7.x in four bands: 1 to 5 red, 6 to 10 amber, 11 to 15 light green,
 * 16 to 20 bright green. Classic is the scheme that older patchers used: dark red for 20, through red,
 * orange, yellow and green to grey for 1. Both are light enough for the dark backgrounds of the game. A
 * colour is RGB565. */
#ifndef RECOMP_ATTR_SCHEME_H
#define RECOMP_ATTR_SCHEME_H

#include <stdint.h>

enum { ATTR_SCHEME_OFF = 0, ATTR_SCHEME_BOSMAN = 1, ATTR_SCHEME_CLASSIC = 2 };

#define ATTR_RGB565(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

/* The Classic colour of a value 1 to 20, from index 0 (value 1, grey) to index 19 (value 20, dark red). */
static const uint16_t attr_classic[20] = {
    ATTR_RGB565(120, 120, 120), ATTR_RGB565(128, 128, 128), ATTR_RGB565(136, 136, 136),
    ATTR_RGB565(144, 144, 144), ATTR_RGB565(152, 152, 160), ATTR_RGB565(128, 150, 176),
    ATTR_RGB565(112, 160, 192), ATTR_RGB565(96, 176, 176),  ATTR_RGB565(96, 192, 144),
    ATTR_RGB565(120, 208, 120), ATTR_RGB565(160, 224, 96),  ATTR_RGB565(200, 232, 80),
    ATTR_RGB565(240, 232, 64),  ATTR_RGB565(255, 208, 48),  ATTR_RGB565(255, 176, 32),
    ATTR_RGB565(255, 140, 32),  ATTR_RGB565(255, 96, 32),   ATTR_RGB565(240, 48, 32),
    ATTR_RGB565(208, 16, 16),   ATTR_RGB565(176, 0, 0)};

/* The colour (RGB565) of value v for a scheme (ATTR_SCHEME_*), or 0 for Off, an unknown scheme or a value
 * outside 1 to 20. */
static inline uint32_t attr_scheme_colour(int scheme, int v)
{
    if (v < 1 || v > 20) return 0;
    if (scheme == ATTR_SCHEME_BOSMAN)
        return v <= 5 ? 0xFA8Au : v <= 10 ? 0xFD84u : v <= 15 ? 0xA70Cu : 0x37E6u;
    if (scheme == ATTR_SCHEME_CLASSIC) return attr_classic[v - 1];
    return 0;
}

#endif
