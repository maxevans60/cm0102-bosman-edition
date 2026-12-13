/* Layout for the bench of 15 (docs/specs/2026-12-13-bench-15-spec.md).
 * Each expanded layout appends its larger arrays to the end of the original object and
 * leaves every original field where it is. Three flags select the layouts for settings or
 * saves that need more than nine substitutes. Keep sizes and relocation arithmetic here. */
#ifndef RECOMP_BENCH_LAYOUT_H
#define RECOMP_BENCH_LAYOUT_H

#include <stdint.h>

enum {
    BENCH_ORIGINAL_PLAYERS = 20,
    BENCH_EXPANDED_PLAYERS = 26,
    BENCH_EXTENSION_ROWS = BENCH_EXPANDED_PLAYERS - BENCH_ORIGINAL_PLAYERS,   /* extension rows a side of a match record */
    BENCH_PLAYER_BYTES = 0x1be,
    BENCH_PLAYER_BANK = 0x4796,
    BENCH_ORIGINAL_BANK_END = 0x8d46,
    BENCH_ORIGINAL_MARKS = 0x8eda,
    BENCH_ORIGINAL_MARKS_END = 0x8f02,
    BENCH_ORIGINAL_ENGINE_BYTES = 0xf63b,
    BENCH_TACTICS_ROSTER = 0xdf0,
    BENCH_TACTICS_ROSTER_END = 0xe40,
    BENCH_TACTICS_BANK_0 = 0x2735,
    BENCH_TACTICS_BANK_1 = 0x6354,
    BENCH_TACTICS_BANK_2 = 0x9f73,
    BENCH_TACTICS_BANK_END_0 = 0x4a0d,
    BENCH_TACTICS_BANK_END_1 = 0x862c,
    BENCH_TACTICS_BANK_END_2 = 0xc24b,
    BENCH_TACTICS_TEAM_BYTES = 0x3c1f,
    BENCH_TACTICS_BYTES = 0xc4e2,
    BENCH_SELECTION_BYTES = 0x91,
    BENCH_SELECTION_METADATA = 0x52,
    BENCH_SELECTION_UNDO_START = 0x30,
    BENCH_SELECTION_UNDO_BYTES = 0x5c,
    BENCH_SELECTION_UNDO_END = 0x5f0,
    BENCH_SELECTION_STATE_BYTES = 0x609,
    BENCH_EXTRA_PLAYER_BYTES = 2 * (BENCH_EXPANDED_PLAYERS - BENCH_ORIGINAL_PLAYERS) * BENCH_PLAYER_BYTES,
    BENCH_EXTRA_MARK_BYTES = 2 * (BENCH_EXPANDED_PLAYERS - BENCH_ORIGINAL_PLAYERS),
    BENCH_ORIGINAL_SIDE_BYTES = BENCH_ORIGINAL_PLAYERS * BENCH_PLAYER_BYTES,      /* 0x22d8 */
    /* Engine: 28 rows a side, so a side is 0x30c8 bytes = 8 * 1561 and the original
     * [engine + side*1115*8 + disp] forms stay expressible. Rows 26 and 27 stay empty. */
    BENCH_ENGINE_ROWS = 28,
    BENCH_ENGINE_BANK = 0xf640,                                               /* after 0xf63b */
    BENCH_ENGINE_MARKS = BENCH_ENGINE_BANK + 2 * BENCH_ENGINE_ROWS * BENCH_PLAYER_BYTES,
    BENCH_ENGINE_BYTES = BENCH_ENGINE_MARKS + 2 * BENCH_ENGINE_ROWS
};

/* Engine layout: the bank of match players and the penalty marks move to the end. */
extern int rt_bench_engine_on;
/* The largest bench that play allows (9 in the original). Random slot picks use 11 plus
 * this many rows, so play with a bench of 9 or fewer stays the same in either layout. */
extern int rt_bench_cap;

static inline uint32_t rt_bench_engine_rows(void)
{
    return rt_bench_engine_on ? BENCH_ENGINE_ROWS : BENCH_ORIGINAL_PLAYERS;
}

static inline uint32_t rt_bench_side_stride(void)
{
    return rt_bench_engine_rows() * BENCH_PLAYER_BYTES;
}

