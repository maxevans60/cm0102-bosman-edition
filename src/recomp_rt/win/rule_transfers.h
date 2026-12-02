/* The sums of the transfer, contract and loan rule options, without game memory (tests/rules/test_transfers_loans.c). */
#ifndef RULE_TRANSFERS_H
#define RULE_TRANSFERS_H

#include <stdint.h>

/* Half of a signing-on fee (s32). */
static inline uint32_t rule_half_fee(uint32_t fee) { return (uint32_t)((int32_t)fee / 2); }

/* 1 when the date joined (day of the year from 0, year) is in January of this year. */
static inline int rule_january_signing(int day, int year, int this_year)
{
    return year == this_year && day >= 0 && day < 31;
}

/* The most loans at one time or in a season: the original's number, or more when the rule option asks for more. */
static inline int rule_loan_limit(int original, int value) { return value > original ? value : original; }

/* The message of a loan limit in text: the word of the original's number becomes the word of the new limit. Nothing
 * happens when the word is not there (a game in another language). */
void rule_loan_message(char *text, int original, int limit);

#endif
