#!/bin/bash
# Builds the three downloads (Mac, Windows, Linux) of one release, checks them and, with --publish, uploads a GitHub release.
#
# Usage:
#   tools/release/make_release.sh --game <clean files> --data-3960 <folder> --data-3965 <folder>
#       --sdl2-mac <folder> --sdl2-mingw <folder> --site-assets <folder> --season-dbs <folder> --own-dbs <folder>
#       --run-set <folder> [--program <cm0102_recomp>] [--pgo <file.profdata>] [--publish]
#   tools/release/make_release.sh --check-set --run-set <folder>
#   tools/release/make_release.sh --check-editor [--schema <file>] [--editor-dir <folder>] [--editor-work <folder>] [--skip-editor-tests]
#
#   --game         the clean files (tools/clean_files/make_clean_files.py). The script checks them
#                  against tools/clean_files/manifest.tsv.
#   --data-3960    the 3.9.60 data set (make_clean_files.py --data-3960), checked against manifest-3960.tsv
#   --data-3965    the 3.9.65 data set (make_clean_files.py --data-3965), checked against manifest-3965.tsv
#                  Both go into the game folder of each download as Data-3.9.60 and Data-3.9.65, where
#                  the option database finds them (src/recomp_rt/win/files.c).
#   --season-dbs   the folder with the zips of the Update Team databases (test-fixtures/databases/zips). The
#                  script makes the 25 season database zips of the season database table from it
#                  (tools/release/make_season_zips.py): each holds only the 20 data files and the source's euro.cfg and player_setup.cfg, in a folder with
#                  the neutral name of docs/research/rules-0.6.0/databases-signatures.tsv. It checks each
#                  zip against that table and stops on a mismatch. The zips go in Seasons/ of the game
#                  folder of each download (src/recomp_rt/win/seasons_db.h unpacks them on the first pick).
#   --own-dbs      the folder with the zips of our own season databases (Summer 2002 for 2002/03, Summer 2004 for
#                  2004/05 and Summer 2006 for 2006/07, Q351), each a zip of the converter's or build's output
#                  folder. make_season_zips.py reads it as a second source.
#   --sdl2-mac     the folder with mac-arm64 and mac-x86_64 SDL2 builds (tools/mac/build_sdl2.sh)
#   --sdl2-mingw   the SDL2 mingw development release (SDL2-2.x.y)
#   --site-assets  the site's pictures (logo, screenshots). They go into site-assets.zip on the release,
#                  where the Pages workflow fetches them, so git never holds them. logo.png also gives
#                  the intro logo, Data/bosman_logo.rgn of each download (tools/release/make_intro_logo.py).
#   --run-set      the --out folder of a run of the release set (tests/seasons/future/run_set.py, the 34 rows of the
#                  release tests from 0.7.1). Before any build the script lists the set with the seed of this release
#                  (version 0.M.P gives the seed M*10+P: 0.7.2 gives 72), runs its release check (run_set.py --verify
#                  --seed) and stops when a game of the set did not pass, when the run used another seed, when the
#                  checker of this checkout finds a fault on a save the run kept, or when the game code changed after
#                  the run's commit (Q12). Then it runs online release test 1 (tests/online/release_mac_run.py: two
#                  and four games through the real lobby and relay) and stops unless it passes. Not needed with
#                  --stage-only.
#   --pgo          a merged clang profile: the Mac build is profile-guided with -O2 (tools/mac/make_app.sh --pgo).
#                  Windows (mingw-w64 gcc) and Linux (gcc in the container) cannot read a clang profile and build
#                  as before.
#   --program      the cm0102_recomp for online release test 1. Default build/cm0102_recomp of this checkout.
#   --no-run-set   skip the run set check (run_set.py --verify) and the --run-set option. Online release test 1 still
#                  runs. Only on a decision of Max to release without the full run set (0.7.2, 17 November 2026).
#   --check-set    a dry run: print the seed and the rows of the release set, run the release check on --run-set and
#                  stop (no build, no online test). It needs only --run-set. Exit 1 when the run does not pass.
#   --stage-only   stop after the game folder and its manifest are staged in build/release-<version> (before the
#                  Mac, Windows and Linux builds). --sdl2-mac and --sdl2-mingw are then not needed. For tests.
#   --publish      tag v<version>, push the tag and upload the release. Without it the script only builds
#                  and checks, and prints what it would upload.
#   --prerelease   a test release that no game offers (game updates spec Q665): the script writes no update files.
#
#   --editor-dir   the folder of Bosman Editor (default $BOSMAN_EDITOR_DIR, else the default of editor_schema_check.py).
#                  Before the schema file goes into the downloads, the script builds the command line program of Bosman Editor
#                  from that folder into build/editor-schema-check (--editor-work gives another folder) and runs the Bosman Editor tests that read the schema
#                  (tools/release/editor_schema_check.py) on packaging/schema.json. It stops when a test fails, when the build fails,
#                  when no test reads the schema and, at the start of the release, when the folder is missing.
#   --skip-editor-tests  skip that step with a warning (also BOSMAN_EDITOR_SKIP=1). For a release with no Bosman Editor folder.
#   --check-editor a dry run of that step alone: no other option is needed. --schema gives another schema file (tests).
#                  Exit 1 when an editor test fails, 2 when the step cannot run.
#
# Update files (game updates spec U1, Q657 to Q666): before any build the script checks that the game has the update
# key (src/recomp_rt/win/update_key.h) and that the keychain item of Sparkle's generate_keys has the same public key.
# A dry run then writes signed update files into build/release-<version>/update-preview. With --publish, once the
# GitHub release is live, tools/release/write_update_files.sh writes site/update.json, update.json.sig and
# appcast.xml, signs them with the keychain key and checks them with the game's own code. They are published with
# the push of main, which runs the site workflow, so the update notice never points at a missing file.
#
# The Mac app holds Sparkle with the update key (tools/mac/add_sparkle.sh, game updates spec U3). The script stops at
# once while MAC_UPDATE_TEST_KEY, MAC_UPDATE_TEST_URL or MAC_UPDATE_TEST_USER is set: those make a test build.
#
# The version is the one in CMakeLists.txt. CHANGELOG.md must hold a "## <version>" section, which
# becomes the release notes. Versions below 1.0.0 go up as pre-releases.
set -euo pipefail

