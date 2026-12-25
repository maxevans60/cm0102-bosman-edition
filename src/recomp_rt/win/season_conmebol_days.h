/* The match days of the South American section of World Cup qualifying in a season game (open item 163 of 0.6.2). */
#ifndef RECOMP_SEASON_CONMEBOL_DAYS_H
#define RECOMP_SEASON_CONMEBOL_DAYS_H

/* 1 when day z (days from 1 January 1970) lies in the days of a South American finals tournament
 * (season_intl_finals_busy for the confederation), so no round takes it. */
typedef int (*SeasonConmebolBusy)(long z);

/* The span of the window rule. */
void season_conmebol_span(int wc, long *first, long *last);

/* 1 when day z is a real matchday of the cycles 2006 to 2026 (real[]): it can lie outside the FIFA list (9 June 2012,
 * Euro 2012; 1 June 2004), and a qualifier on it keeps its day (season_friendly_dates.c fifa_target_by). */
int season_conmebol_real_day(long z);

/* The fields of a round record of the template. */
void season_conmebol_round_fields(long z, int base, int *doy, int *year_off, int *flag);

/* The days of the `rounds` rounds (in order) of the section of World Cup year wc, as days from 1 January 1970, in
 * out[]. 18 rounds of the cycles 2006, 2010, 2014, 2018 and 2026 made before their first day: the real days. */
int season_conmebol_days(int wc, int rounds, long earliest, SeasonConmebolBusy busy, long out[]);

/* The day the section makes its fixtures (WcSouthAmericanLeague +0xb6 day and +0xb8 year offset, set_up_rules
 * 0x921040 at 0x921118 and 0x921133; update_for_date 0x921160 makes them on that day only, 0x921206..0x92123a). */
long season_conmebol_make_day(long first_round, long original, long today);

#endif
