/* Real new players (0.8.0 slice 33, src/recomp_rt/win/real_players_rule.h). */
#include "real_players_rule.h"
#include "save_part.h"
#include "../../src/recomp_rt/host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

static unsigned seed = 1;
static int rnd(int n)
{
    seed = seed * 1103515245u + 12345u;
    return n > 0 ? (int)(seed >> 16) % n : 0;
}

static char *file(const char *dir, const char *name)
{
    char path[1200];
    snprintf(path, sizeof path, "%s/%s", dir, name);
    FILE *f = fopen(path, "rb");
    if (!f) exit(2);
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    rewind(f);
    char *t = malloc((size_t)n + 1);
    if (fread(t, 1, (size_t)n, f) != (size_t)n) exit(2);
    t[n] = 0;
    fclose(f);
    return t;
}

static int by_key(const void *a, const void *b)
{
    uint64_t x = ((const RealPlayer *)a)->key, y = ((const RealPlayer *)b)->key;
    return x < y ? -1 : x > y;
}

static RealPlayer *list;
static RealClub *clubs;
static RealNation *nations;
static int n, nc, nn;

static const RealPlayer *find(const char *first, const char *second)
{
    for (int i = 0; i < n; i++)
        if (!strcmp(list[i].first, first) && !strcmp(list[i].second, second)) return &list[i];
    return NULL;
}

static int maps_to(const char *nation, const char *other)
{
    for (int i = 0; i < nn; i++)
        if (!strcmp(nations[i].nation, nation) && !strcmp(nations[i].other, other)) return 1;
    return 0;
}

static void the_list(const char *dir)
{
    RealFault f = {0, ""};
    n = real_players_parse(file(dir, "real_players.tsv"), &list, &f);
    nc = real_clubs_parse(file(dir, "real_player_clubs.tsv"), &clubs, &f);
    nn = real_nations_parse(file(dir, "real_player_nations.tsv"), &nations, &f);
    printf("%d players, %d clubs, %d nations (%d %s)\n", n, nc, nn, f.line, f.why);
    CHECK(n > 3000 && nc > 1000 && nn > 5);
    if (n < 0 || nc < 0 || nn < 0) exit(1);
    /* 0.8.10 (F541): the game renames Yugoslavia on the way, so each of these has a row for every name that it takes */
    const char *later[3] = {"Yugoslavia", "Serbia and Montenegro", "Serbia"};
    for (int k = 0; k < 3; k++) {
        CHECK(maps_to("Montenegro", later[k]) && maps_to("Kosovo", later[k]));
        CHECK(k == 2 || maps_to("Serbia", later[k]));
    }
    RealPlayer *s = malloc((size_t)n * sizeof *s);
    memcpy(s, list, (size_t)n * sizeof *s);
    qsort(s, (size_t)n, sizeof *s, by_key);
    for (int i = 1; i < n; i++) CHECK(s[i].key != s[i - 1].key);
    free(s);
    for (int i = 0; i < n; i++) {
        uint8_t p[REAL_PLAYER_SIZE], m[REAL_MENTAL];
        int above = 0, twenty = 0, side = 0;
        for (int k = 0; k < 8; k++) above |= list[i].positions[k] > 5;
        CHECK(above);
        memset(p, 0x55, sizeof p);
        real_player_make(&list[i], i % 14, p, m, rnd);
        for (int k = 0; k < 8; k++) twenty |= p[0x0f + k] == 20;
        for (int k = 0; k < 3; k++) side |= p[0x17 + k] == 20;
        CHECK(twenty && (side || p[0x0f] == 20) && (p[0x30] == 20 || p[0x3b] == 20));
        for (int k = 0; k < 0x0f; k++) CHECK(p[k] == 0x55);
        CHECK(p[0x45] == 0x55);
        for (int k = 0x1b; k < 0x45; k++) CHECK((int8_t)p[k] >= -100 && (int8_t)p[k] <= 100);
        CHECK(p[0x44] >= 1 && p[0x44] <= 20);                   /* not converted */
        for (int k = 0; k < 8; k++) CHECK(m[k] >= 1 && m[k] <= 20);
    }
}

static void due(void)
{
    const RealPlayer *messi = find("Lionel", "Messi");
    CHECK(messi && messi->entry == 2004 && messi->born_year == 1987 && messi->born_day == 174);
    if (!messi) return;
    CHECK(real_season(2004, 180) == 2003 && real_season(2004, 181) == 2004 && real_season(2005, 0) == 2004);
    CHECK(!real_due(messi, 2001, 2003) && real_due(messi, 2001, 2004) && real_due(messi, 2001, 2005));
    CHECK(real_due(messi, 2001, 2006) && !real_due(messi, 2001, 2007));
    CHECK(!real_due(messi, 2004, 2005) && !real_due(messi, 2005, 2006));
    RealPlayer o[3] = {{.pa = 150}, {.pa = 160}, {.pa = 160}};
    CHECK(real_before(o, 0, 1) && !real_before(o, 1, 0) && real_before(o, 2, 1) && !real_before(o, 1, 2));
    CHECK(!real_before(o, 1, 1));
    CHECK(real_due(messi, 2003, 2004) && !real_due(messi, 2004, 2004) && !real_due(messi, 2010, 2010));
}

