#!/bin/sh
# The bench-of-15 gate (with up to 15 substitutes used). Usage: tests/smoke/bench_checks.sh BUILD GAME SAVE REFERENCE [--no-same-save]
# BUILD is the build folder (with cm0102_recomp and options_test), GAME the clean game folder, SAVE the
# loaded-world test save and REFERENCE the reference program. Logs go to BUILD/bench-checks.
set -u
build=$(cd "$1" && pwd); game=$2; save=$3; reference=$4; same=${5:-}
here=$(cd "$(dirname "$0")/../.." && pwd)
out=$build/bench-checks; rm -rf "$out"; mkdir -p "$out" "$out/engine15-user" "$out/record-user"
program=$build/cm0102_recomp
failed=0
step() { name=$1; shift; if "$@" > "$out/$name.log" 2>&1; then echo "ok    $name"; else echo "FAIL  $name ($out/$name.log)"; failed=1; fi; }
step storage-and-substitutions sh -c "cd '$build' && ctest -R '^(bench_storage|substitutions)\$' --output-on-failure"
step options "$build/options_test"
step screen python3 "$here/tests/smoke/bench_screen_run.py" "$program" "$game" "$save" "$out/screen" classic screen
step selection python3 "$here/tests/smoke/bench_screen_run.py" "$program" "$game" "$save" "$out/selection" classic selection
step selection-play python3 "$here/tests/smoke/bench_selection_play_run.py" "$program" "$game" "$save" "$out/selection-play"
step engine15 env RECOMP_BENCH_ENGINE15_TEST=1 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy RECOMP_NO_BOX=1 \
    RECOMP_USER_DIR="$out/engine15-user" "$program" --game "$game"
step engine15-world python3 "$here/tests/smoke/bench_engine15_run.py" "$program" "$game" "$save" "$out/engine15-world"
step pick python3 "$here/tests/smoke/bench_pick_run.py" "$program" "$game" "$save" "$out/pick" --ref "$reference"
step record env RECOMP_BENCH_RECORD_TEST=1 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy RECOMP_NO_BOX=1 \
    RECOMP_USER_DIR="$out/record-user" "$program" --game "$game"
if [ "$same" != --no-same-save ]; then
    step same-save python3 "$here/tests/smoke/smoke_run.py" "$program" "$game" --same-save --days 2 \
        --ref-build "$reference" --runs normal
    # Include pre-season matches when comparing original fixtures with the expanded layouts available.
    step layout-trace python3 "$here/tests/smoke/bench_trace_run.py" "$program" "$game" "$out/trace" \
        --layout "${BENCH_TRACE_LAYOUT:-engine,screen,selection,cap=15}" --days 8
    # The player's option: bench_size = 15 turns the bench of 15 on; 14 days, repeatable, no message box.
    step option-15 python3 "$here/tests/smoke/bench_option_run.py" "$program" "$game" "$out/option-15" --check-friendlies
    # Match records keep every named substitute (extension rows), across a save and a load.
    step record-play python3 "$here/tests/smoke/bench_record_run.py" "$program" "$game" "$out/record-play"
    # Up to 15 substitutes used: 14 days with bench_size = substitutes_used = 15 and forced substitutions, repeatable,
    # the readers of extension rows (docs/research/2026-11-27-more-than-9-substitutions.md).
    step subs python3 "$here/tests/smoke/bench_subs_run.py" "$program" "$game" "$out/subs"
fi
[ $failed = 0 ] && echo PASS || echo FAIL
exit $failed
