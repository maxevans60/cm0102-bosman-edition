/* The Turkish names (turkish_name.h). */
#include "turkish_name.h"
#include "turkish_text.h"

#include <string.h>

const struct TurkishPerson *tr_person(const struct TurkishPerson *people, size_t count, const char *first,
                                      const char *second, const char *common, uint16_t day, uint16_t year)
{
    size_t low = 0, high = count;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        const struct TurkishPerson *p = &people[mid];
        int c = strcmp(first, p->first);
        if (!c) c = strcmp(second, p->second);
        if (!c) c = strcmp(common, p->common);
        if (!c) c = (int)year - p->year;
        if (!c) c = (int)day - p->day;
        if (!c) return p;
        if (c < 0) high = mid;
        else low = mid + 1;
    }
    return NULL;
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
