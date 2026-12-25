/* The native set (native.h): NFN(address, stack arguments, 1 when the callee pops them, U32 or F64 result, wrapped).
 * The conventions come from the function map and are checked against the code by the native writer of each one. */
/* The fifth column. 0: native_stubs.c wraps the function. 1: another runtime file wraps it (RT_WRAP) and calls
 * NATIVE_OR where it called o_; native code calls it through that wrapper. 2: the same, but n_ also does what the
 * wrapper adds, so native code calls n_ directly.
 * No include guard: native.h and native_stubs.c include it with their own NFN. */
/* shortlist_manager.cpp */
NFN(0083a730, 1, 1, U32, 1)   /* Shortlist_Manager::update_club_shortlist, thiscall (club) */
NFN(00844660, 2, 1, U32, 0)   /* shortlist_manager_release_club_slot_targets, stdcall (club, entry) */
NFN(0083cb40, 4, 1, U32, 0)   /* Shortlist_Manager::assess_club_squad, thiscall (entry, club, daily, reset) */
NFN(0083b6e0, 1, 1, U32, 1)   /* Shortlist_Manager::allocate_transfer_budget, thiscall (club) */
NFN(0083f3a0, 3, 1, U32, 0)   /* Shortlist_Manager::fill_shortlist_slot, thiscall (slot, club, excluded) */
NFN(00840d80, 6, 1, U32, 1)   /* Shortlist_Manager::value_player_for_club, thiscall (club, player, slot, out, min, flag) */
NFN(00844780, 5, 1, F64, 0)   /* staff_interest_in_job_at_club, stdcall (staff, club, check, job, out_reasons) */
NFN(0084a020, 1, 1, U32, 1)   /* Shortlist_Manager::make_club_bids, thiscall (club) */
NFN(00842c00, 2, 1, U32, 1)   /* Shortlist_Manager::add_player_to_club_shortlists, thiscall (player, force) */
NFN(00842e10, 3, 1, U32, 1)   /* Shortlist_Manager::try_add_player_to_club_shortlist, thiscall (player, club, mask) */
NFN(00843e10, 4, 1, U32, 0)   /* Shortlist_Manager::update_staff_status, thiscall (staff, club, event, kind) */
NFN(00846920, 6, 1, F64, 0)   /* Shortlist_Manager::staff_interest_in_joining_club, thiscall (6 words) */
NFN(0084b180, 3, 1, U32, 1)   /* shortlist_manager_passes_work_permit_check, stdcall */
NFN(0084b6f0, 4, 1, U32, 0)   /* shortlist_manager_is_compensation_deal, stdcall */
NFN(0084af00, 8, 1, U32, 0)   /* shortlist_manager_predict_selling_club_response, stdcall (two int64) */
NFN(008423f0, 2, 1, U32, 0)   /* Shortlist_Manager::add_shortlist_entry, thiscall (player, club) */
NFN(00843800, 4, 1, U32, 0)   /* Shortlist_Manager::club_wants_player, thiscall */
NFN(00844540, 2, 1, U32, 1)   /* Shortlist_Manager::count_slots_with_bids, thiscall (club, position) */
NFN(00849ce0, 4, 1, U32, 0)   /* Shortlist_Manager::find_club_shortlist_entry, thiscall */
NFN(0083bd00, 1, 1, U32, 1)   /* shortlist_position_mask_to_index, stdcall */
NFN(0084b230, 3, 1, U32, 1)   /* shortlist_manager_max_fee_for_squad_status, stdcall */
/* manager_manager.cpp */
NFN(0069d1b0, 4, 1, U32, 1)   /* score_staff_for_job, stdcall (staff, club, viewer, job) */
NFN(0069fc60, 1, 1, U32, 1)   /* MANAGER_MANAGER::is_vacancy_candidate, thiscall (staff) */
/* match_man.cpp */
NFN(006e6340, 6, 0, U32, 0)   /* match_man_score_player_for_selection, cdecl */
NFN(006e86d0, 5, 0, U32, 0)   /* match_man_judge_player_ability, cdecl */
NFN(006e2000, 15, 0, U32, 1)  /* match_man_assign_players_to_positions, cdecl (15 words); call_up_news.c wraps it */
NFN(006e2f20, 15, 0, U32, 2)  /* match_man_score_player_for_role, cdecl (15 words); teamsel.c wraps it (test turbo only) */
/* transfer_manager.cpp */
NFN(008cca10, 2, 1, U32, 0)   /* TRANSFER_MANAGER::get_future_transfer, thiscall (player, out) */
NFN(008c7560, 3, 1, U32, 1)   /* TRANSFER_MANAGER::player_needs_work_permit, thiscall */
NFN(008c5cf0, 3, 1, U32, 0)   /* TRANSFER_MANAGER::get_offers_for_player, thiscall */
NFN(008c5e40, 2, 1, U32, 0)   /* TRANSFER_MANAGER::get_exchange_offers_for_player, thiscall */
/* Database.cpp */
NFN(005408c0, 2, 0, U32, 2)   /* database_get_reputation_scope, cdecl */
NFN(005407e0, 3, 0, U32, 0)   /* database_get_staff_reputation_for_viewer, cdecl */
NFN(0053d980, 3, 0, U32, 1)   /* database_is_staff_foreign, cdecl */
NFN(0053d740, 2, 0, U32, 0)   /* database_is_staff_eu_national, cdecl */
NFN(00544590, 2, 0, U32, 0)   /* staff_is_loan_listed, cdecl */
NFN(00544410, 2, 0, U32, 0)   /* non_player_attribute_rating, cdecl */
NFN(00544520, 2, 0, U32, 0)   /* staff_is_transfer_listed_or_requested, cdecl */
NFN(0053ca90, 1, 0, U32, 0)   /* database_get_club_manager, cdecl */
NFN(0053b900, 1, 0, U32, 0)   /* database_is_national_team, cdecl */
NFN(005409b0, 1, 0, U32, 0)   /* club_is_national_team, cdecl */
/* contract_manager.cpp */
NFN(004cf5a0, 1, 1, U32, 0)   /* CONTRACT_MANAGER::get_contract, thiscall (staff) */
NFN(004cf5f0, 2, 1, U32, 0)   /* CONTRACT_MANAGER::get_contract_for_club, thiscall (staff, club) */
/* human_manager.cpp */
NFN(00600a50, 5, 0, U32, 2)   /* human_manager_is_human_club, cdecl */
NFN(00600e90, 1, 0, U32, 0)   /* human_manager_get_stand_in_manager, cdecl */
NFN(005fd210, 1, 1, U32, 1)   /* HUMAN_MANAGER::is_on_holiday, thiscall */
NFN(005fea50, 2, 1, U32, 0)   /* HUMAN_MANAGER::get_holiday_option, thiscall */
/* fin_prm.cpp */
NFN(005a0590, 1, 1, U32, 0)   /* FinanceTable::get_club_finance, thiscall */
NFN(005986b0, 0, 1, U32, 1)   /* Finance::get_wealth_band, thiscall */
/* injury.cpp, player_stats.cpp, scout_manager.cpp */
NFN(0062c3d0, 1, 1, U32, 0)   /* Injury::get_fatigue, thiscall (staff index) */
NFN(0062ed70, 1, 1, U32, 0)   /* Injury::get_player_injury, thiscall */
NFN(007c6830, 4, 1, U32, 0)   /* PlayerStats::get_language_fluency, thiscall */
NFN(007c1e30, 4, 1, F64, 0)   /* PlayerStats::get_stat, thiscall (player, category, field, default) */
NFN(007c2150, 3, 1, F64, 0)   /* player_stats_get_record_value, stdcall (record, field, default) */
NFN(007c3920, 2, 1, U32, 2)   /* PlayerStats::get_category_record, thiscall; season_nl_stats.c wraps it (0x445f96 only) */
NFN(007c1950, 1, 1, U32, 0)   /* PlayerStats 0x7c1950, thiscall (player) */
NFN(0062c590, 2, 1, U32, 1)   /* Injury::get_condition, thiscall (player, as_percent); columns.c wraps it */
NFN(008c7260, 1, 1, U32, 0)   /* TRANSFER_MANAGER::find_work_permit, thiscall (person) */
NFN(007f7490, 2, 1, U32, 0)   /* SCOUT_MANAGER::is_player_shortlisted, thiscall */
/* Date.cpp */
NFN(0054c8e0, 2, 1, U32, 0)   /* Date::sub_days, thiscall (out, days) */
NFN(0054c5b0, 2, 1, U32, 0)   /* Date::add_days, thiscall (out, days) */
NFN(00417c10, 2, 1, U32, 0)   /* Date::operator=, thiscall (result, src) */
/* utils.cpp */
NFN(0090cfc0, 1, 0, U32, 2)   /* utils_random, cdecl (range) */
/* match_eng.cpp (N2 A1, nmatch_eng.c) */
NFN(006bd760, 0, 1, U32, 0)   /* CM3_MATCH_ENGINE::build_action_order, thiscall (engine) */
NFN(006c3aa0, 0, 1, U32, 0)   /* CM3_MATCH_ENGINE::update_offside_lines, thiscall (engine) */
NFN(006c4130, 1, 1, U32, 0)   /* CM3_MATCH_ENGINE::get_offside_margin, thiscall (engine; player) */
/* match_pl.cpp (N2 A1, nmatch_pl.c) */
NFN(00717410, 0, 1, U32, 0)   /* MATCH_PLAYER::get_position, thiscall (player) */
/* match_eng.cpp and match_pl.cpp (N2 A2, native copies made at build time by tools/native/native_tr.py from the
 * list tools/native/nmatch_pass.txt) */
