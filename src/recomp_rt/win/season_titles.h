/* Titles taken away after the season (0.6.2 item 108). */
#ifndef SEASON_TITLES_H
#define SEASON_TITLES_H

/* The name of the club that held the title of competition `comp` in the start season `start`, place k. */
const char *season_title_then(const char *comp, int start, int label, const char *row, int k, const char **nation);

/* 1 when the table holds competition `comp` in the start season `start`. */
int season_title_has(const char *comp, int start);

#endif
