"""Clean sheets (0.8.0 slice 21, issue 104; src/recomp_rt/win/clean_sheets.c, option clean_sheets).

PlayerStats::record_match 0x7c0d70 at 0x7c118a, after the goals of a match went into a category record: [esp+0x30] the
player data, [esp+0x2c] the category, [esp+0x18] the line-up index, esi the match entry, ecx the opponents' goals.
The reads of the goalkeeper's first list of columns 0xa84a9c: the Profile tab 0x870700 (headings, cells) and the career
history 0x885820 (headings, rows, totals)."""

INSNS = {
    0x7C118A: ("mov cl, byte ptr [esi + 0x2c]",
               "rt_clean_sheet(R32(esp + 0x30u), R8(esp + 0x2cu), R32(esp + 0x18u), esi, R8(ecx)); "
               "ecx = (ecx & 0xffffff00u) | R8(esi + 0x2cu);"),
}
PATCHES = {a: (0xA84A9C, "rt_keeper_columns(0xa84a9cu)")
           for a in (0x8757DD, 0x8758FB, 0x8868A9, 0x886DA6, 0x886FA4)}
