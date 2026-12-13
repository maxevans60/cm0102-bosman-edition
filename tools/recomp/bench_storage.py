"""Bench expansion: the Tactics_Screen layout (rt_bench_screen_on). The engine is bench_engine.py.

The expanded Tactics_Screen keeps every field of the original 0xc4e2 bytes and of its three
Tactics_Team_Data (0x3c1f bytes at +0xe44, +0x4a63, +0x8682) in place and appends an extension at
+0xc4e4 (bench_layout.h): the roster of 26 staff pointers (the whole roster moves, the original 20 at
+0xdf0 stay unused) and rows 20..25 of the three MATCH_PLAYER banks (rows 0..19 stay at screen +0x2735,
+0x6354, +0x9f73). win/bench_screen.c builds and destroys the extension rows and copies them at the 42
snapshot copies. Only own-side rows of bank 0 are ever indexed; banks 1 and 2 are only copied.

Opponent rows are rows of the engine bank (bench_engine.py): side*5*4 becomes
side*rt_bench_engine_rows(). With rt_bench_screen_on = 0 every expression is the original
constant. Every function named below was read in full in the original (cm0102.exe 3.9.68).
"""
import re

PATCHES = {}
INSNS = {}

# Opponent rows of the engine bank: the first lea makes side*5, the next adds row + side*20. Replace that
# second lea with row + side*rows; the arithmetic after it still multiplies by 0x1be. No flags change.
# 0x8aa9d0 (on the pitch), 0x8aaaa0 (on the bench), 0x8aabb0 (yellow cards), 0x8aacb0 (red cards),
# 0x8ab480 (get_staff_for_row), 0x8ab670 (find_row_at_position), 0x8aa200 (label), 0x8aadb0, 0x8aafd0,
# 0x8ab150, 0x8ab260, 0x8ab360, 0x8ac100 (queue_substitution). 0x8ab7e0 (swap_slots) and 0x8ac3d0
# (apply_substitution) make side*5 and shl 2 into a register that indexes two rows (0x8ab869, 0x8ac428).
for address, (text, code) in {
    0x8AAA14: ("lea eax, [ecx + eax*4]", "eax = ecx + (uint32_t)((int32_t)eax / 5) * rt_bench_engine_rows();"),
    0x8AAAF0: ("lea eax, [ecx + eax*4]", "eax = ecx + (uint32_t)((int32_t)eax / 5) * rt_bench_engine_rows();"),
    0x8AABFC: ("lea eax, [ecx + eax*4]", "eax = ecx + (uint32_t)((int32_t)eax / 5) * rt_bench_engine_rows();"),
    0x8AACFC: ("lea eax, [ecx + eax*4]", "eax = ecx + (uint32_t)((int32_t)eax / 5) * rt_bench_engine_rows();"),
    0x8AB583: ("lea eax, [ecx + eax*4]", "eax = ecx + (uint32_t)((int32_t)eax / 5) * rt_bench_engine_rows();"),
    0x8AB6E0: ("lea edx, [edx + ecx*4]", "edx = edx + (uint32_t)((int32_t)ecx / 5) * rt_bench_engine_rows();"),
    0x8AA307: ("lea eax, [eax + edx*4]", "eax = eax + (uint32_t)((int32_t)edx / 5) * rt_bench_engine_rows();"),
    0x8AAE3D: ("lea eax, [eax + ecx*4]", "eax = eax + (uint32_t)((int32_t)ecx / 5) * rt_bench_engine_rows();"),
    0x8AB01D: ("lea eax, [ecx + eax*4]", "eax = ecx + (uint32_t)((int32_t)eax / 5) * rt_bench_engine_rows();"),
    0x8AB1A4: ("lea eax, [ecx + eax*4]", "eax = ecx + (uint32_t)((int32_t)eax / 5) * rt_bench_engine_rows();"),
    0x8AB2AC: ("lea eax, [ecx + eax*4]", "eax = ecx + (uint32_t)((int32_t)eax / 5) * rt_bench_engine_rows();"),
    0x8AB3B1: ("lea eax, [ecx + eax*4]", "eax = ecx + (uint32_t)((int32_t)eax / 5) * rt_bench_engine_rows();"),
    0x8AC259: ("lea edx, [ecx + edx*4]", "edx = ecx + (uint32_t)((int32_t)edx / 5) * rt_bench_engine_rows();"),
    0x8AC2A3: ("lea edx, [ecx + edx*4]", "edx = ecx + (uint32_t)((int32_t)edx / 5) * rt_bench_engine_rows();"),
    0x8AB848: ("lea ecx, [eax + eax*4]", "ecx = eax * (rt_bench_engine_rows() / 4u);"),   # then shl ecx, 2
    0x8AC41A: ("lea edx, [eax + eax*4]", "edx = eax * (rt_bench_engine_rows() / 4u);"),   # then shl edx, 2
    # Constructor 0x8a7440, live match: the preview of the own side copied from the engine (0x8a7843..).
    0x8A7851: ("lea eax, [edx + ecx*4]", "eax = edx + (uint32_t)((int32_t)ecx / 5) * rt_bench_engine_rows();"),
}.items():
    INSNS[address] = (text, code)

