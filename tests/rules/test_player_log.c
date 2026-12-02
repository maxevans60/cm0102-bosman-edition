/* Clean sheets and the last scout ratings: rows and save part (src/recomp_rt/win/player_log.c).
 * Usage: player_log_test <scratch save path> */
#include "player_log.h"
#include "save_part.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int bad;
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); bad++; } } while (0)

/* An empty container of the game (version 2, 1000 rows). */
static void make_save(const char *path)
{
    uint8_t head[12] = {2};
    FILE *f = fopen(path, "wb");
    static uint8_t zero[0x10c];
    fwrite(head, 1, 12, f);
    for (int i = 0; i < 1000; i++) fwrite(zero, 1, sizeof zero, f);
    fclose(f);
}

int main(int argc, char **argv)
{
    if (argc < 2) return 2;
    const char *save = argv[1];
    make_save(save);
    CHECK(!player_log_needed() && player_log_read(save) == 0);
    clean_sheet_add(70000, 2);
    clean_sheet_add(70000, 2);
    clean_sheet_add(70000, 6);
    clean_sheet_add(5, 0);
    clean_sheet_add(5, 7);
    clean_sheet_add(0xffffffffu, 2);
    CHECK(clean_sheet_now(70000, 2) == 2 && clean_sheet_now(70000, 6) == 1 && clean_sheet_now(5, 1) == 0);
    CHECK(player_log_needed());
    /* two stays at one club in one season, not joined, then joined by the history */
    clean_sheet_archive(70000, 2, 2001, 9, 10, 900);
    CHECK(clean_sheet_now(70000, 2) == 0 && clean_sheet_now(70000, 6) == 1);
    clean_sheet_add(70000, 2);
    clean_sheet_archive(70000, 2, 2001, 9, 4, 360);
    CHECK(clean_sheet_history(70000, 2, 2001, 9, 10, 900) == 2 && clean_sheet_history(70000, 2, 2001, 9, 4, 360) == 1);
    CHECK(clean_sheet_history(70000, 2, 2001, 9, 14, 900) == 3 && clean_sheet_history(70000, 2, 2001, 9, 7, 500) == 0);
    CHECK(clean_sheet_history(70000, 2, 2001, 8, 10, 900) == 0 && clean_sheet_history(70000, 2, 2002, 9, 10, 900) == 0);
    CHECK(clean_sheet_total(70000, 2) == 3 && clean_sheet_total(70000, 6) == 1);
    ScoutRating a = {100, 200, 12, 2002, 3, 5}, b = {101, 200, 13, 2002, 1, 0};
    scout_rating_set(&a);
    scout_rating_set(&b);
    a.ability = 4;
    scout_rating_set(&a);
    CHECK(scout_rating_get(100, 200)->ability == 4 && scout_rating_get(101, 200)->ability == 1 && !scout_rating_get(100, 201));
    CHECK(player_log_write(save) == 0);
    player_log_reset();
    CHECK(!player_log_needed() && player_log_read(save) == 1);
    CHECK(clean_sheet_now(70000, 6) == 1 && clean_sheet_total(70000, 2) == 3 && clean_sheet_history(70000, 2, 2001, 9, 4, 360) == 1);
    const ScoutRating *r = scout_rating_get(100, 200);
    CHECK(r && r->ability == 4 && r->potential == 5 && r->day == 12 && r->year == 2002);
    player_log_forget(70000, 200);
    CHECK(!player_log_needed() && !scout_rating_get(101, 200));
    /* a later version with more bytes: kept; a damaged part: nothing taken */
    uint8_t *data;
    uint32_t size;
    CHECK(save_part_read(save, "bosman_player_log.dat", 16, 1 << 20, &data, &size) == 1);
    uint8_t *more = calloc(1, size + 8);
    memcpy(more, data, size);
    more[0] = 2;
    uint32_t want = size + 8;
    more[4] = (uint8_t)want;
    more[5] = (uint8_t)(want >> 8);
    more[size + 7] = 77;
    CHECK(save_part_add(save, "bosman_player_log.dat", more, want) == 0 && player_log_read(save) == 1);
    CHECK(player_log_write(save) == 0);
    free(data);
    CHECK(save_part_read(save, "bosman_player_log.dat", 16, 1 << 20, &data, &size) == 1);
    CHECK(size == want && data[0] == 2 && data[size - 1] == 77);
    data[9] = 0xff;                                  /* more rows than the part holds */
    CHECK(save_part_add(save, "bosman_player_log.dat", data, size) == 0 && player_log_read(save) == -1 && !player_log_needed());
    free(data);
    free(more);
    remove(save);
    printf(bad ? "%d failures\n" : "player_log: all checks passed\n", bad);
    return bad != 0;
}
