/* Daily invariant checks (checks_core.h). Each check tests one data state that an earlier fault left in the game
 * before its error box or stall came, often weeks later. The fault ids are the rows of docs/faults/faults.tsv; the
 * research note docs/research/2026-12-05-daily-checks.md gives the cause of each.
 *
 * The fields, as the original reads them:
 * - Club records [0xae23b4], 0x245 bytes, count [0xae235c]; the national sides are the last 2 * [0xae2350] rows (the
 *   senior and under-21 sides, tier_a.c). +0 the id (= row), +0x53 nation (NULL: none, VIRTUAL_STAFF top-up test
 *   0x90db33), +0x57 division record (comp_util_is_league_division 0x4b0765), +0xd7 the squad, 50 staff pointers
 *   (MATCH_MAN::pick_team duplicate test 0x6dd3c1, slot count 0x90d43a..0x90d469).
 * - Staff records [0xae23bc], 0x6e bytes, count [0xae2364]; +0 id, +0x1a and +0x1e the nations, +0x39 the club. A
 *   virtual player has an id at or above the count (0x90d4f0 adds, 0x90d6b0 removes).
 * - The contract links [0xae2d0c] + id * 79: +0 main, +4 loan contract index, -1 none (sign_loan_contract
 *   0x4d0444..0x4d0467, end_loan 0x4d0857..0x4d088b). The contracts [[0xae1050]] + index * 0x50, +4 the club id.
 * - g_discipline [0xae28f0]: +0xc the international ban index, s16 count +0x12, entries of 8 bytes (staff id,
 *   nation key), filed under the first nation's key (0x556c10..0x556c43), searched under +0x1a and +0x1e by
 *   Discipline::release_ban 0x556d00 (box 0x556dcf).
 * - Competition objects [0xadadfc][record id], [0xadadf8] slots: +4 record (+0 its id), +0xc stage array, +0x2c stage
 *   count, +0x30 the current stage (League::add_result 0x685ddb), +0x3e s16 clubs, +0x40 s16 year, +0x43 type (1 cup,
 *   2 league; 0x4b0749), +0x44 the stage byte (0xff: stages; 0x685dc4), +0x45 made, +0xa7 s16 matches a club
 *   (League::check_complete 0x689b1d), +0xb1 the table, rows of 0x3b bytes with the club at +0 and s8 played at +0x11
 *   (0x689b47..0x689b64), +0xdd complete (0x689b01). A cup's entrant list is +0xee with its s16 count at +0xf2
 *   (Cup::process_fixture's tie search; GreCup 0x5e9a80 sets 0x2c).
 * - League table entries 0xb63d60, 35 of 0x48 bytes: +0 nation, +0xc comp count, +0x10 comp array, +0x35 s16 season
 *   year (game_season_update_pass 0x5d5c0f); nation +0x11c the selected flag (0x5d5be5).
 * - Fixture store [0xae2a58]: year blocks in a ring (+0x112c next, +0x1130 s16 year); block + (day * 3 + slice) * 4
 *   the type lists of a slice, [0xb64738] types; a list's first node at +2, node +0 the fixture, +6 next
 *   (fix_man_get_fixture_list_for_date 0x5ae6a0, foreign.c). Fixture +0x14 record, +0x1c and +0x20 the home and away
 *   clubs (FIXTURE_MANAGER::collect_day_clashes 0x5ade7b..0x5ade9f), +0x42 stage, +0x43 result (-1 unplayed).
 * - Club key ids 0x9d00a4..0x9d0524 (without 0x9d0300 and 0x9d034c) and 0xb63c9c..0xb63d00: club rows, -1 for none
 *   (remap_club_key_id 0x60ba80, original_faults.c group club_keys). */
#include "checks_core.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

