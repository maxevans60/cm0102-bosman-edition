/* Bench-expansion storage and indexing gate. Runs the real engine constructor,
 * destructor, player getter, pitch counter and selected tactics queries in both
 * layouts, including the tactics copy constructor and destructor. This does not
 * establish full match, selection, screen rendering or saved-game support.
 * RECOMP_BENCH_CAPACITY_TEST=1 with an isolated RECOMP_USER_DIR. */
#include "win.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int check_guard(uint32_t engine, uint32_t size)
{
    for (unsigned n = 0; n < 64; n++)
        if (rd8(g_mem, engine + size + n) != 0xcd) {
            fprintf(stderr, "FAIL: engine lifecycle wrote beyond its allocation\n");
            return 0;
        }
    return 1;
}

static void call_engine(uint32_t fn, uint32_t engine)
{
    Cpu saved = cpu;
    cpu.ecx = engine;
    rt_callback(fn, 0, NULL);
    cpu = saved;
}

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t result = rt_callback(fn, n, args);
    cpu = saved;
    return result;
}

/* Exercise the original address getter, not a host-only indexing formula. In the
 * old code away slot 0 aliases home slot 20 when a side grows to 26 players. */
static int check_player_addresses(uint32_t engine, uint32_t per_side)
{
    for (uint32_t side = 0; side < 2; side++)
        for (uint32_t slot = 0; slot < per_side; slot++) {
            uint32_t args[2] = {side, slot};
            uint32_t got = call_this(0x6c2fe0u, engine, 2, args);
            uint32_t expected = engine + rt_bench_engine_bank() + (side * per_side + slot) * 0x1beu;
            if (got != expected) {
                fprintf(stderr, "FAIL: original player getter side %u slot %u: %08x != %08x\n",
                        side, slot, got, expected);
                return 1;
            }
        }
    printf("ok: original player getter addresses both teams' %u slots without overlap\n", per_side);
    return 0;
}

static int check_pitch_counts(uint32_t engine, uint32_t per_side)
{
    for (uint32_t slot = 0; slot < per_side * 2; slot++)
        wr8(g_mem, rt_bench_match_player(engine, 0, slot) + 0x19, 0xfb);
    wr8(g_mem, rt_bench_match_player(engine, 0, per_side - 1) + 0x19, 0);
    wr8(g_mem, rt_bench_match_player(engine, 1, 0) + 0x19, 1);
    wr8(g_mem, rt_bench_match_player(engine, 1, per_side - 1) + 0x19, 2);
    wr8(g_mem, engine + 4, 0x7e);
    wr8(g_mem, engine + 5, 0x7e);
    for (uint32_t side = 0; side < 2; side++) {
        uint32_t got = call_this(0x6cbbb0u, engine, 1, &side) & 0xff;
        if (got != side + 1 || rd8(g_mem, engine + 4 + side) != side + 1 ||
            (side == 0 && rd8(g_mem, engine + 5) != 0x7e) || rd8(g_mem, engine + 4) != 1) {
            fprintf(stderr, "FAIL: original pitch counter side %u: count %u, expected %u\n", side, got, side + 1);
            return 1;
        }
    }
    printf("ok: pitch counting includes the last slot of both %u-player sides\n", per_side);
    return 0;
}

/* Tactics_Screen (bench_layout.h): rows 0..19 of a bank stay where the original has them, rows 20..25
 * and the roster are in the extension. The checks below fake only the screen around the original
 * methods; the rows they read are written at the addresses of the layout, never by a formula of the
 * method under test. */
static uint32_t screen_row(uint32_t screen, uint32_t bank, uint32_t row)
{
    return rt_bench_tactics_row(screen, bank, row);
}

static uint32_t screen_alloc(uint32_t fill)
{
    uint32_t size = rt_bench_tactics_bytes(), screen = rt_alloc(size + 64);
    memset(g_mem + screen, (int)fill, size);
    memset(g_mem + screen + size, 0xcd, 64);
    wr32(g_mem, screen + BENCH_TACTICS_MATCH, UINT32_MAX);   /* a fixture or live match, no saved match */
    return screen;
}

/* Every lookup runs the original screen method against records produced by the original
 * engine constructor, for the opponent (engine rows) and the own side (bank 0 of the screen). */
static int check_opponent_rows(uint32_t engine, uint32_t per_side)
{
    uint32_t screen = screen_alloc(0), output = rt_alloc(4);
    wr32(g_mem, screen + 4, engine);
    wr32(g_mem, screen + 0xde5, engine);
    for (uint32_t side = 0; side < 2; side++) {
        wr8(g_mem, screen + 0xdea, side);
        for (uint32_t slot = 0; slot < per_side; slot++) {
            uint32_t player = rt_bench_match_player(engine, side, slot);
            uint32_t args[2] = {slot, 1};
            uint32_t yellow = 1 + side * per_side + slot, red = 100 - yellow;
            wr8(g_mem, player + 0x19, 0xff);
            wr8(g_mem, player + 0x24, yellow);
            wr8(g_mem, player + 0x23, red);
            uint32_t bench = call_this(0x8aaaa0u, screen, 2, args);
            uint32_t got_yellow = call_this(0x8aabb0u, screen, 2, args) & 0xff;
            uint32_t got_red = call_this(0x8aacb0u, screen, 2, args) & 0xff;
            uint32_t pitch_args[3] = {slot, output, 1};
            wr8(g_mem, player + 0x19, slot % 11);
            wr8(g_mem, output, 0xcc);
            uint32_t on_pitch = call_this(0x8aa9d0u, screen, 3, pitch_args);
            if (bench != 1 || got_yellow != yellow || got_red != red ||
                on_pitch != 1 || rd8(g_mem, output) != slot % 11) {
                fprintf(stderr, "FAIL: opponent lookup side %u slot %u: bench %u cards %u/%u "
                        "pitch %u/%u\n", side, slot, bench, got_yellow, got_red,
                        on_pitch, rd8(g_mem, output));
                return 1;
            }
        }
    }
    /* The match flag controls whether a pending substitute is on the pitch. */
    uint32_t last = rt_bench_match_player(engine, 1, per_side - 1);
    wr8(g_mem, last + 0x19, 0xfe);
    wr8(g_mem, last + 0x1a, 7);
    uint32_t args[3] = {per_side - 1, output, 1};
    uint32_t flag = engine + 0x8eb3;   /* engine fields never move */
    wr8(g_mem, flag, 1);
    if (call_this(0x8aa9d0u, screen, 3, args)) return 1;
    wr8(g_mem, flag, 0);
    if (call_this(0x8aa9d0u, screen, 3, args) != 1 || rd8(g_mem, output) != 7) return 1;
    /* Own-side queries read the screen preview (bank 0), every row of it, rather than the
     * engine bank or the opponent's rows. */
    for (uint32_t slot = 0; slot < per_side; slot++) {
        uint32_t own = screen_row(screen, 0, slot), own_args[2] = {slot, 0};
        wr8(g_mem, own + 0x19, 0xff);
        wr8(g_mem, own + 0x24, 201 - slot);
        wr8(g_mem, own + 0x23, 150 + slot);
        if (call_this(0x8aaaa0u, screen, 2, own_args) != 1 ||
            (call_this(0x8aabb0u, screen, 2, own_args) & 0xff) != 201 - slot ||
            (call_this(0x8aacb0u, screen, 2, own_args) & 0xff) != 150 + slot) {
            fprintf(stderr, "FAIL: own-side bench/card lookup row %u of %u\n", slot, per_side);
            return 1;
        }
        wr8(g_mem, own + 0x19, slot % 11);
        args[0] = slot; args[2] = 0;
        if (call_this(0x8aa9d0u, screen, 3, args) != 1 || rd8(g_mem, output) != slot % 11) return 1;
    }
    /* Reject the first row beyond the active capacity on both sides. */
    args[0] = per_side; args[2] = 0;
    if (call_this(0x8aa9d0u, screen, 3, args)) return 1;
    args[0] = per_side; args[2] = 1;
    if (call_this(0x8aa9d0u, screen, 3, args)) return 1;
    if (!check_guard(screen, rt_bench_tactics_bytes())) return 1;
    rt_free(output);
    rt_free(screen);
    printf("ok: opponent and own-side bench, cards and pitch-position lookups cover all %u rows\n", per_side);
    return 0;
}

