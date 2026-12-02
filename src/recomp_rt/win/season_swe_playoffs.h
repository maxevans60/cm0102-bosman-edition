/* The play-offs of Superettan and the Swedish third tier (0.7.4 slice 16, items P39, P40 and P74;
 * season_swe_playoffs.c). */
#ifndef RECOMP_SEASON_SWE_PLAYOFFS_H
#define RECOMP_SEASON_SWE_PLAYOFFS_H

#include <stdint.h>

/* The stages of the Second Division object in an edition of two groups: Sodra, then at most these ties. */
#define SWE_PO_MAX_TIES 4

/* After set_up_rules of Superettan (season_sizes_rules): the play-off of the 3rd and the 4th from the real 2026. */
void season_swe_po_rules(uint32_t obj);
/* From create_table of the Second Division in an edition of two groups (season_swe_groups.c): the play-off places of
 * Superettan and of the groups, the stage array and the stage count. */
void season_swe_po_table(uint32_t second, int season, const char *playoffs_text);
/* Before the promotion chain: the statuses of the ties that are played. */
void season_swe_po_apply(uint32_t second, uint32_t sodra);
/* The Lower Division clubs that won a relegation play-off, which go up (at most max). */
int season_swe_po_winners(uint32_t second, uint32_t *club, int max);

#endif