static inline uint32_t rt_bench_engine_bank(void)
{
    return rt_bench_engine_on ? BENCH_ENGINE_BANK : BENCH_PLAYER_BANK;
}

static inline uint32_t rt_bench_engine_marks(void)
{
    return rt_bench_engine_on ? BENCH_ENGINE_MARKS : BENCH_ORIGINAL_MARKS;
}

static inline uint32_t rt_bench_engine_bytes(void)
{
    return rt_bench_engine_on ? BENCH_ENGINE_BYTES : BENCH_ORIGINAL_ENGINE_BYTES;
}

/* The size for operator new at an engine allocation; an expanded engine is allocated in the zone (rt.c). */
uint32_t rt_bench_engine_alloc(void);

/* A displacement inside the original bank (+0x4796..+0x8d46): side, then the row and
 * field within that side. Used where the instruction's index already counts rows of
 * the current side stride (or there is no index). */
static inline uint32_t rt_bench_bank_disp(uint32_t original)
{
    uint32_t offset = original - BENCH_PLAYER_BANK;
    return rt_bench_engine_bank() + offset / BENCH_ORIGINAL_SIDE_BYTES * rt_bench_side_stride() +
           offset % BENCH_ORIGINAL_SIDE_BYTES;
}

/* [engine + r*8 + original] with r = side*1115 (side*0x22d8/8): this displacement makes the
 * address the same row of the moved bank. */
static inline uint32_t rt_bench_bank_disp_x8(uint32_t r, uint32_t original)
{
    int32_t side = (int32_t)r / 1115;
    return rt_bench_bank_disp(original) + (uint32_t)side * (rt_bench_side_stride() - BENCH_ORIGINAL_SIDE_BYTES);
}

/* [base + r*4 + 0x8eda] with r = side*5 and base = engine + row: the moved marks. */
static inline uint32_t rt_bench_marks_disp_x4(uint32_t r)
{
    int32_t side = (int32_t)r / 5;
    return rt_bench_engine_marks() + (uint32_t)side * (rt_bench_engine_rows() - BENCH_ORIGINAL_PLAYERS);
}

/* The current engine operation binds the active row count to its fixture. A watched match
 * and a background match can use different counts while sharing the same physical stride. */
extern uint32_t rt_bench_active_rows;
uint32_t rt_bench_rows_for_engine(uint32_t engine);
void rt_bench_with_fixture_rows(uint32_t fixture, void (*fn)(void));

static inline uint32_t rt_bench_engine_loop_rows(void)
{
    if (rt_bench_active_rows) return rt_bench_active_rows;
    return rt_bench_engine_on && rt_bench_cap > 9 ? 11u + (uint32_t)rt_bench_cap
                                                           : BENCH_ORIGINAL_PLAYERS;
}

/* A bench over 9 in the engine (win/bench_engine.c; docs/research/2026-11-26-bench-15-over-9-design.md).
 * Each returns its original argument (or the identity) while rt_bench_engine_loop_rows() is 20.
 * pick_team 0x6dbc50: the 20 row flags at [esp+0x90] (a 28-byte buffer above 20 rows; clear empties it).
 * make_substitutions 0x6e1090: list A at [esp+0x40] and list B at [esp+0x194] (32 dwords each above 20). */
uint32_t rt_bench_pick_flags(uint32_t original);
void rt_bench_pick_flags_clear(void);
uint32_t rt_bench_subs_list_a(uint32_t original);
uint32_t rt_bench_subs_list_b(uint32_t original);
/* fill_match_record 0x729ff0 keeps 20 rows a side: the engine slot shown in a row (slots 0..10, the
 * substitutes who came on, then unused named players, those with events first; row past them: slot 27,
 * always empty), and its inverse (the row of a slot, 0xff when the slot has no row; values of 28 and above
 * stay). Both are the identity unless a slot of 20 and above of that side holds a player. */
uint32_t rt_bench_record_slot(uint32_t engine, uint32_t side, uint32_t row);
uint32_t rt_bench_record_row(uint32_t engine, uint32_t side, uint32_t slot);
/* The row of an event's slot in the event log (record +0x57): rt_bench_record_row, or for a slot in the record's
 * extension rows 20 + its index there (win/bench_record.c), else 0xff. */