# Row bounds. A query checks 0 <= row <= 0x13 at entry; a loop over the rows of a team counts to 0x14.
# The bound becomes the screen's rows (rt_bench_tactics_rows: 20 for a saved match, whose 20-row match
# record the queries 0x8aa200 and 0x8aa550 read, and 26 otherwise with both layouts on). Each entry names
# the register that holds the screen there (read in each function).
BOUNDS = {
    0x8AA21B: (19, 'ecx'),   # 8aa200 label (bl)
    0x8AA56B: (19, 'ecx'),   # 8aa550 (bl)
    0x8AA84A: (19, 'ecx'),   # 8aa830 (bl)
    0x8AA9DD: (19, 'ecx'),   # 8aa9d0 on the pitch (dl)
    0x8AAAB6: (19, 'ecx'),   # 8aaaa0 on the bench (bl)
    0x8AABC2: (19, 'ecx'),   # 8aabb0 yellow cards (bl)
    0x8AACC2: (19, 'ecx'),   # 8aacb0 red cards (bl)
    0x8AADC7: (19, 'ecx'),   # 8aadb0 (bl)
    0x8AAFE3: (19, 'ecx'),   # 8aafd0 (dl)
    0x8AB166: (19, 'ecx'),   # 8ab150 (bl)
    0x8AB272: (19, 'ecx'),   # 8ab260 (bl)
    0x8AB373: (19, 'ecx'),   # 8ab360 (dl)
    0x8AB493: (19, 'ecx'),   # 8ab480 get_staff_for_row (dl)
    0x8AB729: (20, 'esi'),   # 8ab670 find_row_at_position: rows searched (al)
    0x8AB7F8: (19, 'ecx'),   # 8ab7e0 swap_slots, first row (dl)
    0x8AB810: (19, 'ebx'),   # 8ab7e0 swap_slots, second row (cl; ecx is the row here)
    0x8ABA81: (19, 'ecx'),   # 8aba70 (dl)
    0x8ABB6A: (19, 'ecx'),   # 8abb50 (bl)
    0x8ABD1B: (19, 'ecx'),   # 8abd00 (bl)
    0x8ABD91: (20, 'esi'),   # 8abd00 loop over the rows (al)
    0x8AC119: (19, 'ebp'),   # 8ac100 queue_substitution, off (bl)
    0x8AC131: (19, 'ebp'),   # 8ac100 queue_substitution, on (al)
    0x8AC3E6: (19, 'esi'),   # 8ac3d0 apply_substitution (al)
    0x8AC3FD: (19, 'esi'),   # 8ac3d0 apply_substitution (bl)
    0x8A0050: (20, 'ebp'),   # 89f710 captain search through 0x8ab480 (bl)
    0x8A18B1: (20, 'ebp'),   # 89f710 captain search through 0x8ab480 (bl)
    0x8A8506: (20, 'ebp'),   # 8a84a0 walk of bank 0 from 0x8a84ce (bl)
    0x8A85CE: (20, 'ebp'),   # 8a84a0 rows through 0x8ab480 (bl)
    0x8A8963: (20, 'ebp'),   # 8a8630 return to the match: rows through 0x8ab480 (bl)
    0x8A89D6: (20, 'ebp'),   # 8a8630 walk of bank 0 from 0x8a899e (al)
    0x8A8AF3: (19, 'ebp'),   # 8a8630 row check in the loop 0x8a8aeb (al)
    0x8A8BA1: (20, 'ebp'),   # 8a8630 loop 0x8a8aeb (al)
}
for address, (value, this) in BOUNDS.items():
    fn = 'rt_bench_tactics_last_row' if value == 19 else 'rt_bench_tactics_rows'
    PATCHES[address] = (value, f'{fn}(R32({this} + 0x10u))')

