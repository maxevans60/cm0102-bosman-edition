"""Bench of 15: the screens that draw and pick the bench (bench_layout.h, docs/specs/2026-12-13-bench-15-spec.md).

With every layout off each expression below is the original constant, so the screens are the original ones.
Every function named here was read in the original (cm0102.exe 3.9.68) at the addresses given.

Tactics screen builder 0x899ea0. The list of the team is two display areas (Display::add_area 0x55fba0) over
the same rectangle: 9 columns (0x89c894, 0x89c93c) and 2 columns (0x89c8d3, 0x89c97b), each with one row per
match player, plus a heading row when the view has a heading text ([esp+0x9c] not empty, 0x89c850: rect
110,145..440,545 and 21 rows, the heading drawn in row 0 at 0x89c903 and the players from row 1, ebp = 1 at
0x89c908) or without it (rect 110,153..440,537 and 20 rows, ebp = 0 at 0x89c984). The row loop 0x89c98b..
0x89e3fd draws rows 0..19 (`cmp al, 0x14` at 0x89e3f7) through get_staff_for_row 0x8ab480; the row assert
0x89cd93 (`cmp al, 0x13`, error line 0x1b8e) and the three captain searches 0x89cbd4, 0x89cc0d, 0x89cc7d (rows
through 0x8ab480 until the captain [screen+0x4a20]) count to 20 too. Bench rows from 11 + named on (screen
+0xddf low nibble: fixture +0x4d of the fixture copy at +0xd92) are greyed at 0x89cda5 when [screen+0xde1] is
set (0x89cd9b).

The screen now draws max(20, 11 + named) rows, at most the rows a query may address (rt_bench_tactics_rows)
and the slots of the selection store (rt_bench_selection_slots: 0x8ab480 reads the store through 0x8968f0).
A fixture with 9 or fewer named looks as it did. The areas get the same rectangle, and Area::init 0x402ac0
keeps 30 row weights (+0xbad, 7 dwords and a word at 0x402ad8..0x402ae2), so 27 rows fit. With 15 named the
26 rows (27 with the heading) are 14.8 pixels each in classic mode (384 / 26 and 400 / 27 come out the same, so
the heading stays) and 19.8 in widescreen (the runtime scales the area, win/display.c); the name font fits a
row of 14.8 (tests/smoke/bench_ui_run.py dumps both).

The screen is [esp+0x1c] in the builder (0x89c98f; [esp+0x2c] while the four arguments pushed before each
add_area are on the stack) and edi in the loop body (0x89c98f, used at 0x89cbc4 and 0x89cd9b).

Club squad screen 0x456900 (the squad tab, where the human names the eleven and the bench): the selection strip
is one display area of one row and 20 columns (add_area at 0x459a77, `push 0x14` at 0x459a60: 110..780 wide),
one cell per slot of the store (loop 0x459ac2..0x459c3b, `cmp bl, 0x14` at 0x459c38; labels "SB%d" with slot - 10
at 0x459af1). Cells from 11 + named on are drawn grey; without a fixture all 20 are normal (`mov byte ptr [esp +
0x13], 0x14` at 0x459ab5). The strip now has a cell for every slot of the store, rt_bench_selection_slots(), so
no slot that holds a player is hidden; the cells past 11 + named stay grey as in the original. Its input
0x4671f0 adds a player to the first free slot (loop 0x4685e2..0x468609, `cmp bl, 0x14` at 0x468606, then
0x896c60 and 0x896a90): the same count.

Pre-match check 0x7260f0 (the Proceed screen before a match): the loop 0x7261a1..0x7263e7 (`cmp al, 0x14` at
0x7263e1) reads each slot of the human's selection through 0x8968f0 (0x7261b2), counts the eleven and the
named bench, and only for a slot below 11 + named ([fixture+0x4d], 0x7261e6..0x7261f1) appends the player to
seven lists of 20 pointers on the stack: [esp+0x318] count [esp+0x17] (0x72621a), [esp+0x228] count [esp+0x18]
(0x726270), [esp+0x2c8] count [esp+0x16] (0x7262a3), [esp+0x3b8] count [esp+0x14] (0x7262cf), [esp+0x278] count
[esp+0x13] (0x726322, 0x726364), [esp+0x110] count bl, kept at [esp+0x19] (0x726374, 0x726380, 0x72638c, inc
at 0x726393) and [esp+0x368] count [esp+0x15] (0x7263d0). With 20 slots a list gets at most 20 players; with 26
it could get 26, so each append stops at 20 (the player is still counted and checked, only the 21st name of one
message is left out). With 20 slots nothing changes: the count is below 20 at every append.

NationalTeams::select_squad 0x76c120 takes every slot that does not hold one of the squad out of the store
(loop 0x76d3e3..0x76d40c, `cmp esi, 0x14` at 0x76d409, 0x896e90 at 0x76d403): all slots.

Readers of the store by slot outside 0x896000..0x899000 that need nothing: 0x474e00 (loop to 11 + named,
0x474ed2..0x474eea), 0x47a9e0 (11 + named, 0x47bd94..0x47bda8), 0x8cf880 (11 + named, 0x8cf8cf), 0x727e20 (the
eleven, 0x727edf), 0x4682fb/0x468335/0x46834b (the slot of a cell), 0x5feb60 (16 slots into a network table of
16 at +0x9b28, 0x5fecc3: the network game sends the eleven and five substitutes) and 0x7615d0 (16, 0x762674, from
that table). The match screens 0x722ed0, 0x723350, 0x7217a0, 0x721cd0 and the squad screen's loop 0x45b036
read the match record, which keeps 20 rows. MATCH_MAN 0x6db500 and the computer's picks are engine code
(bench_engine.py, bench_selections.py).

Test switch RECOMP_TEST_BENCH_UI_NAMED=n (win/bench_ui.c, 10 to the cap of RECOMP_TEST_BENCH_LAYOUT, selection layout on):
the squad screen names n substitutes in the fixture it reads (0x459aa8), the tactics constructor in its fixture
copy (0x8a799a; the two screens find the next fixture in different ways), and the builder logs the rows of each
list (0x89cd9b). With the switch unset these three sites do what the original does.
"""

