/* The dates of a season database's player_setup.cfg in a season game (open item 229, tools/recomp/player_setup.py).
 * */
#include "win.h"
#include "../rt.h"
#include "season.h"
#include "season_dates.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int original(void)
{
    static int v = -1;
    if (v < 0) { const char *e = getenv("RECOMP_PLAYER_SETUP_DATES"); v = e && !strcmp(e, "original"); }
    return v;
}

/* The plan of the game that is made, 0 when nothing moves. Cached by start year and folder. */
static int plan_now(SeasonShiftPlan *out)
{
    static int cached_year = -1, cached_ok;
    static char cached_dir[1100];
    static SeasonShiftPlan cached;
    int N = season_start_year();
    if (N <= SEASON_FIRST_YEAR || !season_code_on() || original()) return 0;
    const char *dir = win_data_set_dir();
    if (N != cached_year || strcmp(dir, cached_dir)) {
        cached_year = N;
        snprintf(cached_dir, sizeof cached_dir, "%s", dir);
        cached_ok = dir[0] && win_data_set_has("player_setup.cfg") && season_dates_plan(dir, N, &cached);
        if (cached_ok) {
            const char *slash = strrchr(dir, '/');
            fprintf(stderr, "recomp: player setup: the dates of player_setup.cfg move by %d years (years before %d by "
                    "%d, real years by %d; %s, the game in %d)\n", cached.contract_old,
                    cached.D > 2010 ? cached.D : 2010, cached.contract_old, cached.contract_real,
                    slash ? slash + 1 : dir, N);
        }
    }
    *out = cached;
    return cached_ok;
}

uint32_t rt_player_setup_year(uint32_t value)
{
    SeasonShiftPlan p;
    if (!plan_now(&p)) return value;
    int y = (int16_t)value;
    return (value & 0xffff0000u) | (uint16_t)(y + season_dates_contract_shift(&p, y));
}
