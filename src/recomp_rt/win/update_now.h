/* Update now (game updates spec Q654, Q662 to Q664): the hook of the update notice (update_notice.c) for slices U3
 * (Mac: Sparkle's own update window, appcast.xml) and U4 (Windows: the new Setup.exe, its SHA-256 against the
 * signed update.json, a silent run, then quit). U2 builds neither: update_now_available is 0 on every platform, so
 * the notice shows Download (the release page) in its place. Linux never gets Update now (Q664). */
#ifndef UPDATE_NOW_H
#define UPDATE_NOW_H

#include "update_check.h"

/* 1 when this build can update itself to info's version. The notice then shows Update now before Download. */
int update_now_available(const UpdateInfo *info);

/* The click on Update now. 1 when the update started (the notice closes; U3 hands over to Sparkle, U4 quits after
 * the installer starts), 0 when it could not start (the notice stays, Download still works). */
int update_now_start(const UpdateInfo *info);

#endif
