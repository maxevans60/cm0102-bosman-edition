/* The pitch of the player profile (option position_fit, issue 251), without game memory, so that tests/positions can
 * test it: the places on the pitch, which of them a player can take, the colour of a place and where its dot is
 * (profile_pitch.c). */
#ifndef RECOMP_PITCH_LAYOUT_H
#define RECOMP_PITCH_LAYOUT_H

#include "position_keys.h"

#define PITCH_SPOTS 17
#define PITCH_ROWS 7            /* the forwards at the top, the goalkeeper at the bottom */

#define PITCH_PANEL 134         /* the width that the attribute table gives up, classic numbers (of 670) */
#define TABLE_LEFT 110          /* the attribute table of the profile: 0x6e to 0x30c */
#define TABLE_RIGHT 780

/* row 0 to 6 from the top, column 0 left, 1 centre, 2 right. */
static const struct PitchSpot { char name[4]; uint16_t mask; uint8_t row, column; } pitch_spots[PITCH_SPOTS] = {
    {"STL", 0x40 | 0x80, 0, 0}, {"STC", 0x40 | 0x100, 0, 1}, {"STR", 0x40 | 0x800, 0, 2},
    {"AML", 0x20 | 0x80, 1, 0}, {"AMC", 0x20 | 0x100, 1, 1}, {"AMR", 0x20 | 0x800, 1, 2},
    {"ML", 0x10 | 0x80, 2, 0},  {"MC", 0x10 | 0x100, 2, 1},  {"MR", 0x10 | 0x800, 2, 2},
    {"DML", 0x8 | 0x80, 3, 0},  {"DMC", 0x8 | 0x100, 3, 1},  {"DMR", 0x8 | 0x800, 3, 2},
    {"DL", 0x4 | 0x80, 4, 0},   {"DC", 0x4 | 0x100, 4, 1},   {"DR", 0x4 | 0x800, 4, 2},
    {"SW", 0x2, 5, 1},
    {"GK", 0x1, 6, 1},
};

/* 1 when the player can take the place: a position rating and, on D to F, a side rating of 10 or more (the game's
 * "able"). For D and DM on a side the wing-back rating counts as the position rating (0x6e2f20). */
static inline int pitch_able(const uint8_t r[PK_RATINGS], uint16_t mask)
{
    if (mask & 0x3) return r[mask & 1 ? 0 : 1] >= 10;
    int pos = 0;
    for (int i = 2; i < 7; i++)
        if (mask & pk_bits[i] && r[i] >= 10) pos = 1;
    if (mask & 0xc && r[PK_WING_BACK] >= 10) pos = 1;
    return pos && r[mask & 0x80 ? PK_LEFT : mask & 0x800 ? PK_RIGHT : PK_CENTRE] >= 10;
}

/* The colour of a place from its rating, 1 to 20, or 0 for no fit: 2 green from 3.5 of 5 (in half stars, as the
 * stars of the Best XI cards), 1 yellow below, 0 the faint dot. */
static inline int pitch_class(int shown) { return shown <= 0 ? 0 : (shown + 1) / 2 >= 7 ? 2 : 1; }

/* The centre of a place's dot on a pitch x1..y2 (any units). The label goes under it, inside the row. */
static inline void pitch_dot(const struct PitchSpot *s, int x1, int y1, int x2, int y2, int *x, int *y)
{
    *x = x1 + (x2 - x1) * (2 * s->column + 1) / 6;
    *y = y1 + (y2 - y1) * (4 * s->row + 1) / (4 * PITCH_ROWS);
}

/* A left edge in the attribute table made to fit the narrower table. */
static inline int pitch_table_x(int x)
{
    return TABLE_LEFT + (x - TABLE_LEFT) * (TABLE_RIGHT - TABLE_LEFT - PITCH_PANEL) / (TABLE_RIGHT - TABLE_LEFT);
}

#endif
