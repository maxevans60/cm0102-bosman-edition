# Player screen options, 0.8.4 (issues 231, 232, 235)

## Current and potential ability (231, option show_ability)

| Function | Address | What it does | What we change |
|---|---|---|---|
| player_get_relative_rating | 0x544380 | Reads current ability as an s16 at player data +0x05 (0x544389). | Nothing. |
| Profile build | 0x870700 | At 0x874ff7 the Born line is complete in the text buffer 0xde1f64 (sprintf 0x944c9f at 0x874fef). | ability.c puts "CA n, PA m." at its end (the short forms keep the line inside the width with a long nationality and the scout rating), before the last scout rating (scout_rating.py INSNS). |

Potential ability is the s16 at player data +0x07 (player.dat rows of 70 bytes, tools/seasons/own_db/cmdb1.py). A value below 0 is the database's code for a range: the line then gives the current ability only.

## Hidden attributes in a fourth column (232, hidden_attributes = column)

The layout is the one that issue 232 asks for, with code of our own: eleven hidden attributes in alphabetical order to the right of the three columns. In the column Important Matches is called Big Matches, as the longer name does not fit a column of four. Corners (+0x22, stored as the rating) and Penalties (+0x38, stored relative to current ability, converted by 0x544380) are the two that the page of 0.8.0 does not show. The page of 0.8.0 stays as hidden_attributes = page; an old on reads as page.

The profile tab build 0x87a510 lays the table out in three columns:

| Address | Instruction | Role | Four columns |
|---|---|---|---|
| 0x87a6ee | push 6 | the area's column count (area create 0x55fba0 at 0x87a705) | groups_area_before writes 8 |
| 0x87a6d9 | lea eax, [esp+0x58] | the area's weights: 3, 2, 3, 2, 3, 2 (written at 0x87a536..0x87a54f) | groups_area_before gives 5, 2 four times |
| 0x87a805, 0x87a814 | mov word [esp+0x1c], 0; mov [esp+0x1e], 0 | the column counts | rt_groups_cells clears [esp+0x1f] |
| 0x87a834 | cmp eax, 2 | the round robin of 0x87a81e over the counts | rt_groups_last_column() |
| 0x87ac98 | cmp ebx, 5 | the last value column of the cell loop | rt_groups_last_value_column() |
| 0x87acc6, 0x87ad37 | cmp ebp, 6; cmp ebx, 6 | the padding loops after the cells | rt_groups_area_columns() |
| 0x87a8a4, 0x87a94e, 0x87a9ba | push 0x22e; push 0x238 | the left edge of On Loan (the third of three columns) | rt_groups_loan_x(): the third of four columns, 0x1bd |

On Loan is the last cell of the third column in both layouts, and the fourth column leaves that row blank, so the text of On Loan runs over it. With three columns every expression gives the original's constant.

## No attribute masking (235)

The rule option no_attribute_masking of 0.8.0 (rules_list.h id 32, no_masking.c, the wrap of 0x543280) is the request. The issue 122 test of 0.8.0 had not opened a profile with it. tests/smoke/player_screen_run.py now does: a copy of start.sav with the part bosman_rules.dat (the rule on) shows every value of Ben Abbey of Woking, whom the manager does not know, the save without it shows some as "-", and both saves after two days are the same apart from that part.