# Counts of rows written by the screen in a fixture or live match.
PATCHES.update({
    0x8A780F: (20, 'rt_bench_tactics_live_rows()'),   # 8a7440 preview rows copied from the engine
    0x5B2EF2: (20, 'rt_bench_tactics_live_rows()'),   # 5b2e80 rows of the bank it is passed (cmp esi, 0x14)
})

# Walks through bank 0 that step a pointer by 0x1be: row 19 steps to row 20 in the extension. The flags of
# each add are overwritten before any read (cmp, or dec/inc and then cmp/jne, which read no carry).
INSNS.update({
    # 0x5b2e80 (Tactics_Team_Data: is a player of the bank at this pitch position) walks the bank passed
    # as its second argument ([esp + 0x14]); its callers pass screen +0x2735 (0x89e5cb, 0x89e64b,
    # 0x89e65f, 0x89e914, 0x8a2141, 0x8a2650) or 0 (0x415f60 at 0x4166ea). eax points at +0x19 of a row.
    0x5B2EED: ("add eax, 0x1be", "eax = rt_bench_tactics_step(R32(esp + 0x14u) - 0x2735u, 0u, eax);"),
    # 0x8a7440 preview fill: [esp + 0x18] is the row written next, from ebp + 0x2735 (0x8a7827).
    0x8A787C: ("add ecx, 0x1be", "ecx = rt_bench_tactics_step(ebp, 0u, ecx);"),
    0x8A8500: ("add esi, 0x1be", "esi = rt_bench_tactics_step(ebp, 0u, esi);"),   # 8a84a0, from 0x8a84ce
    0x8A89CE: ("add esi, 0x1be", "esi = rt_bench_tactics_step(ebp, 0u, esi);"),   # 8a8630, from 0x8a899e
})

