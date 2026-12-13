"""Readers of the match record that walk into its extension rows (bench of 15; src/recomp_rt/win/bench_record.c).

The record keeps 20 rows a side (0x625-byte team blocks at +0x11f and +0x744, rows of 0x49 bytes from +0x190 and
+0x7b5). With more than 9 named substitutes the named substitutes past row 19 (with more than 9 substitutions,
those who came on beyond the 9th first, row +0x32 their minute; then the unused ones) have extension rows that
bench_record.c keeps for the record in memory. Each site below gives the original value while the record has no
extension rows, so a game with 9 or fewer named substitutes, or with the layouts off, runs the original's code.

Read in the original (clean 3.9.68 cm0102.exe):

- CONTRACT_MANAGER::update_after_match 0x4ca6d0 (thiscall fixture, record; ebp frame, record = [ebp+0xc], side =
  byte [esp+0xd]). The row loop 0x4ca8d5..0x4cad64 walks edi (the row), [esp+0x28] (row + 0x32) and [esp+0x40] (the
  header word at +0x35 + row*2; a zero word for rows 20.., end of file) for 20 rows (`cmp al, 0x14` at 0x4cad52),
  and removes each player it meets from a copy of the club's 50 squad slots (0x4cad09..0x4cad2b). The second loop
  0x4cae98..0x4cb074 treats each squad player left in that copy as left out of the squad:
  update_player_reputation_after_match 0x6d26b0, the omission count contract +0x3e (+1, 0x4cafdb), a move between
  first team and reserves (CONTRACT_MANAGER::toggle_squad_placement 0x4cbd20 at 8 or 14 omissions,
  0x4cafe7..0x4cb02b), morale -8 (0x4cb030..0x4cb051) and contract_manager_lower_match_morale 0x4cb250. A named
  substitute who did not come on and has a row goes through the playing-time path of the first loop instead (minutes
  0, 0x4ca9f2..0x4caa0d, 0x4cab2c..0x4cac64: +0x3e or +0x3f, morale -4 or raise/lower) and the result morale +-3
  (0x4cac6a..0x4cad06).
- Injury::apply_match_effects 0x62c080 (thiscall fixture, record = [esp+0x38]; side countdown [esp+0x24] 2, 1).
  Every row with staff (also an unused substitute: minutes 0, 0x62c108..0x62c111) goes to Injury::set_match_condition
  0x62bd10 with the row's condition word +0x36 (0x62c1c9..0x62c1d6). Row pointer edx = row + 0x30, `add edx, 0x49`
  0x62c2ad, `cmp cl, 0x14` 0x62c2b0.
- The cup final squads Staff_Records::add_cup_winners_record 0x86a800, add_cup_runners_up_record 0x86b0b0,
  add_cup_third_place_record 0x86b710 (from the competitions' result handlers, record = MATCH_DAY_ENTRY+0x5f
  through 0x6b60ad): every row with staff of the club's side gets the honour (0x58e340), unused substitutes too.
  Loops: edi = row 0 of the side, ebx = 20 counted down, `add edi, 0x49` (0x86acf4/0x86adc9, 0x86b519/0x86b5eb,
  0x86bb4c + 0x86bb6d/0x86bc45).
- The squad tab club_screen_draw_squad_tab 0x456900: the last match of the club in the global record 0xad9db8
  (read_match_record at 0x459c8c), side [esp+0x30] = 0 or 0x625 (0x45b013..0x45b02c); the row of the player
  (0x45b036..0x45b048, `add eax, 0x49` 0x45b042, `cmp dl, 0x14` 0x45b045) gives the starter's position or
  "SB%d" with row - 10 (0x45b07c, 0x98ea6c), else nothing.
- The Player Ratings view draw_player_ratings_panel 0x722ed0 (record [esp+0x14], fixture [esp+0x28], side loop
  [esp+0x10] 0..1, row ebp 0..19): an area of 20 rows (`push 0x14` 0x722f80), 7 widgets a row whose numbers the
  update refresh_player_ratings_rows 0x723350 counts from the screen param 0xd (set at side 0 row 0, 0x7230ad..
  0x7230c5) for 20 rows of each side (0x723854..0x723876). With extension rows the area has 20 + more rows and the
  side loop runs 4 passes (`cmp eax, 2` 0x72332d): passes 0 and 1 draw rows 0..19 of sides 0 and 1 as before,
  passes 2 and 3 draw rows 20.. of sides 0 and 1 after them, so the widget numbers of rows 0..19 stay those that
  0x723350 updates. The side is the pass & 1 where the loop reads it (0x722fb6, 0x7231fc, 0x723274); the param
  0xd is set only at pass 0 (0x7230ad tests the pass). Rows 20.. are drawn once (number, name; their cells start
  empty, as an unused substitute's row stays after 0x723350).

With more than 9 substitutions players who came on are in extension rows too (end of this file;
docs/research/2026-11-27-more-than-9-substitutions.md): PlayerStats::record_match 0x7c0d70,
TRANSFER_MANAGER::update_appearance_clauses_after_match 0x8c39f0 (omissions are counted from the squad list,
0x8c3d05..0x8c3e16, so a named substitute who did not play counts the same with or without a row) and
RulingBody::process_match 0x7e7ff0 walk them; the contract word of rows 20.. (0x4ca9b7) is a zero word.

The end of the file also adds the readers that skip a row of index 11 and above whose +0x32 (came on) is 0xff, so an
unused substitute in an extension row changes nothing there: fog_of_war_reveal_match_players 0x5afe00 (0x5afe95),
MANAGER_MANAGER::update_board_after_match 0x695240 (0x6954ac), Comp_Stats::accumulate_match_player_totals 0x4a25f0
(0x4a26c2), Club_Records::update_records_for_match 0x444930 (0x445e37), MONTH_RATINGS::record_match_ratings
0x767ee0 (0x767f07), NationalTeams::record_international_result 0x76b600 (0x76b6a5, 0x76b767, 0x76b864, 0x76ba2b),
nation_awards_build_team_of_the_week 0x769c70 (0x769f55), the report pass of PLAYER_SEARCH::scout_match 0x7b5be0
(0x7b5fa1) and player_search_record_scouted_club_match 0x7bd310 (0x7bd41a); and Fine::is_fine_justified 0x5a69b0
(three walks, one by reason), which walks only the extension rows of players who came on. Read and left at 20 rows:
YEAR_RATINGS::record_match_ratings 0x9315d0 takes rows 0..10 only (0x931625), get_player_match_rating_verdict
0x6ab670 finds the player in rows 0..10 only (0x6ab719, 0x6ab720).

It makes the readers of the event log (+0x57) read a row of 20 or more as the extension row
(match_events_format_player_name 0x6db2d0, draw_match_overview_panel 0x71c270, refresh_latest_scores_rows 0x724520;
the club fixtures printout 0x7d69f0 names through 0x6db2d0), and maps the engine slot that the commentary passes
(Match_Events::show_event_text 0x6d7b00, Match_Events::build_report_text 0x6d8d10) to the record row through the
slot map that bench_record.c keeps with each filled or stored record.

It adds two more row walks after a match: Comp_Stats::record_match_result
0x49f570 (skips unused substitutes, 0x4a0b5c) and match_day_post_player_reaction_news 0x6b79a0 (walks only the
extension rows of players who came on).
"""

