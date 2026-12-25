/* The zone fill table of the Argentine clubs (0.6.0, O259 net B2, O375; tools/seasons/make_arg_zones.py makes
 * season_arg_zones_table.c from docs/research/arg-zones-0.6.0/zones.tsv). */
#ifndef RECOMP_SEASON_ARG_ZONES_H
#define RECOMP_SEASON_ARG_ZONES_H

typedef struct {
    int season, id;
    const char *name;
    char zone;
} SeasonArgZone;

extern const SeasonArgZone season_arg_zones[];
extern const int season_arg_zone_count;

/* The zone letter ('M' or 'I') of the club with this record id and long name in the database of the season, or 0. */
char season_arg_zone_of(int season, int id, const char *name);

#endif
