/* Spain and Portugal: B and C sides newer than the key pairs of 0x540a50 (open items 121 and 122;
 * season_esp_second.c). */
#ifndef RECOMP_SEASON_ESP_SECOND_H
#define RECOMP_SEASON_ESP_SECOND_H

#include <stdint.h>

/* 1 when club. */
int season_esp_barred(uint32_t club, uint32_t div, uint32_t (*planned)(uint32_t club));

/* The club moves of a new game start: the names are read again. */
void season_esp_second_moves(void);

/* Around the original's exchange of the Portuguese Second Division B, por_prm_exchange_second_b_with_lower 0x7cff70.
 * */
/* 1 when a Portuguese reserve side has a club above it in the third tier or lower, so it stays out of the tier's pool
 * (items 121, 122; the pool of season_divisions.c). */
int season_esp_second_barred(uint32_t club);
void season_esp_second_pool(uint32_t nation_key, int phase);

#endif
