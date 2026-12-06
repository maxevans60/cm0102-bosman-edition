/* Daily invariant checks (track H4, RECOMP_CHECKS=1): the scans of game data, with no game state of their own beyond
 * scratch arrays. checks.c runs them once a game day on g_mem; tests/seasons/test_checks.c runs each on a made-up
 * memory image with a good and a bad state. They only read. docs/research/2026-12-05-daily-checks.md lists each
 * check, the fault it comes from (docs/faults/faults.tsv) and the addresses it reads. */
#ifndef CHECKS_CORE_H
#define CHECKS_CORE_H

#include <stdint.h>

typedef struct ChecksMem ChecksMem;

/* A failure: the check's name, a key that names the object (the caller prints each name and key once) and the
 * detail text with the object ids. */
typedef void (*ChecksFail)(void *ctx, const char *name, uint64_t key, const char *detail);

struct ChecksMem {
    const uint8_t *m;          /* the memory image: g_mem in the game */
    uint64_t size;             /* the readable bytes from m */
    ChecksFail fail;
    void *ctx;
    /* The slots of a league's stage array, or NULL for +0x2c. The Eerste Divisie with six periods keeps +0x2c 6 and
     * plays its play-off at stages 6 and 7 of a room of eight (season_sizes_periods.c, rt_league_stage_bytes). */
    uint32_t (*stage_slots)(void *ctx, uint32_t comp, uint32_t count);
};

/* The check names, in the order checks_run runs them. */
extern const char *const checks_names[];
extern const int checks_count;

/* Runs every check whose bit is set in mask (bit i = checks_names[i]). Returns the failures reported. */
int checks_run(const ChecksMem *c, uint32_t mask);

/* The game addresses the checks read (each cited in checks_core.c). The self-test builds its image with them. */
#define CHK_GAME_DATE 0xae2c90u      /* s16 day of the year (0 = 1 January), s16 year */
#define CHK_CLUBS 0xae23b4u          /* club records, 0x245 bytes */
#define CHK_CLUB_COUNT 0xae235cu
#define CHK_CLUB_SIZE 0x245u
#define CHK_NATION_COUNT 0xae2350u   /* the last 2 * nations club rows are the national sides */
#define CHK_STAFF 0xae23bcu          /* staff records, 0x6e bytes */
#define CHK_STAFF_COUNT 0xae2364u
#define CHK_STAFF_SIZE 0x6eu
#define CHK_LINKS 0xae2d0cu          /* 79-byte rows by staff id: +0 main contract, +4 loan contract, -1 none */
#define CHK_LINK_SIZE 79u
#define CHK_CONTRACTS 0xae1050u      /* CONTRACT_MANAGER *: [this] the contract table, 0x50 bytes a contract */
#define CHK_CONTRACT_SIZE 0x50u
#define CHK_DISCIPLINE 0xae28f0u     /* g_discipline */
#define CHK_COMP_TABLE 0xadadfcu     /* Comp *[record id] */
#define CHK_COMP_SLOTS 0xadadf8u
#define CHK_ENTRIES 0xb63d60u        /* the league table entries, 35 of 0x48 bytes */
#define CHK_ENTRY_COUNT 35
#define CHK_ENTRY_SIZE 0x48u
#define CHK_FIXTURES 0xae2a58u       /* FIXTURE_MANAGER: year blocks, +0x112c next, +0x1130 s16 year */
#define CHK_FIX_TYPES 0xb64738u      /* s8: the fixture types of a day */
#define CHK_VIRTUAL 0xde2f70u        /* VIRTUAL_STAFF *: +0x18 the viewed clubs, one per human slot (0x90d4f0) */
#define CHK_VIEWED_SLOTS 17          /* slots 0 to 15 by human, slot 16 with no human (0x90d4f0, 0x90d6b0 loop 0x11) */
#define CHK_KEY_LOWER 0x9cf764u     /* the record id of A Lower Division (key id) */
#define CHK_KEYS_FIRST 0x9d00a4u     /* club key ids (rows), the chain of remap_club_key_id 0x60ba80 */
#define CHK_KEYS_LAST 0x9d0524u
#define CHK_KEYS2_FIRST 0xb63c9cu
#define CHK_KEYS2_LAST 0xb63d00u

#endif
