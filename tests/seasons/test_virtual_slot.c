/* ctest virtual_slot (fault F323): the viewed slot of VIRTUAL_STAFF after 0x90d860 frees a club, on a made-up
 * memory image. The test clears the slot as 0x90d860 does (0x90d886) and then applies the fix of virtual_slot.c. */
#include "virtual_slot.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIZE 0x1000000u
static uint8_t *m;
static void w32(uint32_t a, uint32_t v) { memcpy(m + a, &v, 4); }
static void w16(uint32_t a, int v) { int16_t x = (int16_t)v; memcpy(m + a, &x, 2); }
static uint32_t r32(uint32_t a) { uint32_t v; memcpy(&v, m + a, 4); return v; }

#define VS 0xde0000u
#define MGR 0xd00000u
#define OWN 0xc00000u   /* the human's club */
#define AI1 0xc10000u   /* the AI club a person viewed */
#define AI2 0xc20000u   /* the AI club that signs a player */

static int failed;

/* The slot after 0x90d860 (freed) with the slot holding viewed; manager present or not. */
static uint32_t after(uint32_t viewed, uint32_t freed, int manager)
{
    memset(m, 0, SIZE);
    w32(VS_STAFF_COUNT, 1000);
    w16(VS_PLAYER_SLOT, 1);
    if (manager) {
        w32(VS_MANAGERS + 0x300, MGR);
        w32(MGR, 999);               /* the last staff id: slot 0 */
        w32(MGR + 0x39, OWN);
    }
    uint32_t at = virtual_slot_at(m, VS);
    if (at != VS + VS_SLOTS + 4u * (manager ? 0u : 16u)) {
        printf("FAIL  slot address %x\n", at);
        failed++;
        return 0xffffffffu;
    }
    w32(at, viewed);
    w32(at, 0);                      /* 0x90d860 clears the slot */
    if (virtual_slot_keep(viewed, freed)) w32(at, viewed);
    return r32(at);
}

static void expect(const char *what, uint32_t got, uint32_t want)
{
    if (got != want) {
        printf("FAIL  %s: slot %x, want %x\n", what, got, want);
        failed++;
    } else {
        printf("ok    %s\n", what);
    }
}

int main(void)
{
    m = calloc(1, SIZE);
    if (!m) return 2;
    expect("an AI signing keeps the viewed AI club", after(AI1, AI2, 1), AI1);
    expect("a signing of the viewed AI club clears it", after(AI1, AI1, 1), 0);
    expect("an AI signing keeps the human's own club (it stays when he leaves the job)", after(OWN, AI2, 1), OWN);
    expect("a signing of the human's own club clears it", after(OWN, OWN, 1), 0);
    expect("an empty slot stays empty", after(0, AI2, 1), 0);
    expect("no manager: slot 16 keeps the viewed AI club", after(AI1, AI2, 0), AI1);
    free(m);
    printf("%s: %d failures\n", failed ? "FAIL" : "PASS", failed);
    return failed ? 1 : 0;
}