PATCHES = {}
INSNS = {}


def _call(name, args, ret="uint32_t", params=None):
    """A call of a helper of bench_record.c (declared in bench_layout.h, which rt.h includes)."""
    return f"{name}({', '.join(args)})"


def _rows(record, side):
    return _call("rt_bench_record_rows", [record, side])


def _step(record, p):
    return _call("rt_bench_record_step", [record, p])


# CONTRACT_MANAGER::update_after_match 0x4ca6d0.
_REC = "R32(ebp + 0xcu)"
INSNS.update({
    0x4CAD4C: ("add esi, 0x49", f"esi = {_step(_REC, 'esi')};"),
    0x4CAD4F: ("add edi, 0x49", f"edi = {_step(_REC, 'edi')};"),
})
PATCHES[0x4CAD52] = (0x14, _rows(_REC, "(uint32_t)R8(esp + 0xdu)"))       # cmp al, 0x14

# Injury::apply_match_effects 0x62c080.
INSNS[0x62C2AD] = ("add edx, 0x49", f"edx = {_step('R32(esp + 0x38u)', 'edx')};")
PATCHES[0x62C2B0] = (0x14, _rows("R32(esp + 0x38u)", "(2u - R32(esp + 0x24u))"))   # cmp cl, 0x14

# The cup final squads 0x86a800, 0x86b0b0, 0x86b710.
_ROWS_AT = _call("rt_bench_record_rows_at", ["edi"])
PATCHES[0x86ACF4] = (0x14, _ROWS_AT)                                     # mov ebx, 0x14 (edi = row 0)
PATCHES[0x86B519] = (0x14, _ROWS_AT)
INSNS[0x86BB6D] = ("lea edi, [ecx + edx*4 + 0x190]",
                   f"edi = ecx + edx * 4u + 0x190u; ebx = {_ROWS_AT};")  # ebx = 20 at 0x86bb4c, unused until here
for _at in (0x86ADC9, 0x86B5EB, 0x86BC45):
    INSNS[_at] = ("add edi, 0x49", f"edi = {_step('0u', 'edi')};")

# The squad tab 0x456900: the last match in the global record 0xad9db8.
INSNS[0x45B042] = ("add eax, 0x49", f"eax = {_step('0xad9db8u', 'eax')};")
PATCHES[0x45B045] = (0x14, _rows("0xad9db8u", "(R32(esp + 0x30u) != 0u)"))   # cmp dl, 0x14

# The Player Ratings view 0x722ed0.
_RAT = "R32(esp + 0x14u)"
PATCHES[0x722F80] = (0x14, _call("rt_bench_ratings_rows", ["R32(esp + 0x24u)"]))   # push 0x14 (four pushes)
INSNS.update({
    0x722FB6: ("mov ecx, eax", "eax &= 1u; ecx = eax;"),
    0x722FB8: ("xor ebp, ebp", "ebp = R32(esp + 0x10u) >= 2u ? 20u : 0u;"),
    0x723000: ("lea edi, [edx + eax + 0x190]",
               "edi = ebp < 20u ? edx + eax + 0x190u : "
               f"{_call('rt_bench_record_row_at', ['eax', 'R32(esp + 0x10u)', 'ebp'])};"),
    0x723007: ("mov al, byte ptr [edx + eax + 0x1ac]", "eax = (eax & 0xffffff00u) | R8(edi + 0x1cu);"),
    0x7231FC: ("mov eax, dword ptr [esp + 0x10]", "eax = R32(esp + 0x10u) & 1u;"),
    0x723274: ("mov edx, dword ptr [esp + 0x10]", "edx = R32(esp + 0x10u) & 1u;"),
})
PATCHES[0x72331F] = (0x14, f"(R32(esp + 0x10u) >= 2u ? {_rows(_RAT, '(R32(esp + 0x10u) & 1u)')} : 20u)")  # cmp ebp
PATCHES[0x72332D] = (2, _call("rt_bench_ratings_passes", [_RAT]))         # cmp eax, 2

# ---- More views of the record (read in the original): each again gives the original value without extension rows.

_EMPTY = _call("rt_bench_record_row_at", ["0u", "0u", "0xffu"])     # the empty row (id -1, +0x1d = 0xfb)


def _off(record, side, row):
    return _call("rt_bench_record_row_off", [record, side, row])


# Player Ratings, update refresh_player_ratings_rows 0x723350 (record ebp, 0x7233a2/0x7233b3; side offset ecx =
# [esp+0x28] in 0x625 steps to 0xc4a at 0x72386c; row offset eax = [esp+0x1c] in 0x49 steps to 0x5b4 at 0x723857;
# the row is [edi + ebp + 0x190 + field] with edi = ecx + eax (0x7233dc), the snapshot row ebx = snapshot + edi +
# 0x190 (0x7233e5); widget numbers from param 0xd, 7 a row, in the order of the loops). With extension rows the side
# loop runs 4 passes as the draw does (passes 2 and 3: rows 20.. of sides 0 and 1, at least one row each, so the
# widget numbers follow the draw's), and their rows are compared with the empty row, so they are always written.
INSNS.update({
    0x7233B7: ("mov dword ptr [esp + 0x2c], ebp",
               "W32(esp + 0x2cu, ebp); "
               "if (R32(esp + 0x3cu) == 0x71b08au || R32(esp + 0x3cu) == 0x71c0f8u) "
               + _call("rt_bench_ratings_check_order", ["ebp", "ebx"], ret="void") + ";"),
    0x7233DC: ("lea edi, [ecx + eax]",
               f"edi = ecx < 0xc4au ? ecx + eax : {_off('ebp', '((ecx / 0x625u) & 1u)', '(20u + eax / 0x49u)')};"),
    0x7233E5: ("lea ebx, [edi + eax + 0x190]", f"ebx = ecx < 0xc4au ? edi + eax + 0x190u : {_EMPTY};"),
})
PATCHES[0x723857] = (0x5B4, "(ecx < 0xc4au ? 0x5b4u : 0x49u * "
                     + _call("rt_bench_ratings_extra", ["ebp", "((ecx / 0x625u) & 1u)"]) + ")")   # cmp eax, 0x5b4
