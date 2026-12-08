/* The chains of the Asian and South American club cups (0.7.4 slice 27, season_club_chain.h). */
#include "season_afc_clubs.h"
#include "season_club_chain.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails;

#define CHECK(c, ...)                                                                                                  \
    do {                                                                                                               \
        if (!(c)) {                                                                                                    \
            fails++;                                                                                                   \
            printf("FAIL %d: ", __LINE__);                                                                             \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

static unsigned seed = 12345;

static int rnd(int n, void *ctx)
{
    (void)ctx;
    seed = seed * 1103515245u + 12345u;
    return (int)((seed >> 16) % (unsigned)n);
}

/* Every row reads, its dates go on from phase to phase, and the last step is a final of one tie (or the group of
 * the Pre-Libertadores, or the last qualifying stage). */
static void rows(void)
{
    for (int i = 0; i < season_chain_row_count; i++) {
        const SeasonChainRow *r = &season_chain_rows[i];
        SeasonChain c;
        if (!r->form) continue;
        CHECK(r->source && strlen(r->source) > 3, "%s %d has no source", r->file, r->from);
        int ok = season_chain_parse(r->form, &c);
        CHECK(ok, "%s %d does not read", r->file, r->from);
        if (!ok) continue;
        char form[2 * CHAIN_FORM_MAX];
        c.file = r->file, c.from = r->from;
        season_chain_form(&c, form, sizeof form);
        CHECK(strlen(form) < CHAIN_FORM_MAX - 1, "%s %d: a form of %d letters", r->file, r->from, (int)strlen(form));
        long done = 0;
        for (int ph = 0; ph < c.phases; ph++) {
            long phase_end = 0;
            for (int k = 0; k < c.steps[ph]; k++) {
                const ChainStep *s = &c.step[ph][k];
                long first = season_chain_abs(&s->day[0], r->from), last = season_chain_abs(&s->day[s->days - 1], r->from);
                if (s->days_e) {
                    long fe = season_chain_abs(&s->day_e[0], r->from), le = season_chain_abs(&s->day_e[s->days_e - 1], r->from);
                    first = fe < first ? fe : first, last = le > last ? le : last;
                }
                CHECK(first > done, "%s %d phase %d starts before phase %d ends", r->file, r->from, ph, ph - 1);
                for (int d = 1; d < s->days; d++)
                    CHECK(season_chain_abs(&s->day[d], r->from) > season_chain_abs(&s->day[d - 1], r->from),
                          "%s %d phase %d day %d", r->file, r->from, ph, d);
                for (int d = 1; d < s->days_e; d++)
                    CHECK(season_chain_abs(&s->day_e[d], r->from) > season_chain_abs(&s->day_e[d - 1], r->from),
                          "%s %d phase %d east day %d", r->file, r->from, ph, d);
                if (s->kind == 'G') {
                    int need = (s->size % 2 ? s->size : s->size - 1) * s->meetings;
                    CHECK(s->days == need && (!s->days_e || s->days_e == need), "%s %d phase %d: %d days, want %d",
                          r->file, r->from, ph, s->days, need);
                }
                if (last > phase_end) phase_end = last;
            }
            done = phase_end;
        }
        const ChainStep *f = &c.step[c.phases - 1][0];
        if (strcmp(r->file, "new_liber_qual") && strcmp(r->file, "new_goldcup_qual") && strcmp(r->file, "new_ofc_qual") &&
            strcmp(r->file, "new_acn_qual") && strcmp(r->file, "new_asian_qual"))
            CHECK(f->kind == 'K' && f->all == 1, "%s %d has no final", r->file, r->from);
        /* The next edition of the file starts after this one ends. */
        const SeasonChainRow *n = i + 1 < season_chain_row_count ? &season_chain_rows[i + 1] : NULL;
        SeasonChain d;
        if (n && n->form && !strcmp(n->file, r->file) && n->from == r->from + 1 && season_chain_parse(n->form, &d))
            CHECK(season_chain_abs(&d.step[0][0].day[0], n->from) > done + 10, "%s %d ends too late", r->file, r->from);
    }
}

/* The club counts and forms that the pages give. */
static void forms(void)
{
    CHECK(season_chain_row_count <= CHAIN_ROWS, "%d rows", season_chain_row_count);
    static const struct { const char *file; int y, list; const char *form; } want[] = {
        {"asia_club_champ", 2006, 27, "G4/3x4m2z4,3,4,4,4,4,4IRN1IRQ2KUW2QAT2KSA2SYR2UAE2UZB2AUS2CHN2IDN2JPN2KOR2THA1VIE1|K4x2eang1H1|K2x2ea|K1x2ea"},
        {"asia_club_champ", 2005, 24, "G4/3x4m2z4,4,4,4,4,2,2IRN2IRQ2KUW2QAT2KSA2SYR2UAE2UZB2CHN2JPN2KOR2VIE2|K4x2eang1H1|K2x2ea|K1x2ea"},
        {"asia_club_champ", 2014, 49, "K0/2x1ebMAS1IND1MYA1SIN1|K3/4x1ebQAT1BHR1KUW1JOR1QAT1OMA1THA1w0.0THA1HKG1CHN1w0.1VIE1IDN1|K4/4x1ebKSA1w1.1UAE1w1.0UZB1UAE1IRN1w1.2CHN1w1.3AUS1w1.5KOR1w1.6JPN1w1.4|G4/4x4m2w2KSA3IRN3UZB3UAE2QAT1KOR3JPN3AUS2CHN2THA1VIE1|K4/4x2easg1g2|K2/2x2ea|K1/1x2ea|K1x2eax"},
        {"asia_club_champ", 2016, 47, NULL}, {"asia_club_champ", 2017, 46, NULL}, {"asia_club_champ", 2018, 51, NULL},
        {"asia_club_champ", 2013, 47, NULL}, {"asia_club_champ", 2015, 45, NULL}, {"asia_club_champ", 2012, 35, NULL},
        {"asia_club_champ", 2011, 37, NULL},
        {"asia_club_champ", 2024, 27, "KW1x1ebIRN1UAE1|K1/1x1ebQAT1w0CHN1THA1|L3x4m1w1UAE2KSA3QAT2IRN2UZB1IRQ1JPN3KOR3CHN2THA1AUS1MAS1|K4/4x2ett8|K4x1ecx|K2x1ec|K1x1ec"},
        {"asia_club_champ", 2026, 36, "K2/2x1ebUAE1KSA1UZB1JOR1KOR1JPN1AUS1VIE1|L4x4m1w0KSA4UAE3QAT3IRN2UZB1IRQ1JPN4KOR3THA3CHN2AUS1MAS1|K4/4x2ett8|K4x1ecx|K2x1ec|K1x1ec"},
        {"new_acl_two", 2024, 31, "KW2x1ebIND1TKM1BHR1KUW1|G4/4x4m2w0A2/1KSA1QAT1IRN1UAE1UZB1IRQ1JOR2TJK2IND1BHR1JPN1KOR1CHN1THA2AUS1MAS1VIE1HKG2PHI2SIN2IDN1|K4/4x2esg1g2|K2/2x2e|K1/1x2e|K1x1ecx"},
        {"new_sudamericana", 2002, 21, NULL}, {"new_sudamericana", 2003, 35, NULL}, {"new_sudamericana", 2004, 35, NULL},
        {"new_sudamericana", 2005, 33, NULL}, {"new_sudamericana", 2006, 33, NULL}, {"new_sudamericana", 2007, 34, NULL},
        {"new_sudamericana", 2008, 33, NULL}, {"new_sudamericana", 2009, 30, NULL}, {"new_sudamericana", 2010, 38, NULL},
        {"new_sudamericana", 2012, 46, NULL}, {"new_sudamericana", 2017, 44, NULL}, {"new_sudamericana", 2021, 44, NULL},
        {"new_sudamericana", 2023, 44, "K16x1NBOL4CHI4COL4ECU4PAR4PER4URU4VEN4|G8x4m2w0ARG6BRA6Q4|K8x2dg2X8|K8x2s^#g1w2|K4x2T3|K2x2T3|K1x1ecT3"},
        {"new_liber_qual", 2005, 12, "K6x2anf"}, {"new_liber_qual", 2017, 19, "K3x2anBOL1ECU1PAR1PER1URU1VEN1|K8x2anw0f|K4x2a"},
        /* Slice 28c: the qualifying of the Gold Cup and the OFC Nations Cup. */
        {"new_goldcup_qual", 2003, 3, "G1x3m1Pf"}, {"new_goldcup_qual", 2015, 2, "K1x2eabf"},
        {"new_goldcup_qual", 2021, 12, "K6x1cYf|K3x1cbw0.0w0.5w0.1w0.4w0.2w0.3"}, {"new_goldcup_qual", 2024, 18, "K4x2eabf|K7x2eaZw0f"},
        {"new_ofc_qual", 2002, 5, "G1x5m1Pf"}, {"new_ofc_qual", 2004, 10, "G1x5m1Pf&G1x5m1Pf"}, {"new_ofc_qual", 2024, 3, "G1x3m1Pf"},
        {"new_acn_qual", 2002, 46, "G13x4m2z3,4,4,4,4,4,4,3,4,3,3,3,3Ff"}, {"new_acn_qual", 2012, 46, NULL}, {"new_acn_qual", 2014, 51, NULL},
        {"new_acn_qual", 2026, 54, "K6x2abf|G12x4m2Fw0f"}, {"new_asian_qual", 2003, 41, NULL}, {"new_asian_qual", 2016, 27, NULL},
        /* Slice 28: the pages of the CONCACAF and OFC editions. */
        {"con_champ", 2001, 16, "K8x2eDMEX4USA4CAM6CAR2|K4x2e|K2x2e|K1x1ec"}, {"con_champ", 2003, 8, "K4x2eDMEX2USA2CAM3CAR1|K2x2e|K1x2e"},
        {"con_champ", 2008, 24, "K8x2eaDMEX2USA2CRC1HON1PAN1CAN1GUA1SLV1PAN1BLZ1NCA1JAM1TRI1PUR1|G4x4m2PMEX2USA2CRC1HON1GUA1SLV1w0|K4x2easg1g2|K2x2ea|K1x2ea"}, {"con_champ", 2012, 24, "G8x3m2UMEX2USA2CRC1HON1GUA1PAN1MEX2USA2CRC1HON1SLV1CAN1GUA1PAN1SLV2NCA1CAR3|K4x2eatb1,8|K2x2eabw1.3w1.0w1.2w1.1|K1x2eabw2.1w2.0"},
        {"con_champ", 2017, 16, "K8x2aSMEX4USA4CAN1CRC2HON2PAN1SLV1CAR1|K4x2aB|K2x2ah0|K1x2ah0"}, {"con_champ", 2021, 15, NULL},
        {"con_champ", 2024, 27, "K11x2eaRMEX5USA7CAN3CAM5CAR2|K8x2eacw0.3MEX1w0.4USA1w0.5w0.0w0.6USA1w0.7CAM1w0.8w0.2w0.9w0.1w0.10CAR1|K4x2eah1|K2x2eah1|K1x1eh1"},
        {"oceania_club_champ", 2004, 13, "K5x2eabASA1NZL1COK1NCL1PNG1SAM1TGA1VAN1FIJ1SOL1|G2x4m1w0AUS1TAH2|K2x1ecsg1g2|K1x1ecbl&K1x1ecb"},
        {"oceania_club_champ", 2006, 6, "G2x3m2NZL2NCL1FIJ1SOL1TAH1|K1x2eag1"}, {"oceania_club_champ", 2009, 8, "G2x4m2NZL2FIJ1NCL1PNG1SOL1TAH1VAN1|K1x2eag1"},
        {"oceania_club_champ", 2013, 15, "G1x4m1ASA1COK1SAM1TGA1|G3x4m1g1FIJ2NZL2TAH2VAN2NCL1PNG1SOL1|K2x2eag1b2,1|K1x2ea"}, {"oceania_club_champ", 2017, 18, NULL},
        {"oceania_club_champ", 2023, 18, "G1x4m1ASA1COK1SAM1TGA1&K7x2eaNFIJ2NCL2PNG2SOL2TAH2VAN2NZL2|G2x4m1g1w0|K2x1ecsg1g2|K1x1ec"}, {"oceania_club_champ", 2024, 10, NULL},
        {"oceania_club_champ", 2025, 11, NULL},
    };
    for (size_t i = 0; i < sizeof want / sizeof want[0]; i++) {
        const SeasonChain *c = season_chain(want[i].file, want[i].y);
        char form[CHAIN_FORM_MAX] = "";
        CHECK(c, "%s %d: no chain", want[i].file, want[i].y);
        if (!c) continue;
        season_chain_form(c, form, sizeof form);
        CHECK(season_chain_list(c) == want[i].list, "%s %d: %d clubs in the list, want %d", want[i].file, want[i].y,
              season_chain_list(c), want[i].list);
        CHECK(!want[i].form || !strcmp(form, want[i].form), "%s %d: form %s", want[i].file, want[i].y, form);
    }
    CHECK(!season_chain("asia_club_champ", 2001) && !season_chain("asia_club_champ", 2022), "2001 and 2022 have no chain");
    CHECK(!season_chain("new_liber_qual", 2003) && !season_chain("new_liber_qual", 2004), "no qualifying 2003, 2004");
    CHECK(season_chain("new_sudamericana", 2040) == season_chain("new_sudamericana", 2027), "the last row stays");
}

static void league(void)
{
    for (int cols = 3; cols <= 4; cols++)
        for (int t = 0; t < 50; t++) {
            int8_t h[8][8], a[8][8];
            int met[16][16] = {{0}}, m = season_chain_league(cols, rnd, NULL, h, a);
            CHECK(m == 2 * cols, "league of %d columns: %d matches", cols, m);
            for (int d = 0; d < 8; d++) {
                int played[16] = {0};
                for (int i = 0; i < m; i++) {
                    CHECK(h[d][i] / 4 != a[d][i] / 4 && (h[d][i] / 4 + 1) % cols == a[d][i] / 4, "columns %d %d", h[d][i], a[d][i]);
                    played[h[d][i]]++, played[a[d][i]]++, met[h[d][i]][a[d][i]]++;
                }
                for (int c = 0; c < 4 * cols; c++) CHECK(played[c] == 1, "day %d club %d plays %d", d, c, played[c]);
            }
            for (int x = 0; x < 4 * cols; x++)
                for (int y = 0; y < 4 * cols; y++) CHECK(met[x][y] == ((x / 4 + 1) % cols == y / 4), "%d hosts %d", x, y);
        }
}

/* Slice 28b: the record of rule h, the seats of rule c and the pairs of rule R. */
static void concacaf_rules(void)
{
    ChainRecord a = {0, 0, 0, 0}, b = {0, 0, 0, 0};
    season_chain_record_add(&a, 2, 0, 0), season_chain_record_add(&a, 0, 1, 1);     /* 3 points, +1 */
    season_chain_record_add(&b, 1, 0, 0), season_chain_record_add(&b, 2, 2, 1);     /* 4 points */
    CHECK(season_chain_record_cmp(&a, &b) < 0 && season_chain_record_cmp(&b, &a) > 0, "record: points first");
    ChainRecord c = {3, 1, 2, 1}, d = {3, 1, 2, 0}, e = {3, 2, 2, 0};
    CHECK(season_chain_record_cmp(&c, &d) > 0 && season_chain_record_cmp(&e, &c) > 0, "record: difference, away goals");
    CHECK(season_chain_record_cmp(&c, &c) == 0, "record: level");
    int seen[5] = {0}, n = 0;
    for (int t = 0; t < 8; t++)
        if (season_chain_seat(t) >= 0) seen[season_chain_seat(t)]++, n++;
    for (int i = 0; i < 5; i++) CHECK(seen[i] == 1, "seat %d", i);
    CHECK(n == 5 && season_chain_seat(0) == 0 && season_chain_seat(1) == 4 && season_chain_seat(3) == 3 &&
          season_chain_seat(4) == 1 && season_chain_seat(7) == 2, "the bracket of 2024 to 2026");
    int nation[22], group[22], out[22];
    char zone[22] = {0};
    for (int i = 0; i < 22; i++) nation[i] = 1, group[i] = -1;
    CHECK(season_chain_pairs('R', 0, 2, 22, nation, zone, group, 1, rnd, NULL, out), "R: one nation may meet");
    for (int k = 0; k < 11; k++) CHECK(out[2 * k] >= 11 && out[2 * k + 1] == k, "R: seed %d at home in the second leg", k);
    CHECK(!season_chain_pairs('S', 0, 2, 22, nation, zone, group, 1, rnd, NULL, out), "S: not two of one nation");
    season_chain_pairs('h', 0, 2, 4, nation, zone, group, 1, rnd, NULL, out);
    CHECK(out[0] == 0 && out[1] == 1 && out[3] == 3, "h: the order of the sources");
}

static void pairs(void)
{
    int nation[32], group[32], out[32];
    char zone[32];
    for (int t = 0; t < 200; t++) {
        for (int i = 0; i < 16; i++) nation[i] = i / 4, group[i] = i % 8, zone[i] = i % 8 < 4 ? 'W' : 'E';
        CHECK(season_chain_pairs('s', 1, 2, 16, nation, zone, group, 1, rnd, NULL, out), "s: no pairing");
        for (int k = 0; k < 8; k++) {
            int a = out[2 * k], b = out[2 * k + 1];
            CHECK(b < 8 && a >= 8, "s: the seeded club is at home in the second leg");
            CHECK(zone[a] == zone[b] && group[a] != group[b], "s: zone or group");
        }
        /* 5 winners and 3 runners-up of each zone in the sources' order W, E, W, E (2021 to 2023/24). */
        char zone2[16];
        int group2[16], mixed = 0;
        for (int i = 0; i < 16; i++) zone2[i] = i < 5 || (i >= 10 && i < 13) ? 'W' : 'E', group2[i] = i % 10;
        CHECK(season_chain_pairs('s', 1, 1, 16, nation, zone2, group2, 1, rnd, NULL, out), "s: 5 and 3");
        for (int k = 0; k < 8; k++) mixed += zone2[out[2 * k]] != zone2[out[2 * k + 1]];
        CHECK(!mixed, "s: 5 and 3, zones");
        CHECK(season_chain_pairs('x', 0, 1, 8, nation, zone, group, 1, rnd, NULL, out), "x: no pairing");
        for (int k = 0; k < 4; k++) CHECK(zone[out[2 * k]] != zone[out[2 * k + 1]], "x: zones");
        for (int i = 0; i < 32; i++) nation[i] = i / 4, group[i] = -1;
        CHECK(season_chain_pairs('N', 0, 1, 32, nation, zone, group, 1, rnd, NULL, out), "N: no pairing");
        for (int k = 0; k < 16; k++) CHECK(nation[out[2 * k]] == nation[out[2 * k + 1]], "N: nations");
        CHECK(season_chain_pairs('n', 0, 1, 32, nation, zone, group, 1, rnd, NULL, out), "n: no pairing");
        for (int k = 0; k < 16; k++) CHECK(nation[out[2 * k]] != nation[out[2 * k + 1]], "n: nations");
        for (int i = 0; i < 4; i++) nation[i] = 1;
        CHECK(!season_chain_pairs('n', 0, 1, 4, nation, zone, group, 1, rnd, NULL, out), "n: strict");
        CHECK(season_chain_pairs('n', 0, 1, 4, nation, zone, group, 0, rnd, NULL, out), "n: relaxed");
    }
    /* Rule d: the first of 16 against the last, at home in the second leg. */
    CHECK(season_chain_pairs('d', 0, 2, 16, nation, zone, group, 1, rnd, NULL, out) && out[0] == 15 && out[1] == 0 &&
              out[14] == 8 && out[15] == 7, "d: 1 v 16");
    /* Places 1 to 8 of each table, West first: 1 v 8 in the zone, the higher place at home in the second leg. */
    for (int i = 0; i < 16; i++) zone[i] = i < 8 ? 'W' : 'E';
    CHECK(season_chain_pairs('t', 1, 2, 16, nation, zone, group, 1, rnd, NULL, out) && out[0] == 7 && out[1] == 0 &&
              out[6] == 4 && out[7] == 3 && out[8] == 15 && out[9] == 8, "t: 1 v 8");
    CHECK(season_chain_pairs('b', 0, 2, 4, nation, zone, group, 1, rnd, NULL, out) && out[0] == 0 && out[1] == 1, "b: home");
    CHECK(season_chain_pairs('B', 0, 2, 4, nation, zone, group, 1, rnd, NULL, out) && out[0] == 1 && out[1] == 0 &&
              out[2] == 3 && out[3] == 2, "B: the first is at home in the second leg");
    /* Slice 28: t with no zones, and the halves of S and D with no tie of two clubs of one nation. */
    memset(zone, 0, sizeof zone);
    CHECK(season_chain_pairs('t', 0, 2, 8, nation, zone, group, 1, rnd, NULL, out) && out[0] == 7 && out[1] == 0 &&
              out[6] == 4 && out[7] == 3, "t with no zones: 1 v 8");
    for (int t = 0; t < 200; t++) {
        for (int i = 0; i < 16; i++) nation[i] = i % 4, group[i] = -1;
        CHECK(season_chain_pairs('S', 0, 2, 16, nation, zone, group, 1, rnd, NULL, out), "S: no pairing");
        for (int k = 0; k < 8; k++)
            CHECK(out[2 * k + 1] < 8 && out[2 * k] >= 8 && nation[out[2 * k]] != nation[out[2 * k + 1]], "S: halves or nations");
        CHECK(season_chain_pairs('D', 0, 2, 16, nation, zone, group, 1, rnd, NULL, out), "D: no pairing");
        for (int k = 0; k < 8; k++)
            CHECK((out[2 * k + 1] < 8) != (out[2 * k] < 8) && nation[out[2 * k]] != nation[out[2 * k + 1]], "D: halves or nations");
    }
}

/* Slice i1: the places of the pages by nation and entry round, and the clubs of the table for each place. */
static int places(const SeasonChain *c, const char *code)
{
    int n = 0;
    for (int ph = 0; ph < c->phases; ph++)
        for (int k = 0; k < c->steps[ph]; k++)
            for (int i = 0; i < c->step[ph][k].srcs; i++)
                if (c->step[ph][k].src[i].kind == 'n' && !strcmp(c->step[ph][k].src[i].nation, code)) n += c->step[ph][k].src[i].count;
    return n;
}

static int step_places(const char *file, int y, int ph, const char *code)
{
    const SeasonChain *c = season_chain(file, y);
    int n = 0;
    for (int k = 0; c && k < c->steps[ph]; k++)
        for (int i = 0; i < c->step[ph][k].srcs; i++)
            if (c->step[ph][k].src[i].kind == 'n' && !strcmp(c->step[ph][k].src[i].nation, code)) n += c->step[ph][k].src[i].count;
    return n;
}

static void afc(void)
{
    for (int f = 0; f < 2; f++)
        for (int y = f ? 2024 : 2002; y <= 2026; y++) {
            const char *file = f ? "new_acl_two" : "asia_club_champ";
            char cup = f ? 'B' : 'A';
            const SeasonChain *c = season_chain(file, y);
            if (y == 2022) continue;
            CHECK(c, "%s %d", file, y);
            if (!c) continue;
            int named = 0;
            for (int ph = 0; ph < c->phases; ph++)
                for (int k = 0; k < c->steps[ph]; k++) {
                    const ChainStep *s = &c->step[ph][k];
                    int sum = 0;
                    for (int i = 0; i < s->srcs; i++) {
                        CHECK(s->src[i].kind != 'f', "%s %d phase %d: a place of any nation", file, y, ph);
                        if (s->src[i].kind != 'n') continue;
                        sum += s->src[i].count;
                        int n = places(c, s->src[i].nation);
                        CHECK(season_afc_club(cup, s->src[i].nation, y, n - 1), "%s %d %s: no club for place %d", file, y,
                              s->src[i].nation, n - 1);
                        CHECK(!season_afc_club(cup, s->src[i].nation, y, n), "%s %d %s: more than %d clubs", file, y,
                              s->src[i].nation, n);
                    }
                    CHECK(sum == s->fresh, "%s %d phase %d: %d places of nations, %d new clubs", file, y, ph, sum, s->fresh);
                    named += sum;
                }
            CHECK(named == season_afc_clubs(cup, y), "%s %d: %d places, %d clubs in the table", file, y, named,
                  season_afc_clubs(cup, y));
        }
    /* 2014 (the page's allocation table): IRN 4, KSA 4, UAE 3 + 1, QAT 2 + 2, UZB 1 + 2 and round 1 of five nations. */
    CHECK(step_places("asia_club_champ", 2013, 3, "IRN") == 4 && step_places("asia_club_champ", 2013, 3, "UAE") == 3 &&
          step_places("asia_club_champ", 2013, 1, "QAT") == 2 && step_places("asia_club_champ", 2013, 0, "KUW") == 2, "2014 West");
    /* 2018: JPN 3 + 1, KOR 3 + 1, AUS 2 + 1 (round 2), CHN 2 + 2. */
    CHECK(step_places("asia_club_champ", 2017, 3, "JPN") == 3 && step_places("asia_club_champ", 2017, 2, "JPN") == 1 &&
          step_places("asia_club_champ", 2017, 2, "KOR") == 1 && step_places("asia_club_champ", 2017, 1, "AUS") == 1, "2018 play-off");
    CHECK(!strncmp(season_afc_club('A', "JPN", 2017, 3), "Kashiwa", 7) &&
          !strncmp(season_afc_club('A', "KOR", 2017, 3), "Suwon Bluewings", 15), "2018 play-off clubs");
    /* 2004: two of every nation. */
    CHECK(places(season_chain("asia_club_champ", 2003), "IRN") == 2 && places(season_chain("asia_club_champ", 2003), "VIE") == 2, "2004");
    CHECK(step_places("asia_club_champ", 2027, 0, "IRQ") == 1 && step_places("asia_club_champ", 2027, 1, "JOR") == 1 &&
          places(season_chain("asia_club_champ", 2027), "JPN") == 5, "2027-28");
    const SeasonChain *c = season_chain("asia_club_champ", 2008);
    CHECK(c && c->step[5][0].all == 4 && c->step[5][0].rule == 0, "2009 quarter-finals: no nation protection");
    for (int y = 2009; y <= 2012; y++) {           /* F420: only a nation with exactly two clubs is kept apart */
        c = season_chain("asia_club_champ", y);
        CHECK(c && c->step[c->phases - 3][0].kind == 'K' && c->step[c->phases - 3][0].all == 4 &&
              c->step[c->phases - 3][0].rule == 'p', "%d quarter-finals: rule p", y + 1);
    }
    CHECK(season_chain("asia_club_champ", 2007)->step[1][0].rule == 'n', "2008 quarter-finals: rule n stays");
    c = season_chain("asia_club_champ", 2011);
    CHECK(c && season_chain_step_clubs(&c->step[0][0], 'W') == 2 && season_chain_step_clubs(&c->step[1][0], 'W') == 4, "2012 West play-off");
    SeasonChain bad;
    CHECK(!season_chain_parse("G1/1x2 m1 @1.1 <IRN1 <JPN3", &bad), "the West's nations fill the West's places");
    CHECK(!season_chain_parse("G1/1x2 m1 @1.1 <IRN2 <JPN1", &bad), "every place has a nation");
    CHECK(season_chain_parse("G1/1x2 m1 @1.1 <IRN2 <JPN2", &bad) && bad.step[0][0].fresh_w == 2, "IRN2 JPN2");
    c = season_chain("new_acl_two", 2024);
    CHECK(c && c->step[1][0].fresh_w == 12 && c->step[1][0].fresh_e == 15, "ACL Two 2024: 2 West losers and 1 East loser");
    /* Names: a whole name, a text, an old name, a mark, a reserve side, another nation's club of one name. */
    CHECK(season_afc_match("IRN", "Persepolis", "Pirouzi Tehran", "Pirouzi"), "old name");
    CHECK(season_afc_match("UAE", "Al-Ahli Dubai;Al-Ain", "Al Ahli (UAE)", "Al Ahli (UAE)"), "Al-Ahli Dubai");
    CHECK(!season_afc_match("QAT", "Al-Ahli", "Al Arabi (QAT)", "Al Arabi (QAT)"), "another club");
    CHECK(season_afc_match("JPN", "Jubilo|KOR x", "J\xfa" "bilo Iwata", "J\xfa" "bilo"), "a mark");
    CHECK(!season_afc_match("JPN", "Gamba", "Gamba Osaka U-23", "Gamba Osaka U-23") && season_afc_match("JPN", "Gamba", "Gamba Osaka", "Gamba"),
          "a reserve side");
    CHECK(!season_afc_match("IRN", "Esteghlal", "Esteghlal Ahvaz", "Esteghlal Ahvaz") &&
          season_afc_match("IRN", "Esteghlal", "Esteghlal Tehran", "Esteghlal"), "Esteghlal");
    CHECK(!season_afc_match("MAS", "Johor", "Johor Darul Ta'zim II", "Johor DT II"), "a second side");
    CHECK(season_afc_match("KSA", "Al-Wehda", "Al-Wahda Mekka", "Al-Wahda (KSA)") && season_afc_match("VIE", "Hanoi T&T", "H\xe0 N\xf4i Footbal Club", "HN FC") &&
          season_afc_match("MAS", "Johor", "Johor FA", "Johor FA") && season_afc_match("UZB", "Neftchi", "FK Neft\xe7i Fergana", "Neft\xe7i Fergana") &&
          !season_afc_match("IDN", "Sriwijaya", "Persija Timur", "Persija Timur") &&
          !season_afc_match("IDN", "Persita", "Persitara Jakarta Utara", "Persitara"), "names of the databases");
    CHECK(season_afc_moved("UAE", "Al Ain", "Al Ain", 2010) == 'E' && !season_afc_moved("UAE", "Al Wahda (UAE)", "Al Wahda (UAE)", 2010) &&
          season_afc_moved("UZB", "FC Bunyodkor", "Bunyodkor", 2012) == 'E' && !season_afc_moved("UZB", "FC Bunyodkor", "Bunyodkor", 2013),
          "West clubs in the East");
    /* F385: India played the West of the qualifying of 2008 to 2010. Phase 1 of 2010 (K1/1: the winners of phase 0, one
     * of each zone, IND1 and UAE1, Al-Ain in the East) has a West tie only with the club of India in the West. */
    CHECK(season_afc_moved("IND", "Mohun Bagan", "Mohun Bagan", 2008) == 'W' && season_afc_moved("IND", "Dempo", "Dempo", 2010) == 'W' &&
          !season_afc_moved("IND", "Dempo", "Dempo", 2007) && !season_afc_moved("IND", "Dempo", "Dempo", 2011) &&
          !season_afc_moved("IND", "Dempo", "Dempo", 2013), "F385: India in the West 2008 to 2010");
    {
        int nat[4] = {0, 1, 2, 3}, grp[4] = {-1, -1, -1, -1}, out[4];
        char zn[4] = {'W', 'E', 0, 0};
        zn[2] = season_afc_moved("IND", "Mohun Bagan Athletic Club", "Mohun Bagan", 2010);
        zn[3] = season_afc_moved("UAE", "Al Ain", "Al Ain", 2010);
        if (!zn[2]) zn[2] = 'E';                        /* the nation's own zone (season_chain_zone) */
        CHECK(season_chain_pairs(0, 1, 1, 4, nat, zn, grp, 0, rnd, NULL, out), "F385: 2010 phase 1 has a tie in each zone");
        for (int k = 0; k < 2; k++) CHECK(zn[out[2 * k]] == zn[out[2 * k + 1]], "F385: 2010 phase 1 zones");
    }
    CHECK(season_afc_cup_place('A', "JPN", 2017) == 1 && season_afc_cup_place('A', "KOR", 2025) == -1 &&
          season_afc_cup_place('B', "KOR", 2025) == 0 && season_afc_cup_place('A', "AUS", 2017) == -1, "cup places");
    CHECK(season_afc_last_year('A', "SIN", 2027) == 2023 && season_afc_last_year('A', "SIN", 2022) == 2021, "last year");
    /* The league stage with fewer clubs (L28): each club plays at least `most`, nobody twice, at most 8 days. */
    for (int n = 2; n <= 15; n++) {
        int8_t h[8][8], a[8][8];
        int days = 0, most = 0, m = season_chain_circle(n, rnd, NULL, h, a, &days, &most), played[16] = {0}, met[16][16] = {{0}}, home[16] = {0};
        CHECK(m == n / 2 && days >= 1 && days <= 8, "circle %d: %d a day, %d days", n, m, days);
        for (int d = 0; d < days; d++) {
            int day[16] = {0};
            for (int i = 0; i < m; i++) {
                int x = h[d][i], y = a[d][i];
                CHECK(x != y && x >= 0 && y >= 0 && x < n && y < n, "circle %d", n);
                played[x]++, played[y]++, day[x]++, day[y]++, met[x][y]++, met[y][x]++, home[x]++;
            }
            for (int x = 0; x < n; x++) CHECK(day[x] <= 1, "circle %d: %d matches of a club on a day", n, day[x]);
            int done = 1;                                           /* complete (every club `most`) only after the last day */
            for (int x = 0; x < n; x++) done &= played[x] >= most;
            CHECK(done == (d == days - 1), "circle %d: complete on day %d of %d", n, d + 1, days);
        }
        for (int x = 0; x < n; x++) {
            CHECK(abs(2 * home[x] - played[x]) <= 2, "circle %d: club %d at home %d of %d", n, x, home[x], played[x]);
            for (int y = 0; y < n; y++) CHECK(met[x][y] <= 1, "circle %d", n);
        }
    }
}

/* Slice i1: the bracket of the Copa Sudamericana. */
static void bracket(void)
{
    int nation[16] = {0}, group[16], out[16];
    char zone[16] = {0};
    for (int i = 0; i < 16; i++) group[i] = -1;
    CHECK(season_chain_pairs('T', 0, 2, 8, nation, zone, group, 1, rnd, NULL, out) && out[0] == 0 && out[1] == 7 && out[6] == 3 && out[7] == 4,
          "T: tie 1 against tie 8");
    for (int t = 0; t < 50; t++) {
        CHECK(season_chain_pairs('V', 0, 2, 16, nation, zone, group, 1, rnd, NULL, out), "V");
        for (int i = 0; i < 8; i++)                 /* tie i: seed i + 1 is out[2i + 1]; the first half has the even seeds */
            CHECK((out[2 * i + 1] < 8) == (i % 2 == 1) && (out[2 * i] < 8) == (i % 2 == 0), "V: tie %d", i);
        CHECK(season_chain_pairs('v', 0, 2, 16, nation, zone, group, 1, rnd, NULL, out), "v");
        for (int i = 0; i < 8; i++) CHECK((out[2 * i] < 8) != (out[2 * i + 1] < 8), "v: halves");
        CHECK(season_chain_pairs('e', 0, 2, 16, nation, zone, group, 1, rnd, NULL, out), "e");
        int seen[16] = {0};
        for (int i = 0; i < 16; i++) seen[out[i]]++;
        for (int i = 0; i < 16; i++) CHECK(seen[i] == 1, "e: club %d", i);
    }
    for (int y = 2009; y <= 2030; y++) {
        const SeasonChain *c = season_chain("new_sudamericana", y);
        CHECK(c && c->phases >= 5, "Sudamericana %d", y);
        if (!c) continue;
        int p = c->phases - 4;                      /* the round of 16 */
        const ChainStep *s = &c->step[p][0];
        CHECK(s->kind == 'K' && s->all == 8 && (y >= 2021 ? s->rule == 's' && s->mix && s->res : strchr("tVve", s->rule) != NULL),
              "Sudamericana %d: round of 16 rule %c", y, s->rule);
        for (int ph = p + 1; ph < c->phases; ph++)
            CHECK(c->step[ph][0].rule == 'T' && c->step[ph][0].record == p && c->step[ph][0].own == (ph == p + 2 && y >= 2010 && y <= 2015),
                  "Sudamericana %d phase %d", y, ph);
        if (y >= 2017 && y <= 2020) CHECK(c->step[1][0].rule == 's' && c->step[1][0].mix && c->step[1][0].res && c->step[1][0].src[0].kind == 'X',
                                          "Sudamericana %d: pots of the second stage", y);
    }
}

/* S11: a Venezuelan club with a mark of no South American cup was no club of its nation's places, and clubs of Brazil took
 * them. */
static void marks(void)
{
    CHECK(season_chain_mark_free(0xffffffffu, 60, 5, 60, 455), "no mark");
    CHECK(season_chain_mark_free(0, 60, 5, 60, 455) && season_chain_mark_free(77, 60, 5, 60, 455), "a mark of another value is free");
    CHECK(season_chain_mark_free(60, 60, 5, 60, 455), "its own mark");
    CHECK(!season_chain_mark_free(5, 60, 5, 60, 455) && !season_chain_mark_free(455, 60, 5, 60, 455) &&
          !season_chain_mark_free(60, 5, 5, 60, 455), "a place in another cup");
    CHECK(season_chain_empty_places("new_sudamericana") && season_chain_empty_places("new_liber_qual") &&
          season_chain_empty_places("asia_club_champ") && season_chain_empty_places("new_acl_two") &&
          !season_chain_empty_places("con_champ"), "an empty place, no club of another nation");
}

static void liber(void)
{
    ChainDay g[6], ko[4][2];
    CHECK(!season_liber_dates(2004, g, ko), "2004 keeps the original's days");
    for (int y = 2005; y <= 2040; y++) {
        CHECK(season_liber_dates(y, g, ko), "Libertadores %d does not read", y);
        long last = 0;
        for (int i = 0; i < 6; i++) {
            CHECK(season_chain_abs(&g[i], y) > last, "Libertadores %d day %d", y, i);
            last = season_chain_abs(&g[i], y);
        }
        for (int r = 0; r < 4; r++)
            for (int l = 0; l < 2; l++) {
                if (!ko[r][l].day) continue;
                CHECK(season_chain_abs(&ko[r][l], y) > last, "Libertadores %d round %d leg %d", y, r, l);
                last = season_chain_abs(&ko[r][l], y);
            }
        CHECK((ko[3][1].day == 0) == (y >= 2019), "one final from 2019 (%d)", y);
        /* The qualifying ends before the group draw (two days before the first group day at the latest). */
        const SeasonChain *q = season_chain("new_liber_qual", y);
        CHECK(q, "no qualifying %d", y);
        if (q) {
            const ChainStep *s = &q->step[q->phases - 1][0];
            CHECK(season_chain_abs(&s->day[s->days - 1], y) + 3 <= season_chain_abs(&g[0], y), "qualifying %d ends late", y);
        }
        /* The third places are known before the Sudamericana takes them. */
        const SeasonChain *c = y >= 2017 ? season_chain("new_sudamericana", y) : NULL;
        for (int ph = 0; c && ph < c->phases; ph++)
            for (int i = 0; i < c->step[ph][0].srcs; i++)
                if (c->step[ph][0].src[i].kind == 'X')
                    CHECK(season_chain_abs(&c->step[ph][0].day[0], y) > season_chain_abs(&g[5], y) + 3, "thirds %d", y);
    }
}

/* F370: a fake database for the gap fill: nation k of codes[] holds clubs k * 100 + 1 to k * 100 + 6 (none for a code
 * in ctx), the named clubs are 1000 on. */
static const char *gap_codes[64];
static int gap_ncodes;

static int gap_nation(const char *code)
{
    for (int k = 0; k < gap_ncodes; k++)
        if (!strcmp(gap_codes[k], code)) return k + 1;
    gap_codes[gap_ncodes++] = code;
    return gap_ncodes;
}

static uint32_t gap_next(const char *code, const uint32_t *used, int un, void *ctx)
{
    if (ctx && !strcmp(code, (const char *)ctx)) return 0;
    for (uint32_t j = 1; j <= 6; j++) {
        uint32_t club = (uint32_t)gap_nation(code) * 100u + j;
        int in = 0;
        for (int i = 0; i < un && !in; i++) in = used[i] == club;
        if (!in) return club;
    }
    return 0;
}

/* F370: AFC Champions League Two 2026 in a game of the 2016 database. Nine clubs of the real edition are not in it; before
 * the fix their places stayed empty (stage 2: 1 club and 0 matches, day 236 of 2026). Each takes the next club of its
 * nation, and only a nation with no free club leaves its place empty. */
static void gaps(void)
{
    static const char *lacks[] = {"Gol Gohar", "Al-Khaldiya", "Al-Seeb", "Al-Nahda", "Kuching", "Viettel", "Tai Po",
                                  "Manila Digger", "Arkadag"};
    const SeasonChain *c = season_chain("new_acl_two", 2026);
    CHECK(c, "F370: ACL Two 2026");
    if (!c) return;
    int n = season_chain_list(c), at[2 * CHAIN_CLUBS];
    const char *code[2 * CHAIN_CLUBS];
    int places = season_chain_nation_places(c, n, at, code, 2 * CHAIN_CLUBS);
    CHECK(places == n && n == 31, "F370: %d places of nations, %d in the list", places, n);
    for (int pass = 0; pass < 2; pass++) {
        uint32_t out[2 * CHAIN_CLUBS] = {0}, used[3 * CHAIN_CLUBS];
        int un = 0, empty = 0, q[2 * CHAIN_CLUBS] = {0};
        for (int k = 0; k < places; k++) {
            int nat = gap_nation(code[k]);
            const char *text = season_afc_club('B', code[k], 2026, q[nat]++);
            int lacked = 0;
            for (size_t i = 0; text && i < sizeof lacks / sizeof lacks[0]; i++)
                lacked |= !strncmp(text, lacks[i], strlen(lacks[i]));
            if (lacked) { empty++; continue; }
            out[at[k]] = used[un++] = 1000u + (uint32_t)k;
        }
        CHECK(empty == 9, "F370: %d named clubs lacked, 9 in the game of 2016", empty);
        const char *none = pass ? "PHI" : NULL;          /* pass 1: The Philippines has no club in this database */
        int filled = season_chain_fill_gaps(out, at, code, places, gap_next, (void *)none, used, &un, 3 * CHAIN_CLUBS);
        CHECK(filled == (pass ? 8 : 9), "F370: %d of 9 open places filled (pass %d)", filled, pass);
        for (int k = 0; k < places; k++) {
            uint32_t club = out[at[k]];
            if (pass && !strcmp(code[k], "PHI") && !club) continue;
            CHECK(club, "F370: place %d of %s empty (pass %d)", at[k], code[k], pass);
            CHECK(club >= 1000u || (int)(club / 100u) == gap_nation(code[k]), "F370: place %d of %s has a club of another"
                  " nation", at[k], code[k]);
            for (int i = 0; i < k; i++)
                CHECK(!club || out[at[i]] != club, "F370: club %u twice", (unsigned)club);
        }
    }
}

/* F384: @t gives each tie of a step of one match its own day; the step's day is the earliest. */
static void tie_days(void)
{
    static SeasonChain c;
    CHECK(season_chain_parse("K6 Y neu pen @t2.7,2.7,3.7,3.7,3.7,2.7 <f", &c), "@t parses");
    const ChainStep *s = &c.step[0][0];
    CHECK(s->tdays == 6 && s->days == 1 && s->day[0].day == 2 && s->day[0].month == 7, "@t: 6 days, one leg on 2.7");
    CHECK(s->tday[2].day == 3 && s->tday[5].day == 2, "@t: tie 2 on 3.7, tie 5 on 2.7");
    CHECK(season_chain_parse("K3 @t4.7,2.7,3.7 <f", &c) && c.step[0][0].day[0].day == 2, "@t: the earliest day first");
    CHECK(!season_chain_parse("K6 @t2.7,3.7 <f", &c), "@t: one day for each tie");
    CHECK(!season_chain_parse("G2x3 @t2.7,3.7 <f", &c), "@t: knockout steps only");
}

/* The sources of a step as text: a nation code per place, w<phase>.<tie> for one tie's winner, w<phase> for all. */
static void step_text(const ChainStep *s, char *out, size_t n)
{
    size_t at = 0;
    out[0] = 0;
    for (int i = 0; i < s->srcs && at < n; i++) {
        const ChainSrc *x = &s->src[i];
        for (int j = 0; x->kind == 'n' && j < x->count && at < n; j++) at += (size_t)snprintf(out + at, n - at, "%s%s", at ? " " : "", x->nation);
        if (x->kind == 'w' && x->tie >= 0) at += (size_t)snprintf(out + at, n - at, "%sw%d.%d", at ? " " : "", x->phase, x->tie);
        else if (x->kind == 'w') at += (size_t)snprintf(out + at, n - at, "%sw%d", at ? " " : "", x->phase);
    }
}

/* 0.8.3 (F420, F421): the fixed brackets of the AFC qualifying and of the Copa Sudamericana 2002 to 2008, the rule p and
 * the one tie's winner of a zone. */
static void brackets_083(void)
{
    /* Rule p: a nation with exactly two clubs never meets itself; a nation with four may. */
    int nation[8] = {0, 0, 0, 0, 1, 1, 2, 3}, group[8], out[8], same0 = 0;
    char zone[8] = {0};
    for (int i = 0; i < 8; i++) group[i] = -1;
    for (int t = 0; t < 300; t++) {
        CHECK(season_chain_pairs('p', 0, 2, 8, nation, zone, group, 1, rnd, NULL, out), "p: no pairing");
        for (int k = 0; k < 4; k++) {
            CHECK(!(nation[out[2 * k]] == 1 && nation[out[2 * k + 1]] == 1), "p: the two clubs of a nation meet");
            same0 += nation[out[2 * k]] == 0 && nation[out[2 * k + 1]] == 0;
        }
    }
    CHECK(same0 > 0, "p: two of the four clubs of a nation never meet");
    /* A tie's winner counts for the zone of that tie: 2022 play-off, 6 new clubs in each zone. */
    const SeasonChain *c = season_chain("asia_club_champ", 2021);
    CHECK(c && c->step[1][0].fresh_w == 6 && c->step[1][0].fresh_e == 6, "2022: the East winners are of the East");
    /* The real ties in the order of the sources, rule b (r7-afc-ties.tsv): the first named at home. */
    static const struct { const char *file; int y, ph; const char *ties; } want[] = {
        {"asia_club_champ", 2013, 0, "KUW IRQ OMA KUW JOR BHR IND VIE SIN HKG"},
        {"asia_club_champ", 2013, 2, "w1.0 w1.2 w1.3 w1.1 AUS w1.4 CHN w1.5"},
        {"asia_club_champ", 2015, 1, "CHN w0.0 THA MAS THA MYA VIE HKG"},
        {"asia_club_champ", 2015, 2, "KSA JOR UAE QAT UZB UAE IRN QAT KOR w1.3 AUS w1.0 JPN w1.2 CHN w1.1"},
        {"asia_club_champ", 2018, 2, "QAT w1.3 KSA w1.0 QAT w1.2 UAE w1.1 CHN w1.6 JPN w1.5 JPN w1.4 KOR w1.7"},
        {"asia_club_champ", 2023, 1, "KSA w0.1 IRN w0.0 QAT w0.2 QAT UZB KOR w0.4 JPN w0.3 CHN THA CHN THA"},
        {"asia_club_champ", 2026, 0, "UAE KSA UZB JOR KOR JPN AUS VIE"},
        {"asia_club_champ", 2027, 0, "UAE KSA UZB IRQ KOR JPN AUS SIN"},
        {"new_acl_two", 2026, 0, "IND KUW TKM IND"},
        {"new_acl_two", 2027, 0, "TKM TJK"},
        {"new_sudamericana", 2002, 2, "w1.1 w1.0 w1.6 w1.7 w1.5 w1.2 w1.4 w1.3"},
        {"new_sudamericana", 2003, 3, "w2.0 w2.7 w2.1 w2.6 w2.2 w2.5 w2.4 w2.3"},
        {"new_sudamericana", 2004, 4, "w3.0 w3.4 w2.0 w3.5 w2.1 w3.3 w3.2 w3.1"},
        {"new_sudamericana", 2005, 3, "w2.0 w2.4 w2.1 w2.5 w2.2 w2.6 w2.7 w2.3"},
        {"new_sudamericana", 2006, 3, "w2.4 w2.0 w2.2 w2.5 w2.6 w2.3 w2.1 w2.7"},
        {"new_sudamericana", 2007, 3, "w2.7 w2.0 w2.1 w2.6 w2.5 w2.2 w2.3 w2.4"},
    };
    for (size_t i = 0; i < sizeof want / sizeof want[0]; i++) {
        char text[400];
        c = season_chain(want[i].file, want[i].y);
        CHECK(c && c->step[want[i].ph][0].rule == 'b', "%s %d phase %d: rule b", want[i].file, want[i].y, want[i].ph);
        if (!c) continue;
        text[0] = 0;
        for (int k = 0; k < c->steps[want[i].ph]; k++) {
            char part[400];
            step_text(&c->step[want[i].ph][k], part, sizeof part);
            if (k) strncat(text, " ", sizeof text - strlen(text) - 1);
            strncat(text, part, sizeof text - strlen(text) - 1);
        }
        CHECK(!strcmp(text, want[i].ties), "%s %d phase %d: %s", want[i].file, want[i].y, want[i].ph, text);
    }
    /* Copa Sudamericana 2005 to 2007: the round of 16 in three steps, Argentina at home first (s with Brazil first), then
     * Brazil, then the others by chance; 2008 the others against Argentina and Brazil. The semi-finals of 2007 and 2008. */
    for (int y = 2005; y <= 2008; y++) {
        c = season_chain("new_sudamericana", y);
        CHECK(c && c->phases == 6, "Sudamericana %d: 6 phases", y);
        if (!c) continue;
        const ChainStep *r = c->step[2];
        if (y < 2008)
            CHECK(c->steps[2] == 3 && r[0].rule == 's' && r[1].rule == 's' && !r[2].rule && r[0].all == 2 && r[2].all == 4,
                  "Sudamericana %d: round of 16", y);
        else
            CHECK(c->steps[2] == 1 && r[0].rule == 'D' && r[0].all == 8 && c->step[3][0].mix, "Sudamericana 2008: round of 16");
        CHECK(c->step[4][0].rule == 'b' && c->step[4][0].own == (y == 2007 ? 1 : y == 2008 ? 2 : 0), "Sudamericana %d: semi-finals", y);
    }
    char form[CHAIN_FORM_MAX];
    season_chain_form(season_chain("new_sudamericana", 2008), form, sizeof form);
    CHECK(strstr(form, "b==w3.0w3.3w3.1w3.2") != NULL, "ownc in the form: %s", form);
}

int main(void)
{
    tie_days();
    rows();
    concacaf_rules();
    forms();
    league();
    pairs();
    afc();
    bracket();
    marks();
    liber();
    gaps();
    brackets_083();
    printf(fails ? "%d failures\n" : "ok\n", fails);
    return fails != 0;
}
