/* A fix for the error box "league_stage.cpp 533" of a league load (tools/recomp/league_load.py). */
#include "win.h"
#include "../rt.h"

#include <stdlib.h>
#include <string.h>

uint32_t rt_league_row_read_failed(uint32_t league)
{
    const char *off = getenv("RECOMP_BOX_FIXES");
    if (off && !strcmp(off, "off")) return 1;
    return (int16_t)rd16(g_mem, league + 0xa7u) != 0;
}
