#!/bin/zsh
# make_profile.sh <counting build dir> <out dir> <game folder> <run> [<run> ...]
# Makes the profile of a profile-guided build (speed track H11, issue 76).
#   A run is <save>:<days>[:ENV=VALUE,...], for example s2001.sav:60 or s2001.sav:60:RECOMP_TURBO=5.
# The counting build is configured with -DRECOMP_PGO_GEN=ON (its seasons/ folder sits next to the program).
# The runs play one after the other. Out: <out dir>/game.profdata and <out dir>/order.txt.
# Then build with -DRECOMP_PGO=<out dir>/game.profdata -DRECOMP_ORDER_FILE=<out dir>/order.txt.
set -e
here=${0:A:h}
gen=${1:A}; out=${2:A}; game=${3:A}; shift 3
py=${RECOMP_PYTHON:-python3}
mkdir -p "$out/raw"
i=0
for run in "$@"; do
  i=$((i+1))
  parts=(${(s.:.)run}); save=${parts[1]}; days=${parts[2]}; envs=(${(s.,.)parts[3]})
  LLVM_PROFILE_FILE="$out/raw/run$i-%p.profraw" "$py" -I "$here/profile_run.py" "$gen/cm0102_recomp" "$game" \
    "$save" "$days" "$out/run$i" $envs
done
xcrun llvm-profdata merge -o "$out/game.profdata" "$out"/raw/*.profraw
"$py" -I "$here/order_file.py" "$out/game.profdata" "$out/order.txt"