/* Bytes of a screen that its copy holds as well: everything from the fixture copy at +0xd92 on (the
 * match records before it have their own copy, 0x8a5010), except the original roster of an expanded
 * screen, which nothing may write. */
static int copied_byte(uint32_t at)
{
    if (at < 0xd92) return 0;
    if (rt_bench_screen_on && at >= BENCH_TACTICS_ROSTER && at < BENCH_TACTICS_ROSTER_END) return 0;
    if (at >= BENCH_TACTICS_BYTES && at < BENCH_TACTICS_EXT) return 0;
    return 1;
}

/* The back-pointer +0x19e of a row, which the MATCH_PLAYER destructor 0x6ebd60 clears. */
static int row_engine_field(uint32_t screen, uint32_t at, uint32_t per_side)
{
    for (uint32_t bank = 0; bank < 3; bank++)
        for (uint32_t row = 0; row < per_side; row++) {
            uint32_t field = screen_row(screen, bank, row) + 0x19e - screen;
            if (at - field < 4) return 1;
        }
    return 0;
}

/* Copy-construct a complete screen through the original copy constructor 0x8a7e00, then run the
 * original destructor 0x8a2ca0. The source holds distinct bytes everywhere, so a short copy, an
 * overlap, a stray write into an original field or past the allocation is observable, in every row
 * of each of the three banks and every roster entry. */
