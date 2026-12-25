/* The Russian First Division at its real count (0.7.2 league sizes, slice 12; spec
 * docs/specs/2026-11-13-league-sizes-0.7.2-spec.md, D22). season_sizes_rus.c, tools/recomp/sizes_rus_tur.py. */
#ifndef RECOMP_SEASON_SIZES_RUS_H
#define RECOMP_SEASON_SIZES_RUS_H

#include <stdint.h>

/* RusFirst::create_table 0x7ea6c0 takes the clubs of the division into a stack array of 18 pointers at esp + 0x10
 * (`cmp bl, 0x12` at 0x7ea77d, store at 0x7ea787). */
#define RUS_FIRST_TAKE 18
#define RUS_FIRST_TAKE_MAX 22

/* The bound of the take loop for a table of `count` clubs. */
/* 1 when a division record is one of the six zones of the Russian Second Division ([0x9cf914] to [0x9cf928], which
 * RusPrm's exchange 0x7ebe20 reads at 0x7ebf87..0x7ebfa8). */
int season_sizes_rus_zone(uint32_t record);

static inline int season_rus_first_take(int count)
{
    if (count <= RUS_FIRST_TAKE) return RUS_FIRST_TAKE;
    return count > RUS_FIRST_TAKE_MAX ? RUS_FIRST_TAKE_MAX : count;
}

/* The match days of RusPrm::create_schedule 0x7ead50 (stage -1). */
#define RUS_PRM_DAY_BYTES 0x41
#define RUS_PRM_DAYS_WRITTEN 31

static inline uint32_t season_rus_prm_days_bytes(void)
{
    return (uint32_t)RUS_PRM_DAY_BYTES * RUS_PRM_DAYS_WRITTEN;      /* in every game */
}

#endif
