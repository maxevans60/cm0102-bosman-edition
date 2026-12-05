#!/bin/bash
# Runs inside the container of make_runner.sh. Mounts: /src (repo, read-only), /game (clean files, read-only), /out.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq --no-install-recommends build-essential cmake ninja-build pkg-config python3 python3-venv \
    python3-pip wget ca-certificates file \
    libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxinerama-dev libxss-dev libxxf86vm-dev \
    libxfixes-dev libxkbcommon-dev libwayland-dev wayland-protocols libdecor-0-dev libegl-dev libgl-dev \
    libgles-dev libdrm-dev libgbm-dev libasound2-dev libpulse-dev libpipewire-0.3-dev libdbus-1-dev libudev-dev >/dev/null
python3 -m venv /venv
/venv/bin/pip install -q capstone

# SDL2 2.32.10 from its source release, the one of the Linux download (tools/linux/in_container.sh, step 1).
SDL_VER=2.32.10
SDLP="/build/sdl2-$SDL_VER"
if [ ! -f "$SDLP/lib/libSDL2-2.0.so.0" ]; then
    mkdir -p /work && cd /work
    wget -q -O sdl2.tar.gz "https://github.com/libsdl-org/SDL/releases/download/release-$SDL_VER/SDL2-$SDL_VER.tar.gz"
    echo "5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165  sdl2.tar.gz" | sha256sum -c -
    tar xzf sdl2.tar.gz
    cmake -S "SDL2-$SDL_VER" -B sdl2-build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$SDLP" \
        -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST=OFF >/dev/null
    cmake --build sdl2-build
    cmake --install sdl2-build >/dev/null
    cd /
fi

cmake -S /src -B /build/game -G Ninja -DCMAKE_BUILD_TYPE=Release -DCM0102_EXE=/game/cm0102.exe \
    -DRECOMP_PYTHON=/venv/bin/python -DSDL2_DIR="$SDLP/lib/cmake/SDL2" -DCMAKE_SKIP_RPATH=ON "-DRECOMP_OPT=$OPT" >/dev/null
cmake --build /build/game --target cm0102_recomp -j "$JOBS"

R=/work/runner
rm -rf "$R" && mkdir -p "$R/bin" "$R/lib"
cp /build/game/cm0102_recomp "$R/bin/"
strip "$R/bin/cm0102_recomp"
cp -L "$SDLP/lib/libSDL2-2.0.so.0" "$R/lib/"
# The rules, names and club tables of the build: the test scripts look for seasons/ next to the program.
cp -r /build/game/seasons "$R/bin/seasons"
# The program finds its SDL2 by the library path; run_game.sh sets it.
cat > "$R/run_game.sh" <<'RUN'
#!/bin/sh
# run_game.sh <game folder> [program options]: the program with its own SDL2.
HERE="$(dirname "$(readlink -f "$0")")"
G="$1"; shift
export LD_LIBRARY_PATH="$HERE/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
exec "$HERE/bin/cm0102_recomp" --game "$G" "$@"
RUN
chmod +x "$R/run_game.sh"
file "$R/bin/cm0102_recomp"
LD_LIBRARY_PATH="$R/lib" ldd "$R/bin/cm0102_recomp"
tar czf "/out/cm0102-runner-$ARCH.tar.gz" -C /work runner
ls -la "/out/cm0102-runner-$ARCH.tar.gz"
