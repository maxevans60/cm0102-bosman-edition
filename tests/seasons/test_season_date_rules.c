/* The year rules of the date shifts (season_date_rules.c, state audit H6b, 5 December 2026).
 * History years: every real year moves, the data years up to 1900 too (the December 2025 database keeps the English
 * FA Cup of 1897 at 1873, the Copa America of 1924 at 1900). Year 0 marks a row of no year and stays.
 * Year of birth +0x18: the player set-up 0x535a80 makes a new date of birth from it for a person outside the ages
 * 14 to 50 (0x536859: used when above 1900), so it moves with the date of birth. */
#include "season_date_rules.h"

#include <stdio.h>

static int fails;

static void eq(const char *what, int got, int want)
{
    if (got != want) {
        printf("FAIL %s: %d, want %d\n", what, got, want);
        fails++;
    }
}

int main(void)
{
    eq("history 1873 +24", season_date_rules_history(1873, 24), 1897);
    eq("history 1900 +24", season_date_rules_history(1900, 24), 1924);
    eq("history 1848 +24", season_date_rules_history(1848, 24), 1872);
    eq("history 1999 +24", season_date_rules_history(1999, 24), 2023);
    eq("history 0 +24 (no year)", season_date_rules_history(0, 24), 0);
    eq("history 1899 +0", season_date_rules_history(1899, 0), 1899);
    eq("history 1890 -9", season_date_rules_history(1890, -9), 1881);
    eq("history 1 -9 (no year 0)", season_date_rules_history(1, -9), 1);

    eq("birth field 1916 +24", season_date_rules_birth_field(1916, 24), 1940);
    eq("birth field 1988 +24", season_date_rules_birth_field(1988, 24), 2012);
    eq("birth field 1901 +14", season_date_rules_birth_field(1901, 14), 1915);
    eq("birth field 0 +24 (none)", season_date_rules_birth_field(0, 24), 0);
    eq("birth field 1900 +24 (none)", season_date_rules_birth_field(1900, 24), 1900);
    eq("birth field 56 +24 (none)", season_date_rules_birth_field(56, 24), 56);
    eq("birth field 1950 -9", season_date_rules_birth_field(1950, -9), 1941);
    eq("birth field 1905 -9 (not empty)", season_date_rules_birth_field(1905, -9), 1901);
    eq("birth field 1970 +0", season_date_rules_birth_field(1970, 0), 1970);

    /* The fixed years of the player set-up 0x535a80: the same in a 2001 start, moved by the years after 2001. */
    eq("setup 1980 in 2001", season_date_rules_setup_year(1980, 2001), 1980);
    eq("setup 1967 in 2025", season_date_rules_setup_year(1967, 2025), 1991);
    eq("setup 1940 in 2015", season_date_rules_setup_year(1940, 2015), 1954);
    eq("setup 2010 in 2025", season_date_rules_setup_year(2010, 2025), 2034);
    eq("setup 1999 in 2002", season_date_rules_setup_year(1999, 2002), 2000);

    if (fails) return 1;
    printf("season date rules: all checks pass\n");
    return 0;
}
