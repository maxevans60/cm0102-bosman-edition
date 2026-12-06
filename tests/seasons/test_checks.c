/* ctest checks (track H4): each daily check of src/recomp_rt/win/checks_core.c on a made-up memory image. The good
 * image must pass every check; for each check one change makes the bad state of its source fault, and that check
 * must fail (and only on that change). The image puts the globals at their game addresses and the records in a heap
 * above 16 MB, with the fields that checks_core.c cites. */
#include "checks_core.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIZE 0x2000000u
#define HEAP 0x1000000u

static uint8_t *m;
static uint32_t heap;

static void w32(uint32_t a, uint32_t v) { memcpy(m + a, &v, 4); }
static void w16(uint32_t a, int v) { int16_t x = (int16_t)v; memcpy(m + a, &x, 2); }
static uint32_t alloc(uint32_t n) { uint32_t a = heap; heap += (n + 0xff) & ~0xffu; return a; }

/* The objects of the image. */
static uint32_t CL, ST, NAT, LINKS, CONTR, DISC, BANS, REC, LEAGUE, STAGE, ROWS, ROWS2, CUP, LIST, FM, LS, LT, NODE, FX,
    VIRT, ARR;

#define CLUB(i) (CL + (uint32_t)(i) * CHK_CLUB_SIZE)
#define STAFF(i) (ST + (uint32_t)(i) * CHK_STAFF_SIZE)
#define REC_ID(i) (REC + (uint32_t)(i) * 0x6bu)

