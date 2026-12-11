#!/bin/bash
# Game updates U4 under wine: Update now on Windows end to end, in a linux/amd64 container with a virtual X screen for
# the pictures. The files come from update_now_files.py on the Mac. The cases and checks are in update_now_run.py.
#
#   docker run --rm --platform linux/amd64 -v <repo>:/src:ro -v <files>:/files:ro -v <build-win>:/win:ro \
#       -v <clean files>:/game:ro -v <out folder>:/out ubuntu:22.04 bash /src/tests/update/update_now_wine.sh [slow]
#
# The shell starts every wine program: in the emulated container a 32-bit wine program (the NSIS installer) fails
# in any process below a Python process. Wrap the docker run in build-slot.sh: it counts as a build.
set -uo pipefail
export DEBIAN_FRONTEND=noninteractive
# The NSIS installer is a 32-bit program, so wine32 too, as Windows runs it under WoW64. An image with them already
# (a docker commit of this step) skips it.
command -v wine >/dev/null || { dpkg --add-architecture i386 && apt-get update -qq && apt-get install -y -qq \
    --no-install-recommends wine64 wine32 python3 xvfb imagemagick procps 2>&1 | tail -1; }
export PATH=/usr/lib/wine:$PATH WINEDEBUG=-all WINEPREFIX=/tmp/wp
SLOW=${1:-4}
T=/src/tests/update/update_now_run.py
INSTALL="$WINEPREFIX/drive_c/Program Files/CM 01-02 Bosman Edition"
PROGRAM="$INSTALL/CM 01-02 Bosman Edition.exe"
Xvfb :99 -screen 0 1280x800x24 >/dev/null 2>&1 &
export DISPLAY=:99
sleep 2
wine64 wineboot -i >/dev/null 2>&1; rc=$?; echo "wine $(wine64 --version) wineboot $rc" | tee /out/wine.txt
python3 -I $T serve /files/site /tmp/port &
until [ -s /tmp/port ]; do sleep 0.2; done
BASE="http://127.0.0.1:$(cat /tmp/port)/"
KEY="$(cat /files/site/key.txt)"
FAIL=0
check() { python3 -I $T check "$1" "/out/$1" "${USER_DIR:-/tmp/users/$1}" "$INSTALL" /files /win | tee -a /out/run.log
          [ "${PIPESTATUS[0]}" = 0 ] || FAIL=1; }
