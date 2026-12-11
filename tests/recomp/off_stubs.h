/* The runtime functions that recompiled game code calls for a fix or an option, as the test programs of
 * tests/recomp have them: every one gives the answer of the original. The tests compare with the Unicorn run of
 * the original, so a fix that changes the game must stay off here.
 *
 *   rt_load_all_rows        0 rows: the load-all-players option is off, the original's table sizes.
 *   rt_net_classic_x/y,
 *   rt_net_screen_x/y       the value as it is: classic 800 x 600, where the network scale is the identity.
 *   rt_net_rect_in16        no change to the four words.
 *   rt_text_size            the value as it is: normal text size.
 *   rt_permit_loan_played   0: a loan player who did not play still counts as missed, as in the original.
 *   rt_squad_allocate_*     begin does nothing, mark 0 and high 0: only the original's numbers 1 to 50.
 */
#ifndef TESTS_RECOMP_OFF_STUBS_H
#define TESTS_RECOMP_OFF_STUBS_H
#include "rt.h"

uint32_t rt_load_all_rows(uint32_t from_save) { (void)from_save; return 0; }
uint32_t rt_net_classic_x(uint32_t v, int far_edge) { (void)far_edge; return v; }
uint32_t rt_net_classic_y(uint32_t v, int far_edge) { (void)far_edge; return v; }
uint32_t rt_net_screen_x(uint32_t v, int far_edge) { (void)far_edge; return v; }
uint32_t rt_net_screen_y(uint32_t v, int far_edge) { (void)far_edge; return v; }
void rt_net_rect_in16(uint32_t x1_at, uint32_t y1_at, uint32_t x2_at, uint32_t y2_at)
{
    (void)x1_at; (void)y1_at; (void)x2_at; (void)y2_at;
}
uint32_t rt_text_size(uint32_t v) { return v; }
uint32_t rt_permit_loan_played(uint32_t tm, uint32_t staff, uint32_t club) { (void)tm; (void)staff; (void)club; return 0; }
void rt_squad_allocate_begin(void) {}
uint32_t rt_squad_allocate_mark(uint32_t number) { (void)number; return 0; }
uint32_t rt_squad_allocate_high(uint32_t club) { (void)club; return 0; }
#endif
