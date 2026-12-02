/* The regions and the final ties of the Japanese transition season of 2026 (season_jap_vision_plan.h).
 *
 * The regions: "J1 100 Year Vision League" (Wikipedia, read 2 December 2026): East the ten clubs of the capital area,
 * Kashima, Mito, Urawa, Chiba, Kashiwa, FC Tokyo, Verdy, Machida, Kawasaki and Yokohama F. Marinos; West the ten others.
 * "J2/J3 100 Year Vision League" (Wikipedia, read 2 December 2026, "Participating clubs"): East A, East B, West A and
 * West B of ten, 20 J2 and 20 J3 clubs. The towns stand from the north-east to the south-west, so a J1
 * of the real clubs gives the real regions and any other set of clubs two regions by the map. */
#include "season_jap_vision_plan.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

static const char *const TOWNS[] = {
    "sapporo", "hachinohe", "akita", "yamagata", "sendai", "fukushima", "iwaki", "mito", "kashima", "tochigi", "gunma",
    "kusatsu", "omiya", "urawa", "jef", "chiba", "kashiwa", "tokyo", "verdy", "machida", "kawasaki", "yokohama", "shonan",
    "bellmare", "sagamihara", "kofu", "nagano", "matsumoto", "fujieda", "iwata", "gifu",
    "shimizu", "nagoya", "niigata", "toyama", "kanazawa", "kyoto", "shiga", "gamba", "cerezo", "osaka", "nara", "kobe",
    "okayama", "tottori", "hiroshima", "yamaguchi", "tokushima", "sanuki", "imabari", "ehime", "kochi", "fukuoka",
    "kitakyushu", "tosu", "oita", "kumamoto", "nagasaki", "miyazaki", "kagoshima", "ryukyu",
};
#define NTOWNS ((int)(sizeof TOWNS / sizeof TOWNS[0]))

static int lower(int ch) { return ch >= 'A' && ch <= 'Z' ? ch + 32 : ch; }

static int has(const char *name, const char *part)
{
    size_t n = strlen(name), w = strlen(part);
    for (size_t i = 0; i + w <= n; i++) {
        size_t k = 0;
        while (k < w && lower((unsigned char)name[i + k]) == (unsigned char)part[k]) k++;
        /* at the start of a word: "nara" is not in "Sanfrecce", but a town can be inside a longer word */
        if (k == w && (i == 0 || name[i - 1] == ' ')) return 1;
    }
    return 0;
}

int jap_vision_place(const char *name)
{
    for (int i = 0; name && i < NTOWNS; i++)
        if (has(name, TOWNS[i])) return i;
    return -1;
}

int jap_vision_regions(int n, const char *const *name, const unsigned *id, int *region)
{
    if (n < 2 || n > JAP_VISION_CLUBS || n % 2) return 0;
    int order[JAP_VISION_CLUBS], place[JAP_VISION_CLUBS];
    for (int i = 0; i < n; i++) {
        place[i] = jap_vision_place(name[i]);
        if (place[i] < 0) place[i] = NTOWNS;
        int j = i;
        for (; j > 0; j--) {
            int o = order[j - 1];
            if (place[o] < place[i] || (place[o] == place[i] && id[o] < id[i])) break;
            order[j] = o;
        }
        order[j] = i;
    }
    for (int k = 0; k < n; k++) region[order[k]] = k < n / 2 ? JAP_EAST : JAP_WEST;
    return 1;
}

int jap_vision_stage(int ties, int rank) { return ties - 1 - rank; }
int jap_vision_rank(int ties, int stage) { return ties - 1 - stage; }

void jap_vision_tie(int ties, int rank, int legs, int list[2])
{
    int east = rank, west = ties + rank;
    list[0] = legs == 2 ? west : east;
    list[1] = legs == 2 ? east : west;
}

/* "Participating clubs" of the J2/J3 page, by a part of the name of their records; then the 20 clubs of the J1 page. */
/* A '/' parts the names of one record in the databases: its own and earlier ones (Kagoshima 28, Nagano 7733, Nara 7759,
 * Akita 349, Fukushima 4222, Kumamoto 6205, Gifu 4385, Okayama 8184 and Yamaguchi 12978 got the club's name later); '='
 * the whole name. */
static const char *const REAL[JAP_VISION_REAL] = {
    "vanraure", "blaublitz/=akita", "vegalta", "montedio", "tochigi sc/tochigi s.c.", "tochigi city/tochigi uva",
    "thespa/thespakusatsu", "yokohama fc", "bellmare", "sagamihara",
    "consadole", "fukushima united/=fukushima", "iwaki", "ardija", "ventforet/vent foret", "matsumoto yamaga",
    "parceiro/=nagano", "iwata", "fujieda myfc", "fc gifu/=gifu",
    "albirex", "kataller", "zweigen", "fc osaka", "nara club/=nara", "kamatamare", "vortis", "ehime fc/ehime f.c.", "imabari",
    "kochi united",
    "biwako/reilac", "gainare/gainere/sc tottori", "renofa/=yamaguchi", "giravanz/new wave", "sagan", "roasso/=kumamoto",
    "trinita", "tegevajaro", "kagoshima united/=kagoshima", "ryukyu",
    "antlers", "hollyhock/mito holly", "urawa", "jef", "reysol", "fc tokyo", "verdy", "machida zelvia", "frontale",
    "yokohama f marinos/yokohama f.", "s-pulse", "grampus", "sanga", "gamba", "cerezo", "vissel", "fagiano/=okayama",
    "sanfrecce", "avispa", "v-varen",
};

