/* ctest season_report_part: the parts of the rules report (season_report_part.h), with no game.
 * F389: a chain leg loads the save of a later season and must not write parts of earlier seasons. */
#include <stdio.h>
#include <string.h>
#include "season_report_part.h"

static int bad;

/* One program: human turns on the 13th of each month from y1/m1 to y2/m2. The parts as "2001s 2001e ...". */
static void run(const char *name, int start, int y1, int m1, int y2, int m2, int stop, const char *want)
{
    char got[256] = "";
    int last_start = -1, last_end = -1;
    for (int y = y1, m = m1; y < y2 || (y == y2 && m <= m2); m == 12 ? (m = 1, y++) : m++) {
        int season = 0, part = season_report_part(start, y, m, stop, &last_start, &last_end, &season);
        if (part) sprintf(got + strlen(got), "%s%d%c", *got ? " " : "", season, part);
        if (stop && part) break;
    }
    if (strcmp(got, want)) {
        printf("FAIL %s: got \"%s\", want \"%s\"\n", name, got, want);
        bad = 1;
    }
}

int main(void)
{
    run("new game", 2001, 2001, 7, 2003, 6, 0, "2001s 2001e 2002s 2002e");
    run("chain leg: July save of 2003/04", 2001, 2003, 7, 2004, 6, 0, "2003s 2003e");
    run("chain leg: its save in July 2004", 2001, 2003, 7, 2004, 7, 0, "2003s 2003e");
    run("load in September of a later season", 2001, 2003, 9, 2004, 6, 0, "2003s 2003e");
    run("load in January of a later season", 2001, 2004, 1, 2004, 9, 0, "2003e 2004s");
    run("load in June of a later season", 2001, 2004, 6, 2004, 8, 0, "2003e 2004s");
    run("load in the first season", 2007, 2008, 3, 2008, 6, 0, "2007s 2007e");
    run("a checkpoint of a new game", 2008, 2008, 7, 2009, 6, 0, "2008s 2008e");
    run("stop at start, new game", 2010, 2010, 7, 2010, 9, 1, "2010s");
    run("stop at start, later season", 2001, 2003, 7, 2003, 9, 1, "2003s");
    printf("season report part: %s\n", bad ? "FAIL" : "ok");
    return bad;
}