# Own-side rows of bank 0: [screen + r*2 + 0x2735 + field] with r = row*223. Rows 20..25 are in the
# extension, a constant distance on (rt_bench_tactics_row_disp). The screen is the base register in each.
ROWS = {
    0x8AA332: "lea eax, [esi + ecx*2 + 0x2735]",   # 8aa200
    0x8AAA3F: "lea ecx, [ecx + edx*2 + 0x2735]",   # 8aa9d0
    0x8AAB1B: "lea eax, [ecx + edx*2 + 0x2735]",   # 8aaaa0
    0x8AAC27: "lea eax, [ecx + edx*2 + 0x2735]",   # 8aabb0
    0x8AAD27: "lea eax, [ecx + edx*2 + 0x2735]",   # 8aacb0
    0x8AAE68: "lea eax, [ecx + edx*2 + 0x2735]",   # 8aadb0
    0x8AB048: "lea eax, [ecx + edx*2 + 0x2735]",   # 8aafd0
    0x8AB1CF: "lea eax, [ecx + edx*2 + 0x2735]",   # 8ab150
    0x8AB2D7: "lea eax, [ecx + edx*2 + 0x2735]",   # 8ab260
    0x8AB3DC: "lea eax, [ecx + edx*2 + 0x2735]",   # 8ab360
    0x8AB5AE: "lea eax, [ecx + edx*2 + 0x2735]",   # 8ab480
    0x8AB70B: "lea edx, [esi + ecx*2 + 0x2735]",   # 8ab670
    0x8AB89D: "lea ebp, [ebx + esi*2 + 0x2735]",   # 8ab7e0
    0x8AB8B2: "lea eax, [ebx + ecx*2 + 0x2735]",   # 8ab7e0
    0x8AC1C2: "lea ecx, [ebp + edx*2 + 0x2735]",   # 8ac100 row taken off
    0x8AC1DA: "lea esi, [ebp + edx*2 + 0x2735]",   # 8ac100 row brought on
    0x8AC287: "lea edi, [ebp + edx*2 + 0x2735]",   # 8ac100 engine row copied back (rep movsd 0x6f)
    0x8AC2D1: "lea edi, [ebp + edx*2 + 0x2735]",   # 8ac100 engine row copied back
    0x8A873E: "lea esi, [ebp + ecx*2 + 0x2735]",   # 8a8630 queued row taken off
    0x8A87EE: "lea esi, [ebp + ecx*2 + 0x2735]",   # 8a8630 queued row brought on
    0x8A8A04: "mov eax, dword ptr [ebp + ecx*2 + 0x279e]",   # 8a8630 staff of the chosen row (+0x69)
    0x8A8A0C: "lea esi, [ebp + ecx*2 + 0x2735]",   # 8a8630
    0x8A8528: "lea eax, [ebp + ecx*2 + 0x279e]",   # 8a84a0 staff of the chosen row (+0x69)
}
for address, text in ROWS.items():
    index, disp = re.search(r"\+ (\w+)\*2 \+ (0x[0-9a-f]+)\]$", text).groups()
    PATCHES[address] = (int(disp, 16), f'rt_bench_tactics_row_disp({disp}u, {index} * 2u)')

# The roster (predicted opponent players, filled by predict_opponent_lineup 0x8abe30 through the assignment
# routine 0x6e2000, which clears and writes 11 + bench entries in one run: 0x6e20f8, 0x6e2243). It moves
# whole to the extension: indexed reads 0x8aa3c3 (8aa200), 0x8ab082 (8aafd0), 0x8ab5d4 (8ab480); copies of
# 20 entries in 0x8a4840 (0x8a4996, count 0x8a499e), 0x8a6f80 (0x8a7116, 0x8a711e) and the copy
# constructor (0x8a8004, 0x8a800c); the clear (0x8abea6, count 0x8abeac) and the two calls of 0x6e2000
# (0x8ac07f, 0x8ac0ae) in 0x8abe30. No other instruction reads +0xdf0..+0xe40 of a screen.
for address in (0x8AA3C3, 0x8AB082, 0x8AB5D4, 0x8A4996, 0x8A7116, 0x8A8004, 0x8ABEA6, 0x8AC07F, 0x8AC0AE):
    PATCHES[address] = (0xdf0, 'rt_bench_tactics_roster()')
for address in (0x8A499E, 0x8A711E, 0x8A800C, 0x8ABEAC):
    PATCHES[address] = (20, 'rt_bench_players_per_side()')

# The five allocations of a screen (0x899a50, the builder 0x899ea0, the handler 0x89f710 three times),
# each followed by its constructor (0x8a7440 at 0x899b67, 0x89a0cc, 0x89f7ca; 0x8a7e00 at 0x8a022c, 0x8a1757).
for address in (0x899B27, 0x89A05E, 0x89F75B, 0x8A020A, 0x8A1737):
    PATCHES[address] = (0xc4e2, 'rt_bench_tactics_alloc()')

