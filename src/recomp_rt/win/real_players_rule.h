/* The list of real new players and its rules, without game memory (0.8.0 slice 33, issue 208): for the runtime
 * (real_players.c) and the test (tests/seasons/test_real_players.c). The format of the list and where it comes from:
 * docs/research/2026-12-02-real-players-0.8.0.md. */
#ifndef REAL_PLAYERS_RULE_H
#define REAL_PLAYERS_RULE_H

#include <stddef.h>
#include <stdint.h>

#define REAL_NAME 51                /* a name with its end */
#define REAL_POSITIONS 12           /* player +0x0f to +0x1a */
#define REAL_ATTRIBUTES 42          /* player +0x1b to +0x44 */
#define REAL_MENTAL 8               /* staff +0x56 to +0x5d */
#define REAL_PLAYER_SIZE 0x46       /* a player row of the game */

typedef struct {
    uint64_t key;                   /* stands for him in saves: real_player_key */
    int entry;                      /* start year of the season in which he joins */
    const char *first, *second, *common, *nation, *nation2, *club, *club_nation;
    int born_year, born_day;        /* the day from 0, in a year without 29 February */
    int entry_ca, pa, attr_ca;
    uint8_t positions[REAL_POSITIONS], attributes[REAL_ATTRIBUTES], mental[REAL_MENTAL];
} RealPlayer;

typedef struct {
    const char *club, *nation, *others;     /* the other long names, split by '|' */
} RealClub;

typedef struct {
    const char *nation, *other;
} RealNation;

/* Each takes over text, which stays with the rows and has a 0 after its size bytes. The rows are one block of
 * malloc. Returns the count, or -1 with the line and the reason of the first fault. */
typedef struct { int line; const char *why; } RealFault;
int real_players_parse(char *text, RealPlayer **rows, RealFault *fault);
int real_clubs_parse(char *text, RealClub **rows, RealFault *fault);
int real_nations_parse(char *text, RealNation **rows, RealFault *fault);

/* The key of a player: FNV-1a (64 bits) over names and birth date. It stays when a later list has other row numbers. */
uint64_t real_player_key(const char *first, const char *second, const char *common, const char *born);

/* 1 for equal names: case and accents (code page 1252) do not count. */
int real_same_name(const char *a, const char *b);

/* The season (start year) of a game date. A season starts on 1 July. */
int real_season(int year, int day);
/* 1 when the player can join now: in the season of his entry, which must be later than the start season of the game,
 * and in the REAL_LATE seasons after it when he found no place. */
#define REAL_LATE 2
int real_due(const RealPlayer *r, int start, int season);
/* 1 when row b of the list goes before row a: the higher potential, then the lower row. */
int real_before(const RealPlayer *list, int a, int b);

/* 1 when this person of the game is the player: the same names (first and second, or the common name) and the same
 * birth date. The databases count 29 February or not, so the day can differ by one. 1 January (day 0) stands for an
 * unknown day in both. */
int real_same_person(const RealPlayer *r, const char *first, const char *second, const char *common, int year, int day);

/* How well a club fits the first club of a player: 3 the long name, 2 an other long name, 0 no. nation is the name of
 * the nation of the club, which can be the other name of the list's nation (Serbia: Yugoslavia in 2001). */
int real_club_match(const RealPlayer *r, const RealClub *clubs, int n, const RealNation *nations, int nn,
                    const char *name, const char *nation);
/* The club of his nation when his own has no place: 1 when club b goes before club a. A club with a division goes
 * first, then the reputation that is nearest to ca * 50 (the measure of 0x7ad590). */
int real_club_better(int a_division, int a_reputation, int b_division, int b_reputation, int ca);

/* The database bytes of the player as the load 0x535a80 makes them, into a player row and the 8 mental bytes: the
 * positions, the sides, the feet, the unknown attributes, then the conversion by attr_ca. zone is nation +0x76. The
 * normalisations 0x538ec0 and 0x538bc0 come after it. */
void real_player_make(const RealPlayer *r, int zone, uint8_t *player, uint8_t *mental, int (*random)(int));

/* ---- The save part: the keys of the players who are closed, joined or held by the game at its start ---- */
typedef struct {
    uint64_t *keys;
    uint32_t count, room;
    uint32_t version;               /* of the part read, 0 for none */
    uint8_t *tail;                  /* the bytes after the keys: a part of a later version, kept for the next save */
    uint32_t tail_size;
} RealClosed;

int real_closed_add(RealClosed *c, uint64_t key);                   /* 0 with no memory */
int real_closed_has(const RealClosed *c, uint64_t key);
void real_closed_free(RealClosed *c);
uint32_t real_closed_size(const RealClosed *c);                     /* of the part */
void real_closed_write(const RealClosed *c, uint8_t *out);
int real_closed_read(RealClosed *c, const uint8_t *data, uint32_t size);     /* 1 read, -1 damaged or no memory */

#endif