static void good(void)
{
    memset(m, 0, SIZE);
    heap = HEAP;
    w16(CHK_GAME_DATE, 10);
    w16(CHK_GAME_DATE + 2, 2002);
    /* One nation: its senior and under-21 sides are clubs 3 and 4. */
    NAT = alloc(0x200);
    w32(NAT, 7);
    m[NAT + 0x11c] = 1;
    w32(CHK_NATION_COUNT, 1);
    REC = alloc(4 * 0x6b);
    for (uint32_t i = 0; i < 4; i++) w32(REC_ID(i), i);
    strcpy((char *)m + REC_ID(1) + 4, "Test League");
    strcpy((char *)m + REC_ID(2) + 4, "Test Cup");
    CL = alloc(5 * CHK_CLUB_SIZE);
    w32(CHK_CLUBS, CL);
    w32(CHK_CLUB_COUNT, 5);
    for (uint32_t i = 0; i < 5; i++) {
        w32(CLUB(i), i);
        sprintf((char *)m + CLUB(i) + 4, "Club %u", i);
        w32(CLUB(i) + 0x53, NAT);
    }
    w32(CLUB(0) + 0x57, REC_ID(1));
    w32(CLUB(1) + 0x57, REC_ID(1));
    ST = alloc(30 * CHK_STAFF_SIZE);
    w32(CHK_STAFF, ST);
    w32(CHK_STAFF_COUNT, 30);
    for (uint32_t i = 0; i < 30; i++) {
        w32(STAFF(i), i);
        w32(STAFF(i) + 0x1a, NAT);
    }
    w32(STAFF(0) + 0x39, CLUB(0));
    w32(STAFF(1) + 0x39, CLUB(0));
    w32(STAFF(2) + 0x39, CLUB(1));
    w32(CLUB(0) + 0xd7, STAFF(0));
    w32(CLUB(0) + 0xd7 + 4, STAFF(1));
    w32(CLUB(1) + 0xd7, STAFF(2));
    VIRT = alloc(CHK_STAFF_SIZE);
    w32(VIRT, 50);
    /* Contracts: staff 0 has contract 0 with club 0; the rest none. */
    LINKS = alloc(30 * CHK_LINK_SIZE);
    w32(CHK_LINKS, LINKS);
    memset(m + LINKS, 0xff, 30 * CHK_LINK_SIZE);
    w32(LINKS, 0);
    CONTR = alloc(0x100);
    uint32_t mgr = alloc(16);
    w32(mgr, CONTR);
    w32(CHK_CONTRACTS, mgr);
    w32(CONTR + 4, 0);
    /* A ban of staff 0 under his nation's key 7. */
    DISC = alloc(0x40);
    BANS = alloc(0x40);
    w32(CHK_DISCIPLINE, DISC);
    w32(DISC + 0xc, BANS);
    w16(DISC + 0x12, 1);
    w32(BANS, 0);
    w32(BANS + 4, 7);
    /* A league of record 1 with clubs 0 and 1, one stage; a cup of record 2 with both clubs. */
    uint32_t table = alloc(16);
    w32(CHK_COMP_TABLE, table);
    w32(CHK_COMP_SLOTS, 4);
    LEAGUE = alloc(0x200);
    STAGE = alloc(0x200);
    ROWS = alloc(2 * 0x3b);
    ROWS2 = alloc(2 * 0x3b);
    uint32_t stages = alloc(16);
    w32(table + 4, LEAGUE);
    w32(LEAGUE + 4, REC_ID(1));
    m[LEAGUE + 0x43] = 2;
    m[LEAGUE + 0x44] = 0xff;
    w16(LEAGUE + 0x3e, 2);
    w16(LEAGUE + 0x40, 2002);
    w32(LEAGUE + 0x45, 1);
    w16(LEAGUE + 0xa7, 2);
    w32(LEAGUE + 0xb1, ROWS);
    w32(LEAGUE + 0xc, stages);
    w32(LEAGUE + 0x2c, 1);
    w32(LEAGUE + 0x30, 0);
    w32(stages, STAGE);
    w32(STAGE + 4, REC_ID(1));
    m[STAGE + 0x43] = 2;
    w16(STAGE + 0x3e, 2);
    w16(STAGE + 0xa7, 2);
    w32(STAGE + 0xb1, ROWS2);
    for (uint32_t i = 0; i < 2; i++) {
        w32(ROWS + 0x3b * i, CLUB(i));
        w32(ROWS2 + 0x3b * i, CLUB(i));
    }
    CUP = alloc(0x200);
    LIST = alloc(16);
    w32(table + 8, CUP);
    w32(CUP + 4, REC_ID(2));
    m[CUP + 0x43] = 1;
    w32(CUP + 0xee, LIST);
    w16(CUP + 0xf2, 2);
    w32(LIST, CLUB(0));
    w32(LIST + 4, CLUB(1));
    /* The nation's league table entry 0 holds the league; season 2002. */
    ARR = alloc(16);
    w32(ARR, LEAGUE);
    w32(CHK_ENTRIES, NAT);
    w32(CHK_ENTRIES + 0xc, 1);
    w32(CHK_ENTRIES + 0x10, ARR);
    w16(CHK_ENTRIES + 0x35, 2002);
    /* The fixture store: one block of 2002, today a league fixture of club 0 against club 1. */
    FM = alloc(0x1200);
    w32(CHK_FIXTURES, FM);
    w32(FM + 0x112c, FM);
    w16(FM + 0x1130, 2002);
    m[CHK_FIX_TYPES] = 1;
    LS = alloc(16);
    LT = alloc(16);
    NODE = alloc(16);
    FX = alloc(0x60);
    w32(FM + (10 * 3 + 0) * 4, LS);
    w32(LS, LT);
    w32(LT + 2, NODE);
    w32(NODE, FX);
    w32(FX + 0x14, REC_ID(1));
    w32(FX + 0x1c, CLUB(0));
    w32(FX + 0x20, CLUB(1));
    m[FX + 0x42] = 0;
    m[FX + 0x43] = 0xff;
    for (uint32_t k = CHK_KEYS_FIRST; k <= CHK_KEYS_LAST; k += 4) w32(k, 0xffffffffu);
    for (uint32_t k = CHK_KEYS2_FIRST; k <= CHK_KEYS2_LAST; k += 4) w32(k, 0xffffffffu);
    w32(CHK_KEYS_FIRST, 1);
}

