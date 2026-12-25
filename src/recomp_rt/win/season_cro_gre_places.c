/* The Croatian and Greek places of a rules row (0.7.3 slice 3, open items 281 and 282). */
#include "season_cro_gre_places.h"

#include <string.h>

#define MAX_PLACES 30               /* as set_places */

static int row_places(int row) { return row >= 0 && row <= MAX_PLACES; }

int season_cro_gre_up(const char *file, int one_group, int row_up, int class_up)
{
    return file && !strcmp(file, "cro_a2a") && one_group && row_places(row_up) ? row_up : class_up;
}

int season_cro_gre_down(const char *file, int row_down, int class_down)
{
    if (!file || (strcmp(file, "cro_a2b") && strcmp(file, "gre_second"))) return class_down;
    return row_places(row_down) ? row_down : class_down;
}

int season_gre_prm_down(int group_ups, int row_down)
{
    return row_places(row_down) && row_down > group_ups ? row_down : group_ups;
}

int season_tie_played(int po_up, int po_down, int two_groups, int changing_rules)
{
    return season_ties_played(1, po_up, po_down, two_groups, changing_rules);
}

int season_ties_played(int ties, int po_up, int po_down, int two_groups, int changing_rules)
{
    return ties > 0 && po_up == ties && po_down == ties && !two_groups && changing_rules;
}

int season_tie_skip(int po_up_first, int direct_up)
{
    return po_up_first > 0 ? po_up_first - 1 : direct_up;
}
