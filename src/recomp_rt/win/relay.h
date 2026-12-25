/* Joins through the relay (0.7.0 slice 5, #45, docs/specs/2026-10-27-online-play-0.7.0-spec.md). */
#ifndef RELAY_H
#define RELAY_H

#include "../host_net.h"

#include <stddef.h>
#include <stdint.h>

#define RELAY_BATCH_MS 50
#define RELAY_QUIET_MS 2              /* the bytes that the game writes at once still go in one frame */
#define RELAY_JOIN_MS 10
#define RELAY_PING_MS 30000
#define RELAY_BATCH_MAX (256u << 10)  /* a batch this large goes at once */
#define RELAY_CHANNELS 16
#define RELAY_QUEUE_MAX (4u << 20)   /* bytes for the game that it does not read: the channel ends */
#define RELAY_FRESH_MS 1000          /* see "Host" above: channels that the relay names this soon after a connect */

/* Host, on the game's thread. Each call with another code or token starts a new relay connection. */
void relay_host_set(const char *lobby, const char *code, const char *token);
void relay_host_stop(void);
/* At the program's end: stops the host's relay connection and waits at most ms until the last bytes of each channel
 * (the QUIT of net_core.c) went to the relay and the connection closed. */
void relay_host_finish(int ms);
/* The next human manager's connection for the game's listen socket, or HN_INVALID. *addr is
 * LR_RELAY_PEERS + channel in network order. */
hn_sock relay_take_joiner(uint32_t *addr, uint16_t *port);

typedef enum {
    RJ_OK,
    RJ_GONE,            /* the game is not open (unknown_game, bad_ticket) */
    RJ_VERSION,         /* host_version holds the host's version */
    RJ_PASSWORD,
    RJ_ATTEMPTS,        /* too many wrong passwords this minute */
    RJ_FULL,            /* 16 human managers are connected */
    RJ_HOST_AWAY,       /* the host is not connected to the relay */
    RJ_NAME,            /* the word filter refused the name, or the lobby refused a field */
    RJ_FULL_TODAY,
    RJ_RELAY_DOWN,      /* the lobby gave a ticket, and the relay did not answer */
    RJ_UNAVAILABLE      /* the lobby did not answer */
} RelayJoin;

/* Human manager, on the game's thread in its connect. */
RelayJoin relay_join(const char *lobby, const char *code, const char *version, const char *name,
                     const char *password, int timeout_ms, hn_sock *s, char *host_version, size_t room);

/* Tests: the URL of the relay for a lobby address, or 0 when the address is not one. */
int relay_url(char *out, size_t room, const char *lobby, const char *code, const char *query);

#endif
