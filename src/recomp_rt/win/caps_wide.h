/* International caps and goals above 255. */
#ifndef RECOMP_CAPS_WIDE_H
#define RECOMP_CAPS_WIDE_H

#include <stdint.h>

#define CAPS_BYTE_MAX 255u

/* The new byte after one more cap for the player with this id and this byte: byte + 1 up to 255, then 255 while the
 * store counts on. */
uint32_t caps_wide_add(uint32_t id, uint32_t byte);

/* The full caps of the player with this id and this byte: the stored count when the byte is 255, else the byte. */
uint32_t caps_wide_full(uint32_t id, uint32_t byte);

/* The number of players with a stored count. */
int caps_wide_count(void);

/* International goals. */
uint32_t goals_wide_add(uint32_t id, uint32_t byte, uint32_t n);
uint32_t goals_wide_full(uint32_t id, uint32_t byte);
int goals_wide_count(void);

/* Before a new game, a load, and the end of a game: no stored counts. */
void caps_wide_reset(void);

/* The fields of the season part. */
int caps_wide_form(void);
uint32_t caps_wide_part_size(void);
void caps_wide_part_write(uint8_t *out);
int caps_wide_part_read(const uint8_t *in, uint32_t n, uint32_t form);
/* Version 5 and later (0.6.2 slice 4b): both fields always, the caps then the goals, with counts 0 when empty. */
uint32_t caps_wide_part_size_all(void);
void caps_wide_part_write_all(uint8_t *out);

#endif