static void held(void)
{
    RealPlayer r = {.first = "Mois\xe9s", .second = "Mu\xf1oz", .common = "", .born_year = 1980, .born_day = 100};
    CHECK(real_same_person(&r, "Moises", "MUNOZ", "", 1980, 100));
    CHECK(real_same_person(&r, "Moises", "Munoz", "Moi", 1980, 101) && real_same_person(&r, "Moises", "Munoz", "", 1980, 99));
    CHECK(!real_same_person(&r, "Moises", "Munoz", "", 1980, 102) && !real_same_person(&r, "Moises", "Munoz", "", 1981, 100));
    CHECK(real_same_person(&r, "Moises", "Munoz", "", 1980, 0));            /* an unknown day */
    CHECK(!real_same_person(&r, "Jorge", "Munoz", "", 1980, 100) && !real_same_person(&r, "", "", "", 1980, 100));
    RealPlayer k = {.first = "Ricardo", .second = "Leite", .common = "Kak\xe1", .born_year = 1982, .born_day = 111};
    CHECK(real_same_person(&k, "Ricardo", "dos Santos", "Kaka", 1982, 111));
    CHECK(!real_same_person(&k, "Ricardo", "dos Santos", "", 1982, 111));
    CHECK(real_same_person(&k, "Ricardo", "Leite", "", 1982, 111));
}

static void the_club(void)
{
    RealClub c[] = {{"FC Heim 1846", "Germany", "1. FC Heim|Heimer SB"}, {"FC Heim 1846", "Austria", "Wrong"}};
    RealPlayer r = {.club = "FC Heim 1846", .club_nation = "Germany"}, none = {.club = "", .club_nation = ""};
    RealNation k[] = {{"Serbia", "Yugoslavia"}, {"China", "China PR"}};
    RealPlayer z = {.club = "FK Red", .club_nation = "Serbia"};
    CHECK(real_club_match(&z, c, 2, k, 2, "FK Red", "Yugoslavia") == 3 && real_club_match(&z, c, 2, k, 2, "FK Red", "Serbia") == 3);
    CHECK(!real_club_match(&z, c, 2, k, 2, "FK Red", "China PR") && !real_club_match(&z, c, 2, k, 2, "FK Red", "China"));
    CHECK(real_club_match(&r, c, 2, k, 2, "FC HEIM 1846", "Germany") == 3);
    CHECK(real_club_match(&r, c, 2, k, 2, "1. FC Heim", "Germany") == 2 && real_club_match(&r, c, 2, k, 2, "Heimer SB", "Germany") == 2);
    CHECK(!real_club_match(&r, c, 2, k, 2, "FC Heim 1846", "Austria") && !real_club_match(&r, c, 2, k, 2, "Wrong", "Germany"));
    CHECK(!real_club_match(&r, c, 2, k, 2, "", "Germany") && !real_club_match(&r, c, 2, k, 2, "Heimer", "Germany"));
    CHECK(!real_club_match(&none, c, 2, k, 2, "", ""));
    CHECK(real_club_better(0, 5000, 1, 100, 100) && !real_club_better(1, 100, 0, 5000, 100));
    CHECK(real_club_better(1, 9000, 1, 5200, 100) && !real_club_better(1, 5000, 1, 5000, 100));
}

static void bytes(void)
{
    RealPlayer r = {.attr_ca = 101};
    uint8_t p[REAL_PLAYER_SIZE] = {0}, m[REAL_MENTAL];
    memset(r.positions, 1, sizeof r.positions);
    memset(r.attributes, 15, sizeof r.attributes);
    memset(r.mental, 12, sizeof r.mental);
    r.positions[5] = 16;                    /* the best position becomes 20: attacking midfield */
    r.positions[8] = 20;                    /* right */
    r.attributes[0x30 - 0x1b] = 8;          /* left foot 8, right foot 15: the right one is his */
    r.attributes[0x1e - 0x1b] = 20;
    r.attributes[0x2a - 0x1b] = 3;
    real_player_make(&r, 0, p, m, rnd);
    CHECK(p[0x14] == 20 && p[0x13] == 20 && p[0x15] == 1 && p[0x17] == 20 && p[0x18] == 1);
    CHECK(p[0x30] == 8 && p[0x3b] == 20);
    CHECK((int8_t)p[0x1e] == 49 && (int8_t)p[0x2a] == -35);     /* (200 - 101) / 2 and (30 - 101) / 2, to 0 */
    CHECK((int8_t)p[0x39] == 24 && p[0x1b] == 15 && p[0x34] == 15 && m[0] == 12 && m[7] == 12);
    r.attr_ca = 200, r.attributes[0x1e - 0x1b] = 1;
    real_player_make(&r, 0, p, m, rnd);
    CHECK((int8_t)p[0x1e] == -95);
    r.attributes[0x1e - 0x1b] = 0;          /* unknown: filled, then converted */
    real_player_make(&r, 0, p, m, rnd);
    CHECK((int8_t)p[0x1e] >= -95 && (int8_t)p[0x1e] <= 0);
    CHECK(p[0x25] == 15 && p[0x2d] == 15);                      /* known Dirtiness and Injury Proneness stay */
    r.attributes[0x25 - 0x1b] = r.attributes[0x2d - 0x1b] = 0;  /* unknown: the median, at every ability */
    real_player_make(&r, 0, p, m, rnd);
    CHECK(p[0x25] == 9 && p[0x2d] == 8);
    r.attr_ca = 30;
    real_player_make(&r, 0, p, m, rnd);
    CHECK(p[0x25] == 9 && p[0x2d] == 8);
    r.positions[0] = 18;                    /* a goalkeeper: only that */
    real_player_make(&r, 0, p, m, rnd);
    CHECK(p[0x0f] == 20 && p[0x14] == 1 && p[0x17] == 1 && p[0x2e] == 15);
    r.attributes[0x2e - 0x1b] = 7;
    real_player_make(&r, 0, p, m, rnd);
    CHECK(p[0x2e] >= 5 && p[0x2e] <= 10);
    for (int i = 0; i < 200; i++) {
        real_player_make(&r, 4, p, m, rnd);
        CHECK(m[6] >= 1 && m[6] <= 20 && m[7] >= 1 && m[7] <= 20);
    }
}

