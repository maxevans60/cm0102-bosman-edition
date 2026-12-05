/* The year rules of the date shifts (season_date_rules.h). */
#include "season_date_rules.h"

/* Every year of a row moves, the years up to 1900 too: a history year is a plain year, and the Update Team databases
 * keep the early editions 9 to 24 years early (December 2025: the FA Cup of 1897 at 1873). The shift took over the
 * empty date year 1900 of the dates (season_dates.c, 0.6.0 slice 11b), which left those rows behind. Year 0 is the
 * one value of no year (9 rows in December 2025, 60672 careers in April 2015); a moved year stays at 1 or later. */
int season_date_rules_history(int y, int s)
{
    if (!s || y == 0) return y;
    return y + s < 1 ? 1 : y + s;
}

/* The player set-up of a new game, 0x535a80, gives a new date of birth to each person whose age from +0x10 on the
 * game date is under 14 or over 50 (0x53684b to 0x536853): the year +0x18 when it is above 1900 (0x536859 to
 * 0x536869), else 1980 or 1967 by +0x69 (0x53686b to 0x53687e), with a random day and month (0x536883 to 0x53689c,
 * Date::set 0x54a130). Its non-player pass does the same for the ages 29 to 75 (0x537c71 to 0x537c89: +0x18 when
 * from 1901 to 1966). So +0x18 must move with the date of birth, or a person over 50 gets back the year of the data.
 * 1900 and less is no year there; no moved year goes below 1901. */
int season_date_rules_birth_field(int y, int s)
{
    if (!s || y <= 1900) return y;
    return y + s < 1901 ? 1901 : y + s;
}

/* The fixed years of 0x535a80 suit a 2001 start: 1967 and 1980 for a new date of birth (0x536877, 0x53687e), the
 * bound 1967 and the range 1940 to 1965 of the non-player pass (0x537c83, 0x537c9f), the contract end window 1999 to
 * 2010 (0x535d81, 0x535d87, 0x535df0, 0x535df6). */
int season_date_rules_setup_year(int year, int start_year)
{
    return start_year > 2001 ? year + start_year - 2001 : year;
}
