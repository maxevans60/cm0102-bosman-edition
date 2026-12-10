/* A small app for update_mac_run.py quick (game updates U3): update_now_mac.m without the game. It asks for Update
 * now at once, as a click on the notice does. H_GAME_SEEN=1 acts as a game that was made or loaded (season.h). */
#import <AppKit/AppKit.h>

#include <stdlib.h>
#include <string.h>

#include "update_now.h"

int season_game_seen(void)
{
    return getenv("H_GAME_SEEN") != NULL;
}

void win_leave_full_screen(void)          /* user32.c in the game */
{
}

int update_url_local(const char *url)    /* update_check.c in the game */
{
    return !strncmp(url, "http://127.0.0.1:", 17) || !strncmp(url, "http://localhost:", 17);
}

int main(void)
{
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        dispatch_async(dispatch_get_main_queue(), ^{
            UpdateInfo info;
            memset(&info, 0, sizeof info);
            fprintf(stderr, "harness: available %d\n", update_now_available(&info));
            fprintf(stderr, "harness: start %d\n", update_now_start(&info));
        });
        [NSApp run];
    }
    return 0;
}
