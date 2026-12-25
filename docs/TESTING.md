# Testing

Build the game first (see the README). The tests are in `tests`, and most run with `ctest` in the build folder:

```bash
ctest --test-dir build --output-on-failure
```

## The game checks

These scripts play the game, so they need the built program and a clean game folder. Each prints its options with no arguments.

| Script | What it checks |
|---|---|
| `tests/smoke/smoke_run.py` | The game starts, the main screens draw and a save loads, in classic and widescreen mode |
| `tests/smoke/smoke_run.py --same-save` | The same seed gives the same saved game with the options off |
| `tests/smoke/smoke_run.py --match` | A match plays the same with the display features on and off |
| `tests/seasons/fanout_run.py` | Many seasons play through with no error box or stall |
| `tests/audit/state_run.py` | A new game of each start year holds the right clubs and players |

## Before a pull request

1. Every `ctest` test passes.
2. The smoke run passes in classic and widescreen mode.
3. `--same-save` and `--match` pass, unless the change is meant to change the game.
4. A fix has a test that fails without it.

`docs/faults/README.md` explains the list of known faults. The build switches are in `CMakeLists.txt`, and each `RECOMP_` test switch is explained where the code reads it.
