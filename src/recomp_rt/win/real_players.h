/* Real new players in a game (0.8.0 slice 33, issue 208): real_players.c. */
#ifndef REAL_PLAYERS_H
#define REAL_PLAYERS_H

#include <stdint.h>
#include "real_players_rule.h"

/* ---- The new player of 0x7abac0 (youth_pool.c) ---- */

/* Who takes over a new player. list is his row, -1 for nobody. */
typedef struct {
    int list;
    int nation;                     /* the row of his nation in the nation table */
    uint32_t nation2;               /* the record of his second nation, 0 for none */
    uint32_t names[3];
} RealNew;

RealNew real_players_pick(void);    /* the player who is due now. Writes his names into the name tables */
void real_players_in_call(int on);  /* around 0x7abac0: the new player gets no club there */
int real_players_no_club(void);     /* 1 in such a call (0x7ad0e0, 0x7ad590) */
void real_players_enter(uint32_t self, uint32_t slot, const RealNew *n, const char *replaced);    /* after 0x7abac0 made the new player */
void real_players_forget(uint32_t staff_id);                /* the staff id goes to another player */
const char *real_players_replaced(uint32_t staff_id);       /* whom this real new player replaces, or NULL */
/* The test aid RECOMP_REAL_PLAYERS_NOW, after 0x7a65d0. */
void real_players_test_day(uint32_t self);

/* ---- The game's life (season.c) ---- */
void real_players_reset(void);                              /* no game, or a new one */
int real_players_read(const char *host, RealClosed *out);   /* 1 read, 0 no part, -1 damaged */
void real_players_take(RealClosed *c);                      /* the state of a loaded game */
int real_players_part_needed(void);
int real_players_write(const char *host);                   /* adds the part to a save: 0 on success */

#endif