const char *const checks_names[] = {
    "squad_twice",          /* 0  F001 F002 F022 F023: one player in two squad slots (match_man 1225, news 7797) */
    "squad_virtual",        /* 1  F004: a virtual player left in an AI club's squad that no person views */
    "squad_no_club",        /* 2  F001: a squad of a club in a division holds a player whose club (+0x39) is empty */
    "division_no_nation",   /* 3  F084 F085: a club in a division that plays (a league object) with no nation (virtual_staff 195) */
    "contract_loan_only",   /* 4  F017: a loan contract with no main contract (contract_manager 5941) */
    "contract_no_club",     /* 5  F018: a main contract and no club (Database 17353) */
    "contract_club_id",     /* 6  F018: a main contract whose club id is not a club */
    "ban_nation",           /* 7  F019: a ban index entry under neither of the player's nations (discipline 1149) */
    "table_club",           /* 8  F024 F058 F092: a filled table with an empty row, or a row that is not a club */
    "table_twice",          /* 9  F042 F037: one club in two rows of a table */
    "table_count",          /* 10 F024..F028 F031 F050: a division holds fewer clubs than its table's rows (not a joint table) */
    "league_one_club",      /* 11 F047: a league or group of one club, 0 matches a club (league_stage 533) */
    "stage_index",          /* 12 F045: the current stage outside the stage array, or no stage object */
    "fixture_no_club",      /* 13 F067 F068: an unplayed fixture of the next 7 days with no home or away club */
    "fixture_stage",        /* 14 F044: a fixture's stage above the league's current stage (league 3214) */
    "cup_entrant_twice",    /* 15 F053 F054: one club twice in a cup's entrant list (Cup 1187) */
    "key_club_row",         /* 16 F083: a club key id past the club table (Database 13126) */
    "edition_behind",       /* 17 F036 F040 F041 F042: an open league edition of a selected nation 2 or more seasons behind */
    "loan_own_club",        /* 18 F002: a loan contract with the club of the main contract (the player sits in its
                             *    squad twice: new games of 2017, 2018, 2019 and 2025 in the H4 fan-out) */
};
const int checks_count = (int)(sizeof checks_names / sizeof checks_names[0]);

#define MAX_CLUBS 200000
#define MAX_STAFF 1000000
#define MAX_RECORDS 4096
#define MAX_ROWS 400
#define SQUAD 50

static const ChecksMem *C;
static int failures;
static uint32_t club_base, club_count, national_from, staff_base, staff_count;
static int records[MAX_RECORDS];             /* clubs a division record holds (+0x57) */
static uint32_t seen[MAX_CLUBS];             /* the stamp of the last list that held the club */
static uint32_t stamp;

static uint32_t r32(uint32_t a)
{
    if ((uint64_t)a + 4 > C->size) return 0;
    uint32_t v;
    memcpy(&v, C->m + a, 4);
    return v;
}

static int r16(uint32_t a)
{
    if ((uint64_t)a + 2 > C->size) return 0;
    int16_t v;
    memcpy(&v, C->m + a, 2);
    return v;
}

static uint8_t r8(uint32_t a) { return (uint64_t)a < C->size ? C->m[a] : 0; }

static int readable(uint32_t p) { return p >= 0x10000u && (uint64_t)p + 0x100 <= C->size && p < 0xfff00000u; }

static void fail(const char *name, uint64_t key, const char *fmt, ...)
{
    char detail[400];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(detail, sizeof detail, fmt, ap);
    va_end(ap);
    failures++;
    if (C->fail) C->fail(C->ctx, name, key, detail);
}

static uint64_t key2(uint32_t a, uint32_t b) { return (uint64_t)a << 32 | b; }

/* The row of a club pointer, or -1 when it is not a club record. */
static int club_row(uint32_t p)
{
    if (!club_base || p < club_base || (p - club_base) % CHK_CLUB_SIZE) return -1;
    uint32_t i = (p - club_base) / CHK_CLUB_SIZE;
    return i < club_count && r32(p) == i ? (int)i : -1;
}

/* The name of a record (club +4, competition record +4), printable. */
static const char *name_at(uint32_t a, char *out)
{
    int n = 0;
    for (; n < 50 && readable(a); n++) {
        uint8_t ch = r8(a + (uint32_t)n);
        if (!ch) break;
        out[n] = ch >= 32 && ch < 127 ? (char)ch : '?';
    }
    out[n] = 0;
    return out;
}

static int on(uint32_t mask, int bit) { return (mask >> bit) & 1u; }

static uint32_t comp_of(uint32_t rec_id);

