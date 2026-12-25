/* The rows of the game list (0.7.0 slice 4, #45): the LAN games and the lobby's games, one row for each host. */
#ifndef LOBBY_ROWS_H
#define LOBBY_ROWS_H

#include "lobby.h"

#include <stdint.h>

#define LR_TAG_LEN 19
#define LR_DATAGRAM 119              /* 19 + 50 + 50 (0x77aa7c..0x77aafd) */
#define LR_NAME_AT 69
#define LR_HOST_AT 19
#define LR_NET 0x00420000u           /* 0.66.0.0, host order */
#define LR_FULL_ROW 0x0042ffffu      /* 0.66.255.255: the "full today" row */
#define LR_GONE_ROW 0x0042fffdu      /* 0.66.255.253: no row, so a join gives "no longer in the list" (invite.c). */
#define LR_RELAY_PEERS 0x0042ff00u   /* 0.66.255.<channel>: a human manager through the relay, on the host (relay.h) */
#define LR_DOWN_ROW 0x0042fffeu      /* 0.66.255.254: the "lobby does not answer" row (0.7.0 slice 7) */
#define LR_HOLD_MS 300
#define LR_LOBBY_WAIT_MS 400

/* The game sorts its list by a plain byte compare of the names (0x77b1fc..0x77b222): the leading space puts
 * this row first. */
#define LR_FULL_TEXT " Online games are full today, try again later"
#define LR_DOWN_TEXT " The lobby does not answer, try again later"
/* The most rows that the game takes: the cap at 0x77b0eb, which tools/recomp/game_list.py raises from 9 to 50 (slice
 * 4a). */
#define LR_CAP 50

/* 1 when the datagram has the tag ("CM3 LIST SERVER REQ", "...ACK", "...BYE"). */
int lr_is(const uint8_t *p, long n, const char *tag);

/* The lobby's hostName of a host: "PC-" and 8 hex digits of a hash of its computer name (bytes 19..68 of its ACK). */
void lr_host_key(char out[12], const char *computer_name);

/* The game sent a REQ: its list is empty again (the count resets at 0x81f913, 0x81fc30 and 0x81fde9). */
void lr_request(void);
/* A datagram that the game is about to read, from addr (network order). 0: drop it. */
int lr_arrived(const uint8_t *p, long n, uint32_t addr);
/* A datagram to give the game in place of a real one: its size, or -1. */
long lr_extra(uint8_t *buf, uint32_t room, uint32_t *addr);
/* The lobby's answer for the last request: rows and an LhResult. */
void lr_lobby(const LobbyRow *rows, int n, int result);
/* The lobby row of a joiner's connect to addr (network order): the row, or NULL when addr is not a lobby row. *full
 * is 1 for the "full today" row and 2 for the "lobby does not answer" row. */
const LobbyRow *lr_row_of(uint32_t addr, int *full);

/* The text of the row that the game list shows now for the lobby game with this code: its lobby row, or its LAN row
 * when the host is on this computer's LAN. 0 when the list shows no such row. */
int lr_shown_text(const char *code, char out[50]);
/* The LhResult of the lobby's last answer to the game list. */
int lr_lobby_result(void);

/* Tests: the adapters (network order) and the default route; else the system's own. */
void lr_set_adapters(const uint32_t *addr, const uint32_t *mask, int n, uint32_t route);

#endif