/* The bad state of each check, in the order of checks_names. */
static void bad(int i)
{
    switch (i) {
    case 0: w32(CLUB(0) + 0xd7 + 8, STAFF(0)); break;             /* staff 0 in slots 0 and 2 */
    case 1: w32(CLUB(1) + 0xd7 + 4, VIRT); break;                 /* a virtual player, id 50 of 30 */
    case 2: w32(STAFF(2) + 0x39, 0); break;                       /* in club 1's squad, no club */
    case 3: w32(CLUB(1) + 0x53, 0); break;                        /* in a division, no nation */
    case 4: w32(LINKS + 3 * CHK_LINK_SIZE + 4, 0); break;         /* staff 3: loan contract, no main contract */
    case 5: w32(STAFF(0) + 0x39, 0); break;                       /* staff 0: main contract, no club */
    case 6: w32(CONTR + 4, 99); break;                            /* contract 0 names club id 99 */
    case 7: w32(BANS + 4, 8); break;                              /* ban under nation key 8 */
    case 8: w32(ROWS + 0x3b, 0); break;                           /* a table row with no club */
    case 9: w32(ROWS2 + 0x3b, CLUB(0)); break;                    /* club 0 twice in the stage table */
    case 10: w32(CLUB(1) + 0x57, 0); break;                       /* the division holds 1 club, the table 2 */
    case 11: w16(STAGE + 0x3e, 1); w16(STAGE + 0xa7, 0); break;  /* a group of one club, 0 matches */
    case 12: w32(LEAGUE + 0x30, 1); break;                        /* stage 1 of 1 */
    case 13: w32(FX + 0x20, 0); break;                            /* no away club */
    case 14: m[FX + 0x42] = 1; break;                             /* stage 1, current stage 0 */
    case 15: w32(LIST + 4, CLUB(0)); break;                       /* club 0 twice in the entrant list */
    case 16: w32(CHK_KEYS2_FIRST, 9); break;                      /* row 9 of 5 clubs */
    case 17: w16(LEAGUE + 0x40, 2000); break;                     /* edition 2000 in season 2002 */
    case 18: w32(LINKS + 4, 1); w32(CONTR + 0x50 + 4, 0); break;  /* staff 0: loan contract 1, also with club 0 */
    }
}

/* The game's stage room for the test league: eight slots, as a HolFirst with the size step on. */
static uint32_t slots_of_eight(void *ctx, uint32_t comp, uint32_t count)
{
    (void)ctx;
    return comp == LEAGUE ? 8u : count;
}

static int hits[64];
static char last[512];

static void on_fail(void *ctx, const char *name, uint64_t key, const char *detail)
{
    (void)ctx;
    (void)key;
    for (int i = 0; i < checks_count; i++)
        if (!strcmp(name, checks_names[i])) hits[i]++;
    snprintf(last, sizeof last, "%s: %s", name, detail);
}