# Life of the extension rows. Built once the constructor has built the three banks: 0x8a7440 at 0x8a7544
# (ebp the screen), 0x8a7e00 at 0x8a7f02 (ebx the new screen). Destroyed where a screen's banks are:
# 0x8a2ca0 (esi) and its copies inlined in 0x899a50 (esi) and 0x89f710 (esi at 0x8a29e4/0x8a2b18, ebp at
# 0x89ff92/0x8a008c, where it calls the Tactics_Team_Data destructor 0x899e50 three times).
DESTROYED = {
    0x8A2CC7: ("lea eax, [esi + 0x8682]", 'esi', 'eax = esi + 0x8682u;'),
    0x899BD0: ("lea eax, [esi + 0x8682]", 'esi', 'eax = esi + 0x8682u;'),
    0x899CB0: ("lea eax, [esi + 0x8682]", 'esi', 'eax = esi + 0x8682u;'),
    0x8A29E4: ("lea eax, [esi + 0x8682]", 'esi', 'eax = esi + 0x8682u;'),
    0x8A2B18: ("lea eax, [esi + 0x8682]", 'esi', 'eax = esi + 0x8682u;'),
    0x89FF92: ("lea ecx, [ebp + 0x8682]", 'ebp', 'ecx = ebp + 0x8682u;'),
    0x8A008C: ("lea ecx, [ebp + 0x8682]", 'ebp', 'ecx = ebp + 0x8682u;'),
}
for address, (text, root, code) in DESTROYED.items():
    INSNS[address] = (text, f"SYNC(); rt_bench_tactics_destroyed({root}); RT_AFTER_CALL(); {code}")
INSNS[0x8A7544] = ("lea ecx, [esp + 0x20]",
                   "SYNC(); rt_bench_tactics_built(ebp); RT_AFTER_CALL(); ecx = esp + 0x20u;")
INSNS[0x8A7F02] = ("mov ebp, dword ptr [esp + 0x228]",
                   "SYNC(); rt_bench_tactics_built(ebx); RT_AFTER_CALL(); ebp = R32(esp + 0x228u);")

# The 42 snapshot copies of one Tactics_Team_Data (mov ecx, 0xf07 a few instructions before; esi and edi
# the two teams): the copy of rows 20..25 goes with each.
COPIES = (
    0x8A0B16, 0x8A0C05, 0x8A132D, 0x8A14EC, 0x8A1971, 0x8A1E1C, 0x8A1E4A, 0x8A1F4D, 0x8A224E, 0x8A22E0,
    0x8A273B,                                                      # 89f710
    0x8A49D0, 0x8A49E6, 0x8A49FC, 0x8A4ADA, 0x8A4B03,              # 8a4840
    0x8A7150, 0x8A7166, 0x8A717C, 0x8A7292, 0x8A72C2,              # 8a6f80
    0x8A7DCA,                                                      # 8a7440
    0x8A803E, 0x8A8054, 0x8A806A,                                  # 8a7e00
    0x8A85FC, 0x8A8F26, 0x8A9055, 0x8A9187, 0x8A92BA, 0x8A9682, 0x8A96B4, 0x8A99A6, 0x8A9C4C, 0x8A9C83,
    0x8A9CF1, 0x8A9DD2, 0x8A9EDA, 0x8AA0A9, 0x8AB95E, 0x8AB9C6, 0x8AC157,
)
for address in COPIES:
    INSNS[address] = ("rep movsd dword ptr es:[edi], dword ptr [esi]",
                      f"rt_bench_tactics_team_copy(edi, esi, ecx, {address:#x}u); "
                      "rt_rep_movs(M, 4, &ecx, &esi, &edi);")
assert len(COPIES) == 42 and not set(PATCHES) & set(INSNS)
