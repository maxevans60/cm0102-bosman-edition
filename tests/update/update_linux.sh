#!/bin/bash
# Game updates U2 on Linux: builds the game and the update tests in a linux/amd64 container (Ubuntu 22.04, the SDL2
# of tools/linux/in_container.sh), then runs update_check_run.py and update_game_run.py.
#
#   docker run --rm --platform linux/amd64 -v <repo>:/src:ro -v <clean files>:/game:ro -v <out folder>:/out \
#       -v <a build volume>:/build ubuntu:22.04 bash /src/tests/update/update_linux.sh
#
# Wrap the docker run in build-slot.sh: it counts as a build.
set -uo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq --no-install-recommends build-essential cmake ninja-build pkg-config python3 python3-venv \
    wget ca-certificates libx11-dev libxext-dev libasound2-dev libpulse-dev >/dev/null
python3 -m venv /venv && /venv/bin/pip install -q capstone
SDL_VER=2.32.10
SDLP="/build/sdl2-$SDL_VER"
if [ ! -f "$SDLP/lib/libSDL2-2.0.so.0" ]; then
    mkdir -p /work && cd /work
    wget -q -O sdl2.tar.gz "https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VER/SDL2-$SDL_VER.tar.gz"
    echo "5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165  sdl2.tar.gz" | sha256sum -c - || exit 1
    tar xzf sdl2.tar.gz
    cmake -S "SDL2-$SDL_VER" -B sdl2-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$SDLP" \
        -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST=OFF >/dev/null
    cmake --build sdl2-build && cmake --install sdl2-build >/dev/null
    cd /
fi
cmake -S /src -B /build/u2 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCM0102_EXE=/game/cm0102.exe \
    -DRECOMP_PYTHON=/venv/bin/python -DSDL2_DIR="$SDLP/lib/cmake/SDL2" >/dev/null
cmake --build /build/u2 --target cm0102_recomp update_check_test update_sig_test > /out/build.log 2>&1 || {
    echo "build failed"; tail -30 /out/build.log; exit 1; }
export LD_LIBRARY_PATH="$SDLP/lib"
python3 -I /src/tests/update/update_check_run.py --sign-test /build/u2/update_sig_test \
    --check-test /build/u2/update_check_test > /out/check.log 2>&1
echo "update_check_run exit $?" | tee -a /out/check.log
python3 -I /src/tests/update/update_game_run.py /build/u2/cm0102_recomp /game /out/game \
    --sign-test /build/u2/update_sig_test --slow 2 --jobs 4 > /out/game.log 2>&1
echo "update_game_run exit $?" | tee -a /out/game.log
