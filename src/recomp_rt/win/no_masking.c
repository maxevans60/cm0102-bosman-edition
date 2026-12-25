/* Rule option "No attribute masking" (0.8.0 slice 21, GitHub issue 122). */
#include "win.h"
#include "rules.h"

void o_00543280(void);

RT_WRAP(00543280, staff_is_player_attribute_visible)
{
    if (!rule_on(RULE_NO_MASKING)) {
        o_00543280();
        return;
    }
    rt_ret_cdecl(1);
}
