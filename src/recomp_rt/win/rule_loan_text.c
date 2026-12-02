/* The number word in the message of a loan limit (rule_transfers.h). */
#include "rule_transfers.h"

#include <stdio.h>
#include <string.h>

void rule_loan_message(char *text, int original, int limit)
{
    static const char *const word[] = {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"};
    if (original < 0 || original > 9 || limit < 0 || limit > 9 || original == limit) return;
    char from[32], to[32];
    snprintf(from, sizeof from, "more than %s players", word[original]);
    snprintf(to, sizeof to, "more than %s players", word[limit]);
    char *at = strstr(text, from);
    if (!at) return;
    size_t a = strlen(from), b = strlen(to);
    memmove(at + b, at + a, strlen(at + a) + 1);
    memcpy(at, to, b);
}