PATCHES[0x72386C] = (0xC4A, "(0x625u * " + _call("rt_bench_ratings_passes", ["ebp"]) + ")")          # cmp ecx, 0xc4a

# Team Stats, draw_team_stats_panel 0x7217a0: two areas of 0x15 rows over the same rect (the heading row, then
# 20 rows: 0x72195b, 0x721c17); fill_team_stats_rows 0x721cd0 (side param 0x1b, record ebp 0x721d34/0x721d53,
# side offset [esp+0x40], row [esp+0x18] to 0x14 at 0x722d40, 0x16 columns each; row offset ebx = side offset +
# row*0x49 (0x721daa), the row [ebx + ebp + 0x190 + field], the snapshot row [ebx + snapshot + 0x190] (0x721dc4)
# only read; widgets built at row + 1, or updated in order from param 0x1a). Rows 20.. continue both orders.
INSNS[0x721912] = ("push ebp", _call("rt_bench_team_stats_note", ["eax", "R32(esp + 0x44u)"], ret="void")
                   + "; esp -= 4; W32(esp, ebp);")              # eax: param 0, or param 0x20 (0x721881..0x72189f)
PATCHES[0x72195B] = (0x15, _call("rt_bench_team_stats_rows", [], params="void"))   # push 0x15
PATCHES[0x721C17] = (0x15, _call("rt_bench_team_stats_rows", [], params="void"))   # push 0x15
INSNS.update({
    0x721D7D: ("mov dword ptr [esp + 0x18], ecx", "W32(esp + 0x18u, ecx); "
               "if (R32(esp + 0x12cu) == 0u) "
               + _call("rt_bench_team_stats_check_order", ["ebp"], ret="void") + ";"),
    0x721DAA: ("lea ebx, [eax + edx*8]",
               f"ebx = ecx < 20u ? eax + edx * 8u : {_off('ebp', '(R32(esp + 0x40u) != 0u)', 'ecx')};"),
    0x721DC4: ("lea eax, [ebx + ecx + 0x190]", f"eax = R32(esp + 0x18u) < 20u ? ebx + ecx + 0x190u : {_EMPTY};"),
})
PATCHES[0x722D40] = (0x14, _rows("ebp", "(R32(esp + 0x40u) != 0u)"))      # cmp eax, 0x14

# The tactics screen of a saved match ([screen+0x10] > -1): the record is at screen + 0x18 (read by 0x8a75f6), row
# r of side s at screen + s*0x625 + r*0x49 + 0x1a8 (0x18 + 0x190). The shirt label 0x8aa200 (0x8aa292, 0x8aa299),
# 0x8aa550 (0x8aa606, 0x8aa60d) and get_staff_for_row 0x8ab480 (0x8ab4ee, 0x8ab4f5) read rows 20.. as extension
# rows; the row bound of a saved match is 26 with the layouts on (rt_bench_tactics_rows, bench_layout.h).
_FROM = "rt_bench_record_row_from"
INSNS.update({
    0x8AA292: ("lea ecx, [esi + edx + 0x1a8]", f"ecx = {_call(_FROM, ['edx + 0x1a8u', 'esi / 0x49u'])};"),
    0x8AA299: ("mov dl, byte ptr [esi + edx + 0x1c5]", "edx = (edx & 0xffffff00u) | R8(ecx + 0x1du);"),
    0x8AA606: ("lea eax, [ecx + edx + 0x1a8]", f"eax = {_call(_FROM, ['edx + 0x1a8u', 'ecx / 0x49u'])};"),
    0x8AA60D: ("mov cl, byte ptr [ecx + edx + 0x1c5]", "ecx = (ecx & 0xffffff00u) | R8(eax + 0x1du);"),
    0x8AB4EE: ("mov al, byte ptr [ecx + esi + 0x1c5]",
               f"eax = (eax & 0xffffff00u) | R8({_call(_FROM, ['esi + 0x1a8u', 'ecx / 0x49u'])} + 0x1du);"),
    0x8AB4F5: ("lea esi, [ecx + esi + 0x1a8]", f"esi = {_call(_FROM, ['esi + 0x1a8u', 'ecx / 0x49u'])};"),
})

# PLAYER_SEARCH::scout_match 0x7b5be0, the first walk 0x7b5ecc..0x7b5f3a: is a player of the scout's list named in
# either side (row offset esi to 0x5b4, side bl, record [esp+0x324]; 0x7f8d70 for each row with staff). The second
# walk (from 0x7b5f8e) skips a substitute who did not come on (0x7b5fa1), so it needs no extension rows.
INSNS[0x7B5EED] = ("lea eax, [eax + ecx + 0x190]",
                   f"eax = {_call('rt_bench_record_row_at', ['ecx', '(uint32_t)(int8_t)ebx', 'esi / 0x49u'])};")
PATCHES[0x7B5F2D] = (0x5B4, "(0x49u * " + _rows("R32(esp + 0x324u)", "(uint32_t)(int8_t)ebx") + ")")  # cmp esi, 0x5b4

# 0x723350 tells starters from substitutes by the row offset [esp+0x1c] (0x723634: below 11 rows, 0x723756: up to
# 10 rows). In passes 2 and 3 the offset counts from row 20, so there it reads as a substitute's.
PATCHES[0x723634] = (0x323, "(R32(esp + 0x28u) >= 0xc4au ? 0u : 0x323u)")            # cmp [esp + 0x1c], 0x323
PATCHES[0x723756] = (0x2DA, "(R32(esp + 0x28u) >= 0xc4au ? 0xffffffffu : 0x2dau)")    # cmp [esp + 0x1c], 0x2da

# ---- With more than 9 substitutions players who came on are in
# extension rows too, so these readers after a match walk them. RECOMP_BENCH_ROWS_LOG prints what each reader takes from
# an extension row (rt_bench_rows_stats, _clauses, _discipline and _reader, bench_record.c); the calls run only
# for rows 20.., which exist only with extension rows.

def _log_call(name, args, params=None):
    return _call(name, args, ret="void", params=params) + ";"


