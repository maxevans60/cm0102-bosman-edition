/* Update now (update_now.h). U2: not built yet on any platform. U3 (Mac) and U4 (Windows) replace the bodies. */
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