/* The contract clubs of a staff member, for the detail: main and loan contract club ids, -1 for none. */
static void contract_clubs(uint32_t id, int32_t *main_club, int32_t *loan_club)
{
    uint32_t links = r32(CHK_LINKS), mgr = r32(CHK_CONTRACTS), table = readable(mgr) ? r32(mgr) : 0;
    *main_club = *loan_club = -1;
    if (!readable(links) || !readable(table) || id >= staff_count) return;
    int32_t c[2] = {(int32_t)r32(links + id * CHK_LINK_SIZE), (int32_t)r32(links + id * CHK_LINK_SIZE + 4)};
    if (c[0] >= 0) *main_club = (int32_t)r32(table + (uint32_t)c[0] * CHK_CONTRACT_SIZE + 4);
    if (c[1] >= 0) *loan_club = (int32_t)r32(table + (uint32_t)c[1] * CHK_CONTRACT_SIZE + 4);
}

/* 1 when a human manages the club: the humans are the last 16 staff ids (holiday_next.c), +0x39 their club. */
static int human_club(uint32_t club)
{
    for (uint32_t id = staff_count > 16 ? staff_count - 16 : 0; id < staff_count; id++)
        if (r32(staff_base + id * CHK_STAFF_SIZE + 0x39) == club) return 1;
    return 0;
}

/* The clubs whose squads VIRTUAL_STAFF tops up for a person who views them. The squad list builder 0x4841d0 calls
 * VIRTUAL_STAFF::fill_viewed_club_squad 0x90d4f0 (this [0xde2f70], call at 0x484215) for any club a screen lists,
 * an AI club too. 0x90d4f0 keeps the club in its slot (+0x18, the human's slot or 16) with virtual ids from
 * count + (slot + 36) * 25 (0x90e760), and frees the slot's previous club (0x90d860, or 0x90e9a0 when a fixture or
 * another slot still holds it). No screen exit frees it. A fixture's release 0x90d6b0 renumbers a viewed club's
 * virtual players into its view range (0x90e9a0) and keeps them. Only the next view and a signing (0x90d860 from
 * 0x4cf720, 0x4d01e0, 0x8c9720) free them. So the last AI club a person viewed keeps them in the original too. */
static int viewed_club(uint32_t club)
{
    uint32_t vs = r32(CHK_VIRTUAL);
    if (!readable(vs)) return 0;
    for (uint32_t k = 0; k < CHK_VIEWED_SLOTS; k++)
        if (r32(vs + 0x18 + 4 * k) == club) return 1;
    return 0;
}

/* Clubs: squads, nations, division counts. */
static void check_clubs(uint32_t mask)
{
    char nm[52];
    memset(records, 0, sizeof records);
    for (uint32_t i = 0; i < club_count; i++) {
        uint32_t club = club_base + i * CHK_CLUB_SIZE;
        uint32_t div = r32(club + 0x57);
        if (readable(div)) {
            uint32_t id = r32(div);
            if (id < MAX_RECORDS) records[id]++;
            /* A Lower Division (key [0x9cf764], the turbo's test at 0x5cdd46) holds the clubs with no league: it plays
             * no fixture, so a club there needs no nation (38 such clubs in the 2016 to 2026 checkpoints). */
            /* Only a division that plays: one with a league object. Record 433 of the 2024 and 2025 games holds 370
             * clubs of many nations and has none (fan-out 2, AD Esposende and Oriental Dragon). */
            if (on(mask, 3) && !r32(club + 0x53) && i < national_from && id != r32(CHK_KEY_LOWER) && id < MAX_RECORDS &&
                comp_of(id) && r8(comp_of(id) + 0x43) == 2)
                fail("division_no_nation", key2(i, 0), "club %u '%s' is in division record %u and has no nation", i,
                     name_at(club + 4, nm), id);
        }
        uint32_t slot[SQUAD];
        for (int k = 0; k < SQUAD; k++) slot[k] = r32(club + 0xd7 + 4u * (uint32_t)k);
        for (int k = 0; k < SQUAD; k++) {
            uint32_t p = slot[k];
            if (!p) continue;
            if (on(mask, 0))
                for (int j = k + 1; j < SQUAD; j++)
                    if (slot[j] == p) {
                        int32_t mc, lc;
                        contract_clubs(r32(p), &mc, &lc);
                        fail("squad_twice", key2(i, r32(p)), "club %u '%s' holds staff %u in slots %d and %d (his club "
                             "%d, main contract club %d, loan contract club %d)", i, name_at(club + 4, nm), r32(p), k,
                             j, club_row(r32(p + 0x39)), mc, lc);
                        break;
                    }
            if (!readable(p)) continue;
            uint32_t id = r32(p);
            /* VIRTUAL_STAFF tops up the squad of the club a human views (0x90d4f0, picker.c): Arsenal, the soak's
             * club, holds two on the first day of each new game, and an AI club that a screen lists keeps them until
             * the next view (viewed_club). Only a virtual player of a club in no viewed slot is the fault. */
            if (id >= staff_count) {
                if (on(mask, 1) && !human_club(club) && !viewed_club(club))
                    fail("squad_virtual", key2(i, id), "club %u '%s' slot %d holds virtual player %u (staff count %u)",
                         i, name_at(club + 4, nm), k, id, staff_count);
                continue;
            }
            /* Clubs in a division only: the MLS All-Star sides (no division) keep last summer's picks, some of
             * them released since (fan-out leg 2017), and national sides take players with no club. */
            if (on(mask, 2) && i < national_from && readable(div) && !r32(p + 0x39))
                fail("squad_no_club", key2(i, id), "club %u '%s' slot %d holds staff %u, whose club is empty", i,
                     name_at(club + 4, nm), k, id);
        }
    }
}

