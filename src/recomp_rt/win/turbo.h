#ifndef RECOMP_TURBO_H
#define RECOMP_TURBO_H

#include <stdint.h>

/* The test turbo RECOMP_TURBO=<level> (test only, turbo.c): 0 off (the default), 1 to 6. Read once. */
int turbo_level(void);

/* 1 when the turbo skips this call of update_club_shortlist 0x83a730 or make_club_bids 0x84a020 (both thiscall
 * (club), ret 4), made from the day loop's club loop. The wraps live in tier_a.c. */
int turbo_skip_update(uint32_t club);
int turbo_skip_bids(uint32_t club);

/* The window of one sorted position list that level 2 shows (turbo.c), and its self-test. */
uint32_t turbo_window(const uint8_t *rows, uint32_t n, int loan, double k, double budget, uint64_t r, uint32_t cap,
                      uint32_t *hi);
int turbo_self_test(void);

/* 1 when level 3 skips today's background matches, SimulatedStats::play_daily_matches 0x84be20 (wrap in tier_a.c). */
int turbo_skip_background(void);

/* 1 when level 4 gives a simulated match the instant result of tier_a.c (wrap of 0x6beeb0). */
int turbo_instant_result(void);

/* Level 6 (turbo.c): the offers loop of 0x842c00, and the sort of the position lists (wraps in tier_a.c). */
int turbo_offers_swap(void);
void turbo_offer_part(const uint8_t *list, uint32_t n, uint32_t start, uint32_t k, uint8_t *out);
void turbo_offers_restore(void);
void turbo_note_build(void);
int turbo_skip_sort(void);

#endif
