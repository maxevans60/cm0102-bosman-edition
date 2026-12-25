/* The profiles of human managers and the views of club chairmen (issue 233; option staff_attributes, off). */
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

/* RECOMP_TEST_CHAIRMAN_VIEWS=link (a test aid, read once): with the option on, the chairman's name links to his
 * profile but the Profile tab draws no views, as the original's. */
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