# PlayerStats::record_match 0x7c0d70 (ebp frame, record [ebp+0xc], side [esp+0x20] 0..1 (0x7c0e4a, 0x7c1333)). The
# row loop 0x7c0fbf..0x7c1329: row esi from record + side*0x625 + 0x190 (0x7c0fe9), index [esp+0x18] (edx), 20 rows
# (`cmp edx, 0x14` 0x7c1322). The index is only compared with 10 and 11 (0x7c0ff0 a substitute who did not come on
# (+0x32 = 0xff) is skipped; 0x7c1106 a substitute appearance; 0x7c11ee the minutes), so a row 20.. counts as a
# substitute's. The stats entry eax (0x7c3920 or 0x7c5d80): +0 appearances, +1 as substitute (0x7c10fe..0x7c110d),
# +0xb and +0xc the row's +0x2c and +0x2d (0x7c118a..0x7c119d), the word +0xe the sum of the row's rating +0x35
# (0x7c11ab..0x7c11b0). In a friendly the entry is the friendly kind (0x7c0e75..0x7c0e95), the walk is the same.
_PS = "R32(ebp + 0xcu)"
INSNS.update({
    0x7C11B0: ("add word ptr [eax + 0xe], dx",
               "W16(eax + 0xeu, R16(eax + 0xeu) + edx); if (R32(esp + 0x18u) >= 20u) "
               + _log_call("rt_bench_rows_stats", ["R32(esp + 0x18u)", "R32(esi)", "eax", "esi"])),
    0x7C131F: ("add esi, 0x49", f"esi = {_step(_PS, 'esi')};"),
})
PATCHES[0x7C1322] = (0x14, _rows(_PS, "R32(esp + 0x20u)"))                  # cmp edx, 0x14

# TRANSFER_MANAGER::update_appearance_clauses_after_match 0x8c39f0 (record [esp+0x1e0], side byte [esp+0x11], row
# byte [esp+0x13]). Each pass makes the row as ecx = record + side*0x625 + row*0x49 (0x8c3b18..0x8c3b2e) and reads
# [ecx+0x190] (staff), [ecx+0x1ad] and, for row 11 and up, [ecx+0x1c2] (+0x32, came on: 0x8c3b4c..0x8c3b58); a
# player who played counts an appearance for his clauses (0x8c3b5e..0x8c3cb2) and leaves the omission list
# [esp+0x48] (0x8c3cb7..0x8c3ccb). 20 rows (`cmp dl, 0x14` 0x8c3cd9).
_AC_ROW, _AC_SIDE = "(uint32_t)R8(esp + 0x13u)", "(uint32_t)R8(esp + 0x11u)"
INSNS.update({
    0x8C3B2E: ("add ecx, eax",
               f"ecx = {_AC_ROW} < 20u ? ecx + eax : ecx + {_off('ecx', _AC_SIDE, _AC_ROW)};"),
    0x8C3B5E: ("mov ecx, dword ptr [0xae23bc]",
               f"if ({_AC_ROW} >= 20u) " + _log_call("rt_bench_rows_clauses", [_AC_ROW, "eax"])
               + " ecx = R32(0xae23bcu);"),
})
PATCHES[0x8C3CD9] = (0x14, _rows("R32(esp + 0x1e0u)", _AC_SIDE))           # cmp dl, 0x14

# RulingBody::process_match 0x7e7ff0 (thiscall; after 0x20 bytes of locals and pushes the fixture is [esp+0x24],
# the record [esp+0x28]; side byte [esp+0x13], row byte [esp+0x34]). edi = row + 0x32 from record + side*0x625 +
# 0x1c2 (0x7e81e3), ebp = the row (0x7e81ed), 20 rows (`add edi, 0x49` 0x7e82b2, `cmp dl, 0x14` 0x7e82b7). A
# substitute who did not come on is skipped (0x7e8203..0x7e820b). The row goes to Discipline::handle_referee_assault
# 0x55e300 and to the body's booking slot (vtable +8, 0x7e82a1..0x7e82ab; 30 forms, 0x7db150..0x7e4410 and 0x4011f0),
# which read only fields 0..0x48 of the row they get. In a friendly ([esp+0x1c] = 1, 0x7e8013..0x7e8027) only
# some offences reach the slot (0x7e8270..0x7e829f).
_RB = "R32(esp + 0x28u)"
INSNS.update({
    0x7E82A1: ("mov eax, dword ptr [esp + 0x24]",
               "if ((uint32_t)R8(esp + 0x34u) >= 20u) "
               + _log_call("rt_bench_rows_discipline", ["(uint32_t)R8(esp + 0x34u)", "R32(ebp)", "ebp"])
               + " eax = R32(esp + 0x24u);"),
    0x7E82B2: ("add edi, 0x49", f"edi = {_step(_RB, 'edi')};"),
})
PATCHES[0x7E82B7] = (0x14, _rows(_RB, "(uint32_t)R8(esp + 0x13u)"))         # cmp dl, 0x14

# CONTRACT_MANAGER::update_after_match 0x4ca6d0 (above) also walks the word [esp+0x40] = block + 0x35 + row*2
# (0x4ca8c4, + 2 a row at 0x4cad49), read once at 0x4ca9b7: when it is 1 and the row's +0x22 is set, the bonus of
# contract +0x18 is paid (0x4ca9bb..0x4ca9da). fill_match_record writes the formation's 11 slot positions at block
# +0x35 and the 11 attacking positions at +0x4b (Formation::get_slot_position 0x5b2ae0, 0x72a711..0x72a743), so
# rows 0..10 read their slot's position and rows 11..19 the attacking positions of slots 0..8, as in the original.
# Rows 20.. have no slot (past +0x5f are other header fields: +0x61, +0x65, +0x69..), so they read a zero word.
INSNS[0x4CA9B7] = ("mov eax, dword ptr [esp + 0x40]",
                   "eax = " + _call("rt_bench_record_position_word", ["R32(esp + 0x40u)", "(uint32_t)R8(esp + 0xeu)"])
                   + ";")

# ---- More readers after a match walk the extension rows. Each
# skips a substitute who did not come on (or, Fine, walks only up to the last extension row of one who did), so
# with 9 or fewer substitutions they read what they read before. RECOMP_BENCH_ROWS_LOG: one line a player taken from an
# extension row (rt_bench_rows_reader: the reader's name, the row index, the staff, the row).

def _log(reader, row, staff, at):
    return (f"if (({row}) >= 20u) "
            + _log_call("rt_bench_rows_reader", [f'"{reader}"', row, staff, at],
                        params="const char *, uint32_t, uint32_t, uint32_t") + " ")


# Club_Records::update_records_for_match 0x444930 (ebp frame, record [ebp+0xc]; side [esp+0x64] 0..1, 0x444a9c,
# 0x4473fd; row index [esp+0x74], only compared with 10, 0x445e16). The row is made from the index each pass
# (0x445e09..0x445e2a) and kept in [esp+0x58]; a substitute who did not come on is skipped (0x445e37), so is a
# player at or above [0xae2364] (0x445e8b..0x445e94). 20 rows (`cmp eax, 0x14` 0x4473c7).
_CR, _CR_SIDE, _CR_ROW = "R32(ebp + 0xcu)", "R32(esp + 0x64u)", "R32(esp + 0x74u)"
INSNS.update({
    0x445E2A: ("lea ecx, [edx + ecx + 0x190]",
               f"ecx = {_CR_ROW} < 20u ? edx + ecx + 0x190u : "
               f"{_call('rt_bench_record_row_at', ['ecx', _CR_SIDE, _CR_ROW])};"),
    0x445E58: ("lea edx, [eax + eax*4]",
               _log("club records", _CR_ROW, "eax", "R32(esp + 0x58u)") + "edx = eax + eax * 4u;"),
})
PATCHES[0x4473C7] = (0x14, _rows(_CR, _CR_SIDE))                           # cmp eax, 0x14

