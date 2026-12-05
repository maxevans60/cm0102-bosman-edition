#!/bin/bash
# Runs the fan-out season test (tests/seasons/fanout_run.py) on a rented Linux server, from this Mac. Test tool.
# The server needs only ssh, rsync, python3 (3.8 or newer) and glibc 2.35 or newer (Ubuntu 22.04 or 24.04, Debian 12).
# Nothing is bought or created here: Max rents the server and gives its ssh name.
#
#   remote_fanout.sh push   <host> --runner <cm0102-runner-amd64.tar.gz> --game <clean files> [--checkpoints <folder>]
#                                  [--database "<name of a season database folder>" ...] [--dest <folder on the server>]
#   remote_fanout.sh start  <host> <label> [--dest <folder>] -- <options of fanout_server.py>
#   remote_fanout.sh status <host> [<label>] [--dest <folder>]
#   remote_fanout.sh fetch  <host> <label> --into <local folder> [--dest <folder>]
#   remote_fanout.sh stop   <host> <label> [--dest <folder>]
#
# push    copies the runner (unpacked on the server), the clean game files, the test scripts of this checkout (files of
#         git, tracked or new, of tests, tools and docs: the scripts read tables from docs/research) and the checkpoint
#         saves. rsync copies only what
#         changed, so a repeat push after a new build or a new checkpoint is short.
# start   runs fanout_server.py on the server in the background (setsid, nohup). The options after "--" are those of
#         fanout_run.py, for example:  -- --checkpoints checkpoints --keep runs/<label> --first 2016 --last 2027
#         --report runs/<label>/report.md --env RECOMP_TURBO=1. The program and the game folder are filled in. Paths in
#         the options are relative to the folder on the server. --server-games N sets the games at once (default: cores).
# status  the games and the load on the server, and the tail of the run's log.
# fetch   copies the keep folder of the run back (reports, stderr logs, fanout.tsv, the report.md) without the game's
#         user, home and shots folders, which are big.
# stop    stops the run by the process group of its saved PID, never by name.
#
# RFO_RSH names the remote shell (default ssh). Tests use RFO_RSH="docker exec -i" with a container name as the host.
set -euo pipefail
RSH="${RFO_RSH:-ssh}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
DB_ROOT="${CM0102_DATABASES:-/Users/max/Projects/cm0102/test-fixtures/databases}"
cmd="${1:-}"; [ $# -gt 0 ] && shift
[ -n "$cmd" ] && [ $# -gt 0 ] || { sed -n '2,26p' "$0"; exit 2; }
HOST="$1"; shift
# One command string, run by bash on the server. ssh joins its arguments into one string for the remote shell, so the
# string is quoted once; a test shell such as "docker exec -i" takes the arguments as they are.
if [ -n "${RFO_RSH:-}" ]; then rsh() { $RSH "$HOST" bash -c "$1"; }; else rsh() { $RSH "$HOST" "bash -c $(printf '%q' "$1")"; }; fi
die() { echo "remote_fanout.sh: $*" >&2; exit 2; }

DEST="cm0102-run"; RUNNER=""; GAME=""; CHECK=""; DBS=(); INTO=""; LABEL=""
if [ "$cmd" != push ] && [ $# -gt 0 ] && [[ "$1" != --* ]]; then LABEL="$1"; shift; fi
REST=()
while [ $# -gt 0 ]; do
    case "$1" in
        --dest) DEST="$2"; shift 2 ;;
        --runner) RUNNER="$2"; shift 2 ;;
        --game) GAME="$2"; shift 2 ;;
        --checkpoints) CHECK="$2"; shift 2 ;;
        --database) DBS+=("$2"); shift 2 ;;
        --into) INTO="$2"; shift 2 ;;
        --) shift; REST=("$@"); break ;;
        *) die "unknown option $1" ;;
    esac
done
RR=(rsync -a --partial -e "$RSH")