uint32_t rt_bench_record_event_row(uint32_t engine, uint32_t side, uint32_t slot);
/* rt_bench_record_event_row of every slot of a side at once (one pass of the record's order). */
void rt_bench_record_event_rows(uint32_t engine, uint32_t side, uint8_t rows[BENCH_ENGINE_ROWS]);
uint32_t rt_bench_record_row_at(uint32_t record, uint32_t side, uint32_t row);
/* The named slots of a side that have no row of the 20 (the record's extension rows, win/bench_record.c): those who
 * came on, then the unused ones, each in slot order; their count. */
uint32_t rt_bench_record_extension_slots(uint32_t engine, uint32_t side, uint8_t slots[BENCH_EXTENSION_ROWS]);
/* The record rows of a side's substitutes who came on, in slot order (20.. for extension rows); their count. */
uint32_t rt_bench_came_on_rows(uint32_t engine, uint32_t side, uint8_t rows[BENCH_ENGINE_ROWS]);
/* Entry k of the engine's commentary list (engine +0x8f7a: count at +6, 14-byte entries at +0x720; code +0, slot
 * +5, side +6), 0 past its count. */
uint32_t rt_bench_engine_event(uint32_t engine, uint32_t k);
/* The readers of the event log and the commentary (win/bench_record.c, tools/recomp/bench_record.py): the base of
 * a row 20.. of the log, and the record row of an engine slot. site names the reader in the RECOMP_BENCH_ROWS_LOG line. */
uint32_t rt_bench_record_event_base(uint32_t record, uint32_t side, uint32_t row, const char *site);
uint32_t rt_bench_record_slot_row(uint32_t record, uint32_t side, uint32_t slot, const char *site);
/* MATCH_MAN::bring_on 0x6cdd00: the address of entry esi = side*11 + count of the came-on list (engine +0x453a, 11
 * a side); from the 12th substitute of a side on (engine layout only), in the old bank region (BENCH_CAME_ON_EXT). */
enum { BENCH_CAME_ON = 0x453a, BENCH_CAME_ON_SIDE = 11, BENCH_CAME_ON_EXT = BENCH_PLAYER_BANK, BENCH_CAME_ON_MAX = 16 };
uint32_t rt_bench_came_on_at(uint32_t engine, uint32_t side11, uint32_t index);
/* Test switch RECOMP_TEST_SUBS_FORCE=n (tests/smoke/bench_subs_run.py): the computer makes up to n substitutions at each
 * call of make_substitutions 0x6e1090, for every club. 0 without the switch. */
int rt_bench_test_force(void);
/* Test switch RECOMP_BENCH_ROWS_LOG: the lines of tests/smoke/bench_subs_run.py (bench_engine.c, win/bench_record.c). */
int rt_bench_rows_log_on(void);
/* From the wrap of 0x6e2000 (win/call_up_news.c): with the switch, the picks of a call from make_substitutions. */
void rt_bench_test_force_picks(uint32_t esp_at_entry);
uint32_t rt_bench_ratings_rows(uint32_t record);
uint32_t rt_bench_ratings_extra(uint32_t record, uint32_t side);   /* rows 20.. that a side's pass draws */
/* The C forms of find_nearest_outfield_player 0x6c30e0 (thiscall side, col, row, ignore_delay) and
 * update_offside_lines 0x6c3aa0 over the given rows of each side (the wraps use them above 20 rows). */
uint32_t rt_bench_nearest_outfield(uint32_t engine, uint32_t side, uint32_t col, uint32_t row, uint32_t ignore,
                                   uint32_t rows);
void rt_bench_offside_lines(uint32_t engine, uint32_t rows);

/* Called by the generated code of tools/recomp/bench_record.py (win/bench_record.c): the rows of a match record
 * with extension rows, the ratings and team stats screens, and the readers after a match. */
