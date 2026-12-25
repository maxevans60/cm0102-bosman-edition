/* The up of a short mouse press waits for the game (user32.c, 0.7.2, forum report of 13 November 2026: "I sometimes
 * click on tactics and it won't click into it"). */
#ifndef PRESS_HOLD_H
#define PRESS_HOLD_H

#include <stdint.h>

#define PRESS_HOLD_POLLS 2
#define PRESS_HOLD_LONGEST 500u

typedef struct {
    int pressed;           /* 1 from the down to the up that goes to the game */
    uint32_t down_at;      /* the queue count after the down: the down is in the game once the head passes it */
    int polls;             /* input polls with the down in the game */
    int up_waits;          /* 1 while the up waits */
    uint64_t up_at;        /* when the up came */
} PressHold;

/* A down went into the queue; tail is the queue count after it. */
static inline void press_hold_down(PressHold *h, uint32_t tail)
{
    h->pressed = 1;
    h->down_at = tail;
    h->polls = 0;
    h->up_waits = 0;
}

/* An input poll ran; head is the queue count of the next message the game takes. */
static inline void press_hold_poll(PressHold *h, uint32_t head)
{
    if (h->pressed && (int32_t)(head - h->down_at) >= 0) h->polls++;
}

/* The up of the press came at now. 1: it waits (press_hold_due gives the moment). 0: it goes now. */
static inline int press_hold_up(PressHold *h, uint64_t now)
{
    if (!h->pressed || h->polls >= PRESS_HOLD_POLLS) {
        h->pressed = 0;
        return 0;
    }
    h->up_waits = 1;
    h->up_at = now;
    return 1;
}

/* 1 when the waiting up goes to the game now; the press then ends. */
static inline int press_hold_due(PressHold *h, uint64_t now)
{
    if (!h->up_waits || (h->polls < PRESS_HOLD_POLLS && now - h->up_at < PRESS_HOLD_LONGEST)) return 0;
    h->up_waits = 0;
    h->pressed = 0;
    return 1;
}

#endif
