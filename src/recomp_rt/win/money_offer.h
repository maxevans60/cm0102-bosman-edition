/* The budget checks that keep eax of `Finance::get_transfer_budget` 0x598800 and then pass 2,147,483,647 (issue 281,
 * win/original_faults.c): the funds check of a deal and the board's two money checks. */
#ifndef MONEY_OFFER_H
#define MONEY_OFFER_H

#include <stdint.h>

/* The full budget of the last call of 0x598800. */
struct money_budget_keep {
    uint32_t from;     /* the return address of the call */
    int clamped;
    int64_t full;
    int low;
};

static inline void money_budget_note(struct money_budget_keep *k, uint32_t from, int fixes, int64_t v)
{
    k->from = from;
    k->clamped = fixes && v > INT32_MAX;
    k->full = v;
    k->low = fixes && v < INT32_MIN;
}

/* 1 and the full budget when the last call came from `from` and was clamped, else 0. Clears the note. */
static inline int money_budget_take(struct money_budget_keep *k, uint32_t from, int64_t *full)
{
    int ok = k->from == from && k->clamped;
    *full = ok ? k->full : 0;
    k->from = 0;
    k->clamped = 0;
    k->low = 0;
    return ok;
}

/* The board's read: 1 and the full budget when the last call came from `from` and the wrap clamped it, above or
 * below. Clears the note. */
static inline int money_budget_take_board(struct money_budget_keep *k, uint32_t from, int64_t *full)
{
    int ok = k->from == from && (k->clamped || k->low);
    *full = ok ? k->full : 0;
    k->from = 0;
    k->clamped = 0;
    k->low = 0;
    return ok;
}

static inline int64_t money_offer_budget(int fixes, int clamped, int64_t full, uint32_t rounded)
{
    if (!fixes) return (int64_t)(int32_t)rounded;
    if (clamped) return full;
    return (int32_t)rounded < 0 ? (int64_t)rounded : (int64_t)(int32_t)rounded;
}

/* The board's money checks: `MANAGER_MANAGER::handle_board_request` 0x6a8810 (the "transfer funds" request, call
 * 0x6a8e43) and `decide_ultimatum_response` 0x6aca50 (call 0x6acf96). */
static inline uint32_t money_board_funds(int fixes, int clamped, int64_t full, uint32_t budget, int64_t spend)
{
    if (!fixes) return budget + (uint32_t)spend;
    const int64_t lim = (int64_t)1 << 62;    /* ftol of a double out of range is INT64_MIN */
    if (spend > lim) spend = lim;
    if (spend < -lim) spend = -lim;
    int64_t b = clamped ? full : (int64_t)(int32_t)budget;
    if (b > lim) b = lim;
    int64_t sum = b + spend;
    if (sum > INT32_MAX) sum = INT32_MAX;
    if (sum < INT32_MIN) sum = INT32_MIN;
    return (uint32_t)(int32_t)sum;
}

#endif
