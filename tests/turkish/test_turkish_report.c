/* The pure parts of "Report a bad line" (turkish_report_text.c). */
#include "turkish_report_text.h"

#include <stdio.h>
#include <string.h>

static int failed;
#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); failed = 1; } } while (0)

static int shows(const char *line, const char *screen)
{
    char folded[1024];
    tr_report_fold(screen, folded, sizeof folded);
    return tr_report_shows(line, folded);
}

static int has_path(const char *text)
{
    static const char *const folders[] = {"/Users/ayse", "C:\\Users\\Ay\xc5\x9f""e\\AppData", "/srv/oyun"};
    return tr_report_has_path(text, folders, 3);
}

int main(void)
{
    /* A plain line, its capitals, and a line wrapped over two drawn texts. */
    CHECK(shows("Oyuna devam et", "Oyuna devam et"));
    CHECK(shows("Oyuna devam et", "OYUNA DEVAM ET"));
    CHECK(shows("Oyuna devam et", "Oyuna\ndevam et"));
    CHECK(!shows("Oyuna devam et", "Devam et"));
    /* Fields, tags, markers and formats stand for a name. */
    CHECK(shows("[1] kul\xfc""b\xfc [2] ile anla\xa4t\x90.", "Fener kul\xfc""b\xfc Ali ile anla\xa4t\x90."));
    CHECK(shows("<p1>{dat} g\xfczel pas.", "Ali'ye g\xfczel pas."));
    CHECK(shows("%s takımı %d puanla lider", "Bursa takımı 12 puanla lider"));
    /* The parts must be close and in order. */
    CHECK(!shows("maç [1] bitti", "bitti ama maç"));
    CHECK(!shows("bu maç [1] bitti",
                 "bu maç 0123456789012345678901234567890123456789012345678901234567890123456789 bitti"));
    /* The first place of a part can be the wrong one. */
    CHECK(shows("top [1] kaleci", "top top top kaleci"));
    /* A fixed end is a whole word. */
    CHECK(!shows("Kupa", "Kupas\x90"));
    CHECK(!shows("Kupa", "Avkupa"));
    CHECK(shows("Kupa", "Kupa."));
    CHECK(shows("[1] Kupa", "Fener Kupa"));
    /* Too little fixed text to say anything. */
    CHECK(!shows("[1] - [2]", "Ali - Veli"));
    CHECK(!shows("<p1>{dat}.", "Ali'ye."));

    CHECK(has_path("/Users/ayse/Library/Application Support/cm0102"));
    CHECK(has_path("C:\\Oyunlar\\CM"));
    CHECK(has_path("...\\Documents\\saves"));
    CHECK(has_path("rs\\Ay\xfe""e\\Docum"));
    CHECK(has_path("/srv/oyun/saves"));
    CHECK(!has_path("14.07.2001"));
    CHECK(!has_path("W/D/L"));
    CHECK(!has_path("Skor: 2-1..."));
    CHECK(!has_path("http://example.com"));

    static const uint8_t rgb[2 * 8] = {255, 0, 0, 0, 255, 0, 9, 9, 0, 0, 255, 1, 2, 3, 9, 9};
    FILE *f = tmpfile();
    CHECK(f && !tr_report_png(f, rgb, 2, 2, 8));
    if (f) {
        unsigned char b[256];
        rewind(f);
        size_t n = fread(b, 1, sizeof b, f);
        /* signature, IHDR (25), IDAT (12 + 2 + 5 + 14 + 4), IEND (12) */
        CHECK(n == 8 + 25 + 37 + 12);
        CHECK(!memcmp(b, "\x89PNG", 4) && !memcmp(b + n - 8, "IEND\xae\x42\x60\x82", 8));
        /* The stored rows, their Adler-32 and the CRC of IDAT, as zlib.crc32 and zlib.adler32 give them. */
        static const unsigned char rows[] = {0, 255, 0, 0, 0, 255, 0, 0, 0, 0, 255, 1, 2, 3};
        CHECK(!memcmp(b + 48, rows, sizeof rows));
        fclose(f);
    }
    if (!failed) printf("PASS\n");
    return failed;
}
