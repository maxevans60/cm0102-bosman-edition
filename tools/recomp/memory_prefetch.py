"""A prefetch site for the speed of normal play (issue 76, speed track H9; src/recomp_rt/win/hot_memory.c), found by
L1D miss samples per function (Instruments, CPU Counters, L1D Miss Sampling; docs/research/2026-12-05-memory-speed.md).
A prefetch reads nothing into the game and writes nothing, so the game stays the same. Track C's sites are in
shortlist_prefetch.py."""

INSNS = {
    # fill_shortlist_slot 0x83f3a0, the candidate loop (edx = the rows, ecx = the row): the flag byte that
    # get_future_transfer 0x8cca10 tests at 0x8cca4c for the candidate (called at 0x83fecb).
    0x83FA28: ("mov dword ptr [esp + 0x34], 0", "rt_future_flag_prefetch(edx, ecx, esp); W32(esp + 0x34u, 0u);"),
}