uint32_t rt_bench_record_rows(uint32_t record, uint32_t side);
uint32_t rt_bench_record_rows_at(uint32_t row0);
uint32_t rt_bench_record_step(uint32_t record, uint32_t p);
uint32_t rt_bench_record_row_at(uint32_t record, uint32_t side, uint32_t row);
uint32_t rt_bench_record_row_from(uint32_t row0, uint32_t row);
uint32_t rt_bench_record_row_off(uint32_t record, uint32_t side, uint32_t row);
uint32_t rt_bench_record_position_word(uint32_t p, uint32_t row);
uint32_t rt_bench_record_rows_played(uint32_t record, uint32_t side);
uint32_t rt_bench_record_player_list(uint32_t record, uint32_t side, uint32_t stack);
uint32_t rt_bench_ratings_passes(uint32_t record);
void rt_bench_ratings_check_order(uint32_t record, uint32_t snapshot);
void rt_bench_team_stats_note(uint32_t v, uint32_t side);
uint32_t rt_bench_team_stats_rows(void);
void rt_bench_team_stats_check_order(uint32_t record);
/* The lines of RECOMP_BENCH_ROWS_LOG for a reader that takes an extension row. */
void rt_bench_rows_stats(uint32_t row, uint32_t staff, uint32_t entry, uint32_t at);
void rt_bench_rows_clauses(uint32_t row, uint32_t staff);
void rt_bench_rows_discipline(uint32_t row, uint32_t staff, uint32_t at);
void rt_bench_rows_reader(const char *reader, uint32_t row, uint32_t staff, uint32_t at);
/* Called by the generated code of tools/recomp/bench_ui.py (win/bench_ui.c) and bench_pick.py (win/bench_pick.c). */
uint32_t rt_bench_ui_fixture_named(uint32_t fixture);
void rt_bench_ui_strip_label(uint32_t slot);
void rt_bench_ui_log_rows(uint32_t screen, uint32_t rows);
void rt_bench_pick_fixture(uint32_t fixture);
void rt_bench_pick_log_store(uint32_t club, uint32_t team, uint32_t grey_from);

/* Tactics_Screen layout (bench_storage.py, win/bench_screen.c; below). */
extern int rt_bench_screen_on;
/* Selection store layout (bench_selections.py). The loaded test world owns an original store;
 * the self-test expands a private clone, so the two ABIs never mix. */
extern int rt_bench_selection_on;

static inline uint32_t rt_bench_selection_slots(void)
{
    return rt_bench_selection_on ? BENCH_EXPANDED_PLAYERS : BENCH_ORIGINAL_PLAYERS;
}

static inline uint32_t rt_bench_selection_extra(void)
{
    return 4u * (rt_bench_selection_slots() - BENCH_ORIGINAL_PLAYERS);
}

static inline uint32_t rt_bench_selection_bytes(void)
{
    return BENCH_SELECTION_BYTES + rt_bench_selection_extra();
}

static inline uint32_t rt_bench_selection_field(uint32_t original)
{
    return original + (original >= BENCH_SELECTION_METADATA ? rt_bench_selection_extra() : 0u);
}

/* The expanded store keeps every field of the original 0x609-byte object in place
 * and appends its sixteen enlarged undo records, so the tail fields (+0x5f0..+0x609,
 * read by the constructor, load, save and the computer tactics) never move. The
 * original undo region +0x30..+0x5f0 is unused in the expanded layout. */
static inline uint32_t rt_bench_selection_undo_field(uint32_t original)
{
    return original + (rt_bench_selection_on ? BENCH_SELECTION_STATE_BYTES - BENCH_SELECTION_UNDO_START : 0u);
}

static inline uint32_t rt_bench_selection_undo_bytes(void)
{
    return BENCH_SELECTION_UNDO_BYTES + rt_bench_selection_extra();
}

static inline uint32_t rt_bench_selection_state_bytes(void)
{
    return BENCH_SELECTION_STATE_BYTES + (rt_bench_selection_on ? 16u * rt_bench_selection_undo_bytes() : 0u);
}

/* The store in play (win/bench_selection.c). The global [0xde1d08] holds it; +0x601 the record table,
 * +0x605 the record count. A MATCH_MAN (0xd0 bytes at engine +0x9032 and +0x9102) holds a copy of one
 * record at +0x3f (MATCH_MAN::init 0x6db500 at 0x6dbafc, written back by 0x6dbb10 at 0x6dbb6c). */
