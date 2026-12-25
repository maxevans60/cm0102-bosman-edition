/* The start-year clear of the history rows of the data (season_history_start.h). */
#include "season_history_start.h"

int season_history_start_clear(int n, const int *state, unsigned char *clear)
{
    int pass = 0, same = 0, k = 0;       /* pass: the other states' rows stay out of the test */
    for (int i = 0; i < n; i++) pass |= state[i] != 1;
    for (int i = 0; i < n; i++) same += !(pass && state[i] == 1);
    for (int i = 0; i < n; i++) {
        clear[i] = same < 2 && !(pass && state[i] == 1);
        k += clear[i];
    }
    return k;
}
