# G7 build of the R8 cup rows (0.8.3, issue 142)

Build of 8 December 2026 on `claude/083-g7-cups`. `g7-rows.tsv` gives each research row of the 14 cups below with what the
build did with it. `tools/seasons/r8_cup_rows.py` made the rows from the four research tables (`c1` to `c4`).

## The classes

All 14 are Cup classes. Slot 10 (+0x28) of each vtable is Cup's 0x5a8f60, and `create_round_table` (+0x3c) returns no
table for a stage other than 0xff. The entrant counts are the sums of +0x1c of each class table, read with the emulator of
`make_cup_class_dates.py` (`ENGINE_COUNT` in `make_cups_table.py`).

| Cup | Class, create_round_table, vtable | Wrap |
|---|---|---|
| eng_fa_cup, eng_cc_cup, eng_fa_trophy, fra_cup, fra_lge_cup | 0x56f320, 0x56c570, 0x570ec0, 0x5ba3f0, 0x5bcc40 | existed (0.6.0 slice 21) |
| fin_cup | 0x592510 | existed (0.7.4 slice 24) |
| por_cup, wel_cup, kor_fa_cup, usa_open_cup, pol_cup, bra_cup, cro_cup | 0x7cdc40 (0x96e650), 0x9246e0 (0x970ee0), 0x66a720 (0x96cd30), 0x90b170 (0x970998), 0x7c8040 (0x96e2c0), 0x427700 (0x967cf8), 0x517740 (0x9692e0) | new, `season_kind_cups.c` |
| ire_chal_cup | 0x634360 (0x96bc2c) | the calendar wrap of `season_calendar_game.c` now calls `season_kind_cups_table` first |

## How a research row became a table row

- Split-season cups: the table season is the research season (row 2010/11 is 2010).
- Calendar-year cups (Korea, the USA, Brazil, Finland, the FAI Cup): the table season is the real year, the cup's edition
  (+0x40), as `fin.tsv` already did. Row 2001/02 of the Korean FA Cup (the real 2002) is table row 2002.
- A row is written when the rounds, types, entry or groups change. An "as before" row needs none. An "as class" season
  after a row gets a row of the class form.
- Rows of 2001 stay out: the table has no row before 2002 (Q152).
- An open row writes nothing, so the row before carries on.
- Copa do Brasil: `.` became `P` (decision C4-2).
- Polish Cup 2004/05: the research entry had 0 in the first knockout round after the groups. That round holds the 16
  group qualifiers, so the row has 16 there (the engine's phase rule).

## Dates (an inference)

The host test `season_cups` plans each row on the class's dates. Three classes failed:
- KorFaCup plays five rounds from 17 October to 27 November. Six or more rounds do not fit before its first draw. The
  rows of 2002 and from 2007 have their own dates: March or April to a final at the end of October (the real cup of
  those years). The days are an inference.
- PolCup makes its first round's draw two days after its match in some years (2002, 2013, 2019: draw day 220, match day
  218), so the engine refused rows of those years. Every Polish row except the 2004/05 groups has the class's dates of
  2010 (10 August to 16 May), and the one-match rows from 2018/19 have a final on 2 May.
- BraCup: the eight two-leg rounds of 2013 to 2015 do not fit January to July. The row has dates from March to
  November. The days are an inference.

## Not built, with the reason

| Cup | New rows | Reason |
|---|---|---|
| nir_lge_cup, ire_lge_cup, wel_prm_cup | 11, 10, 1 | League classes with group stages. The engine needs the class's wraps of first group, group stage, advance_stage and the rest (format shapes, "For slices 23 to 29"). |
| swe_cup | 7 | SweCup has its own slot 10 (0x88dfd0) and a pool of preliminary sections. The engine has no form for it. |
| sco_lge_cup | 3 | Its wrap (`season_cup_groups.c`) builds the groups of 2016/17 on. A knockout row before them needs a class-form row at 2016 that the groups code accepts. Not tried. |
| ire_pres_cup | 2 | One match. The difference is the entrants (champions against cup winners), which no engine word holds. |
| bra_champ_cup | 1 | BraChampCup has its own slot 10 (0x4263c0). |
| nor_cup | 1 | The autumn-to-spring cup of 2025/26 needs a dates row and the overlap of two editions (decision C2-5). |
| ire_leinster_cup | 4 | Decision C3-5: no engine rows. |
| ger_lge_cup | 1 | The row (4 2 0, three rounds) equals the class table (GerLgeCup 0x5dc3a0: 4, 2, 0). Nothing to build. |
| 2001 rows of 8 cups | 8 | The base season (Q152). |
| kor_fa_cup 2025/26, ire_chal_cup 2001/02 | 2 | No calendar year: the real season "2026-27" and the split season before the move. |
