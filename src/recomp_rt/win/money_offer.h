/* The budget of the funds check of a deal (issue 281, win/original_faults.c). No game memory here.
 *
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

static inline int64_t money_offer_budget(int fixes, int clamped, int64_t full, uint32_t rounded)
{
    if (!fixes) return (int64_t)(int32_t)rounded;
    if (clamped) return full;
    return (int32_t)rounded < 0 ? (int64_t)rounded : (int64_t)(int32_t)rounded;
}

#endif
