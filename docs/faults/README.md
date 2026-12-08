# Fault register

`faults.tsv` lists every known fault of CM 01/02 Bosman Edition from 0.1.0 on: each error box, crash, hang or stall, and each fixed fault that gave a wrong value. It has one row per fault and one header row. The fields are separated by tabs. A field holds no tab and no line break.

A row records the bad data state behind the fault, the fix, the test that guards it and the daily check that can find the state early. Rows F001 to F137 come from the fault surveys and the runs. F138 to F140 are rows of the 0.8.1 fix branches. Rows F141 and up were added on 6 December 2026 from CHANGELOG.md, the closed GitHub issues and the test notes of each release. A wrong-value row has an empty `box_text` and `box_address`, so `box_report.py` never matches a box to it. Where a source gives no cause or fix, the cell says `not recorded`.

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
- `fixed_in`: the release that shipped the fix, as a plain number such as `0.7.2`. Empty for an open fault or when no source gives the release.
- `issues`: the GitHub issues of the fault, as `#41` or `#41 #57`. Empty when there is none.
- `public_summary`: one plain sentence for the site, at most 25 words, on what the player saw. It holds no path, run folder, address, offset, function name, commit hash, forum user name or private note.
- `kind`: `game` for a fault of the game, `test tool` for a fault of a test check, report or script while the game was right. The site counts only `game` rows and lists `test tool` rows apart. A failed daily check that matches a `test tool` row does not fail a sweep on the site.

## How to add a row

1. Take the next free id. It is the highest id in the file plus one.
2. Copy the box text from the log line as it stands. Do not shorten it or change its case.
3. Write the run folder and the seed or start year in `how_found`.
4. Fill the other columns from the evidence. Leave a column empty when you do not know the value.
5. If a daily check finds the bad state, write its name in `daily_check`. A line `recomp: check failed: <name>: ...` in a run log names it.
6. Write `fixed_in`, `issues`, `public_summary` and `kind`.
7. Run a check that every row has 15 fields and that no id appears twice, then run `python3 tools/site/make_dashboard.py` (below).

`tests/seasons/box_report.py` matches `box_text` and `box_address` against the boxes of a new run. A box that matches a row is a known fault. A box that matches no row needs a new row.

## The fault page of the site

`site/status.html` and `site/status.json` show the register on the site (maxevans60.github.io/cm0102-bosman-edition/status.html). `tools/site/make_dashboard.py` writes both from this file and from `site/sweeps.json`. The page is static and needs no server. Per fault it shows only the id, `found`, the release of `version`, `public_summary`, `status`, `fixed_in`, `kind` and the links of `issues`. The script stops when a `public_summary` is empty or holds a path, an address or a commit hash.

`site/sweeps.json` holds the newest 30 sweeps. After each night run, the run script calls `python3 tools/site/sweep_summary.py <keep folder of fanout_run.py> --out site/sweeps.json`, then `make_dashboard.py`. A sweep with RECOMP_TURBO set in its `run-info.json` is a turbo sweep, any other a full-detail sweep. Several keep folders of one sweep (a sweep split over several runs) make one entry; when two hold a leg, the newer fanout.tsv wins. A start year passes when its leg ends ok and its logs hold no box, fatal, net or FAILED line and no failed check that the register marks as a `test tool` fault.

Commit the register, `site/sweeps.json`, `site/status.json` and `site/status.html` together. The ctest `site_dashboard` fails when the committed page does not match the register.
