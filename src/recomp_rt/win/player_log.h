/* Clean sheets and the last scout ratings (0.8.0 slice 21): the rows and their save part. */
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