static int check_tactics_copy(uint32_t engine, uint32_t per_side)
{
    uint32_t size = rt_bench_tactics_bytes();
    if (size != (per_side == 26 ? 0xe4a8u : 0xc4e2u)) return 1;
    uint32_t src = screen_alloc(0), dst = screen_alloc(0xcd);
    rt_bench_tactics_built(src);   /* a live screen to the snapshot copies (nothing without the layout) */
    if (per_side == 26 && rt_bench_tactics_screen_of(src + BENCH_TACTICS_TEAM_2) != src) return 1;
    for (uint32_t at = 0xd92; at < size; at++) wr8(g_mem, src + at, (uint8_t)(at * 7 + at / 251));
    wr32(g_mem, src + 4, engine);
    wr32(g_mem, src + 0x10, UINT32_MAX);
    wr32(g_mem, src + 0xde5, engine);
    for (uint32_t slot = 0; slot < per_side; slot++)
        wr32(g_mem, src + rt_bench_tactics_roster() + slot * 4, 0x100000 + slot);
    for (uint32_t bank = 0; bank < 3; bank++)
        for (uint32_t slot = 0; slot < per_side; slot++) {
            uint32_t p = screen_row(src, bank, slot);
            wr8(g_mem, p + 0x19, 0xff);
            wr8(g_mem, p + 0x24, 1 + bank * 30 + slot);
            wr8(g_mem, p + 0x23, 200 - slot);
            wr32(g_mem, p + 0x69, 0x200000 + bank * 100 + slot);
            wr32(g_mem, p + 0x19e, engine);
        }
    if (call_this(0x8a7e00u, dst, 1, &src) != dst || !check_guard(dst, size)) return 1;
    if (per_side == 26 && rt_bench_tactics_screen_of(dst + 0x2735) != dst) return 1;
    for (uint32_t at = 0; at < size; at++) {
        uint8_t want = copied_byte(at) ? rd8(g_mem, src + at) : 0xcd;
        if (at >= 0xd92 && rd8(g_mem, dst + at) != want) {
            fprintf(stderr, "FAIL: tactics copy byte +%#x is %02x, not %02x (%u-row layout)\n",
                    at, rd8(g_mem, dst + at), want, per_side);
            return 1;
        }
    }
    uint32_t output = rt_alloc(4);
    for (uint32_t slot = 0; slot < per_side; slot++) {
        uint32_t args[2] = {slot, 0};
        if (call_this(0x8aaaa0u, dst, 2, args) != 1 ||
            (call_this(0x8aabb0u, dst, 2, args) & 0xff) != slot + 1 ||
            (call_this(0x8aacb0u, dst, 2, args) & 0xff) != 200 - slot ||
            call_this(0x8ab480u, dst, 2, args) != 0x200000 + slot) {
            fprintf(stderr, "FAIL: copied own-side bench/card/staff lookup slot %u of %u\n", slot, per_side);
            return 1;
        }
        uint32_t p = screen_row(dst, 0, slot);
        uint32_t pitch_args[3] = {slot, output, 0};
        wr8(g_mem, p + 0x19, slot % 11);
        wr8(g_mem, output, 0xcc);
        if (call_this(0x8aa9d0u, dst, 3, pitch_args) != 1 || rd8(g_mem, output) != slot % 11) {
            fprintf(stderr, "FAIL: copied own-side pitch lookup slot %u of %u\n", slot, per_side);
            return 1;
        }
        wr8(g_mem, p + 0x19, 0xff);
    }
    rt_free(output);
    /* queue_substitution 0x8ac100 (live match): the snapshot of team 0 into team 1 (0x8ac157), then the
     * row taken off (3) and the row brought on (the last one) of bank 0. */
    uint32_t off = 3, on = per_side - 1;
    for (uint32_t slot = 0; slot < per_side; slot++) wr8(g_mem, screen_row(dst, 1, slot) + 0x24, 0xee);
    wr8(g_mem, dst + 0x4a1f, 0);
    wr8(g_mem, screen_row(dst, 0, off) + 0x19, 4);
    wr8(g_mem, screen_row(dst, 0, on) + 0x19, 0xff);
    uint32_t queue[2] = {off, on};
    if (call_this(0x8ac100u, dst, 2, queue) != 1 || !check_guard(dst, size)) return 1;
    for (uint32_t slot = 0; slot < per_side; slot++)
        if (rd8(g_mem, screen_row(dst, 1, slot) + 0x24) != slot + 1) {
            fprintf(stderr, "FAIL: snapshot copy of team 0 missed row %u of %u\n", slot, per_side);
            return 1;
        }
    if (rd8(g_mem, dst + 0x4a1f) != 1 || rd8(g_mem, dst + 0x4a0d) != off || rd8(g_mem, dst + 0x4a16) != on ||
        rd8(g_mem, screen_row(dst, 0, off) + 0x19) != 0xff || rd8(g_mem, screen_row(dst, 0, on) + 0x19) != 0xfc ||
        rd8(g_mem, screen_row(dst, 0, on) + 0x1e) != 1) {
        fprintf(stderr, "FAIL: queue_substitution of rows %u and %u (%u-row layout)\n", off, on, per_side);
        return 1;
    }
    /* swap_slots 0x8ab7e0 without an engine: the snapshot copy 0x8ab9c6, then a formation swap. */
    wr32(g_mem, dst + 4, 0);
    for (uint32_t slot = 0; slot < per_side; slot++) wr8(g_mem, screen_row(dst, 1, slot) + 0x24, 0xee);
    uint32_t swap[3] = {0, 1, 0};
    if (call_this(0x8ab7e0u, dst, 3, swap) != 1) return 1;
    for (uint32_t slot = 0; slot < per_side; slot++)
        if (rd8(g_mem, screen_row(dst, 1, slot) + 0x24) != slot + 1) return 1;
    /* The predicted opponent: with no engine 0x8ab480 reads the roster. */
    wr32(g_mem, dst + 0xde5, engine);
    for (uint32_t slot = 0; slot < per_side; slot++) {
        uint32_t args[2] = {slot, 1};
        if (call_this(0x8ab480u, dst, 2, args) != 0x100000 + slot) {
            fprintf(stderr, "FAIL: roster entry %u of %u through get_staff_for_row\n", slot, per_side);
            return 1;
        }
    }
    uint8_t *before = malloc(size);
    memcpy(before, g_mem + dst, size);
    call_engine(0x8a2ca0u, dst);
    if (!check_guard(dst, size) || rt_bench_tactics_screen_of(dst)) return 1;
    for (uint32_t at = 0xd92; at < size; at++)
        if (row_engine_field(dst, at, per_side) ? rd8(g_mem, dst + at) != 0 : rd8(g_mem, dst + at) != before[at]) {
            fprintf(stderr, "FAIL: tactics destructor byte +%#x (%u-row layout)\n", at, per_side);
            free(before);
            return 1;
        }
    free(before);
    rt_bench_tactics_destroyed(src);
    rt_free(dst);
    rt_free(src);
    printf("ok: original tactics copy, queue, swap and destructor keep three %u-row banks and the roster\n",
           per_side);
    return 0;
}

/* Original screen methods 0x8ab480 and 0x8ab670 select a staff pointer and
 * locate the row occupying a pitch position. Exercise the inline side indexing
 * as well as the own-side preview, independently of the engine's public getter. */
static int check_screen_player_rows(uint32_t engine, uint32_t per_side)
{
    uint32_t screen = screen_alloc(0), pending = rt_alloc(4);
    wr32(g_mem, screen + 4, engine);
    wr32(g_mem, screen + 0xde5, engine);
    for (uint32_t side = 0; side < 2; side++) for (uint32_t slot = 0; slot < per_side; slot++) {
        uint32_t p = rt_bench_match_player(engine, side, slot);
        wr8(g_mem, p + 0x19, 0xff);
        wr32(g_mem, p + 0x69, 0x100000 + side * 100 + slot);
        p = screen_row(screen, 0, slot);
        wr8(g_mem, p + 0x19, 0xff);
        wr32(g_mem, p + 0x69, 0x200000 + slot);
    }
    for (int side = 1; side >= 0; side--) {
        wr8(g_mem, screen + 0xdea, side);
        for (uint32_t slot = 0; slot < per_side; slot++) {
            uint32_t args[2] = {slot, 1};
            uint32_t got = call_this(0x8ab480u, screen, 2, args);
            if (got != 0x100000 + side * 100 + slot) {
                fprintf(stderr, "FAIL: screen staff lookup side %u row %u: %08x\n", side, slot, got);
                return 1;
            }
            args[1] = 0;
            if (call_this(0x8ab480u, screen, 2, args) != 0x200000 + slot) return 1;
        }
        uint32_t last = rt_bench_match_player(engine, side, per_side - 1);
        uint32_t find[3] = {7, pending, 1};
        wr8(g_mem, last + 0x19, 7);
        wr32(g_mem, pending, 0xcdcdcdcd);
        if ((uint8_t)call_this(0x8ab670u, screen, 3, find) != per_side - 1 || rd32(g_mem, pending)) return 1;
        wr8(g_mem, last + 0x19, 0xfe);
        wr8(g_mem, last + 0x1a, 7);
        if ((uint8_t)call_this(0x8ab670u, screen, 3, find) != per_side - 1 || rd32(g_mem, pending) != 1) return 1;
        wr8(g_mem, last + 0x19, 0xff);
    }
    /* Own side: each row 19..25 found at its position, row 19 and the extension rows alike. */
    for (uint32_t slot = 19; slot < per_side; slot++) {
        uint32_t p = screen_row(screen, 0, slot), find[3] = {10, pending, 0};
        wr8(g_mem, p + 0x19, 10);
        if ((uint8_t)call_this(0x8ab670u, screen, 3, find) != slot || rd32(g_mem, pending)) return 1;
        wr8(g_mem, p + 0x19, 0xfe);
        wr8(g_mem, p + 0x1a, 10);
        if ((uint8_t)call_this(0x8ab670u, screen, 3, find) != slot || rd32(g_mem, pending) != 1) return 1;
        wr8(g_mem, p + 0x19, 0xff);
    }
    if (!check_guard(screen, rt_bench_tactics_bytes())) return 1;
    rt_free(pending); rt_free(screen);
    printf("ok: screen staff pointers and position searches reach all %u rows of either side\n", per_side);
    return 0;
}