PATCHES = {}
INSNS = {}


def tactics_rows(screen):
    """Rows of the tactics list of the screen whose address the C expression screen gives."""
    named = f"(11u + (R8({screen} + 0xddfu) & 15u))"
    limit = (f"(rt_bench_tactics_rows(R32({screen} + 0x10u)) < rt_bench_selection_slots() ? "
             f"rt_bench_tactics_rows(R32({screen} + 0x10u)) : rt_bench_selection_slots())")
    return (f"(rt_bench_screen_on && R32({screen} + 0xde1u) && {named} > 20u ? "
            f"({named} < {limit} ? {named} : {limit}) : 20u)")


# Tactics screen builder 0x899ea0.
BUILDER = "R32(esp + 0x2cu)"     # four add_area arguments are on the stack at each push
PATCHES.update({
    0x89C86B: (0x15, f"({tactics_rows(BUILDER)} + 1u)"),    # rows + heading, 9 columns
    0x89C8B1: (0x15, f"({tactics_rows(BUILDER)} + 1u)"),    # rows + heading, 2 columns
    0x89C91A: (0x14, tactics_rows(BUILDER)),                # rows, 9 columns
    0x89C952: (0x14, tactics_rows(BUILDER)),                # rows, 2 columns
    0x89CBD4: (0x14, tactics_rows("edi")),                  # captain search
    0x89CC0D: (0x14, tactics_rows("edi")),                  # captain search
    0x89CC7D: (0x14, tactics_rows("edi")),                  # captain search
    0x89CD93: (0x13, f"({tactics_rows('edi')} - 1u)"),      # row assert
    0x89E3F7: (0x14, tactics_rows("R32(esp + 0x1cu)")),     # row loop
})
# The fixture test of the greying (0x89cd9b, edi the screen): the log of the test switch (win/bench_ui.c).
INSNS[0x89CD9B] = ("mov ecx, dword ptr [edi + 0xde1]",
                   f"ecx = R32(edi + 0xde1u); rt_bench_ui_log_rows(edi, {tactics_rows('edi')});")

# Under the test switch the tactics constructor 0x8a7440 names its count in the screen's copy of the next fixture
# (+0xd92, copied at 0x8a7988..0x8a7999 from the fixture the search 0x5acbe0 finds, then +0xde1 = 1).
INSNS[0x8A799A] = ("mov dword ptr [ebp + 0xde1], 1",
                   "W32(ebp + 0xde1u, 1u); rt_bench_ui_fixture_named(ebp + 0xd92u);")

# Club squad screen 0x456900 and its input 0x4671f0.
for address in (0x459A60, 0x459AB5, 0x459C38, 0x468606):
    PATCHES[address] = (0x14, "rt_bench_selection_slots()")
INSNS[0x459AA8] = ("mov al, byte ptr [eax + 0x4d]",
                   "eax = (eax & 0xffffff00u) | (rt_bench_ui_fixture_named(eax) & 0xffu);")

# The label of a bench cell after the sprintf of "SB%d" (0x459af1..0x459b04, edi the slot): with 26 cells a cell
# of the classic strip is 25.8 pixels wide and the text drawing leaves out "SB10".."SB15" (wider than the cell),
# so the classic strip of 26 names its bench cells "S1".."S15" (win/bench_ui.c). Widescreen cells are 41 wide.
INSNS[0x459B04] = ("add esp, 0xc",
                   "t0 = esp; t1 = 0xcu; t2 = t0 + t1; SETF(K_ADD | SZ4, t0, t1, t2, 0); esp = t2; "
                   "if (rt_bench_selection_slots() > 20u && rt_screen_w < 1024u) "
                   "rt_bench_ui_strip_label(edi);")

# Pre-match check 0x7260f0.
PATCHES[0x7263E1] = (0x14, "rt_bench_selection_slots()")
for address, (index, base) in {
    0x72621A: ("edx", 0x318), 0x726270: ("ecx", 0x228), 0x7262A3: ("edx", 0x2c8), 0x7262CF: ("ecx", 0x3b8),
    0x726322: ("edx", 0x278), 0x726364: ("ecx", 0x278), 0x726374: ("edx", 0x110), 0x726380: ("eax", 0x110),
    0x72638C: ("ecx", 0x110), 0x7263D0: ("ecx", 0x368),
}.items():
    INSNS[address] = (f"mov dword ptr [esp + {index}*4 + {base:#x}], esi",
                      f"if ((int32_t){index} < 20) W32(esp + {index} * 4u + {base:#x}u, esi);")
for address, reg in {
    0x726218: "al", 0x72626E: "al", 0x72629D: "cl", 0x7262CD: "al", 0x726320: "al", 0x726362: "al",
    0x726393: "bl", 0x7263CE: "al",
}.items():
    full = "e" + reg[0] + "x"
    INSNS[address] = (f"inc {reg}",
                      f"t3 = f_cf(F); t0 = ({full} & 0xffu); t2 = t0 < 20u ? ((t0 + 1u) & 0xffu) : t0; "
                      f"SETF(K_INC | SZ1, t0, 1u, t2, t3); {full} = ({full} & 0xffffff00u) | t2;")

# NationalTeams::select_squad 0x76c120.
PATCHES[0x76D409] = (0x14, "rt_bench_selection_slots()")

assert not set(PATCHES) & set(INSNS)
