/* The key attributes of a position, the fit of a player for a position mask, and the colour of a fit, without game
 * memory, so that tests/positions can test them (picker.c, best_xi.c, position_views.c). */
#ifndef RECOMP_POSITION_KEYS_H
#define RECOMP_POSITION_KEYS_H

#include <stdint.h>

#define ATTRIBUTES 31             /* the shown attributes, 1 to 31 in the getter 0x5431e0 (names: 0x5428a0) */
enum { ACCELERATION = 1, AGGRESSION, AGILITY, ANTICIPATION, BALANCE, BRAVERY, CREATIVITY, CROSSING,
       DECISIONS, DETERMINATION, DRIBBLING, FINISHING, FLAIR, HANDLING, HEADING, INFLUENCE, JUMPING,
       LONG_SHOTS, MARKING, OFF_THE_BALL, PACE, PASSING, POSITIONING, REFLEXES, SET_PIECES, STAMINA,
       STRENGTH, TACKLING, TEAMWORK, TECHNIQUE, WORK_RATE };

/* The key attributes of each position, ended by 0. */
enum { ROLE_GK, ROLE_DC, ROLE_DLR, ROLE_DMC, ROLE_MC, ROLE_MLR, ROLE_AM, ROLE_FC };
static const uint8_t pk_keys[][7] = {
    [ROLE_GK] = {HANDLING, REFLEXES, AGILITY, POSITIONING, JUMPING},
    [ROLE_DC] = {TACKLING, MARKING, HEADING, POSITIONING, STRENGTH, JUMPING},
    [ROLE_DLR] = {TACKLING, MARKING, PACE, POSITIONING, CROSSING},
    [ROLE_DMC] = {TACKLING, POSITIONING, PASSING, TEAMWORK, WORK_RATE},
    [ROLE_MC] = {PASSING, DECISIONS, TEAMWORK, WORK_RATE, TECHNIQUE},
    [ROLE_MLR] = {CROSSING, DRIBBLING, PACE, PASSING, TECHNIQUE},
    [ROLE_AM] = {PASSING, CREATIVITY, DECISIONS, TECHNIQUE, FLAIR},
    [ROLE_FC] = {FINISHING, OFF_THE_BALL, ANTICIPATION, TECHNIQUE, PACE},
};

#define PK_RATINGS 11      /* the bytes +0x0f to +0x19 of the player data */
enum { PK_WING_BACK = 7, PK_RIGHT = 8, PK_LEFT = 9, PK_CENTRE = 10 };
static const uint16_t pk_bits[7] = {0x1, 0x2, 0x4, 0x8, 0x10, 0x20, 0x40};

/* The fit of a player for a slot mask, 1 to 20: the lower of the position and the side rating. */
static inline int pk_fit(const uint8_t r[PK_RATINGS], uint16_t mask, uint16_t *bit)
{
    int pos = 0, side = 20;
    if (bit) *bit = 0;
    for (int i = 0; i < 7; i++)
        if (mask & pk_bits[i] && r[i] > pos) {
            pos = r[i];
            if (bit) *bit = pk_bits[i];
        }
    if (!(mask & 1) && (mask & 0x880) && (mask & 0xc) && r[PK_WING_BACK] > pos) {
        pos = r[PK_WING_BACK];
        if (bit) *bit = (mask & 0x4) ? 0x4 : 0x8;
    }
    if (!(mask & 1)) {
        if (mask & 0x80) side = r[PK_LEFT];
        else if (mask & 0x800) side = r[PK_RIGHT];
        else if (mask & 0x700) side = r[PK_CENTRE];
    }
    return pos < side ? pos : side;
}

/* The role (ROLE_*) whose key attributes count for a position bit; wide is not 0 for a slot on a side. */
static inline int pk_role_of_bit(uint16_t bit, int wide)
{
    return bit == 0x1 ? ROLE_GK : bit == 0x2 ? ROLE_DC : bit == 0x4 ? (wide ? ROLE_DLR : ROLE_DC)
         : bit == 0x8 ? ROLE_DMC : bit == 0x10 ? (wide ? ROLE_MLR : ROLE_MC) : bit == 0x20 ? ROLE_AM
         : ROLE_FC;
}

/* The role of a player's main position, from his ratings alone. */
static inline int pk_main_role(const uint8_t r[PK_RATINGS])
{
    int wide = (r[PK_LEFT] > r[PK_RIGHT] ? r[PK_LEFT] : r[PK_RIGHT]) > r[PK_CENTRE];
    int best = 0, rating = 0;
    for (int i = 0; i < 7; i++) {
        int v = r[i];
        if (wide && (i == 2 || i == 3) && r[PK_WING_BACK] > v) v = r[PK_WING_BACK];   /* as pk_fit */
        /* The forward wins a tie with the attacking midfielder: a striker must not get the AM keys. */
        if (v > rating || (v == rating && v && i == 6 && best == 5)) { rating = v; best = i; }
    }
    if (!rating) return -1;
    return pk_role_of_bit(pk_bits[best], wide);
}

/* 1 when attribute k (1 to 31) is a key attribute of the role. */
static inline int pk_is_key(int role, int k)
{
    if (role < 0 || role > ROLE_FC) return 0;
    for (const uint8_t *p = pk_keys[role]; *p; p++)
        if (*p == k) return 1;
    return 0;
}

/* The colour (RGB565) of a fit for a position (issue 75): green for 15 or more (natural, accomplished), amber for 10
 * to 14 (competent), red below 10. */
static inline uint16_t pk_fit_colour(int fit)
{
    return fit >= 15 ? 0x37E6u : fit >= 10 ? 0xFD84u : 0xFA8Au;
}

/* The attribute (1 to 31) whose name in names[k] is text, with the leading spaces of the profile's "  %s" dropped,
 * or 0 (position_views.c). */
static inline int pk_attribute_of(const char (*names)[100], const char *text)
{
    while (*text == ' ') text++;
    if (!*text) return 0;
    for (int k = 1; k <= ATTRIBUTES; k++) {
        const char *a = names[k], *b = text;
        while (*a && *a == *b) a++, b++;
        if (!*a && !*b) return k;
    }
    return 0;
}

/* Planning views (issue 79): 1 when a player who cannot play for this reason (0 can play, 1 injured, 2 away with a
 * national team, 3 a ban, a loan or the rules) stays in the list. */
static inline int pk_plan_listed(int reason, int leave_grey) { return !(reason > 1 && leave_grey); }

#endif