enum {
    BENCH_SELECTION_GLOBAL = 0xde1d08,
    BENCH_SELECTION_TABLE = 0x601,
    BENCH_SELECTION_COUNT = 0x605,
    BENCH_SELECTION_TAIL_BYTES = BENCH_SELECTION_BYTES - BENCH_SELECTION_METADATA,   /* 63 */
    BENCH_MATCH_MAN_RECORD = 0x3f
};

/* The size for operator new at the two store allocations (0x828986 new game, 0x82b8f7 load). An
 * expanded store is allocated in the zone and a heap block of the original's size takes its place until
 * free_data, so every heap address of the game stays the same (Q152). */
uint32_t rt_bench_selection_state_alloc(void);
/* MATCH_MAN keeps the original 0x91-byte view of its record: IDs 0..19 and the metadata. With the
 * selection layout on, the copy goes to a runtime buffer (in), the view is written to MATCH_MAN+0x3f
 * after the copy (split, copied = the result of 0x8983f0) and IDs 20..25 wait in a side table keyed by
 * the MATCH_MAN address until the write-back (out gives the full record to 0x8984d0). Without the
 * layout in and out give MATCH_MAN+0x3f and split does nothing. */
uint32_t rt_bench_match_record_in(uint32_t match_man);
void rt_bench_match_record_split(uint32_t match_man, uint32_t copied);
uint32_t rt_bench_match_record_out(uint32_t match_man);
/* The original table that the original allocated for this store and that the runtime keeps until
 * free_data 0x8961e0 (0 when the store is not expanded). For the tests. */
uint32_t rt_bench_selection_original_table(uint32_t store);

/* Rows of a team on the tactics screen and in the selection: 26 in the expanded screen. */
static inline uint32_t rt_bench_players_per_side(void)
{
    return rt_bench_screen_on ? BENCH_EXPANDED_PLAYERS : BENCH_ORIGINAL_PLAYERS;
}

/* Like the original getter 0x6c2fe0, this computes an address without validating the row.
 * The engine also has callers using -1 as a sentinel, so keep unsigned address arithmetic. */
static inline uint32_t rt_bench_match_player(uint32_t engine, int32_t side, int32_t slot)
{
    uint32_t index = (uint32_t)side * rt_bench_engine_rows() + (uint32_t)slot;
    return engine + rt_bench_engine_bank() + index * BENCH_PLAYER_BYTES;
}

/* Tactics_Screen (0xc4e2 bytes) holds the predicted opponent roster (20 staff pointers at +0xdf0)
 * and three Tactics_Team_Data of 0x3c1f bytes (+0xe44 the current team, +0x4a63 and +0x8682 its
 * snapshots), each with a bank of 20 MATCH_PLAYER rows at +0x18f1 (screen +0x2735, +0x6354, +0x9f73).
 * The expanded screen keeps every one of those fields where it is and appends an extension at
 * +0xc4e4: a roster of 26 contiguous pointers (the whole roster moves there, because the assignment
 * routine 0x6e2000 writes 11 + bench entries in one run, 0x6e2243) and rows 20..25 of each bank.
 * Only screen code (0x899a50..0x8ae000) and the bank walk 0x5b2e80 address the rows; the 0xf07-dword
 * snapshot copies copy rows 0..19 and win/bench_screen.c copies the extension rows (bench_storage.py). */
enum {
    BENCH_TACTICS_EXTRA_ROWS = BENCH_EXPANDED_PLAYERS - BENCH_ORIGINAL_PLAYERS,
    BENCH_TACTICS_EXT = (BENCH_TACTICS_BYTES + 3) & ~3,                                 /* 0xc4e4 */
    BENCH_TACTICS_EXT_ROSTER = BENCH_TACTICS_EXT,
    BENCH_TACTICS_EXT_ROWS = BENCH_TACTICS_EXT_ROSTER + 4 * BENCH_EXPANDED_PLAYERS,       /* 0xc54c */
    BENCH_TACTICS_EXT_BANK_BYTES = BENCH_TACTICS_EXTRA_ROWS * BENCH_PLAYER_BYTES,       /* 0xa74 */
    BENCH_TACTICS_EXPANDED_BYTES = BENCH_TACTICS_EXT_ROWS + 3 * BENCH_TACTICS_EXT_BANK_BYTES,  /* 0xe4a8 */
    BENCH_TACTICS_TEAM_0 = 0xe44,
    BENCH_TACTICS_TEAM_1 = 0x4a63,
    BENCH_TACTICS_TEAM_2 = 0x8682,
    BENCH_TACTICS_TEAM_BANK = 0x18f1,
    BENCH_TACTICS_MATCH = 0x10            /* the saved match shown (> -1) or -1 (fixture or live match) */
};

