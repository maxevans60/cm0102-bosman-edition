/* The rule option "Creativity and marking fixes" (0.8.0 slice 11, GitHub issue 130; tools/recomp/creativity_marking.py
 * has the trace). Off, both hooks give the original's result. No hook draws a random number. */
#include "win.h"
#include "rules.h"
#include "../rt.h"

/* MATCH_PLAYER::calc_match_attributes 0x6ec010 at 0x6eda39: 1 reads Creativity for a CA of 125 or more. */
uint32_t rt_creativity_fix(void)
{
    return (uint32_t)rule_on(RULE_CREATIVITY_MARKING);
}

/* MATCH_PLAYER::calc_ratings 0x6eecb0 at 0x6ef644 (Positioning) and 0x6ef6d8 (Marking): the byte to store for the
 * truncated sum. Its reader 0x6f44a0 takes the byte as signed, so 127 is the most that it can hold. */
uint32_t rt_marking_byte(uint32_t sum)
{
    if ((int32_t)sum > 127 && rule_on(RULE_CREATIVITY_MARKING)) return 127u;
    return sum & 0xffu;
}