static int check_layout(int expanded)
{
    rt_bench_engine_on = rt_bench_screen_on = expanded;
    rt_bench_cap = expanded ? 15 : 9;   /* the expanded checks cover a bench of 15 */
    uint32_t count = 2 * rt_bench_engine_rows(), size = rt_bench_engine_bytes();
    uint32_t bank = rt_bench_engine_bank(), marks = rt_bench_engine_marks();
    /* Assert the requested capacity independently of the implementation's getters. */
    if (count != (expanded ? 56u : 40u) || size != (expanded ? 0x15808u : 0xf63bu) ||
        bank != (expanded ? 0xf640u : 0x4796u)) {
        fprintf(stderr, "FAIL: requested %s layout, got %u player records, %#x bytes\n",
                expanded ? "28-row" : "20-row", count, size);
        return 1;
    }
    /* The moved bank and marks must lie after every original field and inside the allocation. */
    if (expanded && (bank < BENCH_ORIGINAL_ENGINE_BYTES || bank + count * BENCH_PLAYER_BYTES > marks ||
                     marks + count > size)) return 1;
    uint32_t engine = rt_alloc(size + 64);
    memset(g_mem + engine, 0, size);
    memset(g_mem + engine + size, 0xcd, 64);
    call_engine(0x6b7e50u, engine);
    if (!check_guard(engine, size)) return 1;
    for (uint32_t slot = 0; slot < count; slot++) {
        uint32_t player = engine + bank + slot * BENCH_PLAYER_BYTES;
        if (rd8(g_mem, player + 0x19) != 0xfb || rd32(g_mem, player + 0x69) != 0) {
            fprintf(stderr, "FAIL: match-player bank slot %u of %u not initialized "
                    "(status=%02x person=%08x)\n", slot, count,
                    rd8(g_mem, player + 0x19), rd32(g_mem, player + 0x69));
            return 1;
        }
        wr32(g_mem, player + 0x19e, engine); /* destructor must clear every back-pointer */
    }
    /* The constructor must not build players in the original bank region any more. */
    for (uint32_t at = BENCH_PLAYER_BANK; expanded && at < BENCH_ORIGINAL_BANK_END; at++)
        if (rd8(g_mem, engine + at)) {
            fprintf(stderr, "FAIL: expanded engine constructor wrote the original bank at +%#x\n", at);
            return 1;
        }
    uint32_t rows = rt_bench_engine_rows(), named = rt_bench_players_per_side();
    if (check_player_addresses(engine, rows) || check_pitch_counts(engine, rt_bench_engine_loop_rows()) ||
        check_tactics_copy(engine, named) || check_opponent_rows(engine, named) ||
        check_screen_player_rows(engine, named)) return 1;
    call_engine(0x6b97a0u, engine);
    if (!check_guard(engine, size)) return 1;
    for (uint32_t slot = 0; slot < count; slot++)
        if (rd32(g_mem, engine + bank + slot * BENCH_PLAYER_BYTES + 0x19e)) {
            fprintf(stderr, "FAIL: destructor did not clear match-player slot %u of %u\n", slot, count);
            return 1;
        }
    rt_free(engine);
    printf("ok: %s layout constructed and destroyed %u players; allocation guards intact\n",
           expanded ? "expanded" : "original", count);
    return 0;
}

int bench_capacity_self_test(void)
{
    int result = check_layout(0);
    if (!result) result = check_layout(1);
    rt_bench_engine_on = rt_bench_screen_on = 0;
    rt_bench_cap = 9;
    return result;
}

/* Loaded-world gate for the ordinary (not copy) tactics constructor. The world
 * itself stays on the original layout; only the short-lived test screen uses the
 * expanded layout. No test screen is applied and no test game is saved. */
static uint32_t probe_club(int human)
{
    uint32_t clubs = rd32(g_mem, 0xae23b4), count = rd32(g_mem, 0xae235c);
    for (uint32_t n = 0; n < count; n++) {
        uint32_t club = clubs + n * 0x245, players = 0;
        for (uint32_t slot = 0; slot < 50; slot++) {
            uint32_t staff = rd32(g_mem, club + 0xd7 + slot * 4);
            if (staff && rd32(g_mem, staff + 0x61)) players++;
        }
        if (players < 15) continue;
        uint32_t args[5] = {club, 0, 1, 0, 0};
        if (!!call_this(0x600a50u, 0, 5, args) == human) return club;
    }
    return 0;
}

