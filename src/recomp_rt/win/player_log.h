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
 *                      u8 appearances, u16 minutes (low 16 bits), u8 clean sheets, u8 appearances that were counted (1
 *                      or more; both stop at 255). Fewer counted than played shows "-". A row of the season that runs has season, club, appearances and minutes 0.
 *        scout:        u32 manager's staff id, u32 player's staff id, u16 day of the year, u16 year, u8 ability stars,
 *                      u8 potential stars (0 to 5), u16 0
 * The part is written only when it has a row. The bytes of a later version go back into the saves of its game as they
 * are: this version shows nothing of them and adds nothing. */
#ifndef RECOMP_PLAYER_LOG_H
#define RECOMP_PLAYER_LOG_H

#include <stdint.h>

#define PLAYER_LOG_CATEGORIES 6     /* 0x7c14b0: 1 non-competitive, 2 league, 3 cup, 4 continental, 5 international, 6 all */

void player_log_reset(void);
int player_log_needed(void);
int player_log_write(const char *host);          /* 0 on success */
/* Takes the part of the save. 1 read or kept (a later version), 0 no part, -1 damaged: no row is taken. */
int player_log_read(const char *host);

/* Clean sheets. player is the id of the player data (its first u32). -1 stands for not counted. */
void clean_sheet_match(uint32_t player, int category, int clean);   /* one match of a goalkeeper */
uint32_t clean_sheet_counted(uint32_t player, int category);        /* appearances counted in the running record */
int32_t clean_sheet_now(uint32_t player, int category, uint32_t apps);  /* -1 when fewer than apps were counted */
/* The current row of the category goes to the history, as 0x7c5fe0 moves the stats record. */
void clean_sheet_archive(uint32_t player, int category, uint32_t season, uint32_t club, uint32_t apps,
                         uint32_t minutes);
/* The clean sheets of a row of the career history, by its season, club, category, appearances and minutes, or -1 when
 * no stored row fits or fewer appearances were counted than played. live is the running record when it can be part of the row, or NULL. The history may join two
 * stays of one season at one club (0x7c3e40): the joined row has the minutes of one of them and the appearances of
 * both, and gets the sum. Two rows that are not joined differ in the minutes. */
typedef struct { uint32_t apps, minutes; int32_t count; } CleanSheetLive;
int32_t clean_sheet_history(uint32_t player, int category, uint32_t season, uint32_t club, uint32_t apps,
                            uint32_t minutes, const CleanSheetLive *live);

typedef struct { uint32_t manager, staff; uint16_t day, year; uint8_t ability, potential; } ScoutRating;
void scout_rating_set(const ScoutRating *r);
const ScoutRating *scout_rating_get(uint32_t manager, uint32_t staff);

/* The player leaves the game (0x7c6650): his ids go to another player. */
void player_log_forget(uint32_t player, uint32_t staff);
void player_log_forget_manager(uint32_t manager);    /* a new human manager takes the slot */

#endif
