/* The divisions that play a play-off ladder or a play-out (0.7.4 slice 2, season_ladder.h), one row a line. */
#include "season_ladder.h"

#include <stddef.h>

#define PEN LADDER_PENALTIES
#define HIGH LADDER_HIGHER_PLACE
#define ETH LADDER_ET_HIGHER
#define SPA_PO "3rd to 6th (reserve teams excluded, next club moves up) play off for 1 place"

const SeasonLadder season_ladder_rows[] = {
    /* P01. */
    {"eng_first", 2026, 0, "5v8 and 6v7 single-leg eliminators", 6, 3, 2, LADDER_NEUTRAL, PEN, PEN, PEN, 0, 0, 0, NULL,
     -1, 1, 0, 0, 0},
    /* P08 and the play-out of 2003/04 (P12). */
    {"ita_ser_b", 2003, 2003, "6th v Serie A 15th", 1, 6, 2, LADDER_TWO_LEGS, PEN, PEN, PEN, 0, 0, 3,
     "relegation play-out 20th v 21st", 5, 0, 1, 0, 0},
    /* P09. */
    {"ita_ser_b", 2004, 2012, "3rd to 6th, semi-finals and final over two legs", 4, 3, 2, LADDER_TWO_LEGS, HIGH, HIGH,
     ETH, 9, 0, 3, "play-out 4th-last v 5th-last (two legs; not held if gap over 4 points)", 4, 0, 0, 0, 0},
    /* P10, P12. */
    {"ita_ser_b", 2013, 2014, "only clubs within 14 points of the 3rd", 6, 3, 2, LADDER_TWO_LEGS, ETH, HIGH, HIGH, 9,
     14, 3, "play-out 4th-last v 5th-last (two legs; not held if gap over 4 points)", 4, 0, 0, 0, 0},
    /* P10, P12. */
    {"ita_ser_b", 2015, 2016, "only clubs within 14 points of the 3rd", 6, 3, 2, LADDER_TWO_LEGS, ETH, HIGH, HIGH, 9,
     14, 3, "play-out 4th-last v 5th-last (two legs; not held if gap over 4 points)", 4, 0, 0, 1, 0},
    /* P11, P12. */
    {"ita_ser_b", 2017, 0, "3rd to 8th regardless of the points gap", 6, 3, 2, LADDER_TWO_LEGS, ETH, HIGH, HIGH, 14, 0,
     3, "+ play-out", 4, 0, 0, 1, 0},
    /* P18. */
    {"spa_second", 2010, 2010, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, PEN, PEN, PEN, 0, 0, 0, NULL, -1, 0, 0, 0, 3},
    {"spa_second", 2011, 2013, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 3},
    {"spa_second", 2014, 2014, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 4},
    {"spa_second", 2015, 2019, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 3},
    {"spa_second", 2020, 2020, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 7},
    {"spa_second", 2021, 2021, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 8},
    {"spa_second", 2022, 2022, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 6},
    {"spa_second", 2023, 2023, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 7},
    {"spa_second", 2024, 0, SPA_PO, 4, 3, 2, LADDER_TWO_LEGS, ETH, ETH, ETH, 0, 0, 0, NULL, -1, 0, 0, 0, 6},
    /* P53. */
    {"jap_j2", 2011, 2014, "3rd to 6th: single-match semi-finals", 4, 3, 1, LADDER_NEUTRAL, HIGH, HIGH, HIGH, 0, 0, 0,
     NULL, -1, 0, 0, 0, 0},
    /* P53. */
    {"jap_j2", 2015, 2016, "3rd to 6th: single-match semi-finals", 4, 3, 1, LADDER_AT_HIGHER, HIGH, HIGH, HIGH, 0, 0,
     0, NULL, -1, 0, 0, 0, 0},
    /* J2 2023 (row aus-jap-kor-238, season 2022/23, item X19, issue 188): the J.League rules of 20 December 2022 put
     * the semi-finals and the final at the higher place. */
    {"jap_j2", 2022, 2022, "3rd to 6th play-off, single matches", 4, 3, 1, LADDER_AT_HIGHER, HIGH, HIGH, HIGH, 0, 0, 0,
     NULL, -1, 0, 0, 0, 0},
    /* P53. */
    {"jap_j2", 2023, 2024, "3rd to 6th play-off, single matches", 4, 3, 1, LADDER_AT_HIGHER, HIGH,
     HIGH, HIGH, 0, 0, 0, NULL, -1, 0, 0, 0, 0},
    {"jap_j2", 2026, 2026, "3rd to 6th play-off, single matches", 4, 3, 1, LADDER_AT_HIGHER, HIGH,
     HIGH, HIGH, 0, 0, 0, NULL, -1, 0, 0, 0, 0},
};

const int season_ladder_row_count = (int)(sizeof season_ladder_rows / sizeof season_ladder_rows[0]);
