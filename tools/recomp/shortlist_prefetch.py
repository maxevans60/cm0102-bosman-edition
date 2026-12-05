"""Prefetch in the candidate loop of fill_shortlist_slot 0x83f3a0 (issue 76; src/recomp_rt/win/hot_dates.c,
docs/research/2026-12-05-native-shortlist.md). At the head of the loop (0x83fa25, edx = the rows of 12 bytes,
ecx = the row) rt_shortlist_prefetch asks the processor to load the staff record, its contract link and the contract
of rows further on. A prefetch reads nothing into the game and writes nothing, so the game stays the same."""

INSNS = {
    0x83FA25: ("lea eax, [ecx + ecx*2]", "rt_shortlist_prefetch(edx, ecx, esp); eax = (uint32_t)(ecx + ecx * 2u);"),
}
