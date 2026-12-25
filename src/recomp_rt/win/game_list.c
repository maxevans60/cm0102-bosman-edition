/* The game list of 50 games. */
#include "win.h"
#include "../rt.h"

#define NAMES_BYTES (638u * 4u)

uint32_t rt_game_list_names(void)
{
    static uint32_t names;
    if (!names) names = win_static_alloc(NAMES_BYTES);
    return names;
}