# MANAGER_MANAGER::update_board_after_match 0x695240 (record [esp+0x48], side byte [esp+0x13]): the rating of the
# side weighted by minutes. esi = row + 0x34 from 0x695460, index ebx, 20 rows (`add esi, 0x49` 0x695500,
# `cmp ebx, 0x14` 0x695503). Rows 11.. (0x6954ac) take the minutes from +0x32 (came on, 0xff skipped at 0x6954af),
# +0x30 and +0x34 and the rating +0x35 (0x6954f5).
_BD, _BD_SIDE = "R32(esp + 0x48u)", "(uint32_t)R8(esp + 0x13u)"
INSNS.update({
    0x6954B4: ("mov cl, byte ptr [esi]",
               _log("board", "ebx", "R32(esi - 0x34u)", "esi - 0x34u") + "ecx = (ecx & 0xffffff00u) | R8(esi);"),
    0x695500: ("add esi, 0x49", f"esi = {_step(_BD, 'esi')};"),
})
PATCHES[0x695503] = (0x14, _rows(_BD, _BD_SIDE))                          # cmp ebx, 0x14

# fog_of_war_reveal_match_players 0x5afe00 (record [esp+0x1c], side byte [esp+0x13]; bl is the side only until
# 0x5afeb7). esi = the row (0x5afe7c), index dl ([esp+0x18]); a substitute who did not come on is skipped
# (0x5afe95); 0x5b09d0 reveals the player (0x5afec2). 20 rows (`add esi, 0x49` 0x5afecd, `cmp dl, 0x14` 0x5afed0).
_FW, _FW_SIDE = "R32(esp + 0x1cu)", "(uint32_t)R8(esp + 0x13u)"
INSNS.update({
    0x5AFE9B: ("lea ecx, [eax + eax*4]",
               _log("fog of war", "(edx & 0xffu)", "eax", "esi") + "ecx = eax + eax * 4u;"),
    0x5AFECD: ("add esi, 0x49", f"esi = {_step(_FW, 'esi')};"),
})
PATCHES[0x5AFED0] = (0x14, _rows(_FW, _FW_SIDE))                          # cmp dl, 0x14

# Comp_Stats::accumulate_match_player_totals 0x4a25f0 (record ebp = [esp+0x208], side esi 0..1, 0x4a27e6): eax =
# row + 0x32 (0x4a26a4), index edi; a substitute who did not come on is skipped (0x4a26c2); the row's fields are
# added to the competition's totals (0x4a26ca..0x4a27d8). 20 rows (`add eax, 0x49` 0x4a27d9, `cmp edi, 0x14`
# 0x4a27dc).
INSNS.update({
    0x4A26CA: ("xor ebx, ebx", _log("competition totals", "edi", "R32(eax - 0x32u)", "eax - 0x32u") + "ebx = 0u;"),
    0x4A27D9: ("add eax, 0x49", f"eax = {_step('ebp', 'eax')};"),
})
PATCHES[0x4A27DC] = (0x14, _rows("ebp", "esi"))                            # cmp edi, 0x14

# MONTH_RATINGS::record_match_ratings 0x767ee0: ebp = row 0 of the side (record + 0x190, + 0x625 a side at
# 0x767f45; the record argument [esp+0x18] is the side countdown 2, 1 from 0x767ef0), esi the row, index bl. An
# empty row (+0x1d = 0xfb) and a substitute who did not come on are skipped (0x767efc, 0x767f07); 0x767fa0 adds
# the row's rating +0x35 to the player's entry (0x768110). 20 rows (`add esi, 0x49` 0x767f39, `cmp bl, 0x14`
# 0x767f3c).
_MR_SIDE = "(2u - R32(esp + 0x18u))"
_MR = f"(ebp - 0x190u - 0x625u * {_MR_SIDE})"
INSNS.update({
    0x767F2F: ("push esi", _log("month ratings", "(ebx & 0xffu)", "R32(esi)", "esi") + "esp -= 4; W32(esp, esi);"),
    0x767F39: ("add esi, 0x49", f"esi = {_step(_MR, 'esi')};"),
})
PATCHES[0x767F3C] = (0x14, _rows(_MR, _MR_SIDE))                          # cmp bl, 0x14

# NationalTeams::record_international_result 0x76b600 (record ebp = [esp+0x78], fixture [esp+0x74]). Four row
# loops; each skips a row without staff and a substitute who did not come on (0x76b6a5, 0x76b767, 0x76b864,
# 0x76ba2b): 1. 0x76b699..0x76b6e7 (side bl, row ecx, index dl) marks the player's entry of 0xae2d0c (0x76b6da);
# 2. 0x76b75b..0x76b7c8 (side [esp+0x12], row esi, index bl) marks the entry and moves the player's last two
# international dates (0x76b79d..0x76b7b9); 3. 0x76b854..0x76b912 (side [esp+0x12], row edi, index dl =
# [esp+0x13]) passes the player to 0x8ce920; 4. 0x76ba1f..0x76ba60 (side [esp+0x12], row ecx, index dl, count bl)
# lists the players who played at [esp+0x20 + count*4] (0x76ba50) for 0x7706c0 (0x76ba80; it sorts the count it is
# given in place, 0x77070e, and walks it, 0x770ca6..0x770cbf). That list holds 20 dwords (to the return address at
# [esp+0x70]), so with extension rows it is rt_bench_record_player_list. The captain's row of loop 4 is
# [record + side*0x625 + 0x153] (0x76b9f3); 0x7706c0 only compares that player (0x770815, 0x77094c).
_NT, _NT_SIDE = "ebp", "(uint32_t)R8(esp + 0x12u)"
_NT_LIST = _call("rt_bench_record_player_list", ["R32(esp + 0x78u)", _NT_SIDE, "esp + 0x20u"])
INSNS.update({
    0x76B6CB: ("mov eax, dword ptr [eax]",
               _log("national team", "(edx & 0xffu)", "R32(ecx)", "ecx") + "eax = R32(eax);"),
    0x76B6E1: ("add ecx, 0x49", f"ecx = {_step(_NT, 'ecx')};"),
    0x76B7C2: ("add esi, 0x49", f"esi = {_step(_NT, 'esi')};"),
    0x76B908: ("add edi, 0x49", f"edi = {_step(_NT, 'edi')};"),
    0x76BA50: ("mov dword ptr [esp + ebp*4 + 0x20], eax", f"W32({_NT_LIST} + ebp * 4u, eax);"),
    0x76BA5A: ("add ecx, 0x49", f"ecx = {_step(_NT, 'ecx')};"),
    0x76BA6E: ("lea edx, [esp + 0x20]", f"edx = {_NT_LIST};"),
})
PATCHES[0x76B6E4] = (0x14, _rows(_NT, "(ebx & 0xffu)"))                    # cmp dl, 0x14
PATCHES[0x76B7C5] = (0x14, _rows(_NT, _NT_SIDE))                           # cmp bl, 0x14
PATCHES[0x76B90B] = (0x14, _rows(_NT, _NT_SIDE))                           # cmp dl, 0x14
PATCHES[0x76BA5D] = (0x14, _rows(_NT, _NT_SIDE))                           # cmp dl, 0x14

