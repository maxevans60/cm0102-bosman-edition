/* Update now (update_now.h). */
#include "update_now.h"

#if !defined(_WIN32) && !defined(__APPLE__)   /* the Mac: update_now_mac.m (U3) */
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

/* Only Windows has a mark of a started update (update_now_win.c). The Mac and Linux get this empty body. */
#ifndef _WIN32
void update_now_resume(void) {}
#endif