static inline uint32_t rt_bench_tactics_bytes(void)
{
    return rt_bench_screen_on ? BENCH_TACTICS_EXPANDED_BYTES : BENCH_TACTICS_BYTES;
}

/* The roster's displacement from the screen. */
static inline uint32_t rt_bench_tactics_roster(void)
{
    return rt_bench_screen_on ? BENCH_TACTICS_EXT_ROSTER : BENCH_TACTICS_ROSTER;
}

/* Rows a query may address: 26 when both the screen and the engine layout are on (the opponent rows of a fixture or
 * live match are engine rows, and a 20-row engine side would alias the other side's first rows). A saved match
 * ([screen+0x10] > -1) shows its match record at screen + 0x18: rows 20..25 are its extension rows, or empty
 * (win/bench_record.c; the readers 0x8aa200, 0x8aa550, 0x8ab480 in tools/recomp/bench_record.py). */
static inline uint32_t rt_bench_tactics_live_rows(void)
{
    return rt_bench_screen_on && rt_bench_engine_on ? BENCH_EXPANDED_PLAYERS : BENCH_ORIGINAL_PLAYERS;
}

static inline uint32_t rt_bench_tactics_rows(uint32_t match)
{
    (void)match;
    return rt_bench_tactics_live_rows();
}

static inline uint32_t rt_bench_tactics_last_row(uint32_t match)
{
    return rt_bench_tactics_rows(match) - 1u;
}

static inline uint32_t rt_bench_tactics_bank(uint32_t bank)
{
    return bank == 0 ? BENCH_TACTICS_BANK_0 : bank == 1 ? BENCH_TACTICS_BANK_1 : BENCH_TACTICS_BANK_2;
}

/* The address of a row of bank 0..2 of the screen at root. */
static inline uint32_t rt_bench_tactics_row(uint32_t root, uint32_t bank, uint32_t row)
{
    if (rt_bench_screen_on && row >= BENCH_ORIGINAL_PLAYERS)
        return root + BENCH_TACTICS_EXT_ROWS + bank * BENCH_TACTICS_EXT_BANK_BYTES +
               (row - BENCH_ORIGINAL_PLAYERS) * BENCH_PLAYER_BYTES;
    return root + rt_bench_tactics_bank(bank) + row * BENCH_PLAYER_BYTES;
}

/* [root + index + original] with index = row * 0x1be and original inside the first row of bank 0
 * (0x2735 + field): the displacement that makes the address that field of the row. */
static inline uint32_t rt_bench_tactics_row_disp(uint32_t original, uint32_t index)
{
    int32_t row = (int32_t)index / BENCH_PLAYER_BYTES;
    if (!rt_bench_screen_on || row < BENCH_ORIGINAL_PLAYERS) return original;
    return original + (BENCH_TACTICS_EXT_ROWS - BENCH_TACTICS_BANK_END_0);
}

/* A walk through a bank of the screen at root: the pointer p (into a row) moved on by one row,
 * from row 19 to row 20 in the extension. */
static inline uint32_t rt_bench_tactics_step(uint32_t root, uint32_t bank, uint32_t p)
{
    uint32_t next = p + BENCH_PLAYER_BYTES, off = next - (root + rt_bench_tactics_bank(bank));
    if (rt_bench_screen_on && off - BENCH_ORIGINAL_PLAYERS * BENCH_PLAYER_BYTES < BENCH_PLAYER_BYTES)
        return rt_bench_tactics_row(root, bank, BENCH_ORIGINAL_PLAYERS) + off % BENCH_PLAYER_BYTES;
    return next;
}

