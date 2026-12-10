/* ctest offer_budget (issue 281): the budget of the funds check of a deal (src/recomp_rt/win/money_offer.h).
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
    printf(fails ? "offer_budget: %d failed\n" : "offer_budget: all passed\n", fails);
    return fails != 0;
}