int main(void)
{
    m = calloc(1, SIZE);
    if (!m) return 2;
    ChecksMem c = {m, SIZE, on_fail, NULL, NULL};
    uint32_t all = (uint32_t)((1ull << checks_count) - 1);
    int failed = 0;
    good();
    memset(hits, 0, sizeof hits);
    if (checks_run(&c, all)) {
        printf("FAIL  the good image fails: %s\n", last);
        failed++;
    }
    /* A table of empty rows (a stage before its draw), a ranking stage of 2 clubs with 0 matches and a club with no nation
     * in A Lower Division, and a player with no club in the squad of a club with no division, a virtual player of a human's club, a joint table of two divisions, a club with no nation in a division with no league object, and a complete edition that the rules table skips, are not faults. */
    good();
    w32(ROWS2, 0);
    w32(ROWS2 + 0x3b, 0);
    w16(LEAGUE + 0xa7, 0);
    w16(STAGE + 0xa7, 0);
    w32(CHK_KEY_LOWER, 3);                     /* club 2 in A Lower Division (record 3) with no nation */
    w32(CLUB(2) + 0x57, REC_ID(3));
    w32(CLUB(2) + 0x53, 0);
    w32(CHK_NATION_COUNT, 0);                  /* so club 2 is not a national side */
    w16(LEAGUE + 0x3e, 3);                     /* a joint table: club 4 of another division (record 0) in row 2 */
    w32(ROWS + 2 * 0x3b, CLUB(4));
    w32(CLUB(4) + 0x57, REC_ID(0));
    w32(CLUB(4) + 0x53, 0);                    /* club 4 has no nation, its division (record 0) no league object */
    w32(ARR + 4, CUP);                         /* entry 0 also holds a skipped edition: complete, 2 seasons behind */
    w32(CHK_ENTRIES + 0xc, 2);
    m[CUP + 0x43] = 2;
    w32(CUP + 0x45, 1);
    w32(CUP + 0xdd, 1);
    w16(CUP + 0x40, 2000);
    w32(CLUB(3) + 0xd7, STAFF(5));             /* club 3 (no division, an All-Star side) holds staff 5, no club */
    w32(STAFF(29) + 0x39, CLUB(0));            /* staff 29 (a human, one of the last 16 ids) manages club 0 */
    w32(CLUB(0) + 0xd7 + 40, VIRT);            /* the club a human views holds a virtual player */
    uint32_t vs = alloc(0x80);                 /* VIRTUAL_STAFF: club 1 (an AI club) is in viewed slot 16 */
    w32(CHK_VIRTUAL, vs);
    w32(vs + 0x18 + 16 * 4, CLUB(1));
    w32(CLUB(1) + 0xd7 + 8, VIRT);             /* the AI club a person last viewed keeps a virtual player */
    if (checks_run(&c, all)) {
        printf("FAIL  a normal state fails: %s\n", last);
        failed++;
    }
    /* The same AI club after the person views another club (slot 16 now holds club 0): the fault of F004. */
    w32(vs + 0x18 + 16 * 4, CLUB(0));
    memset(hits, 0, sizeof hits);
    if (!checks_run(&c, 1u << 1) || !hits[1]) {
        printf("FAIL  squad_virtual: an AI club that no slot views passes\n");
        failed++;
    } else {
        printf("ok    squad_virtual: no viewed slot: %s\n", last);
    }
    for (int i = 0; i < checks_count; i++) {
        good();
        bad(i);
        memset(hits, 0, sizeof hits);
        int n = checks_run(&c, 1u << i);
        if (!n || !hits[i]) {
            printf("FAIL  %s: the bad state passes\n", checks_names[i]);
            failed++;
        } else {
            printf("ok    %s: %s\n", checks_names[i], last);
        }
        good();
        memset(hits, 0, sizeof hits);
        if (checks_run(&c, 1u << i)) {
            printf("FAIL  %s: the good state fails: %s\n", checks_names[i], last);
            failed++;
        }
    }
    /* F124: the Eerste Divisie with six periods keeps +0x2c 6 and plays its play-off at stages 6 and 7 of a stage
     * array of eight (season_sizes_periods.c). Stage 7 is in the array; stage 8 is not. */
    {
        uint32_t eight = alloc(32);
        ChecksMem room = {m, SIZE, on_fail, NULL, slots_of_eight};
        good();
        w32(LEAGUE + 0xc, eight);
        for (uint32_t s = 0; s < 8; s++) w32(eight + 4 * s, STAGE);
        w32(LEAGUE + 0x2c, 6);
        w32(LEAGUE + 0x30, 7);
        memset(hits, 0, sizeof hits);
        if (checks_run(&room, 1u << 12)) {
            printf("FAIL  stage_index: stage 7 of a room of eight (+0x2c 6) fails: %s\n", last);
            failed++;
        } else {
            printf("ok    stage_index: stage 7 of a room of eight (+0x2c 6) passes\n");
        }
        w32(LEAGUE + 0x30, 8);
        memset(hits, 0, sizeof hits);
        if (!checks_run(&room, 1u << 12) || !hits[12]) {
            printf("FAIL  stage_index: stage 8 of a room of eight passes\n");
            failed++;
        } else {
            printf("ok    stage_index: %s\n", last);
        }
    }
    printf("%s: %d checks, %d failures\n", failed ? "FAIL" : "PASS", checks_count, failed);
    free(m);
    return failed ? 1 : 0;
}
