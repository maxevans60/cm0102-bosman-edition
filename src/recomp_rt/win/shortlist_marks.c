/* Stale bid marks of the computer clubs' shortlists (issue 290, 0.8.8). */
#include "shortlist_marks.h"

#include <string.h>

#define TRANSFERS 0xde1f54u
#define TOP_STAFF_ID 0xae2364u

static uint32_t get32(const uint8_t *mem, uint32_t at)
{
    uint32_t v;
    memcpy(&v, mem + at, 4);
    return v;
}

int shortlist_marks_waiting(const uint8_t *mem, uint32_t mgr, uint32_t club)
{
    return mem[get32(mem, mgr + 0xdcu) + 9u * get32(mem, club) + 4u] == 2;
}

int shortlist_marks_computer_club(const uint8_t *mem, uint32_t club)
{
    uint32_t manager = get32(mem, club + 0xcfu);
    return !manager || (int32_t)get32(mem, manager) < (int32_t)get32(mem, TOP_STAFF_ID) - 16;
}

void shortlist_marks_drop(uint8_t *mem, uint32_t mgr, uint32_t club)
{
    uint32_t entry = get32(mem, mgr + 0xdcu) + 9u * get32(mem, club);
    if (mem[entry + 4u] != 2) return;
    uint32_t slots = get32(mem, entry), offers = get32(mem, TRANSFERS);
    if (!slots || !offers) return;
    uint32_t list = get32(mem, offers), count = get32(mem, offers + 4u);
    for (uint32_t i = 0; i < 40u; i++) {
        uint32_t s = slots + 0x25u * i;
        int32_t player = (int32_t)get32(mem, s + 0xfu), mark = (int32_t)get32(mem, s + 0x17u);
        if (player < 0 || mark < 0) continue;
        uint32_t offer = (uint32_t)mark < count ? get32(mem, list + 4u * (uint32_t)mark) : 0;
        if (offer && get32(mem, offer + 0xcu) == (uint32_t)player && get32(mem, offer + 8u) == get32(mem, club))
            continue;
        memset(mem + s + 0xfu, 0xff, 4);
        memset(mem + s + 0x17u, 0xff, 4);
    }
}

void shortlist_marks_bid_ended(uint8_t *mem, uint32_t mgr, uint32_t club, uint32_t person)
{
    uint32_t entry = get32(mem, mgr + 0xdcu) + 9u * get32(mem, club);
    if (mem[entry + 4u] != 2) return;
    uint32_t slots = get32(mem, entry), id = get32(mem, person);
    for (uint32_t i = 0; slots && i < 40u; i++) {
        uint32_t s = slots + 0x25u * i;
        if (get32(mem, s + 0xfu) == id) memset(mem + s + 0x17u, 0xff, 4);
    }
}
