"""Bench of 15: the assistant's "Pick best team" (bench_layout.h, docs/specs/2026-12-13-bench-15-spec.md).

The Assistant drop-down of the squad screen 0x456900 is runtime code (win/assistant.c): its three pick items
call picker_pick (win/picker.c), which picks 11 + the substitutes named by the club's next fixture (fixture
+0x4d low nibble) and stores them with the store methods 0x896fe0 (clear), 0x896a90 (one slot) and 0x897760
(captain). With the selection layout on those methods take 26 slots (bench_selections.py: the slot bound of
0x896a90 at 0x896aea, the clear of 0x896fe0 at 0x89712c). The original's own pick (0x6db500, 0x6dbc50,
0x6e2000) runs only in a match. So the count of named substitutes is the picker's, and no instruction of the
original needs to change for it.

This module adds only test hooks (win/bench_pick.c). With RECOMP_BENCH_PICK_LOG set: each time the squad
screen builds its selection strip it logs the club's record of the store as it is. The strip (read in
0x456900 at 0x459aa0..0x459c3b): [esp+0x58] the fixture or 0, [esp+0x13] the first grey cell (11 + named,
0x459aa8..0x459aaf, or 20 at 0x459ab5), [esp+0x14] the club (0x459aba), [esp+0x40] the team (pushed for the
getter 0x8968f0 at 0x459b17..0x459b24); esp is the same at 0x459aba and in the cell loop (every push in the
loop is popped at 0x459aec, 0x459b04 or by the callee). The record of team 0 is the club id [club], as
0x8982b0 returns it (0x8983e0) after its checks. With RECOMP_TEST_BENCH_UI_NAMED too, the fixtures of that club that the
fixture search copies name that count (below). Unset, both hooks do what the original does.
"""

PATCHES = {}
INSNS = {}

INSNS[0x459ABA] = ("mov esi, dword ptr [esp + 0x14]",
                   "esi = R32(esp + 0x14u); rt_bench_pick_log_store(esi, R32(esp + 0x40u), R8(esp + 0x13u));")

# The fixture search 0x5acbe0 (thiscall on [0xae2a58], 9 args, ret 0x24 at 0x5aced6), which the picker uses
# for the club's next fixture (win/picker.c next_fixture, today to today + 30 days, first team): each fixture of
# a day list that passes the filters (team byte +0x42 at 0x5acdaa, club id against home +0xc and away +0x10 at
# 0x5acdb4..0x5acdbb, team flags +0x40/+0x41, id +0 at 0x5acde1) is copied into the result list by 0x68d0d0
# (0x5acde9..0x5acdee: `push 0x4f; push eax; mov ecx, ebp; call 0x68d0d0`, which makes a 0x4f-byte copy through
# 0x68cfc0). So the picker reads a copy made at the search, not the fixture the squad screen shows. Under the
# test switches (win/bench_pick.c) the fixture in eax, before it is copied, names the switch's count when it is
# the logged club's; otherwise this is the original push.
INSNS[0x5ACDE9] = ("push 0x4f",
                   "rt_bench_pick_fixture(eax); "
                   "t0 = 0x4fu; esp -= 4; W32(esp, t0);")

assert not set(PATCHES) & set(INSNS)
