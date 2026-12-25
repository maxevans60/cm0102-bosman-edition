/* Update now on the Mac: the Mac bodies of update_now.h. */
#import <AppKit/AppKit.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "update_now.h"
#include "season.h"
#include "win.h"

/* The parts of Sparkle's interface used here (Sparkle 2.10.1, SPUStandardUpdaterController.h, SPUUpdater.h). */
@protocol CmSparkleUpdater <NSObject>
- (BOOL)startUpdater:(NSError **)error;
@property (nonatomic, readonly) BOOL canCheckForUpdates;
@property (nonatomic, readonly) BOOL sessionInProgress;
@end

@protocol CmSparkleController <NSObject>
- (instancetype)initWithStartingUpdater:(BOOL)startUpdater updaterDelegate:(id)updaterDelegate
                     userDriverDelegate:(id)userDriverDelegate;
@property (nonatomic, readonly) id<CmSparkleUpdater> updater;
- (void)checkForUpdates:(id)sender;
@end

static int test_build(void)
{
    id v = [[NSBundle mainBundle] objectForInfoDictionaryKey:@"CM0102UpdateTest"];
    return [v respondsToSelector:@selector(boolValue)] && [v boolValue];
}

/* SPUUpdaterDelegate (informal: Sparkle asks respondsToSelector). */
@interface CmUpdaterDelegate : NSObject
@end

@implementation CmUpdaterDelegate

- (NSString *)feedURLStringForUpdater:(id)updater
{
    (void)updater;
    const char *test = getenv("RECOMP_UPDATE_URL");
    if (!test_build() || !test || !*test || !update_url_local(test)) return nil;   /* nil: SUFeedURL of Info.plist */
    char url[300];
    if (snprintf(url, sizeof url, "%sappcast.xml", test) >= (int)sizeof url) return nil;
    fprintf(stderr, "recomp: update: sparkle feed %s (test)\n", url);
    return [NSString stringWithUTF8String:url];
}

- (void)updater:(id)updater didFindValidUpdate:(id)item
{
    (void)updater;
    NSString *v = [item respondsToSelector:@selector(displayVersionString)] ? [item valueForKey:@"displayVersionString"] : nil;
    fprintf(stderr, "recomp: update: sparkle found %s\n", (v ?: @"?").UTF8String);
}

- (void)updaterDidNotFindUpdate:(id)updater
{
    (void)updater;
    fprintf(stderr, "recomp: update: sparkle found no update\n");
}

- (void)updater:(id)updater didAbortWithError:(NSError *)error
{
    (void)updater;
    fprintf(stderr, "recomp: update: sparkle stopped: %s\n", error.localizedDescription.UTF8String);
}

- (void)updater:(id)updater failedToDownloadUpdate:(id)item error:(NSError *)error
{
    (void)updater; (void)item;
    NSError *under = error.userInfo[NSUnderlyingErrorKey];
    fprintf(stderr, "recomp: update: sparkle download failed: %s (%s %ld)%s%s\n", error.localizedDescription.UTF8String,
            error.domain.UTF8String, (long)error.code, under ? ": " : "", under ? under.description.UTF8String : "");
}

- (void)updater:(id)updater didFinishUpdateCycleForUpdateCheck:(NSInteger)check error:(NSError *)error
{
    (void)updater;
    fprintf(stderr, "recomp: update: sparkle cycle %ld ends%s%s\n", (long)check, error ? ": " : "",
            error ? error.localizedDescription.UTF8String : "");
}

- (BOOL)updater:(id)updater shouldPostponeRelaunchForUpdate:(id)item untilInvokingBlock:(void (^)(void))handler
{
    (void)updater; (void)item; (void)handler;
    if (!season_game_seen()) return NO;
    /* A game was made or loaded after the notice: never quit it unsaved. Sparkle installs on the next quit. */
    fprintf(stderr, "recomp: update: sparkle waits: a game is open\n");
    win_leave_full_screen();          /* else the alert opens behind the game and holds its loop */
    NSAlert *a = [NSAlert new];
    a.messageText = @"Save your game, then quit";
    a.informativeText = @"The update installs when the game closes. Start the game again to play the new version.";
    [a addButtonWithTitle:@"OK"];
    [a runModal];
    return YES;
}

- (void)updaterWillRelaunchApplication:(id)updater
{
    (void)updater;
    fprintf(stderr, "recomp: update: sparkle starts the new version\n");
}

@end

/* ---- test only: Sparkle's buttons and pictures (a test build with RECOMP_UPDATE_TEST_CLICK) ---- */

static NSButton *find_button(NSView *v, NSString *title)
{
    if ([v isKindOfClass:[NSButton class]] && [((NSButton *)v).title isEqualToString:title] && ((NSButton *)v).enabled
        && !v.hiddenOrHasHiddenAncestor)
        return (NSButton *)v;
    for (NSView *s in v.subviews) {
        NSButton *b = find_button(s, title);
        if (b) return b;
    }
    return nil;
}