/* Staff: contracts. */
static void check_staff(uint32_t mask)
{
    uint32_t links = r32(CHK_LINKS), mgr = r32(CHK_CONTRACTS), table = readable(mgr) ? r32(mgr) : 0;
    if (!readable(links) || !staff_base) return;
    for (uint32_t id = 0; id < staff_count; id++) {
        uint32_t row = staff_base + id * CHK_STAFF_SIZE, link = links + id * CHK_LINK_SIZE;
        int32_t main = (int32_t)r32(link), loan = (int32_t)r32(link + 4);
        if (on(mask, 18) && loan >= 0 && main >= 0 && readable(table) &&
            r32(table + (uint32_t)main * CHK_CONTRACT_SIZE + 4) == r32(table + (uint32_t)loan * CHK_CONTRACT_SIZE + 4))
            fail("loan_own_club", key2(id, (uint32_t)loan), "staff %u has main contract %d and loan contract %d with the "
                 "same club %d", id, main, loan, (int32_t)r32(table + (uint32_t)main * CHK_CONTRACT_SIZE + 4));
        if (on(mask, 4) && loan >= 0 && main < 0)
            fail("contract_loan_only", key2(id, 0), "staff %u has loan contract %d and no main contract (club %d)", id,
                 loan, club_row(r32(row + 0x39)));
        if (main < 0) continue;
        if (on(mask, 5) && !r32(row + 0x39)) {
            int32_t cid = readable(table) ? (int32_t)r32(table + (uint32_t)main * CHK_CONTRACT_SIZE + 4) : -1;
            int slots = 0;
            if (cid >= 0 && (uint32_t)cid < club_count)
                for (uint32_t k = 0; k < SQUAD; k++) slots += r32(club_base + (uint32_t)cid * CHK_CLUB_SIZE + 0xd7 + 4 * k) == row;
            fail("contract_no_club", key2(id, 0), "staff %u has main contract %d with club %d, in %d of its squad slots, "
                 "and no club", id, main, cid, slots);
        }
        if (on(mask, 6) && readable(table)) {
            int32_t cid = (int32_t)r32(table + (uint32_t)main * CHK_CONTRACT_SIZE + 4);
            if (cid < 0 || (uint32_t)cid >= club_count)
                fail("contract_club_id", key2(id, (uint32_t)main), "staff %u main contract %d names club id %d (clubs %u)",
                     id, main, cid, club_count);
        }
    }
}

static int32_t nation_key(uint32_t nation) { return readable(nation) ? (int32_t)r32(nation) : -1; }

/* The international ban index of g_discipline. */
static void check_bans(void)
{
    uint32_t d = r32(CHK_DISCIPLINE);
    if (!readable(d)) return;
    uint32_t index = r32(d + 0xc);
    int n = r16(d + 0x12);
    for (int i = 0; readable(index) && i < n && i < 100000; i++) {
        uint32_t e = index + 8u * (uint32_t)i, id = r32(e);
        int32_t key = (int32_t)r32(e + 4);
        if (id >= staff_count) {
            fail("ban_nation", key2(id, (uint32_t)key), "ban entry %d names staff %u (staff count %u)", i, id, staff_count);
            continue;
        }
        uint32_t row = staff_base + id * CHK_STAFF_SIZE;
        int32_t a = nation_key(r32(row + 0x1a)), b = nation_key(r32(row + 0x1e));
        if (key != a && key != b)
            fail("ban_nation", key2(id, (uint32_t)key), "ban entry %d of staff %u is under nation %d, his nations are %d "
                 "and %d", i, id, key, a, b);
    }
}

