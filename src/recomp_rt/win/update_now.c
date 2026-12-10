/* Update now (update_now.h). Windows: update_now_win.c (U4). U3 (Mac) replaces the bodies for the Mac. */
#include "update_now.h"

#ifndef _WIN32
int update_now_available(const UpdateInfo *info)
{
    (void)info;
    return 0;
}

int update_now_start(const UpdateInfo *info)
{
    (void)info;
    return 0;
}
#endif

/* Only Windows has a mark of a started update (update_now_win.c). */
#ifndef _WIN32
void update_now_resume(void) {}
#endif
