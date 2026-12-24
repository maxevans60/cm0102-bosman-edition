/* The Turkish names (turkish_name.h). */
#include "turkish_name.h"
#include "turkish_text.h"

#include <string.h>

const struct TurkishPeople *tr_people_table(const struct TurkishPeople *tables, size_t count, const char *database)
{
    for (size_t i = 0; i < count; i++)
        if (!strcmp(tables[i].database, database)) return &tables[i];
    return NULL;
}

int tr_person(const struct TurkishPeople *table, const char *first, const char *second, const char *common,
              uint16_t day, uint16_t year, struct TurkishPerson *out)
{
    size_t low = 0, high = table ? table->count : 0;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        const unsigned char *r = table->records + table->index[mid];
        uint16_t r_day = (uint16_t)(r[0] | r[1] << 8), r_year = (uint16_t)(r[2] | r[3] << 8);
        const char *names = (const char *)r + 4;
        const char *stored[3] = {names, names + strlen(names) + 1, NULL};
        stored[2] = stored[1] + strlen(stored[1]) + 1;
        int c = strcmp(first, stored[0]);
        if (!c) c = strcmp(second, stored[1]);
        if (!c) c = strcmp(common, stored[2]);
        if (!c) c = (int)year - r_year;
        if (!c) c = (int)day - r_day;
        if (!c) {
            const char *shown = stored[2] + strlen(stored[2]) + 1;
            out->first = stored[0]; out->second = stored[1]; out->common = stored[2];
            out->day = r_day; out->year = r_year;
            out->new_first = shown;
            out->new_second = shown + strlen(shown) + 1;
            out->new_common = out->new_second + strlen(out->new_second) + 1;
            return 1;
        }
        if (c < 0) high = mid;
        else low = mid + 1;
    }
    return 0;
}

static int leap_year(int y) { return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0); }

/* The first row of the table whose stored names are not below these (byte order), and its names. */
static size_t names_start(const struct TurkishPeople *table, const char *first, const char *second, const char *common)
{
    size_t low = 0, high = table ? table->count : 0;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        const unsigned char *r = table->records + table->index[mid];
        const char *names = (const char *)r + 4;
        const char *stored[3] = {names, names + strlen(names) + 1, NULL};
        stored[2] = stored[1] + strlen(stored[1]) + 1;
        int c = strcmp(first, stored[0]);
        if (!c) c = strcmp(second, stored[1]);
        if (!c) c = strcmp(common, stored[2]);
        if (c <= 0) high = mid;
        else low = mid + 1;
    }
    return low;
}

static int row_names_equal(const unsigned char *r, const char *first, const char *second, const char *common)
{
    const char *names = (const char *)r + 4;
    const char *s1 = names + strlen(names) + 1, *s2 = s1 + strlen(s1) + 1;
    return !strcmp(names, first) && !strcmp(s1, second) && !strcmp(s2, common);
}

/* The day of a stored row as the game holds it after a shift: the leap rule of shift_date (season_dates.c). */
static int day_matches(int r_day, int day, int year, int shift)
{
    if (day == r_day) return 1;
    return shift && r_day >= 59 && day == r_day - 1 && !leap_year(year);
}

int tr_person_shifted(const struct TurkishPeople *table, const char *first, const char *second, const char *common,
                      uint16_t day, uint16_t year, int shift, struct TurkishPerson *out)
{
    if (!shift) return tr_person(table, first, second, common, day, year, out);
    int found = 0;
    for (size_t at = names_start(table, first, second, common); table && at < table->count; at++) {
        const unsigned char *r = table->records + table->index[at];
        if (!row_names_equal(r, first, second, common)) break;
        int r_day = r[0] | r[1] << 8, r_year = r[2] | r[3] << 8;
        int moved = r_year <= 1900 ? r_year : r_year + shift;
        if (moved != year || !day_matches(r_day, day, year, shift)) continue;
        if (found++) return 0;
        const char *names = (const char *)r + 4;
        const char *s1 = names + strlen(names) + 1, *s2 = s1 + strlen(s1) + 1, *shown = s2 + strlen(s2) + 1;
        out->first = names; out->second = s1; out->common = s2;
        out->day = (uint16_t)r_day; out->year = (uint16_t)r_year;
        out->new_first = shown;
        out->new_second = shown + strlen(shown) + 1;
        out->new_common = out->new_second + strlen(out->new_second) + 1;
    }
    return found == 1;
}

void tr_person_vote(const struct TurkishPeople *table, const char *first, const char *second, const char *common,
                    uint16_t day, uint16_t year, unsigned votes[TR_SHIFT_MAX + 1])
{
    int found = 0, shift = 0;
    for (size_t at = names_start(table, first, second, common); table && at < table->count; at++) {
        const unsigned char *r = table->records + table->index[at];
        if (!row_names_equal(r, first, second, common)) break;
        int r_day = r[0] | r[1] << 8, r_year = r[2] | r[3] << 8;
        int d = year - r_year;
        if (d < 0 || d > TR_SHIFT_MAX || r_year <= 1900) continue;
        if (!(r_day == day || (r_day >= 59 && day == r_day - 1 && d && !leap_year(year)))) continue;
        if (found++) return;
        shift = d;
    }
    if (found == 1) votes[shift]++;
}

