#!/bin/bash
# Puts Sparkle into the Mac app and writes its keys into Info.plist (game updates spec U3, Q654, Q662).
# tools/mac/make_app.sh runs it after Info.plist is written and before the app is signed.
#
# Usage: tools/mac/add_sparkle.sh <App.app> --sign <identity | ->
#
#   <App.app>  The app. Its Contents/Info.plist must exist.
#   --sign     The identity that signs Sparkle's parts ("Developer ID Application: ..."), with the hardened runtime
#              and a secure timestamp, or "-" for an ad hoc signature. The caller signs the app itself afterwards.
#
# Sparkle comes from tools/release/get_sparkle.sh (Sparkle 2.10.1, pinned by SHA-256), or from $SPARKLE_DIR.
# The game is not sandboxed, so Sparkle's XPCServices are left out (Sparkle's documentation allows that).
#
# Info.plist gets:
#   SUFeedURL                       appcast.xml on the project site (UPDATE_SITE of update_check.h)
#   SUPublicEDKey                   the update key built into the game (src/recomp_rt/win/update_key.h)
#   SURequireSignedFeed             true: appcast.xml carries the signature of update_files.py (U1)
#   SUVerifyUpdateBeforeExtraction  true: the signature of the .dmg is checked before it is opened
#   SUEnableAutomaticChecks         false: the game does its own check (U2); Sparkle starts only on Update now
#   SUAllowsAutomaticUpdates        false
#
# Test build (Q668), never a release: MAC_UPDATE_TEST_KEY (a base64 test public key), MAC_UPDATE_TEST_URL (a local
# test site, http://127.0.0.1:<port>/<folder>/) and MAC_UPDATE_TEST_USER (a user folder), all three or none. The app
# then trusts the test key, gets the bundle identifier <id>.updatetest, the key CM0102UpdateTest, LSEnvironment with
# RECOMP_UPDATE_URL, RECOMP_UPDATE_KEY and RECOMP_USER_DIR (so the game that Sparkle starts again after an update
# checks the test site and keeps away from the player's folder) and local http for Sparkle. make_release.sh refuses
# to run while one of the three is set, and tools/mac/check_package.py fails a test build.
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
APP="${1:-}"
[ -n "$APP" ] && [ -f "$APP/Contents/Info.plist" ] || { echo "add_sparkle.sh: <App.app> with Contents/Info.plist" >&2; exit 2; }
shift
SIGN_ID=""
while [ $# -gt 0 ]; do
    case "$1" in
        --sign) SIGN_ID="${2:-}"; shift 2 ;;
        *) echo "add_sparkle.sh: unknown option $1" >&2; exit 2 ;;
    esac
done
[ -n "$SIGN_ID" ] || { echo "add_sparkle.sh: --sign <identity | -> is required" >&2; exit 2; }

T_KEY="${MAC_UPDATE_TEST_KEY:-}"; T_URL="${MAC_UPDATE_TEST_URL:-}"; T_USER="${MAC_UPDATE_TEST_USER:-}"
TEST=0
if [ -n "$T_KEY$T_URL$T_USER" ]; then
    [ -n "$T_KEY" ] && [ -n "$T_URL" ] && [ -n "$T_USER" ] || {
        echo "add_sparkle.sh: MAC_UPDATE_TEST_KEY, MAC_UPDATE_TEST_URL and MAC_UPDATE_TEST_USER go together" >&2; exit 2; }
    [[ "$T_URL" =~ ^http://(127\.0\.0\.1|localhost):[0-9]+/([A-Za-z0-9._-]+/)*$ ]] || {
        echo "add_sparkle.sh: MAC_UPDATE_TEST_URL must be a local test site, http://127.0.0.1:<port>/.../" >&2; exit 2; }
    [[ "$T_KEY" =~ ^[A-Za-z0-9+/]{43}=$ ]] || { echo "add_sparkle.sh: MAC_UPDATE_TEST_KEY is not a base64 key" >&2; exit 2; }
    TEST=1
fi

KEY="$(sed -n 's/^#define UPDATE_PUBLIC_KEY_B64 "\(.*\)"$/\1/p' "$REPO/src/recomp_rt/win/update_key.h")"
SITE="$(sed -n 's/^#define UPDATE_SITE "\(.*\)"$/\1/p' "$REPO/src/recomp_rt/win/update_check.h")"
[[ "$KEY" =~ ^[A-Za-z0-9+/]{43}=$ ]] || { echo "add_sparkle.sh: no update key in update_key.h" >&2; exit 1; }
[[ "$SITE" =~ ^https://.*/$ ]] || { echo "add_sparkle.sh: no UPDATE_SITE in update_check.h" >&2; exit 1; }

SPARKLE="$("$REPO/tools/release/get_sparkle.sh")"
FW="$APP/Contents/Frameworks/Sparkle.framework"
mkdir -p "$APP/Contents/Frameworks"
[ ! -e "$FW" ] || { echo "add_sparkle.sh: $FW is already there" >&2; exit 1; }
ditto "$SPARKLE/Sparkle.framework" "$FW"         # ditto keeps the framework's symbolic links
rm -rf "${FW:?}/Versions/B/XPCServices" "${FW:?}/XPCServices"

PL="$APP/Contents/Info.plist"
pb() { /usr/libexec/PlistBuddy -c "$1" "$PL"; }
for k in SUFeedURL SUPublicEDKey SURequireSignedFeed SUVerifyUpdateBeforeExtraction SUEnableAutomaticChecks \
         SUAllowsAutomaticUpdates LSEnvironment NSAppTransportSecurity CM0102UpdateTest; do
    pb "Delete :$k" 2>/dev/null || true
done
pb "Add :SUFeedURL string ${SITE}appcast.xml"
pb "Add :SURequireSignedFeed bool true"
pb "Add :SUVerifyUpdateBeforeExtraction bool true"
pb "Add :SUEnableAutomaticChecks bool false"
pb "Add :SUAllowsAutomaticUpdates bool false"
if [ "$TEST" = 1 ]; then
    pb "Add :SUPublicEDKey string $T_KEY"
    id="$(pb "Print :CFBundleIdentifier")"
    pb "Set :CFBundleIdentifier $id.updatetest"
    pb "Add :CM0102UpdateTest bool true"
    pb "Add :LSEnvironment dict"
    pb "Add :LSEnvironment:RECOMP_UPDATE_URL string $T_URL"
    pb "Add :LSEnvironment:RECOMP_UPDATE_KEY string $T_KEY"
    pb "Add :LSEnvironment:RECOMP_USER_DIR string $T_USER"
    pb "Add :NSAppTransportSecurity dict"
    pb "Add :NSAppTransportSecurity:NSAllowsLocalNetworking bool true"
    echo "add_sparkle.sh: TEST BUILD: trusts the test key and $T_URL. Never publish it." >&2
else
    pb "Add :SUPublicEDKey string $KEY"
fi

# Sparkle's parts, inside out (Sparkle's documentation, "Code signing").
V="$FW/Versions/B"
if [ "$SIGN_ID" = "-" ]; then
    SIGN=(codesign --force --sign -)
else
    SIGN=(codesign --force --options runtime --timestamp --sign "$SIGN_ID")
fi
"${SIGN[@]}" "$V/Autoupdate"
"${SIGN[@]}" "$V/Updater.app"
"${SIGN[@]}" "$FW"
codesign --verify --strict --deep "$FW"
echo "add_sparkle.sh: Sparkle $(basename "$SPARKLE" | sed 's/^sparkle-//') in $FW"
