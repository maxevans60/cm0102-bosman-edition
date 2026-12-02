/* The sums of the transfer, contract and loan rule options (0.8.0 slices 26 and 27). */
#include "rule_transfers.h"

#include <stdio.h>
#include <string.h>

static int bad;
#define CHECK(c) do { if (!(c)) { printf("line %d: %s\n", __LINE__, #c); bad++; } } while (0)

static void message(const char *in, int original, int limit, const char *want)
{
    char t[256];
    snprintf(t, sizeof t, "%s", in);
    rule_loan_message(t, original, limit);
    if (strcmp(t, want)) { printf("got %s\nnot %s\n", t, want); bad++; }
}

int main(void)
{
    CHECK(rule_half_fee(0) == 0 && rule_half_fee(1) == 0 && rule_half_fee(1500001) == 750000);
    CHECK(rule_half_fee(0x7fffffffu) == 0x3fffffffu);
    CHECK(rule_january_signing(0, 2002, 2002) && rule_january_signing(30, 2002, 2002));
    CHECK(!rule_january_signing(31, 2002, 2002) && !rule_january_signing(-1, 2002, 2002));
    CHECK(!rule_january_signing(10, 2001, 2002) && !rule_january_signing(200, 2002, 2002));
    CHECK(rule_loan_limit(2, 0) == 2 && rule_loan_limit(5, 2) == 5 && rule_loan_limit(5, 9) == 9 && rule_loan_limit(2, 3) == 3);
    message("Leeds are not allowed to loan more than two players at any one time.", 2, 7,
            "Leeds are not allowed to loan more than seven players at any one time.");
    message("Leeds are not allowed to loan more than five players in a season.", 5, 6,
            "Leeds are not allowed to loan more than six players in a season.");
    message("more than two players", 2, 2, "more than two players");
    message("Leeds ne peut pas", 2, 9, "Leeds ne peut pas");
    printf("%s\n", bad ? "FAIL" : "ok");
    return bad != 0;
}
