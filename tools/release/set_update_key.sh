#!/bin/bash
# Builds the public update key into the game (src/recomp_rt/win/update_key.h, game updates spec Q658 and Q669).
#
# Usage: tools/release/set_update_key.sh <public key in base64>
#
# Max makes the key pair once on his Mac with Sparkle's generate_keys (account UPDATE_KEY_ACCOUNT of update_key.h).
# The private key stays in his keychain. This script writes only the public key, and only after two checks:
#   1. generate_keys -p prints the same public key from the keychain item;
#   2. sign_update signs a test text with the keychain item, and the game's own check (update_sig_tool) accepts
#      that signature with the given key.
# macOS may ask to let generate_keys and sign_update use the keychain item. The key is a one-way door: every later
# game trusts it. A changed key stops here unless --replace is given.
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
HEADER="$REPO/src/recomp_rt/win/update_key.h"
REPLACE=0
[ "${1:-}" = "--replace" ] && { REPLACE=1; shift; }
KEY="${1:-}"
if ! [[ "$KEY" =~ ^[A-Za-z0-9+/]{43}=$ ]]; then
    echo "set_update_key.sh: give the public key, 44 characters of base64 ending in =." >&2; exit 2
fi
ACCOUNT="$(sed -n 's/^#define UPDATE_KEY_ACCOUNT "\(.*\)"$/\1/p' "$HEADER")"
OLD="$(sed -n 's/^#define UPDATE_PUBLIC_KEY_B64 "\(.*\)"$/\1/p' "$HEADER")"
[ -n "$ACCOUNT" ] || { echo "set_update_key.sh: $HEADER names no account." >&2; exit 1; }
if [ "$OLD" = "$KEY" ]; then
    echo "set_update_key.sh: the game already has this key."; exit 0
fi
if [ -n "$OLD" ] && [ "$REPLACE" = 0 ]; then
    echo "set_update_key.sh: the game already has the key $OLD. Every released game trusts it: a new key leaves" >&2
    echo "their players without updates. Give --replace only on Max's decision." >&2
    exit 1
fi
SPARKLE="$("$REPO/tools/release/get_sparkle.sh")"
FROM_KEYCHAIN="$("$SPARKLE/bin/generate_keys" --account "$ACCOUNT" -p)" ||
    { echo "set_update_key.sh: no keychain item for the account $ACCOUNT ($FROM_KEYCHAIN). Run generate_keys first." >&2; exit 1; }
if [ "$FROM_KEYCHAIN" != "$KEY" ]; then
    echo "set_update_key.sh: the keychain item $ACCOUNT has the public key $FROM_KEYCHAIN, not $KEY. Stopped." >&2
    exit 1
fi
cmake --build "$REPO/build" --target update_sig_tool >/dev/null
TMP="$(mktemp -d)"
trap 'rm -rf "${TMP:?}"' EXIT
printf 'CM 01/02 Bosman Edition update key check %s\n' "$(date -u +%FT%TZ)" > "$TMP/check.txt"
"$SPARKLE/bin/sign_update" -p --account "$ACCOUNT" "$TMP/check.txt" > "$TMP/check.txt.sig"
"$REPO/build/update_sig_tool" verify-file "$TMP/check.txt" "$TMP/check.txt.sig" --key "$KEY" >/dev/null ||
    { echo "set_update_key.sh: the keychain key's signature fails the game's check with $KEY. Stopped." >&2; exit 1; }
sed -i '' "s|^#define UPDATE_PUBLIC_KEY_B64 \".*\"$|#define UPDATE_PUBLIC_KEY_B64 \"$KEY\"|" "$HEADER"
cmake --build "$REPO/build" --target update_sig_tool >/dev/null
[ "$("$REPO/build/update_sig_tool" key)" = "$KEY" ] || { echo "set_update_key.sh: the build does not show the key." >&2; exit 1; }
echo "set_update_key.sh: the game now trusts $KEY (keychain item $ACCOUNT). Commit $HEADER."
