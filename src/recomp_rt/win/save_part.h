/* Our own parts of a save container (season.c for the format, the proof that the original skips them and the order
 * of the writes). */
#ifndef RECOMP_SAVE_PART_H
#define RECOMP_SAVE_PART_H

#include <stdint.h>

/* Adds or replaces the part in the save at host. 0 on success; a failure leaves the old file whole. */
int save_part_add(const char *host, const char *name, const uint8_t *data, uint32_t size);

/* Reads the part into a block that the caller frees. 1 read, 0 no such part or no container, -1 damaged: its size
 * is not in min..max, or its bytes end early. */
int save_part_read(const char *host, const char *name, uint32_t min, uint32_t max, uint8_t **data, uint32_t *size);

/* The decoder of zread 0x932c30: n bytes out of at most room stored bytes. 0 when the bytes end early. */
int save_part_decode(const uint8_t *in, uint32_t room, uint8_t *out, uint32_t n);

#endif
