/* The budget checks that keep eax of `Finance::get_transfer_budget` 0x598800 and then pass 2,147,483,647 (issue 281,
 * win/original_faults.c): the funds check of a deal and the board's two money checks. No game memory here.
 *
 * The funds check of a deal.
 * `TRANSFER_MANAGER::check_offer_restrictions` 0x8cfc90 keeps eax of `Finance::get_transfer_budget` 0x598800
 * (call 0x8cfe2d), sets a negative budget to 0 (0x8cfe32..0x8cfe3e) and puts it into a Cash (0x8cfe42). It rounds
 * that Cash with `Cash::round` 0x43f4e0 (flags 4, at 0x8cfe51): to the chosen currency (rate at 0xad9cb8), to the
 * nearest display step, one step up, and back to pounds. Only the 32-bit result comes back, and `cdq` at 0x8cfe56
 * makes the 64-bit budget that the human's check compares with the fee (0x8cfe80: budget x 1.1 against the fee) and
 * adds the pending fees to (0x8cff1c..0x8cff3e).
 * A budget at or near 2,147,483,647 rounds to more than 2,147,483,647, and cdq turns it negative, so every deal
 * fails with "do not currently have enough funds". The wrap of 0x598800 clamps every budget above 2,147,483,647 to
 * 2,147,483,647 for this caller, so every club with a budget above it met the fault.
 *
 * In place of cdq: with the money fixes off, the original's cdq. With them on, the full 64-bit budget when the wrap
 * clamped it, else the rounded amount, which is never negative: the Cash holds 0 to 2,147,483,647, so a negative
 * result is the wrap of the round, and the amount is the unsigned word. */
#ifndef MONEY_OFFER_H
#define MONEY_OFFER_H

#include <stdint.h>

/* The full budget of the last call of 0x598800. Every call notes it, so a later call from another caller replaces
 * it, and the one caller that reads it clears it. `clamped` is 1 when the money fixes are on and the budget is above
 * 2,147,483,647, so the wrap gave that caller 2,147,483,647. `low` is 1 when the budget is below -2,147,483,648, so
 * the wrap gave 0x80000000. The funds check of a deal sets a negative budget to 0, so only the board reads `low`. */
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
 * 0x6a8e43) and `decide_ultimatum_response` 0x6aca50 (call 0x6acf96). Each adds ftol of the board record's net
 * transfer spend (+0x38, a double: fees paid are added at 0x69665a, fees received taken off at 0x6967e8, cleared
 * for a new manager at 0x6950b4) to eax of the budget (`add ebp, eax` 0x6a8e56, `add ebx, eax` 0x6acfa5). The sum
 * is compared signed with an amount from the club reputation, at most 37,500,000 (0x6a8f03, 0x6ad09c): above it,
 * the board refuses more money. With the clamp at 2,147,483,647 any net spend above 0 wrapped the sum negative, so
 * the board of a rich club read it as short of money. `spend` is the 64-bit ftol (edx:eax of 0x945640).
 * With the money fixes off, the original's 32-bit add. With them on, the full budget plus the spend, kept in the
 * 32-bit range so that the signed compare with the reputation amount gives the 64-bit answer. The wrap clamps a
 * budget below -2,147,483,648 to that floor too, and the full budget is kept for that clamp as well. */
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
