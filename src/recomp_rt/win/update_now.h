/* Update now: the hook of the update notice (update_notice.c) for slices U3
 * (Mac. */
#ifndef UPDATE_NOW_H
#define UPDATE_NOW_H

#include "update_check.h"

/* 1 when this build can update itself to info's version. The notice then shows Update now before Download. */
int update_now_available(const UpdateInfo *info);

/* The click on Update now. 1 when the update started (the notice closes; U3 hands over to Sparkle, U4 quits after the
 * installer starts), 0 when it could not start (the notice stays, Download still works). */
int update_now_start(const UpdateInfo *info);

/* At start, after update_notice_start (main.c): the end of an update that the last start began. */
void update_now_resume(void);

#endif