# nation_awards_build_team_of_the_week 0x769c70: the record read into [esp+0x2b0] (0x769e56..0x769e65), side byte
# [esp+0x13], ebp the row (0x769f39), index bl. A substitute who did not come on is skipped (0x769f55); a player's
# entry takes the row's rating +0x35 (0x769fe4) and, for rows 11.., the player's own position (0x76a009..0x76a02e;
# rows 0..10 the slot's position word, 0x769ff0). 20 rows (`add ebp, 0x49` 0x76a04e, `cmp bl, 0x14` 0x76a051).
_TW, _TW_SIDE = "(esp + 0x2b0u)", "(uint32_t)R8(esp + 0x13u)"
INSNS.update({
    0x769FBE: ("mov al, byte ptr [esp + 0x13]",
               _log("team of the week", "(ebx & 0xffu)", "R32(ebp)", "ebp")
               + "eax = (eax & 0xffffff00u) | R8(esp + 0x13u);"),
    0x76A04E: ("add ebp, 0x49", f"ebp = {_step(_TW, 'ebp')};"),
})
PATCHES[0x76A051] = (0x14, _rows(_TW, _TW_SIDE))                          # cmp bl, 0x14

# Fine::is_fine_justified 0x5a69b0: the record read into [esp+0xa4] (0x5a6d05..0x5a6d1d); the side is the one whose
# club ([esp+0xa4] or [esp+0xa8]) is the player's ([[ebx+0x39]], 0x5a6d22..0x5a6d48; ebx is kept in the loop). ecx
# = row + 0x2e (0x5a6d53), index esi; the row of the player (0x5a6d59) decides by +0x2c, +0x2d, +0x2e and +0x2f;
# with no row the fine is decided by a random number (0x5a6c98..0x5a6cbc). Unused substitutes are not skipped, so
# only the extension rows of players who came on are walked (rt_bench_record_rows_played). 20 rows (`add ecx,
# 0x49` 0x5a6ddd, `cmp esi, 0x14` 0x5a6de0).
_FN = "(esp + 0xa4u)"
_FN_SIDE = "(R32(esp + 0xa4u) == R32(R32(ebx + 0x39u)) ? 0u : 1u)"
INSNS.update({
    0x5A6D5E: ("mov dl, byte ptr [ecx - 2]",
               _log("fine", "esi", "edi", "ecx - 0x2eu") + "edx = (edx & 0xffffff00u) | R8(ecx - 2u);"),
    0x5A6DDD: ("add ecx, 0x49", f"ecx = {_step(_FN, 'ecx')};"),
})
PATCHES[0x5A6DE0] = (0x14, _call("rt_bench_record_rows_played", [_FN, _FN_SIDE]))   # cmp esi, 0x14
# Two more walks of the same record for the reasons Dismissal in prior match (jump table 0x5a7388: 0x5a6e49; record
# read at 0x5a6f3e, rows 0x5a6f80..0x5a6fd8) and Violent Behaviour (0x5a702f; 0x5a7100, rows 0x5a7137..0x5a7164):
# eax = row + 0x2e, index edx, the player's row (staff at row + 0, 0x5a6f80 and 0x5a7137) decides by +0x2c..+0x2f
# (dismissal) or +0x2e and +0x2f (violent). The side as above, but from the player argument [esp+0xe30] (0x5a6a01):
# ebx no longer holds the player there (bl takes the period at 0x5a6f72, ebx the staff id at 0x5a712e).
_FN_ARG_SIDE = "(R32(esp + 0xa4u) == R32(R32(R32(esp + 0xe30u) + 0x39u)) ? 0u : 1u)"
INSNS.update({
    0x5A6F85: ("mov cl, byte ptr [eax]",
               _log("fine", "edx", "esi", "eax - 0x2eu") + "ecx = (ecx & 0xffffff00u) | R8(eax);"),
    0x5A6FD2: ("add eax, 0x49", f"eax = {_step(_FN, 'eax')};"),
    0x5A713C: ("mov cl, byte ptr [eax]",
               _log("fine", "edx", "ebx", "eax - 0x2eu") + "ecx = (ecx & 0xffffff00u) | R8(eax);"),
    0x5A715E: ("add eax, 0x49", f"eax = {_step(_FN, 'eax')};"),
})
PATCHES[0x5A6FD5] = (0x14, _call("rt_bench_record_rows_played", [_FN, _FN_ARG_SIDE]))   # cmp edx, 0x14
PATCHES[0x5A7161] = (0x14, _call("rt_bench_record_rows_played", [_FN, _FN_ARG_SIDE]))   # cmp edx, 0x14

# PLAYER_SEARCH::scout_match 0x7b5be0, the report pass 0x7b5f8e..0x7b61ea (record [esp+0x324], side byte
# [esp+0x34], edi = row + 0x30 from 0x7b5f8a, index [esp+0x18]): a substitute who did not come on is skipped
# (0x7b5fa1); the minutes and the rating of the row go to the scout's report. 20 rows (`add edi, 0x49` 0x7b61bf,
# `cmp eax, 0x14` 0x7b61c3).
_SC, _SC_SIDE = "R32(esp + 0x324u)", "(uint32_t)R8(esp + 0x34u)"
INSNS.update({
    0x7B5FB7: ("lea ecx, [eax + eax*4]",
               _log("scout report", "R32(esp + 0x18u)", "eax", "edi - 0x30u") + "ecx = eax + eax * 4u;"),
    0x7B61BF: ("add edi, 0x49", f"edi = {_step(_SC, 'edi')};"),
})
PATCHES[0x7B61C3] = (0x14, _rows(_SC, _SC_SIDE))                          # cmp eax, 0x14

