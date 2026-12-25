/* Rule kind "names" of the season change (season_change.h): a competition takes its name of the new season from the
 * names table of slice 15. */
#include "win.h"
#include "season_change.h"
#include "season_names.h"

#include <stdio.h>
#include <string.h>

/* The object number matters: a file with two objects (ger_regional: North and South) has a name for each. */
static void names_after(const SeasonChange *c)
{
    char old[64], now[64];
    if (!season_names_rename_object(c->comp, c->season, old, sizeof old)) return;
    uint32_t rec = rd32(g_mem, c->comp + 4);
    snprintf(now, sizeof now, "%.50s", win_str(rec + 4));
    if (!strcmp(old, now)) return;                  /* only the short name changed: no news */
    if (*old) season_change_news("%s is now called %s.", old, now);
    else season_change_news("A competition is now called %s.", now);
}

const SeasonRuleKind season_kind_names = {"names", NULL, NULL, NULL, NULL, NULL, names_after};
