/* Clean sheets and the last scout ratings: rows and save part (src/recomp_rt/win/player_log.c).
 * Usage: player_log_test <scratch save path> */
#include "player_log.h"
#include "save_part.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME "bosman_player_log.dat"

static int bad;
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); bad++; } } while (0)

static void matches(uint32_t player, int category, int played, int clean)
{
    for (int i = 0; i < played; i++) clean_sheet_match(player, category, i < clean);
}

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
    matches(70000, 2, 10, 2);
    clean_sheet_match(70000, 6, 1);
    clean_sheet_match(5, 0, 1);
    clean_sheet_match(5, 7, 1);
    clean_sheet_match(0xffffffffu, 2, 1);
    CHECK(clean_sheet_now(70000, 2, 1) == 2 && clean_sheet_now(70000, 6, 1) == 1 && clean_sheet_now(5, 1, 1) == -1);
    clean_sheet_match(5, 1, 0);
    CHECK(clean_sheet_now(5, 1, 1) == 0 && player_log_needed());
    /* two stays at one club in one season, not joined, then joined by the history */
    clean_sheet_archive(70000, 2, 2001, 9, 10, 900);
    CHECK(clean_sheet_now(70000, 2, 1) == -1 && clean_sheet_now(70000, 6, 1) == 1);
    matches(70000, 2, 4, 0);
    CleanSheetLive live = {4, 360, 0}, uncounted = {4, 360, -1};
    CHECK(clean_sheet_history(70000, 2, 2001, 9, 4, 360, &live) == 0);
    CHECK(clean_sheet_history(70000, 2, 2001, 9, 14, 900, &live) == 2);          /* joined with the running record */
    CHECK(clean_sheet_history(70000, 2, 2001, 9, 14, 900, &uncounted) == -1);
    CHECK(clean_sheet_history(70000, 2, 2001, 9, 14, 900, NULL) == -1);          /* appearances are missing */
    clean_sheet_archive(70000, 2, 2001, 9, 4, 360);                              /* a row with 0 */
    CHECK(clean_sheet_history(70000, 2, 2001, 9, 10, 900, NULL) == 2 && clean_sheet_history(70000, 2, 2001, 9, 4, 360, NULL) == 0);
    CHECK(clean_sheet_history(70000, 2, 2001, 9, 14, 900, NULL) == 2 && clean_sheet_history(70000, 2, 2001, 9, 7, 500, NULL) == -1);
    CHECK(clean_sheet_history(70000, 2, 2001, 8, 10, 900, NULL) == -1 && clean_sheet_history(70000, 2, 2002, 9, 10, 900, NULL) == -1);
    /* a goalkeeper is archived in the season, retires, and a new player takes his id in the same season */
    matches(800, 2, 10, 1);
    clean_sheet_archive(800, 2, 2001, 9, 10, 900);
    clean_sheet_match(800, 2, 1);
    player_log_forget(800, 7000);
    CHECK(clean_sheet_now(800, 2, 1) == -1 && clean_sheet_history(800, 2, 2001, 9, 10, 900, NULL) == -1);
    matches(800, 2, 10, 0);
    clean_sheet_archive(800, 2, 2001, 9, 10, 900);
    CHECK(clean_sheet_history(800, 2, 2001, 9, 10, 900, NULL) == 0 && clean_sheet_history(70000, 2, 2001, 9, 10, 900, NULL) == 2);
    player_log_forget(800, 7000);
    /* counted from the middle of a season: fewer counted than played; the counts stop at 255 */
    matches(900, 2, 5, 3);
    CHECK(clean_sheet_now(900, 2, 5) == 3 && clean_sheet_now(900, 2, 6) == -1 && clean_sheet_counted(900, 2) == 5);
    clean_sheet_archive(900, 2, 2001, 9, 6, 540);
    CHECK(clean_sheet_history(900, 2, 2001, 9, 6, 540, NULL) == -1);
    matches(900, 2, 4, 1);
    clean_sheet_archive(900, 2, 2001, 9, 4, 360);
    CHECK(clean_sheet_history(900, 2, 2001, 9, 4, 360, NULL) == 1 && clean_sheet_history(900, 2, 2001, 9, 10, 540, NULL) == -1);
    matches(900, 2, 300, 300);
    CHECK(clean_sheet_counted(900, 2) == 255 && clean_sheet_now(900, 2, 255) == 255 && clean_sheet_counted(901, 2) == 0);
    player_log_forget(900, 7000);
    ScoutRating a = {100, 200, 12, 2002, 3, 5}, b = {101, 200, 13, 2002, 1, 0};
    scout_rating_set(&a);
    scout_rating_set(&b);
    a.ability = 4;
    scout_rating_set(&a);
    CHECK(scout_rating_get(100, 200)->ability == 4 && scout_rating_get(101, 200)->ability == 1 && !scout_rating_get(100, 201));
    CHECK(player_log_write(save) == 0);
    player_log_reset();
    CHECK(!player_log_needed() && player_log_read(save) == 1);
    CHECK(clean_sheet_now(70000, 6, 1) == 1 && clean_sheet_now(5, 1, 1) == 0 && clean_sheet_now(5, 2, 1) == -1);
    CHECK(clean_sheet_history(70000, 2, 2001, 9, 4, 360, NULL) == 0);
    const ScoutRating *r = scout_rating_get(100, 200);
    CHECK(r && r->ability == 4 && r->potential == 5 && r->day == 12 && r->year == 2002);
    player_log_forget_manager(100);
    CHECK(!scout_rating_get(100, 200) && scout_rating_get(101, 200));
    player_log_forget(70000, 200);
    player_log_forget(5, 0xffffffffu);
    CHECK(!player_log_needed() && !scout_rating_get(101, 200));
    uint8_t *data, *again = NULL;
    uint32_t size, size2 = 0;
    CHECK(save_part_read(save, NAME, 16, 1 << 20, &data, &size) == 1);
    /* a truncated part (in the header, in a row, its last row gone), version 0, more rows than bytes */
    uint32_t cuts[] = {8, 20, size - 16, size - 1};
    for (int i = 0; i < 4; i++) {
        CHECK(save_part_add(save, NAME, data, cuts[i]) == 0 && player_log_read(save) == -1 && !player_log_needed());
    }
    data[0] = 0;
    CHECK(save_part_add(save, NAME, data, size) == 0 && player_log_read(save) == -1 && !player_log_needed());
    data[0] = 1, data[9] ^= 1;
    CHECK(save_part_add(save, NAME, data, size) == 0 && player_log_read(save) == -1);
    /* a later version with rows that this one cannot read: the bytes go back as they are */
    data[0] = 2, data[26] = 99;
    CHECK(save_part_add(save, NAME, data, size) == 0 && player_log_read(save) == 1 && player_log_needed());
    clean_sheet_match(5, 1, 1);
    CHECK(clean_sheet_now(5, 1, 1) == -1);
    make_save(save);
    CHECK(player_log_write(save) == 0 && save_part_read(save, NAME, 16, 1 << 20, &again, &size2) == 1);
    CHECK(size2 == size && !memcmp(data, again, size));
    player_log_reset();
    CHECK(!player_log_needed());
    free(data);
    free(again);
    remove(save);
    printf(bad ? "%d failures\n" : "player_log: all checks passed\n", bad);
    return bad != 0;
}
