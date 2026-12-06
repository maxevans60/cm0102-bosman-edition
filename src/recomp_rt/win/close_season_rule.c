/* The rule of the close-season fix (issue 225, close_season.c): a club whose nation's season has ended stays in
 * season while its competitive matches of that season go on. Pure code, tested by tests/rules/test_close_season.c. */
#include "close_season.h"

static int bit(const uint64_t days[2], int k)
{
    return k >= 0 && k < CLOSE_SEASON_DAYS && (int)(days[k >> 6] >> (k & 63) & 1u);
}

/* days: bit k is set when the club plays a competitive match on index day k. k_end: the index day of its nation's
 * end, k_today: the index day of today. The club's matches make a chain when each comes at most CLOSE_SEASON_GAP
 * days after the one before. The chain starts at the club's last match from CLOSE_SEASON_GAP days before the end
 * up to the end. The club is in season on each day up to the last match of the chain, that day too. A club whose
 * next match comes later (the summer qualifiers, the Intertoto Cup) rests from its nation's end, as in the
 * original. */
int close_season_in_season(const uint64_t days[2], int k_end, int k_today)
{
    if (k_end >= k_today || k_end - CLOSE_SEASON_GAP < 0 || k_today >= CLOSE_SEASON_DAYS) return 0;
    int last = -1;
    for (int k = k_end; k >= k_end - CLOSE_SEASON_GAP && last < 0; k--)
        if (bit(days, k)) last = k;
    if (last < 0) return 0;
    for (int k = k_end + 1; k < CLOSE_SEASON_DAYS && k - last <= CLOSE_SEASON_GAP && last < k_today; k++)
        if (bit(days, k)) last = k;
    return last >= k_today;
}
