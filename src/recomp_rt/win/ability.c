/* Current and potential ability on the player profile (0.8.4, GitHub issue 231; option show_ability, off).
 *
 * The player data (staff record +0x61) holds current ability as an s16 at +0x05 (0x544380 reads it at 0x544389 for
 * the ratings that are stored relative to it) and potential ability as an s16 at +0x07 (player.dat rows,
 * tools/seasons/own_db/cmdb1.py). No screen of the original shows either. The profile build 0x870700 has the Born
 * line complete in the text buffer 0xde1f64 at 0x874ff7 (tools/recomp/scout_rating.py calls this hook there, before
 * the last scout rating). With the option on, both numbers go at the end of the line. A potential below 0 is the
 * database's code for a range that the game has not drawn yet: the line then shows the current ability only. The
 * short forms CA and PA keep the line inside the profile's width with a long nationality and the last scout rating.
 *
 * The hook only writes the text of a label. No game value changes, and with the option off the line stays as it is. */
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
