/* The play-offs of Northern Ireland, the Republic of Ireland and Wales in the game (0.7.4 slice 18; season_uk_po.c, the
 * forms season_uk_po_plan.h). */
#ifndef RECOMP_SEASON_UK_PO_H
#define RECOMP_SEASON_UK_PO_H

#include <stdint.h>

/* After the other rule steps of set_up_rules (season_sizes_rules): the stages, the places and the shape notes. */
void season_uk_po_rules(uint32_t obj);
/* The wrap of 0x5a8f60 (season_uefa_cup.c): 1 when obj is wel_first, nir_prm or ire_prm in a season with a play-off. */
int season_uk_po_advance(uint32_t obj);
/* The wraps of IreFirst's advance_stage and result handler (season_playoffs.c). The result: 0 not a tie of this kind, 1
 * done (the caller returns), 2 the last tie (the caller goes on with the English handler 0x576c50). */
int season_uk_po_tie_advance(uint32_t obj);
int season_uk_po_tie_result(uint32_t obj, uint32_t club, int code, int stage);
/* The wrap of 0x686940 (season_playoffs.c): 1 when the result is one of a European play-off or of the play-out. */
int season_uk_po_result(uint32_t obj, uint32_t club, int code, int stage);
/* The wrap of 0x68aa30 (season_bel_playoffs.c), after the original. */
void season_uk_po_final_places(uint32_t obj);
/* season_playoffs_hold, as season_europe_po_unfinished; the net of plain leagues, as season_europe_po_holds. */
int season_uk_po_unfinished(int e, int year, const char **file);
int season_uk_po_holds(uint32_t obj);

#endif
