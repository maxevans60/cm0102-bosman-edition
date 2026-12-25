/* The year rules of the date shifts (season_date_rules.h). */
#include "season_date_rules.h"

/* Every year of a row moves, the years up to 1900 too: a history year is a plain year, and the Update Team databases
 * keep the early editions 9 to 24 years early (December 2025: the FA Cup of 1897 at 1873). */
int season_date_rules_history(int y, int s)
{
    if (!s || y == 0) return y;
    return y + s < 1 ? 1 : y + s;
}

/* The player set-up of a new game, 0x535a80, gives a new date of birth to each person whose age from +0x10 on the
 * game date is under 14 or over 50. */
int season_date_rules_birth_field(int y, int s)
{
    if (!s || y <= 1900) return y;
    return y + s < 1901 ? 1901 : y + s;
}

/* The fixed years of 0x535a80 suit a 2001 start. */
int season_date_rules_setup_year(int year, int start_year)
{
    return start_year > 2001 ? year + start_year - 2001 : year;
}
