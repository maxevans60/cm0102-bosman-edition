/* The pitch on the player profile (option position_fit): profile_pitch.c. */
#ifndef RECOMP_PROFILE_PITCH_H
#define RECOMP_PROFILE_PITCH_H

#include "pitch_layout.h"

#include <stdint.h>

/* The rating of each place of the pitch for this player, 1 to 20, or 0 (picker.c). */
void picker_position_ratings(uint32_t staff, int shown[PITCH_SPOTS]);

/* From the area create of the attribute table (groups.c): y1 and y2 of the table. Returns the table's new right
 * edge, x2 when the option is off. */
int profile_pitch_area(int y1, int x2, int y2);
/* The left and right edges of On Loan, the last row of the third column, in the table as it is. */
int profile_pitch_loan_x(int x);
int profile_pitch_loan_right(int x);
/* The weights of the narrower table's columns, in game memory, or 0 when the table has its own width. */
uint32_t profile_pitch_weights(void);
/* When the profile's table is made: the pitch's widgets for this player. */
void profile_pitch_build(uint32_t staff);
/* After the game draws widget w (names.c, through views_widget_drawn): the pitch and its dots. */
void profile_pitch_widget_drawn(uint32_t w);

#endif