# player_search_record_scouted_club_match 0x7bd310 (called by scout_match; record [esp+0x22c], the scouted club's
# side byte [esp+0x13], index byte [esp+0x12]): the row is made from the index each pass (0x7bd3de..0x7bd3fb, edi);
# a substitute who did not come on is skipped (0x7bd41a); the row's fields go to the club's 50-player history
# (0x7bd4f0..0x7bd65c). 20 rows (`cmp dl, 0x14` 0x7bd671).
_CH, _CH_SIDE, _CH_ROW = "R32(esp + 0x22cu)", "(uint32_t)R8(esp + 0x13u)", "(uint32_t)R8(esp + 0x12u)"
INSNS.update({
    0x7BD3F4: ("lea edi, [eax + ecx + 0x190]",
               f"edi = {_CH_ROW} < 20u ? eax + ecx + 0x190u : "
               f"{_call('rt_bench_record_row_at', ['ecx', _CH_SIDE, _CH_ROW])};"),
    0x7BD3FB: ("mov eax, dword ptr [eax + ecx + 0x190]", "eax = R32(edi);"),
    0x7BD424: ("mov ecx, dword ptr [0xae23bc]",
               _log("club history", _CH_ROW, "eax", "edi") + "ecx = R32(0xae23bcu);"),
})
PATCHES[0x7BD671] = (0x14, _rows(_CH, _CH_SIDE))                          # cmp dl, 0x14

# ---- Two more row walks after a match.

# Comp_Stats::record_match_result 0x49f570 (league and cup matches: Cup::process_fixture 0x51a150, League::add_result
# 0x685d30; record [esp+0x464], side [esp+0x40] 0..1 from 0x49f656, its offset side*0x625 in [esp+0x48] from
# 0x49f681..0x49f697, index [esp+0x14] from 0x4a0b13). The row is made from the index each pass (0x4a0b1b..0x4a0b32,
# ebx; the staff 0x4a0b39); a row without staff or player is skipped (0x4a0b40, 0x4a0b4c), so is a substitute who
# did not come on (0x4a0b55..0x4a0b60). The index is only compared with 10 and 11 (0x4a0b55, 0x4a0bed, 0x4a13ff), so
# a row 20.. counts as a substitute's; the row's goals +0x21, cards +0x2c/+0x2d, rating +0x35 and more go to the
# player's entry of the competition (0x4a0bf8..0x4a1443). 20 rows (`cmp eax, 0x14` 0x4a197a).
_CS, _CS_SIDE, _CS_ROW = "R32(esp + 0x464u)", "R32(esp + 0x40u)", "R32(esp + 0x14u)"
INSNS.update({
    0x4A0B32: ("lea ebx, [eax + ecx + 0x190]",
               f"ebx = {_CS_ROW} < 20u ? eax + ecx + 0x190u : "
               f"{_call('rt_bench_record_row_at', ['ecx', _CS_SIDE, _CS_ROW])};"),
    0x4A0B39: ("mov eax, dword ptr [eax + ecx + 0x190]", "eax = R32(ebx);"),
    0x4A0B66: ("lea edx, [eax + eax*4]", _log("competition stats", _CS_ROW, "eax", "ebx") + "edx = eax + eax * 4u;"),
})
PATCHES[0x4A197A] = (0x14, _rows(_CS, _CS_SIDE))                          # cmp eax, 0x14

# match_day_post_player_reaction_news 0x6b79a0 (cdecl from 0x6b5f00 at 0x6b61a9 and 0x6b61bd: the club [esp+0x214],
# the other club [esp+0x218], the fixture [esp+0x21c], the record [esp+0x224] = match day entry +0x5f, 0x6b5fa0).
# The side is the club's ([[esp+0x214]] against the record's home club +0, 0x6b7b82..0x6b7b89); ebp = row + 0x3e
# (0x6b7b9d), index ebx. A row without staff, or whose +0x3e (engine player +0x01, a match count) is 0, is skipped
# (0x6b7ba4..0x6b7bb4); the first player who passes the checks gets a story (0x6b7c93 or 0x6b7cbb, both return),
# and 0x90cfc0 (random) runs at 0x6b7c49 for a player who reaches it. The loop does not test +0x32 itself, so it walks
# only the extension rows of players who came on (rt_bench_record_rows_played): with 9 or fewer substitutions it
# walks the 20 rows as before. 20 rows (`add ebp, 0x49` 0x6b7c7c, `cmp ebx, 0x14` 0x6b7c7f).
_RN = "R32(esp + 0x224u)"
_RN_SIDE = f"(R32(R32(esp + 0x214u)) != R32({_RN}) ? 1u : 0u)"
INSNS.update({
    0x6B7BBA: ("mov ecx, dword ptr [0xae23bc]",
               _log("reaction news", "ebx", "eax", "ebp - 0x3eu") + "ecx = R32(0xae23bcu);"),
    0x6B7C7C: ("add ebp, 0x49", f"ebp = {_step(_RN, 'ebp')};"),
})
PATCHES[0x6B7C7F] = (0x14, _call("rt_bench_record_rows_played", [_RN, _RN_SIDE]))   # cmp ebx, 0x14

# ---- The readers of the event log (+0x57: 50 entries of side,
# row, type, minute; docs/research/2026-11-27-more-than-9-substitutions.md, "Event readers"). fill_match_record
# gives a player in an extension row the row 20 + its index (rt_bench_record_event_row, bench_engine.py), and the
# readers read the row byte signed, so a row of 20 or more goes to rt_bench_record_event_base (the extension row,
# or the empty row); rows 0..19 and 0xff read as before. The commentary passes an engine slot, not a row: it goes
# through rt_bench_record_slot_row (the slot map of the record's last fill; the slot itself without one).

def _ev(record, side, row, site, original):
    """The base [base + 0x190 + field] of the row `row` (a byte, read signed) of `side`."""
    return (f"((int8_t)({row}) >= 20 ? "
            + _call("rt_bench_record_event_base", [record, f"(uint32_t)({side})", f"(uint32_t)({row})", f'"{site}"'],
                    params="uint32_t, uint32_t, uint32_t, const char *")
            + f" : ({original}))")


