"""Constants of the player profile build 0x87a510 that become run-time values, for the attribute groups (#43).

The build fills a table of 36 cells of 0x65 bytes at 0xddf570 (a name of 100 bytes, then a value byte),
sorts the first 31 by name, adds five rows and lays the cells out in three columns. The runtime
(src/recomp_rt/win/groups.c) puts the cells in group order in a table of its own, with heading rows.
widescreen.py adds these entries to its PATCHES, so the translation checks each constant in the same way.
Evidence: docs/research/2026-10-15-attribute-groups.md.
"""

# address: (constant in the original, C expression)
PATCHES = {
    # The count of cells that the build shares out over the three columns (mov edi, 0x24). At this
    # point the table is full: the runtime builds its own table and gives its count.
    0x87A81E: (0x24, "rt_groups_cells(esp)"),
    # The value byte of the first cell, where the cell loop starts (mov [esp+0x14], 0xddf5d4).
    0x87A85B: (0xDDF5D4, "rt_groups_table()"),
    # The end of the cell loop (cmp eax, 0x24).
    0x87ACB5: (0x24, "rt_groups_count()"),
    # hidden_attributes = column (0.8.4, issue 232): four columns in place of three. With three the expressions give
    # the original's constants. The round robin of the column counts (cmp eax, 2).
    0x87A834: (2, "rt_groups_last_column()"),
    # The last value column of the cell loop (cmp ebx, 5) and the column count of the padding loops (cmp ebp, 6 and
    # cmp ebx, 6).
    0x87AC98: (5, "rt_groups_last_value_column()"),
    0x87ACC6: (6, "rt_groups_area_columns()"),
    0x87AD37: (6, "rt_groups_area_columns()"),
    # On Loan: the left edge of its widget (push 0x22e) and of its text (push 0x238, two paths).
    0x87A8A4: (0x22E, "rt_groups_loan_x(0x22eu)"),
    0x87A94E: (0x238, "rt_groups_loan_x(0x238u)"),
    0x87A9BA: (0x238, "rt_groups_loan_x(0x238u)"),
    # The right edge of On Loan's widget and text: the table is narrower with position_fit (profile_pitch.c).
    0x87A89A: (0x30C, "rt_groups_loan_right(0x30cu)"),
    0x87A949: (0x30C, "rt_groups_loan_right(0x30cu)"),
    0x87A9B5: (0x30C, "rt_groups_loan_right(0x30cu)"),
}
