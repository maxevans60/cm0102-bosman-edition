"""The History option of a competition with no stats object (fault F322, src/recomp_rt/win/comp_history.c).

A competition object keeps its Comp_Stats at +8. The constructors of most classes make one (they call Comp_Stats::Comp_Stats
0x49ee70). SpaLower::SpaLower 0x851020 (the Spanish Lower Division, made by SpaFirst when Spain plays
no Segunda B) and FraLower::FraLower 0x5bd600 make none, so +8 stays 0. The game knows that: League::update_for_date
tests +8 before its stats calls (0x684a92, 0x684ac1), the league save writes the stats only when they exist
(0x68931a), and the competition screen build 0x48fcd0 offers Team Stats, Player Stats, Goals and Assists only when
+8 is set (0x49008c, 0x49021b, 0x49037c, 0x49042f).

The History option (action 4) has no such test: 0x4901b7..0x490212 adds it for every competition but friendlies
(0x5c6710) and the record of [0x9cf6f8]. The input 0x4965d0 opens the history screen with it (0x496b0e,
comp_screens_open_history_screen 0x498780). Every tab of that screen reads the stats object: the default tab
through 0x4a54c0 ([+0x502]) and 0x4a5530 (+0x26), the record tabs through Comp_Stats::build_season_records_list
0x4ab0c0 (0x499c08, 0x49a118, 0x49a628, 0x49ab38, 0x49b048: ecx = [object + 8]). With +8 = 0 the original reads
address 0 and on; on Windows that is an access violation. In the port it read zeros, and the record tab called
FILE_LLIST::get_nodes 0x58f120 with list head 0 and tail 0 for "comp records history.tmp", which showed the box
"file_llist..CPP 554" (coverage monkey, 6 December 2026, Spanish Lower Division, record 98).

At 0x4901d3 the build now also skips the option when the object has no stats, as it does for the stats options.
"""

INSNS = {
    0x4901D3: ("je 0x490213", "if (cc_e(F) || !rt_comp_history_shown(ebp)) goto L_490213;"),
}