/* win/bench_screen.c. The size for operator new at the five screen allocations (an expanded screen goes
 * to the zone, so every heap address of the game stays the same, Q152); a constructed screen (0x8a7440,
 * 0x8a7e00) and a destroyed one (0x8a2ca0 and its five inlined copies); a 0xf07-dword snapshot copy
 * (dwords = ecx, site = the copy's address). Each does nothing while the screen layout is off. */
uint32_t rt_bench_tactics_alloc(void);
void rt_bench_tactics_built(uint32_t root);
void rt_bench_tactics_destroyed(uint32_t root);
void rt_bench_tactics_team_copy(uint32_t dst, uint32_t src, uint32_t dwords, uint32_t site);
/* The live screen that holds this address, or 0. For the tests. */
uint32_t rt_bench_tactics_screen_of(uint32_t addr);

_Static_assert(BENCH_PLAYER_BANK + 2 * BENCH_ORIGINAL_PLAYERS * BENCH_PLAYER_BYTES == BENCH_ORIGINAL_BANK_END,
               "original match-player bank geometry");
_Static_assert(BENCH_ORIGINAL_MARKS_END - BENCH_ORIGINAL_MARKS == 2 * BENCH_ORIGINAL_PLAYERS,
               "original penalty marks geometry");
_Static_assert(BENCH_TACTICS_ROSTER + 4 * BENCH_ORIGINAL_PLAYERS == BENCH_TACTICS_ROSTER_END,
               "original tactics selection pointer roster");
_Static_assert(BENCH_TACTICS_BANK_0 + BENCH_ORIGINAL_PLAYERS * BENCH_PLAYER_BYTES == BENCH_TACTICS_BANK_END_0 &&
               BENCH_TACTICS_BANK_1 + BENCH_ORIGINAL_PLAYERS * BENCH_PLAYER_BYTES == BENCH_TACTICS_BANK_END_1 &&
               BENCH_TACTICS_BANK_2 + BENCH_ORIGINAL_PLAYERS * BENCH_PLAYER_BYTES == BENCH_TACTICS_BANK_END_2,
               "original tactics match-player banks");
_Static_assert(BENCH_TACTICS_TEAM_0 + BENCH_TACTICS_TEAM_BANK == BENCH_TACTICS_BANK_0 &&
               BENCH_TACTICS_TEAM_1 + BENCH_TACTICS_TEAM_BANK == BENCH_TACTICS_BANK_1 &&
               BENCH_TACTICS_TEAM_2 + BENCH_TACTICS_TEAM_BANK == BENCH_TACTICS_BANK_2 &&
               BENCH_TACTICS_TEAM_0 + BENCH_TACTICS_TEAM_BYTES == BENCH_TACTICS_TEAM_1 &&
               BENCH_TACTICS_TEAM_1 + BENCH_TACTICS_TEAM_BYTES == BENCH_TACTICS_TEAM_2 &&
               0xf07 * 4 + 3 == BENCH_TACTICS_TEAM_BYTES,
               "three Tactics_Team_Data of 0x3c1f bytes, each copied as 0xf07 dwords, a word and a byte");
_Static_assert(BENCH_TACTICS_EXT >= BENCH_TACTICS_BYTES && BENCH_TACTICS_EXPANDED_BYTES == 0xe4a8,
               "the screen extension follows every original field");
_Static_assert(2 + BENCH_ORIGINAL_PLAYERS * 4 == BENCH_SELECTION_METADATA,
               "selection metadata follows the named players");
_Static_assert(BENCH_SELECTION_UNDO_START + 16 * BENCH_SELECTION_UNDO_BYTES == BENCH_SELECTION_UNDO_END,
               "sixteen original selection undo buffers");
_Static_assert(BENCH_ENGINE_ROWS * BENCH_PLAYER_BYTES % 8 == 0 && BENCH_ENGINE_BANK >= BENCH_ORIGINAL_ENGINE_BYTES,
               "the moved bank keeps side*stride/8 forms and follows the original engine");
_Static_assert((BENCH_SELECTION_BYTES + 6 * 4) % 4 == 1,
               "selection record copy retains its final byte");
_Static_assert(BENCH_MATCH_MAN_RECORD + BENCH_SELECTION_BYTES == 0xd0,
               "MATCH_MAN holds exactly one original selection record");
#endif
