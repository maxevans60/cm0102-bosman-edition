#!/bin/bash
# The update step of a release (game updates spec U1, Q657, Q662, Q666): writes update.json, update.json.sig and
# appcast.xml for the downloads in --out, signs them with Sparkle's sign_update and checks them with the game's own
# code and key (tools/release/update_files.py). make_release.sh runs it after the GitHub release is live. The files
# then wait in site/ for the push of main, which publishes the site.
#
# Usage: tools/release/write_update_files.sh --version <v> --out <build/release-v> [--site <folder>]
#            [--ed-key-file <file> --public-key <base64>]
#   --out          the folder with the three downloads and notes.md (make_release.sh writes them)
#   --site         default site/ of this checkout
#   --published    the GitHub release v<v> is live: the downloads must match its SHA256SUMS, the live site must not
#                  offer a newer version (its editor entry is kept), and the download addresses must answer with
#                  the signed sizes. make_release.sh gives it after the publish.
#   --replace-unverified  an update.json in --site that fails the check counts as absent (only after a key change)
#   --ed-key-file  a test key outside the repo, with its --public-key: for the dry run (update_dry_run.sh) only.
#                  Without them sign_update signs with the update key in the keychain and the check uses the key
#                  built into the game (src/recomp_rt/win/update_key.h).
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
VERSION=""; OUT=""; SITE="$REPO/site"; KEY_FILE=""; PUBLIC_KEY=""; PUBLISHED=0; REPLACE=()
while [ $# -gt 0 ]; do
    case "$1" in
        --version) VERSION="$2"; shift 2 ;;
        --out) OUT="$2"; shift 2 ;;
        --site) SITE="$2"; shift 2 ;;
        --ed-key-file) KEY_FILE="$2"; shift 2 ;;
        --public-key) PUBLIC_KEY="$2"; shift 2 ;;
        --published) PUBLISHED=1; shift ;;
        --replace-unverified) REPLACE=(--replace-unverified); shift ;;
        *) echo "write_update_files.sh: unknown option $1" >&2; exit 2 ;;
    esac
done
[ -n "$VERSION" ] && [ -n "$OUT" ] || { echo "write_update_files.sh: give --version and --out." >&2; exit 2; }
if [ -n "$KEY_FILE" ] && [ -z "$PUBLIC_KEY" ]; then
    echo "write_update_files.sh: a test --ed-key-file needs its --public-key." >&2; exit 2
fi
SPARKLE="$("$REPO/tools/release/get_sparkle.sh")"
cmake --build "$REPO/build" --target update_sig_tool >/dev/null
SIGN=(--sign-update "$SPARKLE/bin/sign_update")
CHECK=(--verify-tool "$REPO/build/update_sig_tool")
[ -n "$KEY_FILE" ] && SIGN+=(--ed-key-file "$KEY_FILE")
[ -n "$PUBLIC_KEY" ] && CHECK+=(--public-key "$PUBLIC_KEY")
LIVE=()
ONLINE=()
TMP="$(mktemp -d)"
trap 'rm -rf "${TMP:?}"' EXIT
if [ "$PUBLISHED" = 1 ]; then
    [ -z "$KEY_FILE" ] || { echo "write_update_files.sh: --published signs with the keychain key only." >&2; exit 2; }
    gh release download "v$VERSION" --repo maxevans60/cm0102-bosman-edition --pattern SHA256SUMS --dir "$TMP"
    LIVE=(--live https://maxevans60.github.io/cm0102-bosman-edition/ --release-sums "$TMP/SHA256SUMS")
    ONLINE=(--online)
fi
python3 -I "$REPO/tools/release/update_files.py" write --site "$SITE" --version "$VERSION" --notes "$OUT/notes.md" \
    --mac "$OUT/CM-01-02-Bosman-Edition-$VERSION-mac.dmg" \
    --windows "$OUT/CM0102-Bosman-Edition-$VERSION-Setup.exe" \
    --linux "$OUT/CM0102-Bosman-Edition-$VERSION-x86_64.AppImage" \
    "${SIGN[@]}" "${CHECK[@]}" ${LIVE[@]+"${LIVE[@]}"} ${REPLACE[@]+"${REPLACE[@]}"}
python3 -I "$REPO/tools/release/update_files.py" check --site "$SITE" --files "$OUT" "${CHECK[@]}" ${ONLINE[@]+"${ONLINE[@]}"}