static void part(void)
{
    RealClosed c = {0}, d;
    for (uint64_t k = 1; k <= 1000; k++) CHECK(real_closed_add(&c, k * 0x123456789abcdefull));
    uint32_t size = real_closed_size(&c);
    uint8_t *data = malloc(size + 20), *back = NULL;
    real_closed_write(&c, data);
    CHECK(size == 16 + 8000 && data[0] == 1 && data[8] == 0xe8 && data[9] == 3);

    char dir[] = "/tmp/cm0102-real-XXXXXX", save[200];      /* through a save container */
    CHECK(mkdtemp(dir) != NULL);
    snprintf(save, sizeof save, "%s/a.sav", dir);
    FILE *f = fopen(save, "wb");
    uint32_t head[3] = {2, 22, 0};
    fwrite(head, 1, 12, f);
    for (int i = 0; i < 1000 * 0x10c; i++) fputc(0, f);
    fclose(f);
    CHECK(save_part_read(save, "bosman_real_players.dat", 16, 1u << 22, &back, &size) == 0);
    CHECK(save_part_add(save, "bosman_real_players.dat", data, real_closed_size(&c)) == 0);
    CHECK(save_part_read(save, "bosman_real_players.dat", 16, 1u << 22, &back, &size) == 1);
    CHECK(real_closed_read(&d, back, size) == 1 && d.count == 1000 && !memcmp(d.keys, c.keys, 8000) && !d.tail_size);
    CHECK(real_closed_has(&d, 7 * 0x123456789abcdefull) && !real_closed_has(&d, 7));
    real_closed_free(&d);
    free(back);
    unlink(save);
    rmdir(dir);

    size = real_closed_size(&c);
    data[0] = 9, data[4] = (uint8_t)(data[4] + 5);          /* a later version with 5 bytes more */
    memcpy(data + size, "later", 5);
    CHECK(real_closed_read(&d, data, size + 5) == 1 && d.version == 9 && d.tail_size == 5 && d.count == 1000);
    uint8_t *again = malloc(size + 5);
    CHECK(real_closed_size(&d) == size + 5);
    real_closed_write(&d, again);
    CHECK(!memcmp(again, data, size + 5));
    real_closed_free(&d);
    CHECK(real_closed_read(&d, data, size) == -1 && !d.count);      /* ends early */
    CHECK(real_closed_read(&d, data, 15) == -1);
    data[0] = 0;
    CHECK(real_closed_read(&d, data, size + 5) == -1);
    data[0] = 1, data[10] = 1;                              /* more keys than bytes */
    CHECK(real_closed_read(&d, data, size + 5) == -1);
    free(again);
    free(data);
    real_closed_free(&c);
}

static void faults(void)
{
    RealFault f;
    RealNation *k;
    RealPlayer *p;
    char a[] = "#bosman-real-player-nations\t1\t2\nnation\tother_name\nX\tY\n";
    char b[] = "#bosman-real-player-nations\t2\t0\nnation\tother_name\n";
    char c[] = "#bosman-real-players\t1\t0\nid\tentry\n";
    CHECK(real_nations_parse(a, &k, &f) == -1 && f.line == 4);
    CHECK(real_nations_parse(b, &k, &f) == -1 && f.line == 1);
    CHECK(real_players_parse(c, &p, &f) == -1 && f.line == 2);
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    the_list(argv[1]);
    due();
    held();
    the_club();
    bytes();
    part();
    faults();
    printf(fails ? "%d checks failed\n" : "all checks passed\n", fails);
    return fails != 0;
}
