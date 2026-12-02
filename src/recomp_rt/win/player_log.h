/* Clean sheets and the last scout ratings (0.8.0 slice 21): the rows and their save part. No game code here;
 * clean_sheets.c and scout_rating.c fill and show them.
 *
 * The part bosman_player_log.dat of a save, version 1, little endian:
 *   +0   u32 format version (1)
 *   +4   u32 length of the part in bytes (16 + 16 x rows)
 *   +8   u32 count of clean sheet rows
 *   +12  u32 count of scout rows
 *   +16  the clean sheet rows, then the scout rows, 16 bytes each:
 *        clean sheets: u32 player data id, u32 club id (0xffffffff none), u16 season, u8 category 1 to 6,
 *                      u8 appearances, u16 minutes (low 16 bits), u16 clean sheets. A row of the season that runs
 *                      has season, club, appearances and minutes 0.
 *        scout:        u32 manager's staff id, u32 player's staff id, u16 day of the year, u16 year, u8 ability stars,
 *                      u8 potential stars (0 to 5), u16 0
 * The part is written only when it has a row. A later version keeps these fields and may add bytes after them. */
#ifndef RECOMP_PLAYER_LOG_H
#define RECOMP_PLAYER_LOG_H

#include <stdint.h>

#define PLAYER_LOG_CATEGORIES 6     /* 0x7c14b0: 1 non-competitive, 2 league, 3 cup, 4 continental, 5 international, 6 all */

void player_log_reset(void);
int player_log_needed(void);
int player_log_write(const char *host);          /* 0 on success */
/* Takes the part of the save. 1 read, 0 no part, -1 damaged: no row is taken. */
int player_log_read(const char *host);

/* Clean sheets. player is the id of the player data (its first u32). */
void clean_sheet_add(uint32_t player, int category);
uint32_t clean_sheet_now(uint32_t player, int category);
/* The current row of the category goes to the history, as 0x7c5fe0 moves the stats record. */
void clean_sheet_archive(uint32_t player, int category, uint32_t season, uint32_t club, uint32_t apps,
                         uint32_t minutes);
/* The clean sheets of a row of the career history, by its season, club, category, appearances and minutes. The
 * history may join two stays of one season at one club (0x7c3e40): the joined row has the minutes of one of them and
 * more appearances, and gets the sum. Two rows that are not joined differ in the minutes. */
uint32_t clean_sheet_history(uint32_t player, int category, uint32_t season, uint32_t club, uint32_t apps,
                             uint32_t minutes);
uint32_t clean_sheet_total(uint32_t player, int category);   /* history and now */

typedef struct { uint32_t manager, staff; uint16_t day, year; uint8_t ability, potential; } ScoutRating;
void scout_rating_set(const ScoutRating *r);
const ScoutRating *scout_rating_get(uint32_t manager, uint32_t staff);

/* The player leaves the game (0x7c6650): his ids go to another player. */
void player_log_forget(uint32_t player, uint32_t staff);

#endif
