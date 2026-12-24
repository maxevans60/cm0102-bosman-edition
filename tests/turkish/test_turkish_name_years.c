/* Turkish people in a game whose dates of birth were moved (season_dates.c: a database of an earlier season plays in a
 * later one, +24 years in December 2025). The game holds the stored year plus the shift of its database; a stored day
 * from 29 February on is one day less in a year that is no leap year. The test makes that memory from every row of
 * every people table, finds the shift from the people (tr_person_vote), and counts the people found before (the stored
 * year, as 0.8.14 looked) and after (tr_person_shifted). A person must get his own names, never another's.
 * Usage: turkish_name_years_test */
#include "season_dates.h"
#include "turkish_data.h"

#include <stdio.h>
#include <string.h>

static int failures;

static int leap(int y) { return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0); }

static void run(const struct TurkishPeople *t, int shift, int own)
{
    unsigned votes[TR_SHIFT_MAX + 1] = {0};
    size_t rows = 0, before = 0, after = 0, wrong = 0, skipped = 0;
    for (int pass = 0; pass < 2; pass++) {
        for (size_t i = 0; i < t->count; i++) {
            const unsigned char *r = t->records + t->index[i];
            int day = r[0] | r[1] << 8, year = r[2] | r[3] << 8;
            const char *first = (const char *)r + 4, *second = first + strlen(first) + 1, *common = second + strlen(second) + 1;
            int moved = year <= 1900 ? year : year + shift;
            /* 29 February and later in a leap-flag row of a year that is none: one day less (a row with flag 0 keeps it) */
            int d = day;
            if (day >= 59 && shift && !leap(moved) && (i & 1)) d = day - 1;
            if (pass == 0) { tr_person_vote(t, first, second, common, (uint16_t)d, (uint16_t)moved, votes); continue; }
            rows++;
            struct TurkishPerson who;
            if (tr_person(t, first, second, common, (uint16_t)d, (uint16_t)moved, &who)) before++;
            int found = tr_person_shifted(t, first, second, common, (uint16_t)d, (uint16_t)moved,
                                          tr_shift_of_votes(votes), &who);
            if (found) {
                after++;
                if (strcmp(who.first, first) || strcmp(who.second, second) || strcmp(who.common, common) || who.year != year ||
                    (who.day != day))
                    wrong++;
            } else skipped++;
        }
    }
    int found_shift = tr_shift_of_votes(votes);
    printf("%-22s shift %3d (found %3d)%s: %zu people, found before %zu, after %zu, not found %zu\n", t->database, shift,
           found_shift, own ? " own" : "    ", rows, before, after, skipped);
    if (found_shift != shift && t->count > 20) { printf("FAIL %s: shift %d found as %d\n", t->database, shift, found_shift); failures++; }
    if (wrong) { printf("FAIL %s: %zu people got another person's names\n", t->database, wrong); failures++; }
    /* Ambiguous rows (two people of one name, day and shift year) may stay without names, nothing else. */
    if (rows && (after + rows / 100 < rows)) { printf("FAIL %s: only %zu of %zu found\n", t->database, after, rows); failures++; }
    if (shift && before * 2 > rows) { printf("FAIL %s: 0.8.14 already found %zu of %zu\n", t->database, before, rows); failures++; }
}

int main(void)
{
    for (size_t i = 0; i < turkish_people_table_count; i++) {
        const struct TurkishPeople *t = &turkish_people_tables[i];
        int own = -1;
        for (int k = 0; k < season_date_shifts_count; k++)
            if (!strcmp(season_date_shifts[k].name, t->database)) own = season_date_shifts[k].birth;
        if (own > 0) run(t, own, 1);
        run(t, 0, 0);
        run(t, 24, 0);
    }
    printf("%s (%d failures)\n", failures ? "FAIL" : "PASS", failures);
    return failures != 0;
}