int tr_shift_of_votes(const unsigned votes[TR_SHIFT_MAX + 1])
{
    unsigned total = 0, best = 0;
    int shift = 0;
    for (int i = 0; i <= TR_SHIFT_MAX; i++) {
        total += votes[i];
        if (votes[i] > best) { best = votes[i]; shift = i; }
    }
    return best >= 3 && best * 2 > total ? shift : 0;
}

/* A byte that is part of a word: an ASCII letter or digit, a letter of 1252 or one of the six slots. */
static int in_word(unsigned char c)
{
    if (c < 0x80) return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    if (c >= 0xc0) return c != 0xd7 && c != 0xf7;
    return tr_unicode(c) || c == 0x8a || c == 0x8c || c == 0x8e || c == 0x9a || c == 0x9c || c == 0x9e || c == 0x9f;
}

int tr_places(char *s, const struct TurkishPlace *places, size_t count)
{
    unsigned char first[256] = {0};
    for (size_t i = 0; i < count; i++) first[(unsigned char)places[i].stored[0]] = 1;
    int changed = 0;
    size_t length = strlen(s);
    for (size_t at = 0; at < length; at++) {
        if (!first[(unsigned char)s[at]] || (at && in_word((unsigned char)s[at - 1]))) continue;
        for (size_t i = 0; i < count; i++) {
            size_t n = strlen(places[i].stored);
            if (n > length - at || memcmp(s + at, places[i].stored, n) || in_word((unsigned char)s[at + n])) continue;
            memcpy(s + at, places[i].shown, n);
            changed++;
            at += n - 1;
            break;
        }
    }
    return changed;
}

int tr_names(char *s, size_t room, const struct TurkishPlace *names, size_t count)
{
    unsigned char first[256] = {0};
    for (size_t i = 0; i < count; i++) first[(unsigned char)names[i].stored[0]] = 1;
    int changed = 0;
    size_t length = strlen(s);
    for (size_t at = 0; at < length; at++) {
        if (!first[(unsigned char)s[at]] || (at && in_word((unsigned char)s[at - 1]))) continue;
        for (size_t i = 0; i < count; i++) {
            size_t n = strlen(names[i].stored), m = strlen(names[i].shown);
            if (n > length - at || memcmp(s + at, names[i].stored, n) || in_word((unsigned char)s[at + n])) continue;
            if (length - n + m + 1 > room) break;
            memmove(s + at + m, s + at + n, length - at - n + 1);
            memcpy(s + at, names[i].shown, m);
            length = length - n + m;
            changed++;
            at += m - 1;
            break;
        }
    }
    return changed;
}

/* A place name of the club table is shown whole and the names table does not look inside it ("FK Austria Vienna"
 * keeps Austria). Outside a club name, the names table works as in tr_names. One pass, so a club name does not stop
 * the nation or competition names of the same text (0.8.16). Returns 1 when the text changed. */
int tr_places_names(char *s, size_t room, const struct TurkishPlace *places, size_t place_count,
                    const struct TurkishPlace *names, size_t name_count)
{
    char out[2048];
    size_t length = strlen(s), at = 0, o = 0;
    if (length + 1 > sizeof out) return 0;
    unsigned char first_place[256] = {0}, first_name[256] = {0};
    for (size_t i = 0; i < place_count; i++) first_place[(unsigned char)places[i].stored[0]] = 1;
    for (size_t i = 0; i < name_count; i++) first_name[(unsigned char)names[i].stored[0]] = 1;
    while (at < length) {
        unsigned char c = (unsigned char)s[at];
        int done = 0;
        if (!(at && in_word((unsigned char)s[at - 1]))) {
            if (first_place[c])
                for (size_t i = 0; i < place_count && !done; i++) {
                    size_t n = strlen(places[i].stored);
                    if (n > length - at || memcmp(s + at, places[i].stored, n) || in_word((unsigned char)s[at + n])) continue;
                    if (o + n + 1 > sizeof out) return 0;
                    memcpy(out + o, places[i].shown, n);
                    o += n; at += n; done = 1;
                }
            if (!done && first_name[c])
                for (size_t i = 0; i < name_count && !done; i++) {
                    size_t n = strlen(names[i].stored), m = strlen(names[i].shown);
                    if (n > length - at || memcmp(s + at, names[i].stored, n) || in_word((unsigned char)s[at + n])) continue;
                    if (o + m + 1 > sizeof out) return 0;
                    memcpy(out + o, names[i].shown, m);
                    o += m; at += n; done = 1;
                }
        }
        if (done) continue;
        if (o + 2 > sizeof out) return 0;
        out[o++] = (char)c;
        at++;
    }
    out[o] = 0;
    if (o + 1 > room || !strcmp(out, s)) return 0;
    memcpy(s, out, o + 1);
    return 1;
}