/* One league table (a competition or a stage of type 2): its rows. */
static void check_table(uint32_t o, uint32_t mask, uint32_t rec_id, int stage)
{
    char nm[52];
    if (r8(o + 0x43) != 2) return;
    uint32_t rows = r32(o + 0xb1);
    int n = r16(o + 0x3e);
    if (!readable(rows) || n <= 0 || n > MAX_ROWS) return;
    /* A table of empty rows is not filled yet (a stage before its draw, record 437 in the calibration run): only a
     * table that holds a club and an empty row, or a row that is neither a club nor empty, is a fault. */
    int filled = 0;
    for (int i = 0; i < n && !filled; i++) filled = club_row(r32(rows + 0x3bu * (uint32_t)i)) >= 0;
    if (!filled) return;
    stamp++;
    for (int i = 0; i < n; i++) {
        uint32_t club = r32(rows + 0x3bu * (uint32_t)i);
        int row = club_row(club);
        if (row < 0) {
            if (on(mask, 8))
                fail("table_club", key2(rec_id, ((uint32_t)stage + 1) << 16 | (uint32_t)i),
                     "%s record %u stage %d row %d of %d holds %08x, not a club", name_at(r32(o + 4) + 4, nm), rec_id,
                     stage, i, n, club);
            continue;
        }
        if (row < MAX_CLUBS && seen[row] == stamp) {
            if (on(mask, 9))
                fail("table_twice", key2(rec_id, ((uint32_t)stage + 1) << 16 | (uint32_t)row),
                     "%s record %u stage %d holds club %d twice (row %d)", name_at(r32(o + 4) + 4, nm), rec_id, stage,
                     row, i);
        } else if (row < MAX_CLUBS) {
            seen[row] = stamp;
        }
    }
    /* The ranking stage of the runners-up of the European Championship qualifying (stage 8, season_intl_euroq.c,
     * 0x57ff34) has 9 or 10 clubs and 0 matches by design; only the table of one club is the fault's state. */
    if (on(mask, 11) && n == 1 && r16(o + 0xa7) == 0)
        fail("league_one_club", key2(rec_id, (uint32_t)stage + 1), "%s record %u stage %d: 1 club and 0 matches a "
             "club", name_at(r32(o + 4) + 4, nm), rec_id, stage);
}

static uint32_t comp_of(uint32_t rec_id)
{
    uint32_t table = r32(CHK_COMP_TABLE);
    int32_t slots = (int32_t)r32(CHK_COMP_SLOTS);
    if (!readable(table) || (int32_t)rec_id >= slots || rec_id >= MAX_RECORDS) return 0;
    uint32_t o = r32(table + 4u * rec_id);
    return readable(o) ? o : 0;
}