static int check_primary_screen(uint32_t club, int expanded)
{
    rt_bench_engine_on = rt_bench_screen_on = expanded;
    uint32_t per_side = expanded ? 26 : 20, size = rt_bench_tactics_bytes();
    uint32_t screen = rt_alloc(size + 64);
    memset(g_mem + screen, 0xcd, size + 64);
    uint32_t args[6] = {club, 0, 0, 0, 0xffffffffu, 0};
    if (call_this(0x8a7440u, screen, 6, args) != screen || rt_unwinding || !check_guard(screen, size)) return 1;
    if (rd32(g_mem, screen) != club || rd32(g_mem, screen + 4)) return 1;
    if (expanded && rt_bench_tactics_screen_of(screen + BENCH_TACTICS_TEAM_1) != screen) {
        fprintf(stderr, "FAIL: normal tactics constructor did not register its screen\n");
        return 1;
    }
    for (uint32_t bank = 0; bank < 3; bank++)
        for (uint32_t slot = 0; slot < per_side; slot++) {
            uint32_t p = screen_row(screen, bank, slot);
            if (rd8(g_mem, p + 0x19) != 0xfb || rd32(g_mem, p + 0x19e)) {
                fprintf(stderr, "FAIL: normal tactics constructor snapshot %u slot %u of %u "
                        "(status %02x engine %08x)\n", bank, slot, per_side,
                        rd8(g_mem, p + 0x19), rd32(g_mem, p + 0x19e));
                return 1;
            }
            wr32(g_mem, p + 0x19e, 0x5a5a5a5a);   /* the destructor must clear every row */
        }
    /* Prediction clears every unfilled slot of the roster, even when the next
     * fixture supplies fewer players. The added entries must never retain poison. */
    for (uint32_t slot = 20; slot < per_side; slot++)
        if (rd32(g_mem, screen + rt_bench_tactics_roster() + slot * 4)) {
            fprintf(stderr, "FAIL: normal tactics constructor did not clear roster slot %u\n", slot);
            return 1;
        }
    /* An expanded screen never writes the original roster or the bytes before its extension. */
    for (uint32_t at = 0; expanded && at < BENCH_TACTICS_EXT - BENCH_TACTICS_ROSTER; at++) {
        uint32_t field = at < 4 * BENCH_ORIGINAL_PLAYERS ? BENCH_TACTICS_ROSTER + at : BENCH_TACTICS_BYTES + at;
        if (field < BENCH_TACTICS_EXT && rd8(g_mem, screen + field) != 0xcd) {
            fprintf(stderr, "FAIL: expanded tactics constructor wrote +%#x\n", field);
            return 1;
        }
    }
    if (rd32(g_mem, screen + 0xe40) > 1 || rd32(g_mem, screen + 0xc4de)) {
        fprintf(stderr, "FAIL: normal tactics constructor did not initialize its metadata\n");
        return 1;
    }
    call_engine(0x8a2ca0u, screen);
    if (!check_guard(screen, size) || rt_bench_tactics_screen_of(screen)) return 1;
    for (uint32_t bank = 0; bank < 3; bank++)
        for (uint32_t slot = 0; slot < per_side; slot++)
            if (rd32(g_mem, screen_row(screen, bank, slot) + 0x19e)) {
                fprintf(stderr, "FAIL: tactics destructor left bank %u row %u of %u\n", bank, slot, per_side);
                return 1;
            }
    rt_free(screen);
    fprintf(stderr, "ok: normal tactics constructor/destructor, club %u, %u-player layout\n",
            rd32(g_mem, club), per_side);
    return 0;
}

int bench_screen_test_turn(void)
{
    static int state = -1;
    if (state < 0) state = getenv("RECOMP_BENCH_SCREEN_TEST") != NULL;
    if (!state) return 0;
    state = 0;
    uint32_t human = probe_club(1), ai = probe_club(0);
    if (!human || !ai) {
        fprintf(stderr, "FAIL: bench screen probe needs human and computer clubs\n");
        return 2;
    }
    int failed = check_primary_screen(human, 0) || check_primary_screen(ai, 0) ||
                 check_primary_screen(human, 1) || check_primary_screen(ai, 1);
    rt_bench_engine_on = rt_bench_screen_on = 0;
    if (failed) return 2;
    fprintf(stderr, "bench screen: PASS (normal constructor; human and computer clubs; both layouts)\n");
    return 1;
}

/* Clone only the selection state, leaving formation/database pointers read-only.
 * The saved reference world keeps its original ABI. The private table inserts six
 * empty player IDs before the existing 63-byte captain/set-piece metadata. */
static uint32_t clone_selection_state(uint32_t original, uint32_t *table_out, uint32_t *count_out)
{
    uint32_t count = rd32(g_mem, original + 0x605), table = rd32(g_mem, original + 0x601);
    if (!table || !count || count > 100000) return 0;
    uint32_t state = rt_alloc(rt_bench_selection_state_bytes() + 64);
    memset(g_mem + state, 0xcd, rt_bench_selection_state_bytes() + 64);
    memcpy(g_mem + state, g_mem + original, BENCH_SELECTION_STATE_BYTES);
    /* The expanded layout must never touch the original undo region again. */
    if (rt_bench_selection_on)
        memset(g_mem + state + BENCH_SELECTION_UNDO_START, 0xcd, BENCH_SELECTION_UNDO_END - BENCH_SELECTION_UNDO_START);
    for (uint32_t row = 0; row < 16; row++) {
        uint32_t from = original + 0x30 + row * 0x5c;
        uint32_t to = state + rt_bench_selection_undo_field(0x30) + row * rt_bench_selection_undo_bytes();
        memcpy(g_mem + to, g_mem + from, 0x5c);
        memset(g_mem + to + 0x5c, 0xff, rt_bench_selection_extra());
        wr32(g_mem, to + 8, 0);       /* no outstanding undo copies in this test clone */
    }
    wr8(g_mem, state + 0x5f0, 0);
    uint32_t copied = rt_alloc(count * rt_bench_selection_bytes() + 64);
    memset(g_mem + copied + count * rt_bench_selection_bytes(), 0xcd, 64);
    for (uint32_t row = 0; row < count; row++) {
        uint32_t from = table + row * 0x91, to = copied + row * rt_bench_selection_bytes();
        memcpy(g_mem + to, g_mem + from, 0x52);
        memset(g_mem + to + 0x52, 0xff, rt_bench_selection_extra());
        memcpy(g_mem + to + rt_bench_selection_field(0x52), g_mem + from + 0x52, 63);
    }
    wr32(g_mem, state + 0x601, copied);
    *table_out = copied;
    *count_out = count;
    return state;
}

/* The original methods 0x8972c0/0x8973e0 find/swap rows; 0x896e90 clears
 * one row. 0x896fe0 backs up, clears and restores the active manager's rows.
 * Exercise the original methods with real staff pointers from the loaded world. */
