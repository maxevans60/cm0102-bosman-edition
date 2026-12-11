/* The pure decisions of the FA's verdict on a World Cup qualifying campaign (issue 282, group fa_verdicts of
 * original_faults.c and rt_wcq26_south_america_bound of season_wcq26.c). A grade is 1 better than the expectation,
 * 0 as expected, -1 worse. */
#ifndef RECOMP_FA_VERDICTS_H
#define RECOMP_FA_VERDICTS_H

/* Africa (0x911ba0, F513): the grade of a favourite (predicted 1st), by its final place code. The original gave -1
 * always, also to a group winner. */
static inline int fa_africa_favourite_grade(int final_place)
{
    return final_place == 1 ? 0 : -1;
}

/* Asia (0x920260, F514): the grade of a team that ended within the direct places of its final group. A favourite
 * (predicted 1st) gets 0, the others 1. */
static inline int fa_asia_qualified_grade(int predicted)
{
    return predicted == 1 ? 0 : 1;
}

/* South America (0x921630 and 0x921670, F511): the bound the two functions read. The original's 6 is its 4 direct
 * places plus 2. In the 2026 gate the direct places are 6, so the bound is 8. */
static inline unsigned fa_south_america_bound(int gate, unsigned original)
{
    return gate ? 8u : original;
}

/* The table places that count as qualified: a place below the bound less the exempt hosts (+0xee). 2006: 5 places.
 * The 2026 gate: 7. The gate with 3 hosts (2030): 4. */
static inline int fa_south_america_places(unsigned bound, int hosts)
{
    int n = (int)bound - hosts - 1;
    return n > 0 ? n : 0;
}

#endif
