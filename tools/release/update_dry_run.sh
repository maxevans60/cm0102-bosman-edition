#!/bin/bash
# Dry run of the update step of a release (game updates spec U1): the same write_update_files.sh that
# make_release.sh runs, with Sparkle's real sign_update, on stand-in downloads named like the real ones and the
# CHANGELOG section of this version, signed with a test key pair made here. It never touches the update key in the
# keychain, the site/ of this checkout or GitHub. The check tool must accept the files.
#
# Usage: tools/release/update_dry_run.sh [--keep <folder>]
#   --keep  copy the written update.json, update.json.sig and appcast.xml to <folder> to read them
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
KEEP=""
[ "${1:-}" = "--keep" ] && KEEP="$2"
VERSION="$(sed -n 's/^project([^)]*VERSION \([0-9][0-9.]*\).*/\1/p' "$REPO/CMakeLists.txt" | head -n 1)"
cmake --build "$REPO/build" --target update_sig_test update_sig_tool >/dev/null
TMP="$(mktemp -d)"
trap 'rm -rf "${TMP:?}"' EXIT
OUT="$TMP/release-$VERSION"
mkdir -p "$OUT" "$TMP/site"
for n in "CM-01-02-Bosman-Edition-$VERSION-mac.dmg" "CM0102-Bosman-Edition-$VERSION-Setup.exe" \
         "CM0102-Bosman-Edition-$VERSION-x86_64.AppImage"; do
    head -c 200000 /dev/urandom > "$OUT/$n"
done
# The .dmg gets the real size (0.8.4: 521 MB), sparse: the check tool once refused files over 4 MB.
dd if=/dev/null of="$OUT/CM-01-02-Bosman-Edition-$VERSION-mac.dmg" bs=1048576 seek=530 2>/dev/null
awk -v v="## $VERSION" 'index($0, v) == 1 { on = 1; next } /^## / && on { exit } on' "$REPO/CHANGELOG.md" > "$OUT/notes.md"
[ -s "$OUT/notes.md" ] || { echo "update_dry_run.sh: CHANGELOG.md has no section for $VERSION." >&2; exit 2; }
PUB="$("$REPO/build/update_sig_test" keygen "$TMP/test.key")"
echo "update_dry_run.sh: $VERSION, test public key $PUB"
"$REPO/tools/release/write_update_files.sh" --version "$VERSION" --out "$OUT" --site "$TMP/site" \
    --ed-key-file "$TMP/test.key" --public-key "$PUB"
# Sparkle's own check of the signed feed, with the same test key.
"$("$REPO/tools/release/get_sparkle.sh")/bin/sign_update" --verify --ed-key-file "$TMP/test.key" "$TMP/site/appcast.xml"
echo "update_dry_run.sh: Sparkle's sign_update --verify accepts appcast.xml"
if [ -n "$KEEP" ]; then
    mkdir -p "$KEEP"
    cp "$TMP/site/update.json" "$TMP/site/update.json.sig" "$TMP/site/appcast.xml" "$KEEP/"
    echo "update_dry_run.sh: copies in $KEEP"
fi
echo "update_dry_run.sh: passed"
