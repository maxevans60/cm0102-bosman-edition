"""The squad list in three columns (0.8.0 slice 18, issue 118; docs/research/2026-12-02-screen-fixes-0.8.0.md).

The squad list builder 0x456900 shows the Position(s) view in two halves of four columns each: the cells of a
player are made in the columns ebx to ebx + 3, and after each player the build adds 4 to ebx (0x45c013), and
goes to the next row, with ebx back at 0, when ebx is above 4 (cmp ebx, 4 at 0x45c016, jle 0x45cae7). So the
players run along each row, two to a row. With rt_squad_edge() = 8 the build puts a third player in a row,
in the columns 8 to 11. The area of the list (squad_columns.c) then gets 12 columns. With the option off
rt_squad_edge() is 4, as in the original.
"""

# address: (constant in the original, C expression)
PATCHES = {
    0x45C016: (4, "rt_squad_edge()"),
}
