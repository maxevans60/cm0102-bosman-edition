"""Blank name rows for real new players (0.8.0 slice 32, issue 208).

The load 0x528540 sizes the name tables from the row counts of index.dat, with 16 rows for the human managers (ebp,
0 for a save). rt_name_rows_extra (src/recomp_rt/win/name_rows.c) gives the rows to add to the count of a table: 0
with the rule option off and for a save. The register feeds both the count and the size of the memory block; the
count in the index entry, which the read of the file uses, stays.
"""

# address: (the instruction in the original, C code)
INSNS = {
    0x52997B: ("mov eax, dword ptr [esi]", "eax = R32(esi) + rt_name_rows_extra(0u);"),
    0x52999E: ("mov eax, dword ptr [esi]", "eax = R32(esi) + rt_name_rows_extra(1u);"),
    0x5299C1: ("mov eax, dword ptr [esi]", "eax = R32(esi) + rt_name_rows_extra(2u);"),
    # 0x539c60 draws a row of the second name table with the count of first names (rt_name_rows_first_limit).
    0x539DB1: ("mov esi, dword ptr [0xae2398]", "esi = rt_name_rows_first_limit(R32(0xae2398u));"),
}