static int selection_edits_check(uint32_t state, uint32_t record, uint32_t club,
                                 uint32_t team, const uint32_t *players)
{
    uint32_t slots = rt_bench_selection_slots();
    uint32_t get[3] = {club, 0, team};
    for (uint32_t slot = 0; slot < slots; slot++) {
        uint32_t find[3] = {club, players[slot], team};
        if ((uint8_t)call_this(0x8972c0u, state, 3, find) != slot) {
            fprintf(stderr, "FAIL: selection search missed slot %u\n", slot);
            return 1;
        }
    }
    uint32_t swap[4] = {club, 0, slots - 1, team};
    if (call_this(0x8973e0u, state, 4, swap) != 1 ||
        call_this(0x8968f0u, state, 3, get) != players[slots - 1]) return 1;
    get[1] = slots - 1;
    if (call_this(0x8968f0u, state, 3, get) != players[0] ||
        call_this(0x896e90u, state, 3, get) != 1 ||
        call_this(0x8968f0u, state, 3, get) != 0) {
        fprintf(stderr, "FAIL: swap/clear did not reach the last selection row\n");
        return 1;
    }
    uint32_t missing[3] = {club, players[0], team};
    if ((uint8_t)call_this(0x8972c0u, state, 3, missing) != 255) return 1;
    uint32_t set[4] = {club, 0, players[0], team};
    if (call_this(0x896a90u, state, 4, set) != 1) return 1;
    set[1] = slots - 1; set[2] = players[slots - 1];
    if (call_this(0x896a90u, state, 4, set) != 1) return 1;

    uint32_t key[2] = {club, team};
    uint32_t clear[4] = {club, team, 1, 0};
    if (call_this(0x897250u, state, 2, key) != 0 ||
        call_this(0x896fe0u, state, 4, clear) != 1 ||
        call_this(0x897250u, state, 2, key) != 1 ||
        rd8(g_mem, state + 0x5f0) != 1) {
        fprintf(stderr, "FAIL: selection clear did not create an undo record\n");
        return 1;
    }
    for (uint32_t slot = 0; slot < slots; slot++) {
        get[1] = slot;
        if (rd32(g_mem, record + 2 + slot * 4) != UINT32_MAX ||
            call_this(0x8968f0u, state, 3, get)) return 1;
    }
    clear[3] = 1;
    if (call_this(0x896fe0u, state, 4, clear) != 1 ||
        call_this(0x897250u, state, 2, key) != 0 ||
        rd8(g_mem, state + 0x5f0) != 0) return 1;
    for (uint32_t slot = 0; slot < slots; slot++) {
        get[1] = slot;
        if (call_this(0x8968f0u, state, 3, get) != players[slot]) {
            fprintf(stderr, "FAIL: undo truncated the restored selection at slot %u\n", slot);
            return 1;
        }
    }

    /* Seed all sixteen private undo entries. Every editing path must traverse
     * the enlarged stride and invalidate only entries for the changed team. */
    for (unsigned action = 0; action < 5; action++) {
        uint8_t payload[16][26 * 4];
        uint32_t undo_bytes = rt_bench_selection_undo_bytes();
        for (unsigned row = 0; row < 16; row++) {
            uint32_t undo = state + rt_bench_selection_undo_field(0x30) + row * undo_bytes;
            wr32(g_mem, undo, club);
            wr32(g_mem, undo + 4, row == 7 ? team + 42 : team);
            wr32(g_mem, undo + 8, 1);
            memset(g_mem + undo + 12, 0x20 + row, slots * 4);
            memcpy(payload[row], g_mem + undo + 12, slots * 4);
        }
        wr8(g_mem, state + 0x5f0, 16);
        uint32_t result;
        if (action == 0) result = call_this(0x896a90u, state, 4, set);
        else if (action == 1) result = call_this(0x896e90u, state, 3, get);
        else if (action == 2) result = call_this(0x8973e0u, state, 4, swap);
        else if (action == 3) {
            clear[2] = 0; clear[3] = 1;  /* discard undo, retain the selected rows */
            result = call_this(0x896fe0u, state, 4, clear);
        } else {
            uint32_t remove[4] = {club, players[0], team, 0};
            result = call_this(0x896c60u, state, 4, remove);
        }
        if (result != 1 || rd8(g_mem, state + 0x5f0) != 1) return 1;
        for (unsigned row = 0; row < 16; row++) {
            uint32_t undo = state + rt_bench_selection_undo_field(0x30) + row * undo_bytes;
            if (rd32(g_mem, undo + 8) != (row == 7) ||
                memcmp(payload[row], g_mem + undo + 12, slots * 4)) {
                fprintf(stderr, "FAIL: selection action %u damaged undo entry %u\n", action, row);
                return 1;
            }
            wr32(g_mem, undo + 8, 0);
        }
        wr8(g_mem, state + 0x5f0, 0);
    }
    fprintf(stderr, "ok: %u-slot search/swap/clear/restore and all sixteen undo buffers, team %u\n", slots, team);
    return 0;
}

