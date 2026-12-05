# Fault register

`faults.tsv` lists every fault of CM 01/02 Bosman Edition that showed an error box, a crash, a hang or a stall. It has one row per fault and one header row. The fields are separated by tabs. A field holds no tab and no line break.

A row records the bad data state behind the box, the fix, the test that guards it and the daily check that can find the state early. Faults that only gave wrong values are not in the register.

## Columns

- `id`: F plus three digits. F001 to F112 follow the numbering of the first fault survey. The gaps F072 and F089 are kept. F113 and up are later rows.
- `found`: the date of the report or the run, as YYYY-MM-DD. Empty when no source gives it.
- `version`: the release the fault was found in or fixed for.
- `how_found`: the run type, start year, seed, run folder or issue number, as far as the sources state them.
- `box_text`: the exact text of the box, for example `Cup.cpp 1187`. A stall reads `stall: <what stops>`, a crash `crash at 0x...`, a hang `hang`. Several boxes of one fault are joined with ` | `.
- `box_address`: the address of the box call or check, with the function and its address.
- `cause`: the bad data state in one or two sentences, with the field offsets.
- `fix`: the commit or branch, if known, and one line on what the fix does.
- `guard_test`: the ctest or test script that guards the fix. Empty when no source names one.
- `daily_check`: the name of the daily check (RECOMP_CHECKS, `src/recomp_rt/win/checks_core.c`, docs/research/2026-12-05-daily-checks.md) that finds the bad state. Empty when no check applies. Two names are separated by a comma.
- `status`: `fixed`, `open` or `turbo only`. A fault that is not reproduced, not fully fixed or has no known cause is `open`. `turbo only` is a box that came in a run with the test turbo (RECOMP_TURBO) and not again when the same leg was played with the turbo off. No row uses it yet.

## How to add a row

1. Take the next free id. It is the highest id in the file plus one.
2. Copy the box text from the log line as it stands. Do not shorten it or change its case.
3. Write the run folder and the seed or start year in `how_found`.
4. Fill the other columns from the evidence. Leave a column empty when you do not know the value.
5. If a daily check finds the bad state, write its name in `daily_check`. A line `recomp: check failed: <name>: ...` in a run log names it.
6. Run a check that every row has 11 fields and that no id appears twice.

`tests/seasons/box_report.py` matches `box_text` and `box_address` against the boxes of a new run. A box that matches a row is a known fault. A box that matches no row needs a new row.
