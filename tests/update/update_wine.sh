#!/bin/bash
# Game updates U2 under wine: the update check test (update_check_run.py) and the notice in the game
# (update_game_run.py) with the Windows build, in a linux/amd64 container, as the release checks run the Windows
# smoke test. The test site is made on the Mac (update_site.py --out, its key in <site>/key.txt).
#
#   docker run --rm --platform linux/amd64 -v <repo>:/src:ro -v <clean files>:/game:ro -v <build-win>:/win:ro \
#       -v <site>:/site:ro -v <out folder>:/out ubuntu:22.04 bash /src/tests/update/update_wine.sh
#
# Wrap the docker run in build-slot.sh: it counts as a build.
set -uo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq && apt-get install -y -qq --no-install-recommends wine64 python3 2>&1 | tail -1
export PATH=/usr/lib/wine:$PATH WINEDEBUG=-all WINEPREFIX=/tmp/wp SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
wine64 wineboot -i >/dev/null 2>&1; rc=$?; echo "wine $(wine64 --version) wineboot $rc" | tee /out/wine.txt
printf '#!/bin/sh\nexec wine64 /win/cm0102_recomp.exe "$@"\n' > /tmp/cm0102; chmod +x /tmp/cm0102
KEY="$(cat /site/key.txt)"
cp -r /site /tmp/site
UPDATE_TEST_SLOW=6 python3 -I /src/tests/update/update_check_run.py --check-test /win/update_check_test.exe \
    --runner wine64 --site /tmp/site --key "$KEY" > /out/check.log 2>&1
echo "update_check_run exit $?" | tee -a /out/check.log
python3 -I /src/tests/update/update_game_run.py /tmp/cm0102 /game /out/game --site /tmp/site --key "$KEY" \
    --slow 4 --jobs 3 > /out/game.log 2>&1
echo "update_game_run exit $?" | tee -a /out/game.log
