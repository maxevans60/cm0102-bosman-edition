/* The profiles of human managers and the views of club chairmen (issue 233; option staff_attributes, off). Display only.
 *
 * Human managers are the last 16 rows of the staff table (count at 0xae2364). The staff profile leaves them out in three
 * places, each with the test "id >= count - 16 and id < count":
 * - staff_screens_build_profile_screen 0x870700, at 0x874a95 and 0x874ac1: the Profile tab gets the grey colour, and
 *   the next tab takes its place (esi stays 0 at 0x874ad0), so a human manager's profile has no Profile tab.
 * - staff_screens_draw_profile_tab 0x87a510, at 0x87a65f: "There is no profile available." (0x87ccf2).
 * Job 2, managing director, has the same two outcomes (0x874a8f, 0x87a64d) and keeps them.
 * rt_profile_limit gives the limit of those tests. With the option on it is one above the id of a human row, so the
 * row passes as any other staff. The Profile tab then draws the twelve non-player attributes (0x87ad61..0x87adb4,
 * staff_compute_non_player_attribute 0x543fd0), the coaching style (+0x12) and the preferred formation and style
 * (0x87b869 on) of the non-player record (+0x69), which a human manager has (the database load gives it an ability
 * and a potential, 0x537f75). The hidden ability and potential are not shown. The Transfer tab stays grey (0x874c03).
 *
 * A chairman (job +0x3d of 1) skips the attributes (0x87ad57), and his views (Business Acumen, Discipline,
 * Interference, Man Handling, Patience, Resources, Ambition, 0x87b12c..0x87b843, from +0xf to +0x20 of the non-player
 * record) are drawn only when bit 0x40 of byte +0xb of his row in the staff state table [0xae2d0c] (0x4f bytes a row)
 * is set (0x87b117). The one setter that a search of the readers of [0xae2d0c] finds is regenerate_as_youth_player
 * 0x7abac0 (0x7abb53, a new young player). The new game clears the bit
 * (0x828110), and a load copies it (0x82a9c0). The Non-Playing Staff list of the club information (club_screens
 * 0x460590) tests the same bit for a chairman (0x4617bf): without it his name is a plain label, with it a link to his
 * profile (0x8040a0 with link 0x7d7 at 0x46185e on). So in the original a chairman has no profile that a player can
 * open, and it would be empty. rt_chairman_views gives the byte with the bit set for a chairman with the option on,
 * at both tests. The second test of the bit
 * (0x87b854) stays, so his Profile tab ends after the views, as the original's. The state row is only read. */
#include "win.h"
#include "options.h"

#include <stdlib.h>
#include <string.h>

#define HUMAN_ROWS 16u
#define STAFF_JOB 0x3du
#define JOB_CHAIRMAN 1u
#define STATE_SHOWN 0x40u

uint32_t rt_profile_limit(uint32_t staff_id, uint32_t staff_count)
{
    int32_t id = (int32_t)staff_id, count = (int32_t)staff_count;
    if (options_bool(OPT_STAFF_ATTRIBUTES) && id >= count - (int32_t)HUMAN_ROWS && id < count) return staff_id + 1;
    return staff_count - HUMAN_ROWS;
}

/* RECOMP_TEST_CHAIRMAN_VIEWS=link (a test aid, read once): with the option on, the chairman's name links to his profile
 * but the Profile tab draws no views, as the original's. Opening a staff profile changes later days of the game, so the
 * same-save check (same_save_views.py --check staff) opens the chairman's profile in both runs and compares the drawing
 * of the views alone. */
static int views_drawn(void)
{
    static int drawn = -1;
    if (drawn < 0) {
        const char *v = getenv("RECOMP_TEST_CHAIRMAN_VIEWS");
        drawn = !(v && !strcmp(v, "link"));
    }
    return drawn;
}

uint32_t rt_chairman_views(uint32_t staff, uint32_t state, uint32_t profile_tab)
{
    if (staff && g_mem[staff + STAFF_JOB] == JOB_CHAIRMAN && options_bool(OPT_STAFF_ATTRIBUTES) &&
        (!profile_tab || views_drawn()))
        return state | STATE_SHOWN;
    return state;
}