static void save_picture(NSWindow *w, int n)
{
    const char *dir = getenv("RECOMP_UPDATE_TEST_SHOTS");
    NSView *v = w.contentView;
    if (!dir || !*dir || !v) return;
    NSBitmapImageRep *rep = [v bitmapImageRepForCachingDisplayInRect:v.bounds];
    if (!rep) return;
    [v cacheDisplayInRect:v.bounds toBitmapImageRep:rep];
    NSData *png = [rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    NSString *path = [NSString stringWithFormat:@"%s/sparkle-%02d.png", dir, n];
    if ([png writeToFile:path atomically:YES]) fprintf(stderr, "recomp: update: sparkle picture %s\n", path.UTF8String);
}

static void texts(NSView *v, NSMutableString *out)
{
    if ([v isKindOfClass:[NSTextField class]] && ((NSTextField *)v).stringValue.length)
        [out appendFormat:@" | %@", ((NSTextField *)v).stringValue];
    for (NSView *s in v.subviews) texts(s, out);
}

static void test_clicks(void)
{
    static NSMutableDictionary<NSString *, NSDate *> *seen;
    static int pictures;
    seen = [NSMutableDictionary new];
    /* Common modes: the timer also runs while an alert of Sparkle is modal. */
    NSTimer *timer = [NSTimer timerWithTimeInterval:0.5 repeats:YES block:^(NSTimer *t) {
        (void)t;
        for (NSWindow *w in NSApp.windows) {
            NSString *cls = NSStringFromClass([w.windowController class] ?: [w class]);
            int sparkle = [cls hasPrefix:@"SU"], alert = [w isKindOfClass:[NSPanel class]];
            NSString *wkey = [NSString stringWithFormat:@"%p", (void *)w];
            if (w.visible && !seen[wkey]) {   /* every new window once, for the test log */
                seen[wkey] = [NSDate distantPast];
                NSMutableString *t = [NSMutableString new];
                texts(w.contentView, t);
                fprintf(stderr, "recomp: update: window %s \"%s\"%s\n", cls.UTF8String, w.title.UTF8String, t.UTF8String);
            }
            if (!w.visible || !(sparkle || alert)) continue;
            NSArray *titles = sparkle ? @[@"Install Update", @"Install and Relaunch"] : @[@"OK", @"Cancel Update"];
            for (NSString *title in titles) {
                NSButton *b = find_button(w.contentView, title);
                if (!b) continue;
                NSString *key = [NSString stringWithFormat:@"%p %@", (void *)w, title];
                NSDate *first = seen[key];
                if (!first) {                 /* a moment to draw, then the picture and the click */
                    seen[key] = [NSDate date];
                    NSMutableString *t = [NSMutableString new];
                    texts(w.contentView, t);
                    fprintf(stderr, "recomp: update: sparkle window %s \"%s\" shows %s%s\n", cls.UTF8String,
                            w.title.UTF8String, title.UTF8String, t.UTF8String);
                } else if (first.timeIntervalSinceNow < -1.5 && first.timeIntervalSinceNow > -1000) {
                    save_picture(w, ++pictures);
                    fprintf(stderr, "recomp: update: sparkle test click %s\n", title.UTF8String);
                    seen[key] = [NSDate distantPast];
                    [b performClick:nil];
                }
            }
        }
    }];
    [[NSRunLoop mainRunLoop] addTimer:timer forMode:NSRunLoopCommonModes];
}

/* ---- update_now.h ---- */

static int load_state;                  /* 0 not tried, 1 ready, -1 no Sparkle */
static id<CmSparkleController> controller;
static CmUpdaterDelegate *delegate;     /* Sparkle keeps its delegate weakly */

static int load_sparkle(void)
{
    if (load_state) return load_state > 0;
    load_state = -1;
    if (![NSThread isMainThread]) {
        fprintf(stderr, "recomp: update: no Update now: not the main thread\n");
        return 0;
    }
    NSBundle *main = [NSBundle mainBundle];
    if (![main.bundlePath.pathExtension isEqualToString:@"app"]) {
        fprintf(stderr, "recomp: update: no Update now: the game is not in an app\n");
        return 0;
    }
    NSString *path = [main.privateFrameworksPath stringByAppendingPathComponent:@"Sparkle.framework"];
    NSBundle *sparkle = [NSBundle bundleWithPath:path];
    NSError *err = nil;
    if (!sparkle || ![sparkle loadAndReturnError:&err]) {
        fprintf(stderr, "recomp: update: no Update now: Sparkle does not load (%s)\n",
                err ? err.localizedDescription.UTF8String : "not in the app");
        return 0;
    }
    Class c = NSClassFromString(@"SPUStandardUpdaterController");
    if (!c) return 0;
    delegate = [CmUpdaterDelegate new];
    controller = [(id<CmSparkleController>)[c alloc] initWithStartingUpdater:NO updaterDelegate:delegate
                                                         userDriverDelegate:nil];
    if (![controller.updater startUpdater:&err]) {
        fprintf(stderr, "recomp: update: no Update now: Sparkle does not start (%s)\n",
                err ? err.localizedDescription.UTF8String : "");
        controller = nil;
        return 0;
    }
    NSString *v = [sparkle objectForInfoDictionaryKey:@"CFBundleShortVersionString"];
    fprintf(stderr, "recomp: update: Sparkle %s ready\n", (v ?: @"?").UTF8String);
    load_state = 1;
    if (test_build() && getenv("RECOMP_UPDATE_TEST_CLICK")) test_clicks();
    return 1;
}

int update_now_available(const UpdateInfo *info)
{
    (void)info;
    @autoreleasepool {
        return load_sparkle();
    }
}

int update_now_start(const UpdateInfo *info)
{
    (void)info;
    @autoreleasepool {
        if (!load_sparkle()) return 0;
        fprintf(stderr, "recomp: update: Update now hands over to Sparkle%s\n",
                controller.updater.sessionInProgress ? " (its window is open)" : "");
        win_leave_full_screen();          /* Sparkle's window would open behind a full-screen game */
        [NSApp activateIgnoringOtherApps:YES];
        [controller checkForUpdates:nil];       /* Sparkle's window; a session in progress comes to the front */
        return 1;
    }
}
