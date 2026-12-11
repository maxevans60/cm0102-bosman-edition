/* ctest offer_budget (issue 281): the budget checks of src/recomp_rt/win/money_offer.h that pass 2,147,483,647 after
 * the clamp of get_transfer_budget 0x598800: the funds check of a deal (F510), the board's two money checks (F512),
 * and the note of the full budget that original_faults.c keeps for them.
 * The figures are from the forum save of issue 281 (Panionios, 13.6.2182): a budget of 10,884,037,596, clamped to
 * 2,147,483,647 for the check, which Cash::round 0x43f4e0 turned into 2,148,000,000, a negative word. */
#include "money_offer.h"

#include <stdio.h>

static int fails;

static void expect(const char *what, int64_t got, int64_t want)
{
    if (got != want) {
        printf("FAIL: %s: %lld, expected %lld\n", what, (long long)got, (long long)want);
        fails++;
    }
}

int main(void)
{
    const uint32_t rounded = 2148000000u;     /* the round of 2,147,483,647 */
    /* The fault: cdq of the rounded word is negative, so no fee fits. */
    expect("fixes off: the original's cdq", money_offer_budget(0, 1, 10884037596LL, rounded), -2146967296LL);
    expect("fixes on, clamped: the full budget", money_offer_budget(1, 1, 10884037596LL, rounded), 10884037596LL);
    /* A budget below the clamp whose round passed 2,147,483,647: the unsigned amount. */
    expect("fixes on, round wrapped", money_offer_budget(1, 0, 2147400000LL, rounded), 2148000000LL);
    /* Every budget that fits keeps the original's value. */
    expect("fixes on, a small budget", money_offer_budget(1, 0, 21500000LL, 22000000u), 22000000LL);
    expect("fixes on, no budget", money_offer_budget(1, 0, -5000000LL, 0u), 0LL);
    expect("fixes off, a small budget", money_offer_budget(0, 0, 21500000LL, 22000000u), 22000000LL);
    /* The check of the forum deal: budget x 1.1 (0x9689c0) against the fee of 21,500,000 (0x8cfe80). */
    if (!((double)money_offer_budget(1, 1, 10884037596LL, rounded) * 1.1 > 21500000.0)) {
        printf("FAIL: the forum deal of 21,500,000 does not fit\n");
        fails++;
    }
    if (!((double)money_offer_budget(0, 1, 10884037596LL, rounded) * 1.1 < 21500000.0)) {
        printf("FAIL: the fault does not show with the fixes off\n");
        fails++;
    }

    /* The note of the full budget (original_faults.c: money_budget_note in the wrap of 0x598800, money_budget_take
     * in rt_offer_budget and rt_board_funds). */
    struct money_budget_keep k = {0, 0, 0, 0};
    int64_t full = -1;
    money_budget_note(&k, 0x8cfe32u, 1, 10884037596LL);
    expect("note: the funds check gets its clamped budget", money_budget_take(&k, 0x8cfe32u, &full), 1);
    expect("note: the full budget", full, 10884037596LL);
    expect("note: cleared after use", money_budget_take(&k, 0x8cfe32u, &full), 0);
    expect("note: nothing after the clear", full, 0);
    money_budget_note(&k, 0x6a8e48u, 1, 10884037596LL);
    expect("note: the board's call is not the funds check", money_budget_take(&k, 0x8cfe32u, &full), 0);
    expect("note: the wrong caller clears it too", money_budget_take(&k, 0x6a8e48u, &full), 0);
    money_budget_note(&k, 0x8cfe32u, 1, 10884037596LL);
    money_budget_note(&k, 0x83b74eu, 1, 3000000000LL);    /* another caller's call replaces the note */
    expect("note: not carried over from another caller", money_budget_take(&k, 0x8cfe32u, &full), 0);
    money_budget_note(&k, 0x8cfe32u, 0, 10884037596LL);
    expect("note: money fixes off, no clamp", money_budget_take(&k, 0x8cfe32u, &full), 0);
    money_budget_note(&k, 0x8cfe32u, 1, 2147483647LL);
    expect("note: 2,147,483,647 is not clamped", money_budget_take(&k, 0x8cfe32u, &full), 0);
    money_budget_note(&k, 0x8cfe32u, 1, 2147483648LL);
    expect("note: 2,147,483,648 is clamped", money_budget_take(&k, 0x8cfe32u, &full), 1);
    expect("note: 2,147,483,648 in full", full, 2147483648LL);

    /* The edge budgets in the funds check. 2,147,483,647 is not clamped, and its round 2,148,000,000 wraps:
     * the unsigned amount. 2,147,483,648 is clamped to 2,147,483,647, which rounds the same: the full budget. */
    expect("check: budget 2,147,483,647", money_offer_budget(1, 0, 2147483647LL, rounded), 2148000000LL);
    expect("check: budget 2,147,483,648", money_offer_budget(1, 1, 2147483648LL, rounded), 2147483648LL);
    expect("check: 2,147,483,648, fixes off", money_offer_budget(0, 0, 2147483648LL, rounded), -2146967296LL);

    /* The board's money checks (0x6a8e56, 0x6acfa5): the clamped budget plus the net transfer spend, compared signed
     * with an amount from the reputation (at most 25,000,000 x 1.5 at reputation 10,000). */
    const int32_t rep_amount = 37500000;
    expect("board: fixes off, the original's wrap", (int32_t)money_board_funds(0, 1, 10884037596LL, 0x7fffffffu,
           21500000LL), -2125983649LL);
    expect("board: clamped budget plus spend", (int32_t)money_board_funds(1, 1, 10884037596LL, 0x7fffffffu,
           21500000LL), 2147483647LL);
    if (!((int32_t)money_board_funds(1, 1, 10884037596LL, 0x7fffffffu, 21500000LL) > rep_amount)) {
        printf("FAIL: the board of a rich club that bought a player reads it as poor\n");
        fails++;
    }
    if (!((int32_t)money_board_funds(0, 1, 10884037596LL, 0x7fffffffu, 21500000LL) < rep_amount)) {
        printf("FAIL: the fault does not show with the fixes off\n");
        fails++;
    }
    expect("board: clamped budget, money taken in", (int32_t)money_board_funds(1, 1, 2147483648LL, 0x7fffffffu,
           -3000000000LL), -852516352LL);
    expect("board: budget 2,147,483,647 plus 1", (int32_t)money_board_funds(1, 0, 2147483647LL, 0x7fffffffu, 1LL),
           2147483647LL);
    expect("board: budget 2,147,483,648 plus 1", (int32_t)money_board_funds(1, 1, 2147483648LL, 0x7fffffffu, 1LL),
           2147483647LL);
    expect("board: a small budget as the original", (int32_t)money_board_funds(1, 0, 0, 20000000u, 5000000LL),
           25000000LL);
    expect("board: a small budget, fixes off", (int32_t)money_board_funds(0, 0, 0, 20000000u, 5000000LL),
           25000000LL);
    expect("board: a debt and money taken in", (int32_t)money_board_funds(1, 0, 0, (uint32_t)-2000000000, -500000000LL),
           -2147483648LL);
    expect("board: ftol out of range", (int32_t)money_board_funds(1, 1, 10884037596LL, 0x7fffffffu, INT64_MIN),
           -2147483648LL);
    /* A budget below -2,147,483,648 is clamped to that floor. The board adds the spend to the full budget. */
    money_budget_note(&k, 0x6a8e48u, 1, -3000000000LL);
    expect("note: low budget, the board gets the full one", money_budget_take_board(&k, 0x6a8e48u, &full), 1);
    expect("note: low budget in full", full, -3000000000LL);
    money_budget_note(&k, 0x6a8e48u, 1, -3000000000LL);
    expect("note: low budget is not the funds check's", money_budget_take(&k, 0x6a8e48u, &full), 0);
    money_budget_note(&k, 0x6a8e48u, 1, -2147483648LL);
    expect("note: -2,147,483,648 is not clamped", money_budget_take_board(&k, 0x6a8e48u, &full), 0);
    expect("board: low budget, spend 4 billion",
           (int32_t)money_board_funds(1, 1, -3000000000LL, 0x80000000u, 4000000000LL), 1000000000LL);
    expect("board: low budget, full sum below the reputation amount",
           (int32_t)money_board_funds(1, 1, -3000000000LL, 0x80000000u, 3001000000LL), 1000000LL);
    expect("board: low budget, spend 2.5 billion, sum stays negative",
           (int32_t)money_board_funds(1, 1, -3000000000LL, 0x80000000u, 2500000000LL), -500000000LL);
    printf(fails ? "offer_budget: %d failed\n" : "offer_budget: all passed\n", fails);
    return fails != 0;
}
