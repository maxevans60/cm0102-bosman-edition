/* The Russian First Division at its real count (0.7.2 league sizes, slice 12; spec
 * docs/specs/2026-11-13-league-sizes-0.7.2-spec.md, D22). season_sizes_rus.c, tools/recomp/sizes_rus_tur.py. */
#ifndef RECOMP_SEASON_SIZES_RUS_H
#define RECOMP_SEASON_SIZES_RUS_H

#include <stdint.h>

/* RusFirst::create_table 0x7ea6c0 takes the clubs of the division into a stack array of 18 pointers at esp + 0x10
 * (`cmp bl, 0x12` at 0x7ea77d, store at 0x7ea787). The array runs into the text buffer at esp + 0x58, which only the
 * error path of a failed allocation uses (0x7ea6eb..0x7ea741, before the loop). The next buffer starts at
 * esp + 0x158 (frame 0x248, sub esp at 0x7ea6c0), so 22 pointers (to esp + 0x68) are safe. */
#define RUS_FIRST_TAKE 18
#define RUS_FIRST_TAKE_MAX 22

/* The bound of the take loop for a table of `count` clubs: the original's 18, or the count when it is larger, up to
 * RUS_FIRST_TAKE_MAX. A smaller count keeps 18: the loop takes the clubs of the division up to 18, orders them
 * (0x4afbd0: a qsort, then random swaps) and adds the first `count` (0x7ea7bf), so a division of `count` clubs still
 * enters in full. */
/* 1 when a division record is one of the six zones of the Russian Second Division ([0x9cf914] to [0x9cf928], which RusPrm's
 * exchange 0x7ebe20 reads at 0x7ebf87..0x7ebfa8). No object plays them. */
int season_sizes_rus_zone(uint32_t record);

static inline int season_rus_first_take(int count)
{
    if (count <= RUS_FIRST_TAKE) return RUS_FIRST_TAKE;
    return count > RUS_FIRST_TAKE_MAX ? RUS_FIRST_TAKE_MAX : count;
}

/* The match days of RusPrm::create_schedule 0x7ead50 (stage -1). The class allocates 30 of 0x41 bytes (push 0x79e at
 * 0x7ead88) and gives the count 30 (0x7ead8d), but in a year of a live World Cup or Euro with Russia in it, it writes 31:
 * 0x68a160 with the index 0x1e (0x7eb15e, 0x7eb161), 12 November, after 5 November as the 30th. 0x68a160 stores +0 to
 * +4 and the dword +0x3d of a record, so 0x41 bytes past the block are written: a 0 byte over the state of the heap
 * header of the second block after it, and the game stops with code 70 when that block is freed (a 2016 game with
 * Belgium, Denmark, Greece, Japan, Russia and Turkey: written on day 175 of 2020, freed in June 2021). The block holds
 * the 31 match days that the class writes. The count stays 30, so no one reads the last one. */
#define RUS_PRM_DAY_BYTES 0x41
#define RUS_PRM_DAYS 30
#define RUS_PRM_DAYS_WRITTEN 31

static inline uint32_t season_rus_prm_days_bytes(void)
{
    return (uint32_t)RUS_PRM_DAY_BYTES * RUS_PRM_DAYS_WRITTEN;      /* in every game (Max, 2 December 2026; an exception to L3) */
}

#endif
