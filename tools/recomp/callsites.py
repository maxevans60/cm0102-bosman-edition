"""Calls of the original whose return address the runtime tests, so that a wrap acts on one call site only.

Each entry names a call instruction and the function it calls. The translation checks that the
instruction at the address is that call, and the build stops if it is not. table.c gets a constant
`rt_site_<name>` with the return address (the address of the call plus 5), for the runtime to compare
with the return address on the stack. The evidence for each address is in
docs/research/2026-10-14-columns-and-colours-inventory.md and
docs/research/2026-10-15-squad-dropdown-inventory.md, docs/research/2026-10-15-commentary-speed-inventory.md,
and for setup_menu in
docs/research/2026-10-13-screen-stack-inventory.md section 6a.
"""

# name: (address of the call, called function)
CALL_SITES = {
    # The tactic block of each rating round of choose_computer_tactic 0x6e0230 (0.8.9, sweeper_choice.c).
    "tactic_rate_block": (0x6E06BF, 0x896570),
    # The common name of a new player (0.8.0 slice 28, regen_rules.c): 0x53a5b0 in 0x7abac0.
    "retire_new": (0x7A58B5, 0x7A8510),           # find_new_retirements 0x7a5790
    "retire_first": (0x7A5998, 0x7A8510),         # the new game's list 0x7a58f0
    "regen_common_name": (0x7ABD91, 0x53A5B0),
    # Attribute colours (#19): the label create 0x804100 of an attribute number.
    "profile_value": (0x87AC15, 0x804100),       # player profile, every value cell (0x87a510)
    "squad_attribute": (0x45C7CA, 0x804100),     # squad list, View Attributes (0x456900)
    # Attribute groups (#43): the attribute area and the name label of each cell of the player profile
    # 0x87a510 (docs/research/2026-10-15-attribute-groups.md).
    "profile_area": (0x87A705, 0x55FBA0),
    "profile_name": (0x87AA09, 0x804100),
    # Test saves (testrun.c): the write of 0x1cc stack bytes that the save 0x52dad0 never sets, into
    # index.dat (docs/research/2026-10-15-attribute-groups.md).
    "index_pad": (0x53142B, 0x932E10),
    # Match columns (#23): the player list area of the tactics screen 0x899ea0, 9 columns.
    "tactics_area_heading": (0x89C894, 0x55FBA0),  # with a heading row
    "tactics_area": (0x89C93C, 0x55FBA0),          # without a heading row
    # Match columns (#23): the status text of a row in the Condition and Match Rating views.
    "tactics_status": (0x89E01A, 0x8AADB0),
    # Match columns (#23): the Player Ratings area of the match screen 0x722ed0, 16 columns.
    "ratings_area": (0x722FA3, 0x55FBA0),
    # Data set choice (#39): the menu builder call of the Setup Game build 0x81bab0, with 9 items.
    "setup_menu": (0x81BCC5, 0x5ED300),
    # Setup Game menu B (0.6.0, Max's play test): the sub-heading "Setup Game" of the build 0x81bab0. The
    # season strip takes its place (database.c).
    "setup_subheading": (0x81BB5F, 0x803F80),
    # Assistant drop-down (#12): the Clear Squad button of the squad list 0x456900.
    "squad_clear": (0x458AD0, 0x8040A0),
    # Team views (#22): the Filter button of the squad list 0x456900, made after Clear Squad.
    "squad_filter": (0x458B10, 0x8040A0),
    # Holiday until next match (#30): the Go on Holiday item create of the left bar build 0x75db00
    # (docs/research/2026-10-15-holiday-next-match-inventory.md, 4a).
    "holiday_item": (0x75F1D4, 0x55F990),
    # Holiday job filters (issue 299): the call of apply_for_job for a manager on holiday (holiday_next.c).
    "holiday_apply": (0x69C50B, 0x69CA00),
    # Faster commentary (#31): the Very Fast item create of the speed popup on the match screen 0x718e90,
    # and the speed getter call whose result the build copies into the match (esi) at 0x719c4e.
    "speed_very_fast": (0x719861, 0x55F990),
    "speed_copy": (0x719C49, 0x5FCFF0),
    # Quick result (0.8.0 slice 14): the Commentary Speed button create of the match screen build 0x718e90, and
    # the holiday tests of the match engine that decide who makes a side's changes
    # (docs/research/2026-12-02-quick-result-0.8.0.md).
    "speed_button": (0x719775, 0x55F990),
    "holiday_takers": (0x6BE5BE, 0x5FD210),      # choose_shootout_takers 0x6be520
    "holiday_subs_home": (0x6C57DC, 0x5FD210),   # handle_stoppage 0x6c54a0, the home side's substitutions
    "holiday_subs_away": (0x6C5985, 0x5FD210),   # handle_stoppage 0x6c54a0, the away side's
    "holiday_sent_off": (0x6CDB2B, 0x5FD210),    # send_off_player 0x6cda20
    "holiday_off_pitch": (0x6CDED7, 0x5FD210),   # remove_player_from_pitch 0x6cdd50
    "holiday_injured": (0x6D0DCF, 0x5FD210),     # process_injured_players 0x6d0b60
    "holiday_fouls": (0x6D15DD, 0x5FD210),       # process_queued_fouls 0x6d1210
    "holiday_score": (0x6E38CF, 0x5FD210),       # match_man_score_player_for_role 0x6e2f20
    # No CD box: the message box "CD Not Required" (title 0xa81384, text 0xa81354) at the end of a new game
    # 0x828110 and of a load 0x82a9c0. Both callers drop the return value (0x82a990, 0x82e405).
    "cd_box_new": (0x82A98B, 0x5E8290),
    "cd_box_load": (0x82E400, 0x5E8290),
    # No box Database..cpp 7784: the error box of database_load_language_names 0x5339a0 when the counts in
    # the header of CM3_TEMP\<lang>.lng differ from the database (checks 0x533e6a..0x533ec5, the only
    # jumps to 0x53585d). The caller drops the return value (0x5358bc).
    "lng_count_box": (0x5358B7, 0x5E8290),
    # Screen fixes (0.8.0 slice 18, docs/research/2026-12-02-screen-fixes-0.8.0.md): the league table of the
    # competition screen 0x491380 (the area of 11 columns, the "Ag" heading, and the "For" and "Ag" cells of a
    # row), and the area of the squad list 0x456900 in its Position(s) view.
    "table_area": (0x491C27, 0x55FBA0),
    "table_head_against": (0x491DFE, 0x804100),
    "table_for": (0x4922AB, 0x804100),
    "table_against": (0x4922E5, 0x804100),
    # League table colours (issue 230, table_places.c): the position cell of a row of the same table, a cell button
    # (+0x3c not 0) or a label.
    "table_position_button": (0x491FD5, 0x8040A0),
    "table_position_label": (0x49200B, 0x804100),
    "squad_area": (0x45AE41, 0x55FBA0),
    # Foreign player colour (#47): the name of each row, the cell button of the squad list 0x456900 and the
    # widget create of the tactics screen 0x899ea0 (docs/research/2026-10-16-foreign-and-tactics-positions.md).
    "squad_name": (0x45BA84, 0x8040A0),
    "tactics_name": (0x89E3EB, 0x55F990),
    # Saved teams (0.8.7, issue 67): the popup area of the Tactics menu button of the tactics screen 0x899ea0, made
    # only when the screen can change the team (+0xe40 = 0, 0x89a197). Its items follow (0x89a2a7).
    "tactics_menu": (0x89A244, 0x55FBA0),
    # Position colours (0.8.0 slice 20, issue 75): the label create of the positions text in the squad list
    # 0x456900, in the Position view (0x45c00e) and in the Positions column (0x45c3ed); position_views.c.
    "squad_pos_a": (0x45C00E, 0x804100),
    "squad_pos_b": (0x45C3ED, 0x804100),
    # Options box (#56): the Game Settings item create of the side bar drop-down "Game Options" in 0x75db00
    # (docs/research/2026-10-16-options-screen.md, 1a). The new item follows it.
    "options_item": (0x760602, 0x55F990),
    # Options box (#56): the input poll of the main loop 0x7fc7e0. Its result goes to the Game Settings hook
    # test at 0x7fcd25.
    "main_poll": (0x7FCC14, 0x55F620),
    # Work permits after Brexit (0.6.0 slice 17, season_kind_nation.c): the calls of player_needs_work_permit
    # 0x8c7560 where a signing is decided (docs/research/2026-10-17-season-rules-17.md, section 5): the two offer
    # checks of 0x8c7470 and the two of 0x8c7690, the completion 0x8c38b0 and its call of is_work_permit_granted
    # 0x8c7950.
    "permit_offer_a": (0x8C74A9, 0x8C7560),
    "permit_offer_b": (0x8C7539, 0x8C7560),
    "permit_check_a": (0x8C7704, 0x8C7560),
    "permit_check_b": (0x8C7872, 0x8C7560),
    "permit_complete": (0x8C3902, 0x8C7560),
    "permit_decide": (0x8C391B, 0x8C7950),
    # Screen extras (0.8.0 slice 30, docs/research/2026-12-02-screen-extras-0.8.0.md): an amount of the bid
    # popups of 0x8e9760; the two own club tests of the club info tab 0x460590; the sub-heading and the
    # International item of Job Information 0x6b0b10; the name of a row of the player search 0x808690; the commentary
    # step of the match screen input 0x71a240.
    "bid_amount": (0x8EC339, 0x55F990),
    "finances_keep": (0x46066F, 0x600C90),
    "finances_items": (0x4608EA, 0x600C90),
    "jobs_heading": (0x6B0C30, 0x803F80),
    "jobs_international": (0x6B0D70, 0x55F990),
    "search_name": (0x80D9A4, 0x8040A0),
    "match_line": (0x71A4FD, 0x6B55C0),
    # Manager options (0.8.0 slice 8, manager_options.c): the job scores of an application 0x69ca00 and of a vacancy
    # 0x69ba50, and the tests of club_can_be_managed 0x544820 for the two buttons of a club screen 0x482a40 and the
    # Job Information list 0x6b0b10 (docs/research/2026-12-02-manager-options-0.8.0.md).
    "job_apply": (0x69CCED, 0x69D1B0),
    "job_pick": (0x69BE55, 0x69D1B0),
    "job_rumour": (0x69BFC4, 0x69D1B0),
    "button_apply": (0x482CAC, 0x544820),
    "button_control": (0x482A6A, 0x544820),
    "job_list": (0x6B0FFF, 0x544820),
    "job_missing": (0x69D09B, 0x544820),          # fix_missing_jobs 0x69d060
}

SITES = {addr: (name, target) for name, (addr, target) in CALL_SITES.items()}