shot() { import -window root -resize 800x "$1" 2>/dev/null; }
pngs() { for f in "$1"/*.bmp; do [ -e "$f" ] && convert "$f" -resize 800x "${f%.bmp}.png"; done; }

# run <case> <program> [args...]: the game with a fresh user folder (unless it has one), the case's script, the
# update test switches in $CASE_ENV, its log in /out/<case>/stderr.txt and its exit code in code.txt.
run() {
    local case=$1 program=$2; shift 2
    local out=/out/$case user=${USER_DIR:-/tmp/users/$case}
    mkdir -p "$out" "$user"
    [ -f "$user/settings.txt" ] || printf 'display = widescreen\ndatabase = 3.9.68\n' > "$user/settings.txt"
    local script; script="$(python3 -I $T script "$case" "$out" "$SLOW")"
    # shellcheck disable=SC2086
    local user_env="RECOMP_USER_DIR=$user"
    [ "$case" = update ] && user_env="RECOMP_UNUSED=1"         # the default user folder, as a player has it
    env "$user_env" RECOMP_FIXED_CLOCK=1 RECOMP_NO_BOX=1 SDL_AUDIODRIVER=dummy RECOMP_SCREEN_LOG=1 \
        RECOMP_SCRIPT="$script" $CASE_ENV timeout $((900 * SLOW)) wine64 "$program" "$@" > "$out/stderr.txt" 2>&1
    echo $? > "$out/code.txt"
    pngs "$out"
}

# install: the old version, as a player has it.
mkdir -p /out/install
wine /files/old/Setup.exe /S > /out/install/stderr.txt 2>&1; echo $? > /out/install/code.txt
# wine writes the registry to system.reg some seconds later.
for _ in $(seq 1 120); do grep -q 'Uninstall\\\\CM0102BosmanEdition\]' "$WINEPREFIX/system.reg" && break; sleep 1; done
check install

UPDATE_ENV="RECOMP_UPDATE_URL=${BASE}good/ RECOMP_UPDATE_KEY=$KEY RECOMP_UPDATE_FILES=${BASE}files/"
CASE_ENV="$UPDATE_ENV SDL_VIDEODRIVER=dummy" run portable /win/cm0102_recomp.exe --game /game; check portable
CASE_ENV="$UPDATE_ENV SDL_VIDEODRIVER=dummy RECOMP_UPDATE_FILES=${BASE}changed/" run changed "$PROGRAM"
check changed
CASE_ENV="$UPDATE_ENV SDL_VIDEODRIVER=dummy RECOMP_UPDATE_FILES=${BASE}long/" run long "$PROGRAM"; check long
CASE_ENV="$UPDATE_ENV SDL_VIDEODRIVER=dummy RECOMP_UPDATE_TEST_DENY=1" run deny "$PROGRAM"; check deny
mkdir -p /tmp/users/notdone/update
printf '0.9.9\nC:\\nowhere\\x-Setup.exe\n' > /tmp/users/notdone/update/pending.txt
CASE_ENV="SDL_VIDEODRIVER=dummy" run notdone "$PROGRAM"; check notdone

# update: the game's window on the X screen under the progress box, with the default user folder (%APPDATA%\cm0102):
# the installer starts the game again only when that folder holds the mark. A save and settings.txt must stay.
USER_DIR="$(wine64 winepath -u "$(wine64 cmd /c echo %APPDATA% 2>/dev/null | tr -d '\r')" 2>/dev/null)"
USER_DIR="${USER_DIR%/}/cm0102"
case "$USER_DIR" in "$WINEPREFIX"/*) ;; *) echo "FAIL: update: no %APPDATA% folder ($USER_DIR)" | tee -a /out/run.log
                                        FAIL=1; USER_DIR=/nowhere/cm0102 ;; esac
mkdir -p "$USER_DIR" /out/update
printf 'display = widescreen\ndatabase = 3.9.68\n' > "$USER_DIR/settings.txt"
echo "a save of the old version" > "$USER_DIR/keep-me.sav"
python3 -I $T user-hashes "$USER_DIR" > /out/update/user-before.txt
cp "$USER_DIR/settings.txt" /out/update/settings-before.txt
echo "$USER_DIR" > /out/update/user-dir.txt
(until grep -q "recomp: update: download http" /out/update/stderr.txt 2>/dev/null; do sleep 0.2; done
 sleep 3; shot /out/update/progress.png) &
CASE_ENV="$UPDATE_ENV" run update "$PROGRAM"
# The installer waits for the old program, installs and starts the game: the new game's process.
for _ in $(seq 1 $((300 * SLOW))); do
    p=$(ps -eo pid,args | grep -F "CM 01-02 Bosman Edition.exe" | grep -v -i -e grep -e Setup -e explorer | head -1)
    [ -n "$p" ] && { echo "$p" > /out/update/started.txt; break; }
    sleep 1
done
sleep $((15 * SLOW)); shot /out/update/after.png
# The new game ends when its script runs out (it shows no notice). wineserver -w would wait for wine's desktop too.
for _ in $(seq 1 $((300 * SLOW))); do
    ps -eo args | grep -F "CM 01-02 Bosman Edition" | grep -v -i -e grep -e explorer -q || break
    sleep 1
done
cp "$USER_DIR/settings.txt" /out/update/settings-after.txt 2>/dev/null
check update
echo "update_now_wine: $([ $FAIL = 0 ] && echo 'all passed' || echo FAIL)" | tee -a /out/run.log
exit $FAIL