if [ -n "${MAC_UPDATE_TEST_KEY:-}${MAC_UPDATE_TEST_URL:-}${MAC_UPDATE_TEST_USER:-}" ]; then
    echo "make_release.sh: MAC_UPDATE_TEST_KEY, MAC_UPDATE_TEST_URL or MAC_UPDATE_TEST_USER is set: that makes a test" \
         "build of the Mac app (tools/mac/add_sparkle.sh). Unset them. Stopped." >&2
    exit 2
fi
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
GH_REPO="maxevans60/cm0102-bosman-edition"
GAME=""; DATA_3960=""; DATA_3965=""; SDL_MAC=""; SDL_MINGW=""; SITE=""; SEASON_DBS=""; OWN_DBS=""; RUN_SET=""; STAGE_ONLY=0
EDITOR_DIR="${BOSMAN_EDITOR_DIR:-/Users/max/Projects/cm0102/bosman-editor}"; EDITOR_WORK=""; SKIP_EDITOR=0; CHECK_EDITOR=0; SCHEMA_FILE=""
PUBLISH=0; CHECK_SET=0; PROGRAM=""; NO_RUN_SET=0; PGO=""; PRERELEASE=0
while [ $# -gt 0 ]; do
    case "$1" in
        --game) GAME="$2"; shift 2 ;;
        --data-3960) DATA_3960="$2"; shift 2 ;;
        --data-3965) DATA_3965="$2"; shift 2 ;;
        --sdl2-mac) SDL_MAC="$2"; shift 2 ;;
        --sdl2-mingw) SDL_MINGW="$2"; shift 2 ;;
        --site-assets) SITE="$2"; shift 2 ;;
        --season-dbs) SEASON_DBS="$2"; shift 2 ;;
        --own-dbs) OWN_DBS="$2"; shift 2 ;;
        --run-set) RUN_SET="$2"; shift 2 ;;
        --program) PROGRAM="$2"; shift 2 ;;
        --pgo) PGO="$2"; shift 2 ;;
        --check-set) CHECK_SET=1; shift ;;
        --check-editor) CHECK_EDITOR=1; shift ;;
        --editor-dir) EDITOR_DIR="$2"; shift 2 ;;
        --editor-work) EDITOR_WORK="$2"; shift 2 ;;
        --skip-editor-tests) SKIP_EDITOR=1; shift ;;
        --schema) SCHEMA_FILE="$2"; shift 2 ;;
        --no-run-set) NO_RUN_SET=1; shift ;;
        --stage-only) STAGE_ONLY=1; shift ;;
        --publish) PUBLISH=1; shift ;;
        --prerelease) PRERELEASE=1; shift ;;
        *) echo "make_release.sh: unknown option $1" >&2; exit 2 ;;
    esac