/* A second, youth, school or university team of the databases: "Gamba Osaka U-23", "FC Tokyo 23", "FC Gifu II", "Tokushima
 * Vortis High School", "Hachinohe University" (Tochigi City itself is in the University League of the December 2025 data,
 * so the division does not tell). */
int jap_vision_other(const char *name)
{
    static const char *const WORDS[] = {"reserves", "u-", "23", "ii", "high", "school", "university"};
    for (unsigned i = 0; i < sizeof WORDS / sizeof WORDS[0]; i++)
        if (has(name, WORDS[i])) return 1;
    return 0;
}

int jap_vision_slot(const char *name)
{
    if (!name || jap_vision_other(name)) return -1;
    for (int i = 0; i < JAP_VISION_REAL; i++)
        for (const char *p = REAL[i]; *p;) {
            char part[32];
            int whole = *p == '=', n = 0;
            if (whole) p++;
            for (; *p && *p != '/'; p++)
                if (n < (int)sizeof part - 1) part[n++] = *p;
            part[n] = 0;
            if (*p) p++;
            if (has(name, part) && (!whole || strlen(name) == (size_t)n)) return i;
        }
    return -1;
}

int jap_vision_real(const char *name)
{
    int slot = jap_vision_slot(name);
    return slot < 0 ? -1 : slot < JAP_VISION_CLUBS ? slot / 10 : JAP_VISION_GROUPS;
}

int jap_vision_groups(int n, const char *const *name, const unsigned *id, int *group)
{
    if (n < 4 * 4 || n > JAP_VISION_CLUBS || n % JAP_VISION_GROUPS) return 0;
    int k = n / JAP_VISION_GROUPS, held[JAP_VISION_GROUPS] = {0}, order[JAP_VISION_CLUBS], m = 0;
    for (int i = 0; i < n; i++) order[i] = -1;
    /* The clubs from the north-east: level places by id, so the groups do not hang on the order of the table. */
    int place[JAP_VISION_CLUBS];
    for (int i = 0; i < n; i++) {
        place[i] = jap_vision_place(name[i]);
        if (place[i] < 0) place[i] = NTOWNS;
        int j = m++;
        for (; j > 0; j--) {
            int o = order[j - 1];
            if (place[o] < place[i] || (place[o] == place[i] && id[o] < id[i])) break;
            order[j] = o;
        }
        order[j] = i;
        group[i] = -1;
    }
    for (int j = 0; j < n; j++) {
        int g = jap_vision_real(name[order[j]]);
        if (g >= 0 && g < JAP_VISION_GROUPS && held[g] < k) group[order[j]] = g, held[g]++;
    }
    for (int j = 0, g = 0; j < n; j++) {
        if (group[order[j]] >= 0) continue;
        while (held[g] >= k) g++;
        group[order[j]] = g;
        held[g]++;
    }
    return k;
}

int jap_vision_rounds(int n, const int *group, JapVisionRounds *r)
{
    memset(r, 0, sizeof *r);
    for (int g = 0; g < JAP_VISION_GROUPS; g++) {
        int list[JAP_VISION_CLUBS], m = 0;
        for (int i = 0; i < n; i++)
            if (group[i] == g) list[m++] = i;
        int even = m + (m & 1), days = even - 1;
        if (m < 2 || 2 * days > JAP_VISION_ROUNDS) return 0;
        if (2 * days > r->rounds) r->rounds = 2 * days;
        for (int d = 0; d < days; d++)
            for (int q = 0; q < even / 2; q++) {        /* the circle: the last place stays */
                int a = q ? (d + q) % days : d, b = q ? (d + days - q) % days : even - 1, swap = q ? q & 1 : d & 1;
                if (a >= m || b >= m) continue;         /* a rest */
                for (int leg = 0; leg < 2; leg++) {
                    int day = d + leg * days, at = r->count[day];
                    if (at >= JAP_VISION_CLUBS / 2) return 0;
                    r->count[day]++;
                    r->home[day][at] = list[swap ^ leg ? b : a];
                    r->away[day][at] = list[swap ^ leg ? a : b];
                }
            }
    }
    return r->rounds;
}

int jap_vision_first(int rank, int side) { return 2 * rank + side; }
int jap_vision_second(int k, int rank, int losers) { return 4 * k - 1 - (2 * rank + losers); }

void jap_vision_second_of(int k, int stage, int *rank, int *losers)
{
    int v = 4 * k - 1 - stage;
    *rank = v / 2;
    *losers = v % 2;
}

int jap_vision_better(const int a[3], const int b[3])
{
    for (int i = 0; i < 3; i++)
        if (a[i] != b[i]) return b[i] > a[i];
    return 0;
}

const char *jap_vision_form(int k, char *out, unsigned size)
{
    snprintf(out, size, "4g%d.2m.pk>EAvEB.1a+WAvWB.1a>W.1b+L.1b", k);
    return out;
}
