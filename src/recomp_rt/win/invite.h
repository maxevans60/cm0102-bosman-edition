/* Invite links (0.7.0 slice 8, #45, docs/specs/2026-10-27-online-play-0.7.0-spec.md). */
#ifndef INVITE_H
#define INVITE_H

#include "lobby.h"

#include <stdint.h>

/* 1 when text is an invite link, "cm0102://join/<code>" with an optional "/" at the end, and code then holds the game
 * code in capitals (9 bytes). */
int invite_parse(const char *text, char code[9]);

/* A link from the command line or a drop event. */
void invite_open(const char *text);

/* Each pass of the game's event poll: when the lookup has an answer, it is logged, and a game that is open goes to
 * invite_join. */
void invite_poll(void);

/* The last game that an invite link found, or NULL. For tests and logs. */
const LobbyRow *invite_last(void);

/* Join this network game, as a click on its row in the game list (see invite.c). Called once for each invite link,
 * on the game's thread. */
void invite_join(const LobbyRow *row);

/* The inputs of the screens on the way (invite.c), for a call with no widget clicked: the command word to set for
 * that call, or 0. */
enum { INVITE_SETUP, INVITE_NETWORK_PLAY };
uint16_t invite_command(int screen);
/* Calls the input with the command word 0xdd6bde set to command, and gives the word its old value back
 * (net_password.c, which keeps that word for the join again of slice 6). */
void invite_call(void (*original)(void), uint16_t command);
/* The player clicked a widget on one of the screens on the way: the join of the link ends. */
void invite_clicked(void);
/* The game list's input with no widget: 1 when out holds the Join text, and the input must take Next. */
int invite_list_join(char *out, unsigned room);

/* At start: write the cm0102:// link handler of this computer when Online play is on, and remove it when it is off
 * (host_link_handler, host.h). */
void invite_register(void);

#endif