done
[ "$SKIP_EDITOR" = 1 ] && export BOSMAN_EDITOR_SKIP=1
# The Bosman Editor tests on a schema file (Q652): the release must not break the app that reads the file.
editor_schema_check() {
    python3 -I "$REPO/tools/release/editor_schema_check.py" --schema "$1" --editor "$EDITOR_DIR" \
        --work "${EDITOR_WORK:-$REPO/build/editor-schema-check}"
}
if [ "$CHECK_EDITOR" = 1 ]; then
    echo "make_release.sh: dry run of the Bosman Editor tests on the schema file"
    editor_schema_check "${SCHEMA_FILE:-$REPO/packaging/schema.json}"
    exit $?
fi
NEEDED="GAME DATA_3960 DATA_3965 SDL_MAC SDL_MINGW SITE SEASON_DBS OWN_DBS RUN_SET"
[ "$NO_RUN_SET" = 1 ] && NEEDED="GAME DATA_3960 DATA_3965 SDL_MAC SDL_MINGW SITE SEASON_DBS OWN_DBS"
[ "$STAGE_ONLY" = 1 ] && NEEDED="GAME DATA_3960 DATA_3965 SITE SEASON_DBS OWN_DBS"
[ "$CHECK_SET" = 1 ] && NEEDED="RUN_SET"
for v in $NEEDED; do
    [ -n "${!v}" ] || { echo "make_release.sh: give --$(echo $v | tr 'A-Z_' 'a-z-' | sed 's/sdl-/sdl2-/')." >&2; exit 2; }
done
[ "$CHECK_SET" = 1 ] || [ -f "$GAME/cm0102.exe" ] || { echo "make_release.sh: $GAME has no cm0102.exe." >&2; exit 2; }

VERSION="$(sed -n 's/^project([^)]*VERSION \([0-9][0-9.]*\).*/\1/p' "$REPO/CMakeLists.txt" | head -n 1)"
TAG="v$VERSION"
# The seed of the release tests (spec R8): each row plays this seed, so a release is repeatable and the next release
# plays other games. Version 0.M.P gives M*10+P: 0.7.1 gives 71, 0.7.2 gives 72.
SEED="$(echo "$VERSION" | awk -F. '{ print $2 * 10 + $3 }')"
if [ "$CHECK_SET" = 1 ]; then
    echo "make_release.sh: dry run of the release set for $VERSION, seed $SEED"
    python3 -I "$REPO/tests/seasons/future/run_set.py" --list --set release --seed "$SEED"
    python3 -I "$REPO/tests/seasons/future/run_set.py" --verify "$RUN_SET" --seed "$SEED"
    exit $?
fi
# The Bosman Editor folder is needed late, so the check comes first: a release must not build for an hour and then stop.
if [ "$SKIP_EDITOR" = 0 ] && [ "${BOSMAN_EDITOR_SKIP:-}" != 1 ] && [ ! -f "$EDITOR_DIR/CMakeLists.txt" ]; then
    echo "make_release.sh: no Bosman Editor folder at $EDITOR_DIR. Give --editor-dir or set BOSMAN_EDITOR_DIR. To release" \
         "without its tests, give --skip-editor-tests or set BOSMAN_EDITOR_SKIP=1. Stopped." >&2
    exit 2
fi
NOTES="$(awk -v v="## $VERSION" 'index($0, v) == 1 { on = 1; next } /^## / && on { exit } on' "$REPO/CHANGELOG.md")"
[ -n "$NOTES" ] || { echo "make_release.sh: CHANGELOG.md has no section for $VERSION." >&2; exit 2; }
if [ -n "$(git -C "$REPO" status --porcelain)" ]; then
    echo "make_release.sh: commit or remove every change and every new file first, so that the tag names the code that was built." >&2; exit 2
fi

