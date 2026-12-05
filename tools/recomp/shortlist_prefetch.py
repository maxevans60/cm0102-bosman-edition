"""Prefetch in the candidate loop of fill_shortlist_slot 0x83f3a0 (issue 76; src/recomp_rt/win/hot_dates.c,
docs/research/2026-12-05-native-shortlist.md). At the head of the loop (0x83fa25, edx = the rows of 12 bytes,
ecx = the row) rt_shortlist_prefetch asks the processor to load the staff record, its contract link and the contract
of rows further on; at 0x842d97 rt_club_loop_prefetch does the same for the clubs of add_player_to_club_shortlists
0x842c00. A prefetch reads nothing into the game and writes nothing, so the game stays the same."""

INSNS = {
    # add_player_to_club_shortlists 0x842c00: the loop over the clubs (ebp = the next club id of [0xae2d1c]).
    0x842D97: ("mov eax, dword ptr [ebp]", "rt_club_loop_prefetch(ebp, esp); eax = R32(ebp);"),
    0x83FA25: ("lea eax, [ecx + ecx*2]", "rt_shortlist_prefetch(edx, ecx, esp); eax = (uint32_t)(ecx + ecx * 2u);"),
}