# match_events_format_player_name 0x6db2d0 (cdecl record [esp+0x26c], row byte [esp+0x270], side byte [esp+0x274]
# after 0x258 bytes of locals and 4 pushes): without the clash check (arg byte 5, or 0x90cfc0(5)) the name of the
# row's ids +8, +0xc, +0x10 and staff +0 (0x6db2f4..0x6db354, eax = record + side*0x625 + row*0x49 at 0x6db323);
# with it esi = the row (0x6db3a4) for the name (0x6db3a7..0x6db3c8) and for the compare with the club's squad
# (0x541f90, 0x6db41d..0x6db44b) and the last name (0x6db4b1..0x6db4d4). Its callers: the overview 0x71c270, Latest
# Scores 0x724520, the club fixtures printout (0x7d7654, 0x7d7837), the commentary 0x6d7b00 and 0x6d8d10.
_NH_ROW, _NH_SIDE = "R8(esp + 0x270u)", "R8(esp + 0x274u)"
INSNS.update({
    0x6DB323: ("lea eax, [ecx + edx]",
               f"eax = {_ev('R32(esp + 0x26cu)', _NH_SIDE, _NH_ROW, 'name helper', 'ecx + edx')};"),
    0x6DB3A4: ("lea esi, [ecx + edx]", f"esi = {_ev('edi', _NH_SIDE, _NH_ROW, 'name helper', 'ecx + edx')};"),
    0x6DB3A7: ("mov edx, dword ptr [ecx + edx + 0x190]", "edx = R32(esi + 0x190u);"),
})

# draw_match_overview_panel 0x71c270 (record ebx = MATCH_DAY_ENTRY +0x5f, 0x71c594; the event entry [esp+0x3c],
# 0x71cd32). The event loop 0x71cd21..0x71d3c6: the row's name ids (0x71cd4d..0x71cd8c: side al, row dl; ecx = the
# base, 0x71cd6e); a scorer's staff and +0x14 for 0x53e990 (0x71d009..0x71d02b: entry edi); the later entries of
# the same scorer (0x71d199..0x71d1d3: entry ebp - 2). The shoot-out list from 0x71d50d (entry esi): the kicker's
# name ids (0x71d525..0x71d55a) and staff (0x71d64f..0x71d670). Its 7 helper calls are covered above.
INSNS.update({
    0x71CD6E: ("lea ecx, [esi + edi]", f"ecx = {_ev('ebx', 'eax & 0xffu', 'edx & 0xffu', 'overview', 'esi + edi')};"),
    0x71CD71: ("mov esi, dword ptr [esi + edi + 0x198]", "esi = R32(ecx + 0x198u);"),
    0x71D028: ("lea ecx, [eax + esi]", f"ecx = {_ev('ebx', 'R8(edi)', 'R8(edi + 1u)', 'overview', 'eax + esi')};"),
    0x71D02B: ("mov eax, dword ptr [eax + esi + 0x190]", "eax = R32(ecx + 0x190u);"),
    0x71D1D3: ("mov ecx, dword ptr [eax + esi + 0x190]",
               f"ecx = R32({_ev('ebx', 'R8(ebp - 2u)', 'R8(ebp - 1u)', 'overview tally', 'eax + esi')} + 0x190u);"),
    0x71D546: ("lea eax, [ecx + edi]",
               f"eax = {_ev('ebx', 'edx & 0xffu', 'R8(esi + 1u)', 'overview shoot-out', 'ecx + edi')};"),
    0x71D549: ("mov ecx, dword ptr [ecx + edi + 0x198]", "ecx = R32(eax + 0x198u);"),
    0x71D66E: ("add ecx, edx", f"ecx = {_ev('ebx', 'R8(esi)', 'R8(esi + 1u)', 'overview shoot-out', 'ecx + edx')};"),
})

# refresh_latest_scores_rows 0x724520 (the live record edi = [entry + 0x5f], 0x724cfd; event index ebp, entry
# edi + ebp*4 + 0x57). Display mode 2 ([esp+0x15], 0x724d8e) reads the row's name ids itself (side [esp+0x38], row
# [esp+0x40], 0x724d8a/0x724d90; [ecx + ebp + field] from 0x724db4 to 0x724ddb, ebp reloaded at 0x724dcc); the
# scorer's staff and +0x14 (0x725208..0x725232: side bl, row [esp+0x40]); the later entries of the same scorer
# (0x7252aa..0x7252d3: record [esp+0x54], side [esp+0x17], row [ebp - 1]). Its 5 helper calls are covered above.
_LS_TALLY = _ev('R32(esp + 0x54u)', 'R8(esp + 0x17u)', 'R8(ebp - 1u)', 'latest scores tally', 'eax + edx * 4u + edi')
INSNS.update({
    0x724DB4: ("mov edx, dword ptr [ecx + ebp + 0x198]",
               f"ebp = {_ev('edi', 'R8(esp + 0x38u)', 'R8(esp + 0x40u)', 'latest scores', 'ecx + ebp')} - ecx; "
               "edx = R32(ecx + ebp + 0x198u);"),
    0x725228: ("lea eax, [ecx + edx]",
               f"eax = {_ev('edi', 'ebx & 0xffu', 'R8(esp + 0x40u)', 'latest scores', 'ecx + edx')};"),
    0x72522B: ("mov edx, dword ptr [ecx + edx + 0x190]", "edx = R32(eax + 0x190u);"),
    0x7252D0: ("lea eax, [eax + edx*4]",
               f"eax = {_LS_TALLY} - edi;"),
})

# The commentary: Match_Events::show_event_text 0x6d7b00 (the line of the match screen; record ebp = arg 1, loaded
# at 0x6d7c42 and again each pass at 0x6d887c) and Match_Events::build_report_text 0x6d8d10 (the match report;
# ebp = arg 1 at 0x6d8d2f and 0x6d97b6) pass the event's engine slot +5 (side +6) or +7 (side +8) to 0x6db2d0 as
# the row (pushes at 0x6d7dad, 0x6d7f28, 0x6d8e4b, 0x6d8f5b).
def _slot_row(side, slot, site):
    return _call("rt_bench_record_slot_row", ["ebp", f"(uint32_t)({side})", f"(uint32_t)({slot})", f'"{site}"'],
                 params="uint32_t, uint32_t, uint32_t, const char *")


INSNS.update({
    0x6D7DA3: ("mov cl, byte ptr [ebx + 5]",
               f"ecx = (ecx & 0xffffff00u) | {_slot_row('eax & 0xffu', 'R8(ebx + 5u)', 'commentary')};"),
    0x6D7F1E: ("mov cl, byte ptr [ebx + 7]",
               f"ecx = (ecx & 0xffffff00u) | {_slot_row('eax & 0xffu', 'R8(ebx + 7u)', 'commentary second')};"),
    0x6D8E34: ("mov cl, byte ptr [ecx + 6]",
               f"eax = (eax & 0xffffff00u) | {_slot_row('R8(ecx + 6u)', 'eax & 0xffu', 'report')}; "
               "ecx = (ecx & 0xffffff00u) | R8(ecx + 6u);"),
    0x6D8F44: ("mov cl, byte ptr [ecx + 8]",
               f"eax = (eax & 0xffffff00u) | {_slot_row('R8(ecx + 8u)', 'eax & 0xffu', 'report second')}; "
               "ecx = (ecx & 0xffffff00u) | R8(ecx + 8u);"),
})