# A release branch without main's newest site or README text would publish old text.
if [ "$PUBLISH" = 1 ]; then
    git -C "$REPO" fetch -q origin main || exit 2
    if [ -n "$(git -C "$REPO" log --cherry-pick --right-only --no-merges --format=%h HEAD...origin/main -- README.md site/index.html)" ]; then
        echo "make_release.sh: origin/main has site or README commits that this branch lacks. Take them first." >&2; exit 2
    fi
fi

# The update key (game updates spec Q658): the key built into the game must be the key that signs the update files,
# so the check runs before the long builds. generate_keys -p only reads the keychain item: it never makes a key.
UPDATE_KEY=""
if [ "$STAGE_ONLY" = 0 ] && [ "$PRERELEASE" = 0 ]; then
    cmake --build "$REPO/build" --target update_sig_tool >/dev/null
    UPDATE_KEY="$("$REPO/build/update_sig_tool" key 2>/dev/null || true)"
    if [ -z "$UPDATE_KEY" ]; then
        if [ "$PUBLISH" = 1 ]; then
            echo "make_release.sh: the game has no update key (src/recomp_rt/win/update_key.h, tools/release/set_update_key.sh)." >&2
            exit 2
        fi
        echo "make_release.sh: WARNING: the game has no update key, so this dry run writes no update files." >&2
    else
        SPARKLE="$("$REPO/tools/release/get_sparkle.sh")"
        UPDATE_ACCOUNT="$(sed -n 's/^#define UPDATE_KEY_ACCOUNT "\(.*\)"$/\1/p' "$REPO/src/recomp_rt/win/update_key.h")"
        KEYCHAIN_KEY="$("$SPARKLE/bin/generate_keys" --account "$UPDATE_ACCOUNT" -p)" ||
            { echo "make_release.sh: no update key in the keychain for the account $UPDATE_ACCOUNT." >&2; exit 2; }
        if [ "$KEYCHAIN_KEY" != "$UPDATE_KEY" ]; then
            echo "make_release.sh: the keychain update key $KEYCHAIN_KEY is not the game's key $UPDATE_KEY." >&2; exit 2
        fi
        echo "make_release.sh: update key $UPDATE_KEY (keychain item $UPDATE_ACCOUNT)"
        # The update files in site/ must pass with this key now, or the write after the publish stops.
        if [ -f "$REPO/site/update.json" ]; then
            python3 -I "$REPO/tools/release/update_files.py" check --site "$REPO/site" --verify-tool "$REPO/build/update_sig_tool" ||
                { echo "make_release.sh: site/update.json fails the check (above). After a key change, see write_update_files.sh --replace-unverified." >&2; exit 2; }
        fi
    fi
fi

# The release set (release tests from 0.7.1, Q12): every row passed with this release's seed and the checker finds no
# fault on its saves. Then online release test 1 (two and four games through the real lobby and relay).
if [ "$STAGE_ONLY" = 0 ]; then
    echo "make_release.sh: release set of $VERSION, seed $SEED"
    python3 -I "$REPO/tests/seasons/future/run_set.py" --list --set release --seed "$SEED"
    if [ "$NO_RUN_SET" = 1 ]; then
        echo "make_release.sh: WARNING: the run set check is skipped (--no-run-set)." >&2
    else
        python3 -I "$REPO/tests/seasons/future/run_set.py" --verify "$RUN_SET" --seed "$SEED" ||
            { echo "make_release.sh: the run set in $RUN_SET does not pass (above)." >&2; exit 1; }
    fi
    PROGRAM="${PROGRAM:-$REPO/build/cm0102_recomp}"
    [ -x "$PROGRAM" ] || { echo "make_release.sh: no program $PROGRAM for online release test 1. Give --program." >&2; exit 2; }
    # The online test must run the program that played the set (its sha256 is in the head line of results.tsv).
    if [ "$NO_RUN_SET" = 0 ]; then
        grep -q "$(shasum -a 256 "$PROGRAM" | cut -d' ' -f1)" "$RUN_SET/results.tsv" ||
            { echo "make_release.sh: $PROGRAM is not the program that played the run set. Give --program." >&2; exit 2; }
    fi
    python3 -I "$REPO/tests/online/release_mac_run.py" "$PROGRAM" "$GAME" ||
        { echo "make_release.sh: online release test 1 did not pass (above)." >&2; exit 1; }