/* Competitions: tables, stages, division counts, cup entrant lists. */
static void check_comps(uint32_t mask)
{
    char nm[52];
    int32_t slots = (int32_t)r32(CHK_COMP_SLOTS);
    for (int32_t id = 0; id < slots && id < MAX_RECORDS; id++) {
        uint32_t o = comp_of((uint32_t)id);
        if (!o) continue;
        uint8_t type = r8(o + 0x43);
        check_table(o, mask, (uint32_t)id, -1);
        int32_t count = (int32_t)r32(o + 0x2c), cur = (int32_t)r32(o + 0x30);
        uint32_t stages = r32(o + 0xc);
        for (int32_t s = 0; type == 2 && readable(stages) && s < count && s < 64; s++) {
            uint32_t st = r32(stages + 4u * (uint32_t)s);
            if (readable(st)) check_table(st, mask, (uint32_t)id, s);
        }
        if (on(mask, 12) && type == 2 && count > 0 && count <= 64) {
            /* The bound is the stage array, not +0x2c: League::update_for_date calls stages 0 to +0x30 (0x6848ee..
             * 0x684901, 0x6849b3..0x6849cf), and League::save and load go to +0x30 too (0x689912..0x6899f1,
             * 0x68900d). The Eerste Divisie with six periods keeps +0x2c 6 and its play-off at stages 6 and 7 (F124). */
            int32_t room = C->stage_slots ? (int32_t)C->stage_slots(C->ctx, o, (uint32_t)count) : count;
            if (cur >= room || cur < -1)
                fail("stage_index", key2((uint32_t)id, (uint32_t)cur), "%s record %d: current stage %d of %d stages",
                     name_at(r32(o + 4) + 4, nm), id, cur, room);
            else if (cur >= 0 && !readable(r32(stages + 4u * (uint32_t)cur)))
                fail("stage_index", key2((uint32_t)id, (uint32_t)cur), "%s record %d: current stage %d has no object",
                     name_at(r32(o + 4) + 4, nm), id, cur);
        }
        uint32_t rows = r32(o + 0xb1);
        int n = r16(o + 0x3e);
        uint32_t rec = r32(o + 4);
        if (on(mask, 10) && type == 2 && r32(o + 0x45) && !r32(o + 0xdd) && readable(rows) && n > 0 && n <= MAX_ROWS &&
            readable(rec) && r32(rec) == (uint32_t)id) {
            /* Fewer only: a division of groups or zones (Brazilian Serie C, Belgian Third Division, Ykkonen, Russian
             * Second League B in the calibration run) holds more clubs than the one table of its object. */
            /* A joint table holds clubs of another division by design (the J2/J3 100 Year Vision League of 2026: 40
             * rows, 20 clubs of J2 and 20 of J3, fan-out leg 2025): left out. */
            uint32_t first = r32(rows);
            int joint = 0;
            for (int i = 0; i < n && !joint; i++) {
                uint32_t c = r32(rows + 0x3bu * (uint32_t)i), d = club_row(c) >= 0 ? r32(c + 0x57) : 0;
                joint = readable(d) && d != rec && r32(d) != r32(CHK_KEY_LOWER);
            }
            if (!joint && club_row(first) >= 0 && r32(first + 0x57) == rec && records[id] < n)
                fail("table_count", key2((uint32_t)id, (uint32_t)records[id]), "%s record %d: table of %d clubs, the "
                     "division holds %d", name_at(rec + 4, nm), id, n, records[id]);
        }
        if (on(mask, 15) && type == 1) {
            uint32_t list = r32(o + 0xee);
            int e = r16(o + 0xf2);
            if (!readable(list) || e <= 1 || e > 1024) continue;
            int clubs = 1;
            for (int i = 0; i < e && clubs; i++) {
                uint32_t p = r32(list + 4u * (uint32_t)i);
                if (p && club_row(p) < 0) clubs = 0;       /* not a list of clubs (the World Cup's pots) */
            }
            if (!clubs) continue;
            stamp++;
            for (int i = 0; i < e; i++) {
                int row = club_row(r32(list + 4u * (uint32_t)i));
                if (row < 0 || row >= MAX_CLUBS) continue;
                if (seen[row] == stamp)
                    fail("cup_entrant_twice", key2((uint32_t)id, (uint32_t)row), "%s record %d: club %d twice in the "
                         "entrant list of %d (place %d)", name_at(rec + 4, nm), id, row, e, i);
                seen[row] = stamp;
            }
        }
    }
}

/* Fixtures of today and the next 7 days of the year block in memory. */
static void check_fixtures(uint32_t mask)
{
    char nm[52];
    int today = r16(CHK_GAME_DATE), year = r16(CHK_GAME_DATE + 2);
    uint32_t block = r32(CHK_FIXTURES);
    int n = 0;
    while (readable(block) && n++ < 100 && r16(block + 0x1130) != year) block = r32(block + 0x112c);
    if (!readable(block) || r16(block + 0x1130) != year) return;
    int types = (int8_t)r8(CHK_FIX_TYPES);
    if (types < 1 || types > 40) return;
    for (int d = today; d < today + 8 && d < 366; d++)
        for (uint32_t slice = 0; slice < 3; slice++) {
            uint32_t lists = r32(block + ((uint32_t)d * 3 + slice) * 4);
            for (int t = 0; readable(lists) && t < types; t++) {
                uint32_t list = r32(lists + 4u * (uint32_t)t);
                uint32_t node = readable(list) ? r32(list + 2) : 0;
                for (int k = 0; readable(node) && k < 4000; node = r32(node + 6), k++) {
                    uint32_t f = r32(node);
                    if (!readable(f) || (int8_t)r8(f + 0x43) >= 0) continue;
                    uint32_t h = r32(f + 0x1c), w = r32(f + 0x20), rec = r32(f + 0x14);
                    uint32_t rid = readable(rec) ? r32(rec) : 0xffffffffu;
                    if (on(mask, 13) && (club_row(h) < 0 || club_row(w) < 0))
                        fail("fixture_no_club", key2(f, 0), "fixture %08x of %s (record %d) on day %d of %d: home %08x "
                             "(club %d), away %08x (club %d)", f, readable(rec) ? name_at(rec + 4, nm) : "?", (int)rid,
                             d, year, h, club_row(h), w, club_row(w));
                    uint32_t o = comp_of(rid);
                    uint8_t st = r8(f + 0x42);
                    /* A cup's stage is checked past its stage count too: a draw ahead of +0x30 is not a fault. */
                    int type = o ? r8(o + 0x43) : 0;
                    if (on(mask, 14) && o && (type == 2 || (type == 1 && (int8_t)st >= (int32_t)r32(o + 0x2c))) &&
                        r8(o + 0x44) == 0xff && st != 0xff && (int8_t)st > (int32_t)r32(o + 0x30))
                        fail("fixture_stage", key2(f, st), "fixture %08x of %s (record %u) on day %d of %d: stage %d, the "
                             "competition's current stage %d", f, name_at(rec + 4, nm), rid, d, year, (int8_t)st,
                             (int32_t)r32(o + 0x30));
                }
            }
        }
}

