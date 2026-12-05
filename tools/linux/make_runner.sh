#!/bin/bash
# Makes the headless test runner for Linux: cm0102-runner-<arch>.tar.gz with the program (bin/cm0102_recomp), its SDL2
# (lib/) and nothing else. It is a test tool, no download for players. It runs in a Linux container on this Mac
# (Docker, Colima or OrbStack), the way make_appimage.sh does, and the tar.gz runs on a rented server.
#
# Usage:
#   tools/linux/make_runner.sh --game <clean files> [--arch amd64|arm64] [--out <folder>] [--opt "-O1"] [--jobs 6]
#
#   --arch  amd64 (default): x86-64 for a rented server. On an Apple silicon Mac the container runs under Rosetta
#           (Colima with --vz-rosetta) and the build takes about 25 minutes. arm64: the native build of this Mac's
#           Linux VM, for a speed comparison with the Mac (same CPU family) and for ARM servers.
#   --out   output folder. Default: build/runner in the repo.
#   --opt   RECOMP_OPT, the flags of the game code. Default -O1, as the release.
#
# Not part of the release. Run it through /Users/max/Projects/cm0102/build-slot.sh on the lead's Mac.
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
GAME=""; ARCH=amd64; OUT="$REPO/build/runner"; OPT="-O1"; JOBS=6
while [ $# -gt 0 ]; do
    case "$1" in
        --game) GAME="${2:-}"; shift 2 ;;
        --arch) ARCH="${2:-}"; shift 2 ;;
        --out) OUT="${2:-}"; shift 2 ;;
        --opt) OPT="${2:-}"; shift 2 ;;
        --jobs) JOBS="${2:-}"; shift 2 ;;
        *) echo "make_runner.sh: unknown option $1" >&2; exit 2 ;;
    esac
done
[ -f "$GAME/cm0102.exe" ] || { echo "make_runner.sh: give --game <clean files>." >&2; exit 2; }
case "$ARCH" in amd64|arm64) ;; *) echo "make_runner.sh: --arch is amd64 or arm64." >&2; exit 2 ;; esac
command -v docker >/dev/null || { echo "make_runner.sh: Docker is not installed." >&2; exit 2; }
MEM=$(docker info --format '{{.MemTotal}}' 2>/dev/null || echo 0)
if [ "${MEM:-0}" -lt $((6 * 1024 * 1024 * 1024)) ]; then
    echo "make_runner.sh: Docker's VM has $((MEM / 1024 / 1024)) MiB of memory; the build needs at least 6 GiB." >&2
    exit 2
fi
GAME="$(cd "$GAME" && pwd)"
mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
docker run --rm --platform "linux/$ARCH" -v "$REPO:/src:ro" -v "$GAME:/game:ro" -v "$OUT:/out" \
    -v "${RUNNER_BUILD_VOLUME:-cm0102-runner-$ARCH}:/build" -e ARCH="$ARCH" -e OPT="$OPT" -e JOBS="$JOBS" \
    ubuntu:22.04 bash /src/tools/linux/runner_in_container.sh
echo "== $OUT/cm0102-runner-$ARCH.tar.gz"