fi
OUT="$REPO/build/release-$VERSION"
mkdir -p "$OUT"
CLEAN="$REPO/tools/clean_files"
python3 -I "$CLEAN/make_clean_files.py" --check "$GAME" --manifest "$CLEAN/manifest.tsv"
python3 -I "$CLEAN/make_clean_files.py" --check "$DATA_3960" --manifest "$CLEAN/manifest-3960.tsv"
python3 -I "$CLEAN/make_clean_files.py" --check "$DATA_3965" --manifest "$CLEAN/manifest-3965.tsv"

# The game folder of the downloads: the clean files and the two extra data sets. Its manifest is the
# three manifests, with the data set paths in their folders.
# --delete keeps a file of an earlier run out of it.
STAGE="$OUT/game"
mkdir -p "$STAGE"
rsync -a --delete --exclude .DS_Store --exclude /Data-3.9.60 --exclude /Data-3.9.65 "$GAME/" "$STAGE/"
rsync -a --delete --exclude .DS_Store "$DATA_3960/" "$STAGE/Data-3.9.60/"
rsync -a --delete --exclude .DS_Store "$DATA_3965/" "$STAGE/Data-3.9.65/"
# The intro logo (Q208): made from the site logo, in the downloads only. The game shows it in place of
# Data/logo.rgn (src/recomp_rt/win/files.c).
python3 -I "$REPO/tools/release/make_intro_logo.py" "$SITE/logo.png" "$STAGE/Data/bosman_logo.rgn"
# The season databases (0.6.0 slice 14): one zip each, checked against the signatures table. The first rsync
# above removed any Seasons folder of an earlier run, and the tool stops when its output folder is not empty.
python3 -I "$REPO/tools/release/make_season_zips.py" --season-dbs "$SEASON_DBS" --season-dbs "$OWN_DBS" --out "$STAGE/Seasons"
# The rules table of the game (0.6.0 slice 12): one file from the parts of docs/research/rules-0.6.0. The game
# reads Seasons/rules.tsv at the start (src/recomp_rt/win/season_rules.c). The tool stops on a row it cannot read.
python3 -I "$REPO/tools/seasons/make_rules.py" --out "$STAGE/Seasons/rules.tsv"
# The names table and the club moves table (0.6.0 slice 15): the game reads them at the start
# (src/recomp_rt/win/season_names.c, season_clubs.c).
python3 -I "$REPO/tools/seasons/make_names.py" --out "$STAGE/Seasons/names.tsv"
python3 -I "$REPO/tools/seasons/make_clubs.py" --out "$STAGE/Seasons/clubs.tsv"
python3 -I "$REPO/tools/seasons/make_club_records.py" --out "$STAGE/Seasons/club_records.tsv"
# The list of real new players (0.8.0 slice 33, src/recomp_rt/win/real_players.c).
python3 -I "$REPO/tools/real_players/check_list.py"
for t in real_players real_player_clubs real_player_nations; do
    cp "$REPO/docs/research/real-players-0.8.0/$t.tsv" "$STAGE/Seasons/$t.tsv"
done
# The schema file of Bosman Editor (the glossary "Schema file", tools/schema/make_schema.c): in the game folder of all
# three downloads. It must match the record tables of this checkout and keep the promises of its version.
cmake --build "$REPO/build" --target make_schema >/dev/null
rc=0
"$REPO/build/make_schema" --exe "$GAME/cm0102.exe" --check "$REPO/packaging/schema.json" || rc=$?
[ "$rc" = 2 ] && { echo "make_release.sh: make_schema cannot read $GAME/cm0102.exe (above)." >&2; exit 1; }
[ "$rc" = 0 ] ||
    { echo "make_release.sh: packaging/schema.json differs from the record tables (target schema_update)." >&2; exit 1; }
python3 -I "$REPO/tests/schema/version_check.py" "$REPO/packaging/schema.json" ||
    { echo "make_release.sh: packaging/schema.json breaks its schema version (above)." >&2; exit 1; }
# The Bosman Editor tests (Q652): the app must still read the file that the downloads ship.
rc=0
editor_schema_check "$REPO/packaging/schema.json" || rc=$?
[ "$rc" = 0 ] ||
    { echo "make_release.sh: the Bosman Editor tests do not pass on packaging/schema.json (above, exit $rc)." >&2; exit 1; }
