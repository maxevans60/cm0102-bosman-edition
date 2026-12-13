"""Guarded expansion of Tactics selected-player records and their undo buffers.

Read original 0x8968f0/0x896a90 (get/set), 0x896e90 (clear one),
0x896fe0/0x897250 (undo), 0x8972c0 (find), 0x8973e0 (swap), and
0x8983f0/0x8984d0 (record copy/write). Records contain a formation index,
20 staff IDs, then captain/set-piece metadata. Six more IDs grow 0x91 to
0xa9 bytes; the sixteen undo records grow from 0x5c to 0x74 bytes.

The expanded object appends its sixteen 0x74-byte undo records after the
original 0x609 bytes (bench_layout.h), so every field from +0x5f0 keeps its
offset: only the undo displacements, strides and record strides change.

The flag rt_bench_selection_on enables this ABI (0 in play; the test switch
RECOMP_TEST_BENCH_LAYOUT=selection turns it on at the start). The allocation, the
conversion of the table after the constructor, save and load (tactics.dat
stays in the 3.9.68 format, IDs 20..25 go to bosman_bench.dat) and the
MATCH_MAN copy are in src/recomp_rt/win/bench_selection.c.
"""

PATCHES = {}
INSNS = {}

# Bounds on named-player rows; these are signed-char indices in the original.
for address in (0x896948, 0x896AEA, 0x896EEA, 0x89743B, 0x897452):
    PATCHES[address] = (19, 'rt_bench_selection_slots() - 1u')
PATCHES[0x8973BD] = (20, 'rt_bench_selection_slots()')

for address in (0x896BDA, 0x896F5D, 0x897229, 0x8974DC):
    PATCHES[address] = (0x5c, 'rt_bench_selection_undo_bytes()')
for address in (0x897108, 0x89712C, 0x8971C5):
    PATCHES[address] = (0x50, '4u * rt_bench_selection_slots()')
for address in (0x8984A9, 0x89859B):
    PATCHES[address] = (0x24, 'rt_bench_selection_bytes() / 4u')

# The original makes 145*index as (index*9 << 4) + index. Replace only
# its last add, retaining the original addition flags in the original layout.
for address, dest in {
    0x89697E: 'esi', 0x896B94: 'edx', 0x896F1E: 'edx',
    0x8970F3: 'ecx', 0x89711A: 'ecx', 0x8971B1: 'ecx',
    0x8973A9: 'edx', 0x897480: 'ecx',
    0x89849D: 'edx', 0x898599: 'edx',
}.items():
    INSNS[address] = (f'add {dest}, eax',
        't0 = eax * (rt_bench_selection_bytes() - 1u); t1 = eax; '
        f't2 = t0 + t1; SETF(K_ADD | SZ4, t0, t1, t2, 0); {dest} = t2;')

# Undo entries are indexed in words: old 24*index-index -> 23 words;
# expanded 30*index-index -> 29 words. Preserve the subtraction flags too.
for address, index in ((0x8970CD, 'ecx'), (0x897191, 'ecx'), (0x89728A, 'eax')):
    INSNS[address] = (f'sub edx, {index}',
        f't0 = {index} * (rt_bench_selection_undo_bytes() / 4u + 1u); t1 = {index}; '
        't2 = t0 - t1; SETF(K_SUB | SZ4, t0, t1, t2, 0); edx = t2;')

# Selection-related methods 0x896660/0x8967d0 (formation get/set), 0x896c60
# (remove all occurrences of a player), 0x897590..0x897880 (captain),
# 0x897990/0x897bb0 (set-pieces), 0x897dc0/0x897ee0 (playmakers), and
# 0x898040/0x898150 (eleven shootout slot indices). These original functions
# were read in full. Only the number of named-player slots grows: role counts,
# first/second choices, and eleven shootout positions keep their original sizes.
for address, offset in {
    0x89765A: 0x52, 0x897750: 0x52, 0x8977ED: 0x52, 0x897971: 0x52,
    0x897A47: 0x5e, 0x897A4B: 0x5e, 0x897AE5: 0x5e,
    0x897C6E: 0x5e, 0x897CA1: 0x5e, 0x897CC0: 0x5e,
    0x897CF0: 0x5e, 0x897CF4: 0x5e, 0x897CFE: 0x5e,
    0x897E44: 0x56, 0x897F7D: 0x56, 0x897FA7: 0x56,
    0x897FB5: 0x5a, 0x897FB8: 0x56, 0x897FC1: 0x5a,
    0x8980C2: 0x86, 0x8981F1: 0x86,
}.items():
    PATCHES[address] = (offset, f'rt_bench_selection_field(0x{offset:x}u)')
for address in (0x89766A, 0x8977B2):
    PATCHES[address] = (20, 'rt_bench_selection_slots()')