static int selection_roles_check(uint32_t state, uint32_t record, uint32_t club,
                                 uint32_t team, const uint32_t *players)
{
    uint32_t slots = rt_bench_selection_slots(), metadata = 2 + slots * 4;
    uint8_t original[0xa9];
    memcpy(original, g_mem + record, rt_bench_selection_bytes());
    /* Formation index stays at the front of a record. The selection-store
     * setter must use the same enlarged stride as every named-player method. */
    uint32_t tactic[3] = {club, 0, team};
    if (call_this(0x8967d0u, state, 3, tactic) != 1 || rd16(g_mem, record) != 0) return 1;
    uint32_t human[5] = {club, 0, 1, 0, 0};
    uint32_t club_key[2] = {club, team};
    if (!call_this(0x600a50u, 0, 5, human) &&
        call_this(0x896660u, state, 2, club_key) !=
        rd32(g_mem, state + 0x5f9)) return 1;
    memcpy(g_mem + record, original, 2);
    uint32_t captain[3] = {club, players[slots - 1], team};
    uint32_t key[2] = {club, team}, find[3] = {club, team, 1};
    if (call_this(0x897880u, state, 3, captain) != 1 ||
        rd32(g_mem, record + metadata) != rd32(g_mem, players[slots - 1]) ||
        call_this(0x8976a0u, state, 2, key) != rd32(g_mem, players[slots - 1]) ||
        (uint8_t)call_this(0x897590u, state, 3, find) != slots - 1) {
        fprintf(stderr, "FAIL: captain ID/slot used the wrong selection record or metadata offset\n");
        return 1;
    }
    captain[1] = slots - 2;
    if (call_this(0x897760u, state, 3, captain) != 1 ||
        call_this(0x8976a0u, state, 2, key) != rd32(g_mem, players[slots - 2]) ||
        (uint8_t)call_this(0x897590u, state, 3, find) != slots - 2) return 1;

    for (uint32_t role = 0; role < 5; role++) {
        for (uint32_t choice = 0; choice < 2; choice++) {
            uint32_t player = players[slots - 1 - choice];
            uint32_t set[5] = {club, role, choice, player, team};
            uint32_t get[4] = {club, role, choice, team};
            if (call_this(0x897bb0u, state, 5, set) != 1 ||
                rd32(g_mem, record + metadata + 12 + (role * 2 + choice) * 4) != rd32(g_mem, player) ||
                call_this(0x897990u, state, 4, get) != player) {
                fprintf(stderr, "FAIL: set-piece role %u choice %u in %u-slot record\n", role, choice, slots);
                return 1;
            }
        }
        uint32_t clear[5] = {club, role, 0, 0, team};
        uint32_t first[4] = {club, role, 0, team}, second[4] = {club, role, 1, team};
        if (call_this(0x897bb0u, state, 5, clear) != 1 ||
            call_this(0x897990u, state, 4, first) != players[slots - 2] ||
            call_this(0x897990u, state, 4, second) != 0) return 1;
    }
    for (uint32_t choice = 0; choice < 2; choice++) {
        uint32_t player = players[slots - 1 - choice];
        uint32_t set[4] = {club, choice, player, team}, get[3] = {club, choice, team};
        if (call_this(0x897ee0u, state, 4, set) != 1 ||
            rd32(g_mem, record + metadata + 4 + choice * 4) != rd32(g_mem, player) ||
            call_this(0x897dc0u, state, 3, get) != player) return 1;
    }
    uint32_t clear[4] = {club, 0, 0, team};
    uint32_t first[3] = {club, 0, team}, second[3] = {club, 1, team};
    if (call_this(0x897ee0u, state, 4, clear) != 1 ||
        call_this(0x897dc0u, state, 3, first) != players[slots - 2] ||
        call_this(0x897dc0u, state, 3, second) != 0) return 1;
    for (uint32_t order = 0; order < 11; order++) {
        uint32_t slot = slots - 1 - order;
        uint32_t set[4] = {club, order, slot, team}, get[3] = {club, order, team};
        if (call_this(0x898150u, state, 4, set) != 1 ||
            (uint8_t)call_this(0x898040u, state, 3, get) != slot ||
            rd8(g_mem, record + metadata + 52 + order) != slot) return 1;
        set[2] = UINT32_MAX;
        if (call_this(0x898150u, state, 4, set) != 1 ||
            (uint8_t)call_this(0x898040u, state, 3, get) != 255) return 1;
    }
    if (memcmp(original, g_mem + record, metadata)) {
        fprintf(stderr, "FAIL: role editing overwrote the formation index or selected players\n");
        return 1;
    }
    uint32_t removed = players[slots - 2];
    wr32(g_mem, record + 2, rd32(g_mem, removed)); /* duplicate in the first and last rows */
    uint32_t remove[4] = {club, removed, team, 1};
    if (call_this(0x896c60u, state, 4, remove) != 1 ||
        rd32(g_mem, record + 2) != UINT32_MAX ||
        rd32(g_mem, record + 2 + (slots - 2) * 4) != UINT32_MAX ||
        call_this(0x897dc0u, state, 3, first) || call_this(0x897dc0u, state, 3, second)) return 1;
    for (uint32_t role = 0; role < 5; role++) for (uint32_t choice = 0; choice < 2; choice++) {
        uint32_t get[4] = {club, role, choice, team};
        if (call_this(0x897990u, state, 4, get)) return 1;
    }
    /* Subsequent editing checks expect the same original captain/set-piece data. */
    memcpy(g_mem + record, original, rt_bench_selection_bytes());
    fprintf(stderr, "ok: captain, all set-pieces/playmakers and eleven shootout entries, %u slots, team %u\n", slots, team);
    return 0;
}

static int selection_key_check(uint32_t state, uint32_t table, uint32_t count,
                               uint32_t club, uint32_t team, const uint32_t *players)
{
    uint32_t slots = rt_bench_selection_slots(), bytes = rt_bench_selection_bytes();
    uint32_t key[2] = {club, team}, index = call_this(0x8982b0u, state, 2, key);
    if (index >= count) return 1;
    uint32_t record = table + index * bytes;
    uint8_t metadata[63], before[0xa9], after[0xa9];
    memcpy(metadata, g_mem + record + rt_bench_selection_field(0x52), 63);
    if (index) memcpy(before, g_mem + record - bytes, bytes);
    if (index + 1 < count) memcpy(after, g_mem + record + bytes, bytes);
    /* Start with the last bench slot: the original rejects 25 before attempting
     * any access through a store whose physical layout it cannot yet understand. */
    uint32_t set[4] = {club, slots - 1, players[slots - 1], team};
    if (call_this(0x896a90u, state, 4, set) != 1) {
        fprintf(stderr, "FAIL: original selection setter rejects slot %u in a %u-slot store\n", slots - 1, slots);
        return 1;
    }
    for (uint32_t slot = 0; slot < slots; slot++) {
        set[1] = slot; set[2] = players[slot];
        if (call_this(0x896a90u, state, 4, set) != 1) return 1;
        uint32_t get[3] = {club, slot, team};
        uint32_t got = call_this(0x8968f0u, state, 3, get);
        if (got != players[slot] || rd32(g_mem, record + 2 + slot * 4) != rd32(g_mem, players[slot])) {
            fprintf(stderr, "FAIL: stored selection club %u team %u slot %u: %08x != %08x\n",
                    rd32(g_mem, club), team, slot, got, players[slot]);
            return 1;
        }
    }
    if (selection_roles_check(state, record, club, team, players)) return 1;
    if (memcmp(metadata, g_mem + record + rt_bench_selection_field(0x52), 63) ||
        (index && memcmp(before, g_mem + record - bytes, bytes)) ||
        (index + 1 < count && memcmp(after, g_mem + record + bytes, bytes))) {
        fprintf(stderr, "FAIL: selection writes changed captain/set-pieces or a neighboring team record\n");
        return 1;
    }
    uint32_t buffer = rt_alloc(bytes + 64);
    memset(g_mem + buffer, 0xcd, bytes + 64);
    uint32_t transfer[3] = {club, buffer, team};
    if (call_this(0x8983f0u, state, 3, transfer) != 1 ||
        memcmp(g_mem + buffer, g_mem + record, bytes) || !check_guard(buffer, bytes)) {
        fprintf(stderr, "FAIL: selection record copy truncated the %u-byte record\n", bytes);
        return 1;
    }
    wr32(g_mem, buffer + 2 + (slots - 1) * 4, rd32(g_mem, players[0]));
    if (call_this(0x8984d0u, state, 3, transfer) != 1 ||
        memcmp(g_mem + buffer, g_mem + record, bytes) || !check_guard(buffer, bytes)) {
        fprintf(stderr, "FAIL: selection record write truncated the %u-byte record\n", bytes);
        return 1;
    }
    wr32(g_mem, buffer + 2 + (slots - 1) * 4, rd32(g_mem, players[slots - 1]));
    if (call_this(0x8984d0u, state, 3, transfer) != 1 ||
        selection_edits_check(state, record, club, team, players)) return 1;
    if (memcmp(metadata, g_mem + record + rt_bench_selection_field(0x52), 63) ||
        (index && memcmp(before, g_mem + record - bytes, bytes)) ||
        (index + 1 < count && memcmp(after, g_mem + record + bytes, bytes))) {
        fprintf(stderr, "FAIL: selection editing changed metadata or a neighboring team\n");
        return 1;
    }
    rt_free(buffer);
    fprintf(stderr, "ok: selected-player set/get and full record copy/write, club %u team %u, %u slots\n",
            rd32(g_mem, club), team, slots);
    return 0;
}

