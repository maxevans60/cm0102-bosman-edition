/* The lobby's HTTP calls (0.7.0 slice 4, #45). */
#ifndef LOBBY_HTTP_H
#define LOBBY_HTTP_H

#include <stddef.h>

#define LH_TIMEOUT_MS 10000
#define LH_BODY_MAX 65536

typedef enum {
    LH_OK,             /* a 2xx answer of the lobby */
    LH_API_ERROR,      /* an error answer of the lobby: its code is in LhAnswer.code */
    LH_FULL_TODAY,     /* the free plan is used up until 00:00 UTC */
    LH_UNAVAILABLE     /* no answer, or an answer that is not from the lobby */
} LhResult;

typedef struct {
    int status;                    /* the HTTP status, 0 when none came */
    int api;                       /* the answer has X-Bosman-Api: 1 */
    char code[32];                 /* LH_API_ERROR: the "error" field, for example unknown_game */
    size_t len;
    char body[LH_BODY_MAX + 1];    /* the first LH_BODY_MAX bytes, with an end */
} LhAnswer;

/* One call. base is the lobby address, for example "https. */
LhResult lobby_http(const char *base, const char *method, const char *path, const char *token, const char *json,
                    int timeout_ms, LhAnswer *a);

/* 1 when base is an address that lobby_http can call. */
int lobby_http_usable(const char *base);
/* The host, the port and the scheme (tls 1 for https) of base. 0 when base is not such an address. */
int lobby_http_parse(const char *base, char *host, size_t room, unsigned *port, int *tls);
/* The text of the string field name in a JSON body, or "" (no escapes: codes, tickets and versions are plain). */
void lobby_json_word(const char *body, const char *name, char *out, size_t room);

#endif