static void check_keys(void)
{
    for (uint32_t k = CHK_KEYS_FIRST; k <= CHK_KEYS2_LAST; k += 4) {
        if (k > CHK_KEYS_LAST && k < CHK_KEYS2_FIRST) k = CHK_KEYS2_FIRST;
        if (k == 0x9d0300u || k == 0x9d034cu) continue;
        int32_t row = (int32_t)r32(k);
        if (row != -1 && (row < 0 || (uint32_t)row >= club_count))
            fail("key_club_row", key2(k, (uint32_t)row), "club key %#x holds row %d (clubs %u)", k, row, club_count);
    }
}

/* Leagues of the selected nations whose edition year (+0x40) is 2 or more seasons below the entry's year (+0x35). */
static void check_editions(void)
{
    char nm[52];
    for (int e = 0; e < CHK_ENTRY_COUNT; e++) {
        uint32_t entry = CHK_ENTRIES + (uint32_t)e * CHK_ENTRY_SIZE, nation = r32(entry);
        if (!readable(nation) || !r8(nation + 0x11c)) continue;
        int season = r16(entry + 0x35);
        uint32_t arr = r32(entry + 0x10);
        int32_t n = (int32_t)r32(entry + 0xc);
        for (int32_t k = 0; readable(arr) && k < n && k < 256; k++) {
            uint32_t o = r32(arr + 4u * (uint32_t)k);
            /* A complete edition (+0xdd) waits by design: the rules table skips a cup in the seasons it is not held
             * (season_kind_cup_breaks.c; the FAI Super Cup stays at 2001 in the soak). A stall is an open edition. */
            if (!readable(o) || r8(o + 0x43) != 2 || !r32(o + 0x45) || r32(o + 0xdd)) continue;
            int y = r16(o + 0x40);
            if (y < season - 1)
                fail("edition_behind", key2(o, (uint32_t)y), "%s (entry %d): edition %d, the entry's season %d",
                     name_at(r32(o + 4) + 4, nm), e, y, season);
        }
    }
}

int checks_run(const ChecksMem *c, uint32_t mask)
{
    C = c;
    failures = 0;
    club_base = r32(CHK_CLUBS);
    club_count = r32(CHK_CLUB_COUNT);
    staff_base = r32(CHK_STAFF);
    staff_count = r32(CHK_STAFF_COUNT);
    if (!readable(club_base) || club_count > MAX_CLUBS || !readable(staff_base) || staff_count > MAX_STAFF) return 0;
    uint32_t nations = r32(CHK_NATION_COUNT);
    national_from = 2 * nations < club_count ? club_count - 2 * nations : 0;
    if (mask & 0x1fu || on(mask, 10)) check_clubs(mask);
    if (mask & 0x70u || on(mask, 18)) check_staff(mask);
    if (on(mask, 7)) check_bans();
    if (mask & 0x9f00u) check_comps(mask);
    if (mask & 0x6000u) check_fixtures(mask);
    if (on(mask, 16)) check_keys();
    if (on(mask, 17)) check_editions();
    return failures;
}