static int check_selection_state(uint32_t club, const uint32_t *players, int expanded)
{
    rt_bench_selection_on = expanded;
    uint32_t table = 0, count = 0;
    uint32_t state = clone_selection_state(rd32(g_mem, 0xde1d08), &table, &count);
    if (!state) return 1;
    if (rt_bench_selection_bytes() != (expanded ? 0xa9u : 0x91u) ||
        rt_bench_selection_state_bytes() != (expanded ? 0xd49u : 0x609u)) return 1;
    uint32_t preset_count = rd32(g_mem, state + 0x5fd);
    uint32_t ai_count = rd32(g_mem, state + 0x5f5);
    for (uint32_t index = 0; index < preset_count + ai_count; index++) {
        uint32_t bank = index < preset_count ? 0x5f9 : 0x5f1;
        uint32_t row = index < preset_count ? index : index - preset_count;
        uint32_t expected = rd32(g_mem, state + bank) + row * 0x18e3;
        uint32_t args[2] = {index, 0};
        if (call_this(0x896570u, state, 2, args) != expected) {
            fprintf(stderr, "FAIL: relocated formation bank entry %u\n", index);
            return 1;
        }
        if (index < preset_count) {
            args[1] = 1;
            if (call_this(0x896570u, state, 2, args) != expected) return 1;
        }
    }
    int failed = selection_key_check(state, table, count, club, 0, players) ||
                 selection_key_check(state, table, count, club, 1, players);
    for (uint32_t at = BENCH_SELECTION_UNDO_START; expanded && at < BENCH_SELECTION_UNDO_END; at++)
        if (rd8(g_mem, state + at) != 0xcd) {
            fprintf(stderr, "FAIL: expanded selection store wrote the original undo region at +0x%x\n", at);
            failed = 1;
            break;
        }
    if (!check_guard(table, count * rt_bench_selection_bytes()) ||
        !check_guard(state, rt_bench_selection_state_bytes())) failed = 1;
    /* Formation/statistics allocations are shared with the read-only reference
     * world, so detach them before exercising the original free_data method. */
    wr32(g_mem, state, 0);
    for (uint32_t field = 0x5f1; field <= 0x5fd; field += 4)
        wr32(g_mem, state + field, 0);
    call_engine(0x8961e0u, state);
    if (rd32(g_mem, state + 0x601) ||
        rd32(g_mem, state + 0x605) ||
        !check_guard(state, rt_bench_selection_state_bytes())) failed = 1;
    rt_free(state);
    return failed;
}

static uint32_t selection_probe_club(int human, uint32_t *players)
{
    uint32_t clubs = rd32(g_mem, 0xae23b4), count = rd32(g_mem, 0xae235c);
    for (uint32_t row = 0; row < count; row++) {
        uint32_t club = clubs + row * 0x245, n = 0;
        for (uint32_t slot = 0; slot < 50 && n < 26; slot++) {
            uint32_t player = rd32(g_mem, club + 0xd7 + slot * 4);
            if (!player || !rd32(g_mem, player + 0x61) ||
                rd32(g_mem, player) >= rd32(g_mem, 0xae2364) ||
                rd32(g_mem, player + 0x39) != club) continue;
            int duplicate = 0;
            for (uint32_t previous = 0; previous < n; previous++) duplicate |= players[previous] == player;
            if (!duplicate) players[n++] = player;
        }
        if (n != 26) continue;
        uint32_t args[5] = {club, 0, 1, 0, 0};
        if (!!call_this(0x600a50u, 0, 5, args) == human) return club;
    }
    return 0;
}

int bench_selection_test_turn(void)
{
    static int state = -1;
    if (state < 0) state = getenv("RECOMP_BENCH_SELECTION_TEST") != NULL;
    if (!state) return 0;
    state = 0;
    int failed = 0;
    for (int human = 1; human >= 0 && !failed; human--) {
        uint32_t players[26], club = selection_probe_club(human, players);
        if (!club) {
            fprintf(stderr, "FAIL: selection fixture needs a %s club with 26 real players\n", human ? "human" : "computer");
            failed = 1;
        } else failed = check_selection_state(club, players, 0) || check_selection_state(club, players, 1);
    }
    rt_bench_selection_on = 0;
    if (failed) return 2;
    fprintf(stderr, "bench selection: PASS (26 real players per human/computer club; private store; both layouts)\n");
    return 1;
}
