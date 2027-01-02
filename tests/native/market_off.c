/* The names of market_par.c for a test program that has no market workers: the code runs as in the game process. */
#include "market_par.h"

#include <stdlib.h>

int mp_worker, mp_alias_n;
void mp_bail(void) { abort(); }
uint32_t mp_alias(uint32_t addr, uint32_t size) { (void)size; return addr; }
uint32_t mp_held_slow(uint32_t addr) { return addr; }
