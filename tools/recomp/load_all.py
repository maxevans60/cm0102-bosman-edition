"""Load every player (0.8.0 slice 9, GitHub issue 128): instruction rows (address: (the instruction in the original,
C code)) of the rule option load_all_players. The runtime is src/recomp_rt/win/load_all.c, the evidence
docs/research/2026-12-02-load-all-players-0.8.0.md. With the option off each row does what the original does.
"""

INSNS = {
    # database_trim_staff_tables 0x524d70, the keep loop over the staff table. The blank reserve rows have gone out
    # before (+0x5f is 6, 0x525331). The marks [eax + id * 4] are the best staff of each nation (0x525028..0x525320), and a
    # marked row stays (0x525359) before any other test and any random draw. With the option each row counts as marked.
    0x525353: ("cmp dword ptr [eax + edx*4], 0",
               "t0 = R32(eax + edx * 4u) | rt_load_all_players(); t1 = 0u; t2 = t0; "
               "SETF(K_SUB | SZ4, t0, t1, t2, 0);"),
    # The load 0x528540: spare rows at the end of the player block (the size in bytes at [esp + 0x30])
    # and of the preferences block (the push of its malloc, at two sites: the index row 22, and the old form
    # of staff.dat, which only files hold). The trim then shrinks both blocks in place (0x52602b, and the boxes
    # Database.cpp 399 and 401). The flag [esp + 0x23] is set when a save loads.
    0x529C19: ("mov dword ptr [esp + 0x30], eax", "W32(esp + 0x30u, eax + rt_load_all_rows(R8(esp + 0x23u)) * 0x46u);"),
    0x529BAC: ("push edx", "t0 = edx + rt_load_all_rows(R8(esp + 0x23u)) * 0x34u; esp -= 4; W32(esp, t0);"),
    0x52CBB0: ("push eax", "t0 = eax + rt_load_all_rows(0u) * 0x34u; esp -= 4; W32(esp, t0);"),
    # The copy loop of the trim (0x525eb7..0x525f76) moves the player, non-player and preferences rows forward in place,
    # in staff order. Staff rows that point back out of that order then lose their row. esi is the source row: with the
    # option it comes from a copy of the table, made before its first move.
    0x525EED: ("mov ecx, 0x11", "ecx = 0x11u; esi = rt_load_all_source(0u, esi);"),
    0x525F1E: ("mov ecx, 0x11", "ecx = 0x11u; esi = rt_load_all_source(1u, esi);"),
    0x525F45: ("mov ecx, 0xd", "ecx = 0xdu; esi = rt_load_all_source(2u, esi);"),
    0x525F7C: ("mov dword ptr [esp + 0x50], ebx", "W32(esp + 0x50u, ebx); rt_load_all_copied();"),
}