cp "$REPO/packaging/schema.json" "$STAGE/schema.json"
GAME="$STAGE"
MANIFEST="$OUT/manifest-download.tsv"
{
    cat "$CLEAN/manifest.tsv"
    grep -v '^#' "$CLEAN/manifest-3960.tsv" | awk -F '\t' -v OFS='\t' '{ $3 = "Data-3.9.60/" $3; print }'
    grep -v '^#' "$CLEAN/manifest-3965.tsv" | awk -F '\t' -v OFS='\t' '{ $3 = "Data-3.9.65/" $3; print }'
    printf '%s\t%s\tData/bosman_logo.rgn\n' "$(shasum -a 256 "$STAGE/Data/bosman_logo.rgn" | cut -d ' ' -f 1)" \
        "$(wc -c < "$STAGE/Data/bosman_logo.rgn" | tr -d ' ')"
    for z in "$STAGE"/Seasons/*.zip; do
        printf '%s\t%s\tSeasons/%s\n' "$(shasum -a 256 "$z" | cut -d ' ' -f 1)" "$(wc -c < "$z" | tr -d ' ')" "$(basename "$z")"
    done
    for t in rules names clubs club_records real_players real_player_clubs real_player_nations; do
        printf '%s\t%s\tSeasons/%s.tsv\n' "$(shasum -a 256 "$STAGE/Seasons/$t.tsv" | cut -d ' ' -f 1)" \
            "$(wc -c < "$STAGE/Seasons/$t.tsv" | tr -d ' ')" "$t"
    done
    printf '%s\t%s\tschema.json\n' "$(shasum -a 256 "$STAGE/schema.json" | cut -d ' ' -f 1)" \
        "$(wc -c < "$STAGE/schema.json" | tr -d ' ')"
} > "$MANIFEST"
CHECK_ARGS=(--manifest "$MANIFEST")
if [ "$STAGE_ONLY" = 1 ]; then
    echo "== Staged in $STAGE, manifest $MANIFEST"
    du -sh "$STAGE/Seasons"
    exit 0
fi

echo "== Mac"
"$REPO/tools/mac/make_app.sh" --game "$GAME" --sdl2-arm64 "$SDL_MAC/mac-arm64" --sdl2-x86_64 "$SDL_MAC/mac-x86_64" \
    --out "$REPO/build/mac" --dmg-logo "$SITE/logo.png" ${PGO:+--pgo "$PGO"}
DMG="$REPO/build/mac/CM-01-02-Bosman-Edition-$VERSION-mac.dmg"
# MAC_SIGN_ID and MAC_NOTARY_PROFILE (tools/mac/make_app.sh) sign and notarise the Mac download; the check then
# asks for that signature and the stapled ticket.
MAC_CHECK=()
[ -n "${MAC_SIGN_ID:-}" ] && MAC_CHECK+=(--sign-id "$MAC_SIGN_ID")
[ -n "${MAC_NOTARY_PROFILE:-}" ] && MAC_CHECK+=(--notarized)
python3 -I "$REPO/tools/mac/check_package.py" "$DMG" ${CHECK_ARGS[@]+"${CHECK_ARGS[@]}"} ${MAC_CHECK[@]+"${MAC_CHECK[@]}"}
cp "$DMG" "$OUT/"

echo "== Windows"
# The source is this checkout (-S): with -B only, cmake takes the current folder as the source of a new build folder,
# so a dry run started in another checkout built that checkout's code (gate (d) on 61bbb76d: the exe had version
# 0.5.0, the main checkout's, and the setup name was the 0.5.0 one). A build-win made from another source stops here.
CACHE="$REPO/build-win/CMakeCache.txt"
if [ -f "$CACHE" ]; then
    HOME_DIR="$(sed -n 's/^CMAKE_HOME_DIRECTORY:INTERNAL=//p' "$CACHE")"
    if [ "$HOME_DIR" != "$REPO" ]; then
        echo "make_release.sh: $REPO/build-win was made from $HOME_DIR, not from this checkout. Remove that folder and run again." >&2
        exit 1
    fi
fi
cmake -S "$REPO" -B "$REPO/build-win" -DCMAKE_TOOLCHAIN_FILE="$REPO/packaging/windows/mingw-w64-x86_64.cmake" \
    -DSDL2_DIR="$SDL_MINGW/x86_64-w64-mingw32/lib/cmake/SDL2" -DCM0102_EXE="$GAME/cm0102.exe" \
    -DCM0102_GAME_DIR="$GAME" >/dev/null
cmake --build "$REPO/build-win" -j --target windows_installer
SETUP="$REPO/build-win/CM0102-Bosman-Edition-$VERSION-Setup.exe"
python3 -I "$REPO/tools/windows/check_installer.py" "$REPO/build-win/cm0102_recomp.exe" "$SETUP" --version "$VERSION" \
    --manifest "$MANIFEST" --game-dir "$GAME" --nsis-log "$REPO/build-win/installer-log.txt"
cp "$SETUP" "$OUT/"

echo "== Linux"
# One x86-64 AppImage, built and checked in a linux/amd64 container (Docker, Colima or OrbStack).
"$REPO/tools/linux/make_appimage.sh" --game "$GAME" --manifest "$MANIFEST" --out "$REPO/build/linux"
APPIMAGE="$REPO/build/linux/CM0102-Bosman-Edition-$VERSION-x86_64.AppImage"
[ -f "$APPIMAGE" ] || { echo "make_release.sh: the Linux build made no AppImage." >&2; exit 1; }
# Arch, CachyOS and the Steam Deck: the AppImage must run with a graphics renderer on a current Arch image.
"$REPO/tools/linux/arch_check.sh" "$APPIMAGE"
cp "$APPIMAGE" "$OUT/"

echo "== Site pictures"
# Write to a new file and move it over the old one, so that a removed picture does not stay.
SITE_TMP="$(mktemp "$OUT/site-assets.XXXXXX")"
( cd "$SITE" && zip -q -r -X - . -x '.*' ) > "$SITE_TMP"
mv -f "$SITE_TMP" "$OUT/site-assets.zip"

( cd "$OUT" && shasum -a 256 "$(basename "$DMG")" "$(basename "$SETUP")" "$(basename "$APPIMAGE")" site-assets.zip > SHA256SUMS )
printf '%s\n' "$NOTES" > "$OUT/notes.md"
echo "== Built in $OUT"
ls -la "$OUT"

if [ "$PUBLISH" != 1 ]; then
    if [ -n "$UPDATE_KEY" ]; then
        # The update step with the keychain key, into a preview folder: the publish then writes the same files.
        rm -rf "${OUT:?}/update-preview"
        "$REPO/tools/release/write_update_files.sh" --version "$VERSION" --out "$OUT" --site "$OUT/update-preview"
    fi
    echo "Dry run. Run again with --publish to tag $TAG and upload these files to $GH_REPO."
    exit 0
fi

PRE=()
case "$VERSION" in 0.*) PRE=(--prerelease) ;; esac
[ "$PRERELEASE" = 1 ] && PRE=(--prerelease)
git -C "$REPO" tag -a "$TAG" -m "CM 01/02 Bosman Edition $VERSION"
git -C "$REPO" push origin "$TAG"
gh release create "$TAG" --repo "$GH_REPO" ${PRE[@]+"${PRE[@]}"} --title "CM 01/02 Bosman Edition $VERSION" \
    --notes-file "$OUT/notes.md" "$OUT/$(basename "$DMG")" "$OUT/$(basename "$SETUP")" "$OUT/$(basename "$APPIMAGE")" "$OUT/site-assets.zip" "$OUT/SHA256SUMS"
echo "Published $TAG."

# The update files (Q666): only now that the release and its downloads are live.
if [ "$PRERELEASE" = 1 ]; then
    echo "make_release.sh: a test release (--prerelease): no update files, so no game offers it (Q665)."
    exit 0
fi
"$REPO/tools/release/write_update_files.sh" --version "$VERSION" --out "$OUT" --published || {
    echo "make_release.sh: the release is live, but the update files failed (above). Fix the cause and run:" >&2
    echo "  tools/release/write_update_files.sh --version $VERSION --out $OUT --published" >&2
    exit 1
}
echo "make_release.sh: site/update.json, update.json.sig and appcast.xml are signed and checked against the live release."
echo "Commit them and, with Max's yes, push main: the site workflow publishes them, and the games of 0.8.4 and later"
echo "then offer $VERSION. Then check the live files:"
echo "  python3 tools/release/update_files.py check --site https://maxevans60.github.io/cm0102-bosman-edition/ --online"
