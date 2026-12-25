/* Rule kind "league_late" of the season change (season_change.h; 0.8.10, F542): a league that missed its update day
 * makes the fixtures of its next season in the past, so they are squeezed into the days after the change. */
#include "win.h"
#include "season.h"
#include "season_change.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_KIND 0x43u              /* byte: 2 for a league */
#define COMP_YEAR 0x40u              /* s16: the edition year */

static int fix_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *e = getenv("RECOMP_LEAGUE_LATE");
        on = !(e && !strcmp(e, "off"));
    }
    return on;
}

/* RECOMP_TEST_LEAGUE_LATE=<file>:<season>: 1 when the league of this class file does not start that season. */
static int test_hold(const char *file, int season)
{
    const char *e = getenv("RECOMP_TEST_LEAGUE_LATE");
    if (!e || !*e) return 0;
    const char *colon = strchr(e, ':');
    if (!colon || (size_t)(colon - e) != strlen(file) || strncmp(e, file, (size_t)(colon - e))) return 0;
    return atoi(colon + 1) == season;
}

static void league_late_before(const SeasonChange *c)
{
    if (!season_code_on() || !c->comp || c->start) return;
    if (rd8(g_mem, c->comp + COMP_KIND) != 2) return;
    if (!c->nation) return;                                 /* a continental or world league can play every other year */
    if (test_hold(c->file, c->season)) {
        season_change_skip();
        fprintf(stderr, "recomp: league_late: test: %s does not start %d\n", c->file, c->season);
        return;
    }
    if (!fix_on()) return;
    int year = (int16_t)rd16(g_mem, c->comp + COMP_YEAR);
    if (year + 1 >= c->season) return;                      /* on time, or ahead: the original */
    wr16(g_mem, c->comp + COMP_YEAR, (uint16_t)(c->season - 1));
    fprintf(stderr, "recomp: league_late: %s was late, edition year %d, starts %d (year %d to %d)\n", c->file, year,
            c->season, year, c->season - 1);
}

const SeasonRuleKind season_kind_league_late = {"league_late", NULL, NULL, NULL, NULL, league_late_before, NULL};
