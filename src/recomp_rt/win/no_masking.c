/* Rule option "No attribute masking" (0.8.0 slice 21, GitHub issue 122).
 *
 * Database::staff_is_player_attribute_visible 0x543280 (cdecl: viewer manager, staff, attribute) is the test of the
 * screens for one attribute of a player. It gives 1 (shown) when the viewer, the staff or the fog of war is missing
 * (0x543283..0x54329d), when the game's masking switch [0x9cc270] is 0 (0x5432a3), when the viewer has no fog map,
 * and when the club's knowledge level of the player is 3. For levels 1 and 2 it gives 1 or 0 by a pattern of
 * attributes (0x5432db..0x543432). The getter 0x543440 shows 0xf9 ("-") when the test gives 0 (0x5434c6).
 *
 * With the option on the test gives 1. Its callers are screens and lists only: the squad list 0x456900, the compare
 * and sort helpers 0x486620 and 0x81a220, the search filter 0x807450 / 0x808000 / 0x808080, the search screens
 * 0x808690 / 0x808800, the profile getter 0x543440, and our picker and profile code (picker.c, groups.c). The AI
 * does not call it. The transfer budget 0x598800 and the fog map 0x5b02f0 read the masking switch and the fog map
 * themselves and stay as they are, so the game's decisions do not change. The test also writes the cache global
 * 0xae1080 (through 0x5b02f0, when the viewer's club differs from the player's); with the option on it does not.
 * Not checked: every reader of that global (the profile 0x87a510 sets it itself before its own use, 0x87a9..). The
 * same-save check with the option on is in the list of tests not run. */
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
