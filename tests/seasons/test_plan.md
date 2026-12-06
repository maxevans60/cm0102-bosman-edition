# Test plan from a change (tests/seasons/test_plan.py)

The planner picks the season legs that a change touches, from a coverage map. The map says which translated
functions and runtime hooks ran in each leg, and which seasons, competitions and nations each leg loaded.

## Use

```
python3 tests/seasons/test_plan.py plan <base>..<head> --map <map.json> --games 3
```

It prints the legs, the commands and the expected wall time against the full sweep. For a change that it cannot
map, it prints "RUN EVERYTHING" and the reasons.

## The coverage build

The marks cost 3 to 4 % of a game day, so only a coverage build has them. Release builds and normal test builds
have no marks. Use a build folder of its own:

```
cmake -S . -B build-cov -DCM0102_EXE=<cm0102.exe> -DRECOMP_PYTHON=<python> -DRECOMP_COVERAGE_BUILD=ON
/Users/max/Projects/cm0102/build-slot.sh cmake --build build-cov -j8 --target cm0102_recomp
```

In that build, RECOMP_COVERAGE=@/coverage.txt writes the coverage of a game at exit. The @ is the folder of
RECOMP_RULES_REPORT, so each soak or fan-out leg writes into its own folder. A %p is the process id, for smoke runs whose
games share a folder (a network host and its joiners).

## Make the map again after a merge

The map holds addresses of the original and the names that the generated code calls. Make it again when a merge
changes a hook, a patch table of tools/recomp, the turbo, or the seasons that the sweep plays. A plan from an old map
can miss a new hook. When in doubt, make it again: it takes one fan-out.

1. Update the coverage build folder to the merged branch and build it (see above).
2. Copy the July checkpoints (cp-2016.sav to cp-2026.sav) into a new checkpoint folder.
3. Play the fan-out with coverage. Use `--last` one year after the last checkpoint with `--available`, so every leg
   saves and plays its season change:

   ```
   python3 tests/seasons/fanout_run.py build-cov/cm0102_recomp <game folder> --checkpoints <ckpt> --keep <map-fan> \
       --first 2016 --last 2027 --available --games 3 --env RECOMP_TURBO=3 --env RECOMP_COVERAGE=@/coverage.txt
   ```

4. Play the single-nation seasons with the same switches, one soak leg each, for example:

   ```
   python3 tests/seasons/soak_run.py build-cov/cm0102_recomp <game folder> --keep <map-eng2001> --start 2001 \
       --last 2001 --nations England --env RECOMP_TURBO=3 --env RECOMP_COVERAGE=@/coverage.txt
   ```

   Write `leg.json` into each leg folder (`<keep>/leg00`), for example
   `{"type": "single", "seconds": 150, "saves": false, "command": "<the soak command>"}`. The seconds come from
   soak.tsv.
5. Write the map:

   ```
   python3 tests/seasons/test_plan.py map <map.json> --gen build-cov/recomp/gen \
       --rules-table build-cov/seasons/rules.tsv --fanout <map-fan> --leg eng2001=<map-eng2001>/leg00 ...
   ```

6. Check that every leg passed (fanout.tsv, soak.tsv). A leg with a box gives a map with less coverage: fix the
   fault first.

## Limits

- Coverage shows that a function ran, not that the changed line in it ran.
- The map is one seed at one turbo level. A turbo step of a higher level runs in hooks that a turbo 3 leg also
  enters, so the plan does not prove that step.
- Generator scripts of tools/seasons, CMake build lines and tables with no season column give "RUN EVERYTHING".
