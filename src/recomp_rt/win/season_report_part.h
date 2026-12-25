/* Which part of the rules report a human turn writes (season_report.c season_report_turn). */
#ifndef SEASON_REPORT_PART_H
#define SEASON_REPORT_PART_H

/* y and m: the game date. last_start and last_end: the last season of each part, -1 before the first turn. */
static inline int season_report_part(int start_year, int y, int m, int stop_at_start, int *last_start,
                                     int *last_end, int *season)
{
    if (*last_start < 0) {
        int now = m >= 7 ? y : y - 1;           /* the season of the date */
        if (now <= start_year || stop_at_start) {
            *season = now <= start_year ? start_year : now;
            *last_start = *season;
            return 's';
        }
        *last_start = *last_end = now - 1;      /* a later season: the parts before it are another program's */
    }
    if (m >= 8 && y > *last_start) {
        *season = *last_start = y;
        return 's';
    }
    if (m >= 6 && m < 8 && y - 1 > *last_end && y - 1 >= start_year) {
        *season = *last_end = y - 1;
        return 'e';
    }
    return 0;
}

#endif
