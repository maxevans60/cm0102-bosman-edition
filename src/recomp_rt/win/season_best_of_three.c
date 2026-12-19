/* Best-of-three ties, the pure part: season_best_of_three.h. */
#include "season_best_of_three.h"

int season_best_of_three_third(int h2, int a2, int h1, int a1, int *host)
{
    int second = (h2 > a2) - (h2 < a2);             /* the second leg's home side: 1 won, -1 lost */
    int first = (a1 > h1) - (a1 < h1);              /* the same side in the first leg, as the away side */
    if (second + first) return 0;                   /* two wins, or a win and a draw */
    int difference = (h2 + a1) - (a2 + h1);
    int away = a1 - a2;                             /* its away goals less the other side's */
    *host = difference > 0 ? 0 : difference < 0 ? 1 : away > 0 ? 0 : 1;
    return 1;
}