NFN(006c6a30, 8, 1, U32, 0)   /* CM3_MATCH_ENGINE::find_best_pass_receiver, thiscall (engine; 8 words) */
NFN(006bce80, 4, 1, U32, 0)   /* CM3_MATCH_ENGINE::choose_move_cell, thiscall (engine; player, col, row, flags) */
NFN(006f9f90, 6, 1, U32, 0)   /* MATCH_PLAYER::is_cell_in_view, thiscall (player; 6 words) */
NFN(006bc030, 1, 1, U32, 0)   /* CM3_MATCH_ENGINE::choose_marking_target, thiscall (engine; player) */
NFN(006c30e0, 4, 1, U32, 0)   /* CM3_MATCH_ENGINE::find_nearest_outfield_player, thiscall (engine; 4 words) */
NFN(006c3950, 4, 1, F64, 0)   /* CM3_MATCH_ENGINE::min_outfield_distance_to_cell, thiscall (engine; 4 words) */
NFN(006c3a00, 4, 1, U32, 0)   /* CM3_MATCH_ENGINE::count_players_near_cell, thiscall (engine; 4 words) */
NFN(006c3010, 3, 1, U32, 0)   /* CM3_MATCH_ENGINE::is_closest_teammate_to_cell, thiscall (engine; player, col, row) */
/* match_eng.cpp, match_pl.cpp and match_man.cpp: the rest of the hot match code, native copies by native_tr.py too */
NFN(006f09f0, 5, 1, U32, 0)   /* MATCH_PLAYER::move_to */
NFN(006fad40, 7, 1, U32, 0)   /* MATCH_PLAYER::pass */
NFN(006fa490, 2, 1, U32, 0)   /* MATCH_PLAYER::play_ball_into_area */
NFN(006fa250, 5, 1, U32, 0)   /* MATCH_PLAYER::play_pass_to */
NFN(00700bd0, 2, 1, U32, 0)   /* MATCH_PLAYER::get_shot_score */
NFN(006f4aa0, 0, 1, U32, 0)   /* MATCH_PLAYER::update_match_rating */
NFN(006f44a0, 0, 1, U32, 0)   /* MATCH_PLAYER::roll_current_ratings */
NFN(006f55c0, 0, 1, U32, 0)   /* MATCH_PLAYER::update_ratings_and_condition */
NFN(006eecb0, 1, 1, U32, 0)   /* MATCH_PLAYER::calc_ratings */
NFN(006ec010, 0, 1, U32, 0)   /* MATCH_PLAYER::calc_match_attributes */
NFN(006cfe10, 5, 1, U32, 0)   /* CM3_MATCH_ENGINE 0x6cfe10 */
NFN(006c87e0, 9, 1, U32, 0)   /* CM3_MATCH_ENGINE::get_opposition_challenge */
NFN(006c0c60, 1, 1, U32, 0)   /* CM3_MATCH_ENGINE 0x6c0c60 (the strength of a side in a quick match) */
NFN(006c06b0, 2, 1, U32, 0)   /* CM3_MATCH_ENGINE 0x6c06b0 */
NFN(006c07a0, 2, 1, U32, 0)   /* CM3_MATCH_ENGINE 0x6c07a0 */
NFN(006c0a70, 2, 1, U32, 0)   /* CM3_MATCH_ENGINE 0x6c0a70 */
NFN(006c2050, 2, 1, U32, 0)   /* CM3_MATCH_ENGINE 0x6c2050 */
NFN(006c23f0, 2, 1, U32, 0)   /* CM3_MATCH_ENGINE 0x6c23f0 */
NFN(006c2750, 1, 1, U32, 0)   /* CM3_MATCH_ENGINE 0x6c2750 */
NFN(006c2880, 1, 1, U32, 0)   /* CM3_MATCH_ENGINE 0x6c2880 */
NFN(006e1cf0, 0, 1, U32, 0)   /* match_man_get_captain_score */
/* match_pl.cpp, the player turn (N2 A3, nmatch_turn.c) */
NFN(007103e0, 0, 1, U32, 0)   /* MATCH_PLAYER::take_turn, thiscall (player) */
NFN(007109f0, 1, 1, U32, 0)   /* MATCH_PLAYER::decide_ball_action, thiscall (player; unused) */
NFN(00714d40, 0, 1, U32, 0)   /* MATCH_PLAYER::choose_defensive_off_ball_move, thiscall (player) */
NFN(00713fc0, 1, 1, U32, 0)   /* MATCH_PLAYER::choose_attacking_off_ball_move, thiscall (player; flag) */
