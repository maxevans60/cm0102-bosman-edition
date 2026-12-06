/* The viewed slot of VIRTUAL_STAFF (virtual_slot.c, fault F323). Pure, so tests/seasons/test_virtual_slot.c
 * runs it on a made-up memory image. */
#ifndef VIRTUAL_SLOT_H
#define VIRTUAL_SLOT_H

#include <stdint.h>

#define VS_SLOTS 0x18u          /* VIRTUAL_STAFF +0x18: the viewed club of each human slot, 17 entries */
#define VS_SLOT_COUNT 17
#define VS_MANAGERS 0xb74c26u   /* the manager of a player slot, 0x300 bytes a slot */
#define VS_PLAYER_SLOT 0xb77c7au /* s16: the player slot that has the turn */
#define VS_STAFF_COUNT 0xae2364u

/* The address of the viewed slot that 0x90d860 clears, as 0x90d860 computes it (0x90d86b..0x90d886): the s16
 * difference of the staff count and the turn's manager id, minus 1, or 16 with no manager. 0 outside 0..16. */
uint32_t virtual_slot_at(const uint8_t *m, uint32_t vs);

/* 1 when the slot must keep its club after 0x90d860 freed another club: the slot held a club, not the freed one,
 * and not the turn's own club (own: the manager's club +0x39, 0 for none). */
int virtual_slot_keep(uint32_t viewed, uint32_t freed, uint32_t own);

#endif