PATCHES[0x8981BA] = (19, 'rt_bench_selection_slots() - 1u')
PATCHES[0x896D7F] = (0x50, '4u * rt_bench_selection_slots()')
PATCHES[0x896E6E] = (0x5c, 'rt_bench_selection_undo_bytes()')
for address, dest in {
    0x896767: 'ecx', 0x89685A: 'edx', 0x896D4B: 'edx',
    0x89763E: 'edx', 0x897747: 'edx', 0x8977DC: 'ecx', 0x89796B: 'ecx',
    0x897A40: 'esi', 0x897C6A: 'esi', 0x897C99: 'ecx',
    0x897E42: 'ecx', 0x897F79: 'esi', 0x897F9D: 'ecx',
    0x8980B3: 'edx', 0x8981E6: 'edx',
}.items():
    INSNS[address] = (f'add {dest}, eax',
        't0 = eax * (rt_bench_selection_bytes() - 1u); t1 = eax; '
        f't2 = t0 + t1; SETF(K_ADD | SZ4, t0, t1, t2, 0); {dest} = t2;')

# The sixteen undo records (row: +0x30 club, +0x34 team, +0x38 valid, +0x3c IDs)
# follow the original object in the expanded layout. Each site below adds one of
# these displacements to store + row*stride, or starts a 16-row walk at +0x38.
# Read in 0x893dc0 (constructor clear), 0x896a90, 0x896c60, 0x896e90, 0x896fe0,
# 0x897250 and 0x8973e0.
for address, offset in {
    0x893EDA: 0x38,                                     # lea eax, [ebx + 0x38]: constructor clear
    0x896BA6: 0x38, 0x896E43: 0x38, 0x896F32: 0x38,     # lea eax, [esi + 0x38]: invalidate a team
    0x8971FE: 0x38, 0x8974B1: 0x38,
    0x8970CF: 0x38, 0x8970E3: 0x30, 0x8970E9: 0x34,     # 0x896fe0 back-up
    0x8970EC: 0x38, 0x8970F7: 0x3c,
    0x897193: 0x38, 0x89719E: 0x30, 0x8971A3: 0x34,     # 0x896fe0 restore
    0x8971AB: 0x3c, 0x8971CE: 0x38, 0x8971DB: 0x38,
    0x89728F: 0x38, 0x897297: 0x30, 0x8972A2: 0x34,     # 0x897250 has-undo
}.items():
    PATCHES[address] = (offset, f'rt_bench_selection_undo_field(0x{offset:x}u)')
PATCHES[0x893EE4] = (0x5c, 'rt_bench_selection_undo_bytes()')  # add eax, 0x5c: constructor clear
# The two allocations of the store object (new game 0x828986, load 0x82b8f7): `push 0x609` before
# operator new 0x944cf1. An expanded store goes to the zone (win/bench_selection.c), so the heap of the
# game keeps its addresses.
for address in (0x828986, 0x82B8F7):
    PATCHES[address] = (0x609, 'rt_bench_selection_state_alloc()')

# 0x896290 (thiscall (fixture), one caller 0x6ba9a0, the end of a match): for the home and the away club
# it reads the formation index of the club's record, [table + club id * 0x91] (0x89640b..0x89641b), and adds
# the result to that formation's statistics ([store] + index * 0x28). Read in full; this is its only use
# of the table.
INSNS[0x896413] = ('add edx, eax',
    't0 = eax * (rt_bench_selection_bytes() - 1u); t1 = eax; '
    't2 = t0 + t1; SETF(K_ADD | SZ4, t0, t1, t2, 0); edx = t2;')

# MATCH_MAN (0xd0 bytes at engine +0x9032 and +0x9102, which do not grow) holds one record at +0x3f,
# exactly 0x91 bytes. Read 0x6db500..0x6dbb0d (MATCH_MAN::init), 0x6dbb10..0x6dbb72 (the write-back) and
# every MATCH_MAN method 0x6dbb80..0x6e1cdb: only these two lea instructions touch +0x3f..+0xcf of the
# object, and no engine instruction uses a displacement in +0x9071..+0x9101 or +0x9141..+0x91d1. With
# the selection layout on, the copy goes to a runtime buffer and MATCH_MAN keeps the original view; IDs
# 20..25 wait in a side table keyed by the MATCH_MAN address (bench_layout.h).
INSNS[0x6DBAF0] = ('lea eax, [ebp + 0x3f]', 'eax = rt_bench_match_record_in(ebp);')
# 0x6dbafc call 0x8983f0 (club [ebp+0x2f], dest, team [ebp+0x19]), result 1 copied or 0. The call
# as translate.py writes it, then the split; eax is free here (0x6dbb03 mov al, bl).
INSNS[0x6DBAFC] = ('call 0x8983f0',
    'esp -= 4; W32(esp, 0x6dbb01u); SYNC(); f_008983f0(); LOAD(); RT_AFTER_CALL(); '
    'rt_bench_match_record_split(ebp, eax);')
# 0x6dbb60, before 0x8984d0 at 0x6dbb6c: out may call 0x8983f0, so the registers go to cpu first.
INSNS[0x6DBB60] = ('lea eax, [esi + 0x3f]', 'SYNC(); eax = rt_bench_match_record_out(esi);')
