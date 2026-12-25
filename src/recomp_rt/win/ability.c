/* Current and potential ability on the player profile (0.8.4, GitHub issue 231; option show_ability, off). */
#include "win.h"
#include "options.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEXT 0xde1f64u
#define TEXT_ROOM 1000u

void rt_profile_ability(uint32_t staff)
{
    if (!staff || !options_bool(OPT_SHOW_ABILITY)) return;
    uint32_t data = rd32(g_mem, staff + 0x61);
    if (!data) return;
    int current = (int16_t)rd16(g_mem, data + 0x05), potential = (int16_t)rd16(g_mem, data + 0x07);
    char *t = (char *)g_mem + TEXT;
    size_t n = strnlen(t, TEXT_ROOM);
    if (n >= TEXT_ROOM - 64) return;
    if (potential > 0) snprintf(t + n, 64, " CA %d, PA %d.", current, potential);
    else snprintf(t + n, 64, " CA %d.", current);
    /* RECOMP_COLOUR_LOG=1 (a test aid, as in columns.c): tests/smoke/player_screen_run.py reads the numbers. */
    if (getenv("RECOMP_COLOUR_LOG")) fprintf(stderr, "recomp: profile ability %d potential %d\n", current, potential);
}
