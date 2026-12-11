#!/bin/bash
# Fetches Sparkle's release (its tools generate_keys and sign_update, and Sparkle.framework for the Mac app, game
# updates spec Q662) into build/sparkle-<version> of this checkout, or into $SPARKLE_DIR. It checks the SHA-256 of
# the download against the one below (GitHub's digest of the release file) and stops on a difference.
# It prints the folder on standard output. A second run with the folder in place downloads nothing.
#
# Usage: tools/release/get_sparkle.sh
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
VER=2.10.1
SHA=1a856d2a9edb8e628de88121d7be04cf0e2167f8641650b78fca00b14244cf27
URL="https://github.com/sparkle-project/Sparkle/releases/download/$VER/Sparkle-$VER.tar.xz"
DIR="${SPARKLE_DIR:-$REPO/build/sparkle-$VER}"
if [ -x "$DIR/bin/sign_update" ] && [ -x "$DIR/bin/generate_keys" ] && [ "$(cat "$DIR/.sha256" 2>/dev/null)" = "$SHA" ]; then
    echo "$DIR"
    exit 0
fi
TMP="$(mktemp -d)"
trap 'rm -rf "${TMP:?}"' EXIT
echo "get_sparkle.sh: downloading Sparkle $VER" >&2
curl -fsSL --retry 2 -o "$TMP/sparkle.tar.xz" "$URL"
GOT="$(shasum -a 256 "$TMP/sparkle.tar.xz" | cut -d ' ' -f 1)"
if [ "$GOT" != "$SHA" ]; then
    echo "get_sparkle.sh: the download has SHA-256 $GOT, not $SHA. Stopped." >&2
    exit 1
fi
mkdir -p "$TMP/x"
tar -xf "$TMP/sparkle.tar.xz" -C "$TMP/x"
rm -rf "${DIR:?}"
mkdir -p "$(dirname "$DIR")"
mv "$TMP/x" "$DIR"
echo "$SHA" > "$DIR/.sha256"
echo "$DIR"