case "$cmd" in
push)
    [ -f "$RUNNER" ] || die "--runner <cm0102-runner-amd64.tar.gz> (tools/linux/make_runner.sh makes it)"
    [ -f "$GAME/cm0102.exe" ] || die "--game <clean files>"
    rsh "mkdir -p '$DEST'/{runner,game,repo,checkpoints,databases,runs}"
    # The server needs rsync too: the remote side of -e is the rsync of the server.
    echo "push: runner"; "${RR[@]}" "$RUNNER" "$HOST:$DEST/"
    rsh "cd '$DEST' && rm -rf runner/new && mkdir runner/new && tar xzf '$(basename "$RUNNER")' -C runner/new && rm -rf runner/old && { [ -d runner/bin ] && mkdir runner/old && mv runner/bin runner/lib runner/seasons runner/run_game.sh runner/old/ 2>/dev/null || true; } && mv runner/new/runner/* runner/ && rm -rf runner/new runner/old"
    echo "push: game files"; "${RR[@]}" "$GAME/" "$HOST:$DEST/game/"
    echo "push: test scripts"
    ( cd "$REPO" && git ls-files --cached --others --exclude-standard tests tools docs | sort -u \
        | "${RR[@]}" --files-from=- ./ "$HOST:$DEST/repo/" )
    if [ -n "$CHECK" ]; then echo "push: checkpoints"; "${RR[@]}" "$CHECK/" "$HOST:$DEST/checkpoints/"; fi
    for d in ${DBS[@]+"${DBS[@]}"}; do echo "push: database $d"; "${RR[@]}" "$DB_ROOT/$d" "$HOST:$DEST/databases/"; done
    rsh "cd '$DEST' && python3 --version && nproc && free -g | sed -n 2p && df -h . | tail -1"
    ;;
start)
    [ -n "$LABEL" ] || die "start <host> <label> -- <options>"
    [ ${#REST[@]} -gt 0 ] || die "give the options of fanout_server.py after --"
    q=""; for a in "${REST[@]}"; do q+=" $(printf '%q' "$a")"; done
    rsh "set -e; cd '$DEST'; D=\$(pwd); mkdir -p runs/'$LABEL'; [ ! -e runs/'$LABEL'.pid ] || { echo 'run $LABEL has a PID file'; exit 3; }
         export LD_LIBRARY_PATH=\$D/runner/lib RECOMP_NO_BOX=1
         nohup setsid python3 -u repo/tests/seasons/fanout_server.py \$D/runner/bin/cm0102_recomp \$D/game --databases \$D/databases $q \
             > runs/'$LABEL'.log 2>&1 < /dev/null &
         echo \$! > runs/'$LABEL'.pid; sleep 2; echo started PID \$(cat runs/'$LABEL'.pid); tail -3 runs/'$LABEL'.log"
    ;;
status)
    rsh "cd '$DEST' && uptime && echo games: \$(pgrep -cf '[r]unner/bin/cm0102_recomp --game' || true) && free -g | sed -n 2p && df -h . | tail -1;
         for p in runs/*.pid; do [ -e \$p ] && echo \$p \$(kill -0 \$(cat \$p) 2>/dev/null && echo running || echo ended); done;
         [ -z '$LABEL' ] || tail -15 runs/'$LABEL'.log; [ -z '$LABEL' ] || cat runs/'$LABEL'/fanout.tsv 2>/dev/null || true"
    ;;
fetch)
    [ -n "$LABEL" ] && [ -n "$INTO" ] || die "fetch <host> <label> --into <folder>"
    mkdir -p "$INTO"
    "${RR[@]}" --exclude user --exclude home --exclude shots "$HOST:$DEST/runs/$LABEL/" "$INTO/"
    "${RR[@]}" "$HOST:$DEST/runs/$LABEL.log" "$INTO/"
    echo "fetch: $INTO"
    ;;
stop)
    [ -n "$LABEL" ] || die "stop <host> <label>"
    rsh "cd '$DEST'; P=\$(cat runs/'$LABEL'.pid); kill -TERM -- -\$P 2>/dev/null || kill -TERM \$P; for g in runs/'$LABEL'/leg*/game.pid; do [ -e \$g ] && kill \$(cat \$g) 2>/dev/null; done; rm -f runs/'$LABEL'.pid; echo stopped"
    ;;
*) die "unknown command $cmd" ;;
esac
