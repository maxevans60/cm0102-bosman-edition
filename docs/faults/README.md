# Fault list

`faults.tsv` lists the known faults of CM 01/02 Bosman Edition, one row per fault, with tabs between the fields. The status page of the site is made from it.

- `id`: F plus three digits.
- `found`: the date of the report, as YYYY-MM-DD, or empty.
- `version`: the release the fault was found in or fixed for.
- `box_text` and `box_address`: the text and the address of the error box, or empty for a fault with no box. `tests/seasons/box_report.py` matches a box to its row by them.
- `daily_check`: the name of the daily check that finds the fault early, or empty.
- `status`: `fixed`, `open` or `turbo only` (seen only in a run with the test turbo).
- `fixed_in`: the release with the fix.
- `issues`: the GitHub issues of the fault.
- `public_summary`: one sentence on what the player saw.
- `kind`: `game` for a fault of the game, `test tool` for a fault of a test.

The other columns are empty.
