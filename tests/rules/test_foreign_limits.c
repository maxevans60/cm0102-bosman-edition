/* Test of foreign_limits.h: every call of 0x53d980 in the .text of 3.9.68, by its kind. */
#include "foreign_limits.h"

#include <stdio.h>

static const uint32_t limit_calls[] = {
    0x666d7b, 0x666daf, 0x666ec7, 0x666f15, 0x666f58, 0x666fca, 0x667011, 0x7d3f69, 0x7d3fac, 0x7d40f3,
    0x7d4170, 0x7d4201, 0x7d4288, 0x7d430c, 0x8597dd, 0x8598fe, 0x85996d, 0x8599fc, 0x8cec7b, 0x8e8604,
    0x8e8644, 0x8e86df, 0x8e8734, 0x8e886d, 0x8e88bd, 0x8e891a, 0x8e895b, 0x8e898f
};
static const uint32_t other_calls[] = {
    0x484272, 0x484da1, 0x484e17, 0x487b74, 0x533208, 0x53322c, 0x540910, 0x54092f, 0x5d217e, 0x5d2314,
    0x695625, 0x69e60f, 0x69e71d, 0x69e79e, 0x69e941, 0x69e9b0, 0x69e9f1, 0x6e89c8, 0x6e89f0, 0x6e8b3b,
    0x6e8b63, 0x6e8c84, 0x6e8ca0, 0x6e910b, 0x6e912b, 0x737799, 0x7ad124, 0x7b7643, 0x82865f, 0x83ff36,
    0x8418a2, 0x844a74, 0x845a31, 0x845a79, 0x846c64, 0x848138, 0x848256, 0x868e16, 0x8695a3, 0x86a276,
    0x86a935, 0x86b1e4, 0x86b83f, 0x8cebce, 0x8cf937, 0x8cf955
};
#define N(a) (int)(sizeof a / sizeof a[0])

int main(void)
{
    int failures = 0;
    for (int i = 0; i < N(limit_calls); i++)
        if (!foreign_limit_call(limit_calls[i] + 5)) failures += printf("FAIL not lifted: 0x%x\n", limit_calls[i]) > 0;
    for (int i = 0; i < N(other_calls); i++)
        if (foreign_limit_call(other_calls[i] + 5)) failures += printf("FAIL lifted: 0x%x\n", other_calls[i]) > 0;
    /* Issue 239: the match squad counts. */
    static const uint32_t squad_calls[] = {0x8cf937, 0x8cf955, 0x6e89c8, 0x6e89f0, 0x6e8b3b, 0x6e8b63, 0x6e8c84,
                                           0x6e8ca0, 0x6e910b, 0x6e912b, 0x484da1, 0x484e17, 0x484272, 0x487b74};
    for (int i = 0; i < N(squad_calls); i++)
        if (!foreign_squad_call(squad_calls[i] + 5) || foreign_limit_call(squad_calls[i] + 5))
            failures += printf("FAIL squad call: 0x%x\n", squad_calls[i]) > 0;
    for (int i = 0; i < N(limit_calls); i++)
        if (foreign_squad_call(limit_calls[i] + 5)) failures += printf("FAIL squad call: 0x%x\n", limit_calls[i]) > 0;
    static const struct { const char *name; int y, want; } mls[] = {
        {"Toronto FC", 2006, 0}, {"Toronto FC", 2007, 1}, {"Toronto Lynx", 2007, 0}, {"Vancouver Whitecaps", 2010, 0},
        {"Vancouver Whitecaps FC", 2011, 1}, {"Montreal Impact", 2011, 0}, {"Montr\xe9" "al Impact", 2012, 1},
        {"CF Montr\xe9" "al", 2021, 1}, {"Club de Foot Montr\xe9" "al", 2021, 1}, {"Columbus Crew", 2020, 0}, {"Inter Miami CF", 2026, 0}};
    for (int i = 0; i < N(mls); i++)
        if (foreign_mls_canada(mls[i].name, mls[i].y) != mls[i].want)
            failures += printf("FAIL mls canada: %s %d\n", mls[i].name, mls[i].y) > 0;
    printf("%d limit calls, %d other calls, %d failures\n", N(limit_calls), N(other_calls), failures);
    return failures != 0;
}
