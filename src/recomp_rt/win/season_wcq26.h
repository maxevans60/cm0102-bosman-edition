/* World Cup qualifying from the 2026 cycle (0.6.0 slice 29, season_wcq26.c). */
#ifndef RECOMP_SEASON_WCQ26_H
#define RECOMP_SEASON_WCQ26_H

#include <stdint.h>

/* 1 when a qualifying section plays for a World Cup of 48 teams in a season game. */
int season_wcq26(uint32_t self);

/* Called first by slice 28's wraps of wc_europe_league (season_nl_wc.c) at their entry state: the template 0x9185c0,
 * the play-off 0x919910 and get_asia_play_off_team 0x91def0. */
int season_wcq26_europe_template(void);
int season_wcq26_europe_paths(void);
int season_wcq26_europe_no_asia(void);

/* The test log. */
void season_wcq26_log_pool(uint32_t self, const char *what);

/* The places of each confederation with hosts (0.6.2 slice 5, open item 59; season_wcq26_places.c). Index of a
 * confederation in the arrays. */
enum { WCQ_UEFA, WCQ_CONMEBOL, WCQ_CONCACAF, WCQ_CAF, WCQ_AFC, WCQ_OFC, WCQ_CONFS };

/* The direct places of each confederation (hosts not counted) for its hosts in a World Cup of 48 teams: each keeps
 * its 2026 total less its hosts (UEFA 16, CONMEBOL 6, CONCACAF 6, CAF 9, AFC 8, OFC 1). */
void season_wcq26_places(const int hosts[WCQ_CONFS], int direct[WCQ_CONFS]);

/* The direct places of AFC final group g (0 or 1) of the `places` of the AFC: group A takes the odd one. */
int season_wcq26_asia_group(int places, int g);
/* 1 when the team ended within the direct places of an Asian final group, 0 below them, -1 when it played in neither
 * (issue 282, group fa_verdicts). */
int season_wcq26_asia_final_direct(uint32_t comp, uint32_t team);

#endif
