/* The suffix table of the Turkish slice 1. Names and forms are written in UTF-8 and compared in game bytes. */
#include "turkish_name.h"
#include "turkish_text.h"
#include "turkish_screen.h"

#include <stdio.h>
#include <string.h>

static int failures;

static void check(const char *what, const char *got, const char *want_utf8)
{
    char want[256];
    tr_from_utf8(want, sizeof want, want_utf8);
    if (strcmp(got, want)) { printf("FAIL %s: want %s got ", what, want_utf8); for (const char *g = got; *g; g++) printf((unsigned char)*g < 128 ? "%c" : "<%02x>", (unsigned char)*g); printf("\n"); failures++; }
}

/* name, genitive, accusative, dative, locative, ablative, instrumental: the suffix after the apostrophe, or NULL. */
static const char *const ROWS[][7] = {
    /* Turkish names */
    {"Galatasaray", "ın", "ı", "a", "da", "dan", "la"},
    {"Beşiktaş", "ın", "ı", "a", "ta", "tan", "la"},
    {"Fenerbahçe", "nin", "yi", "ye", "de", "den", "yle"},
    {"Trabzonspor", "un", "u", "a", "da", "dan", "la"},
    {"Göztepe", "nin", "yi", "ye", "de", "den", "yle"},
    {"Hakan Şükür", "ün", "ü", "e", "de", "den", "le"},
    {"Yılmaz", "ın", "ı", "a", "da", "dan", "la"},
    {"İbrahim", "in", "i", "e", "de", "den", "le"},
    {"Ümit", "in", "i", "e", "te", "ten", "le"},
    {"Tarık", "ın", "ı", "a", "ta", "tan", "la"},          /* a name keeps its k: no soft g */
    {"Kemal", "in", "i", "e", "de", "den", "le"},          /* front l */
    {"Arda", "nın", "yı", "ya", "da", "dan", "yla"},
    {"BEŞİKTAŞ", "ın", "ı", "a", "ta", "tan", "la"},
    /* foreign names */
    {"Arsenal", "in", "i", "e", "de", "den", "le"},
    {"Liverpool", "un", "u", "a", "da", "dan", "la"},
    {"Bolton", "ın", "ı", "a", "da", "dan", "la"},
    {"Manchester United", "ın", "ı", "a", "da", "dan", "la"},
    {"Manchester City", "nin", "yi", "ye", "de", "den", "yle"},
    {"Real Madrid", "in", "i", "e", "de", "den", "le"},
    {"Paris Saint-Germain", "in", "i", "e", "de", "den", "le"},
    {"Nice", "in", "i", "e", "te", "ten", "le"},           /* silent final letters */
    {"Rennes", "in", "i", "e", "de", "den", "le"},
    {"Lens", "in", "i", "e", "te", "ten", "le"},
    {"Girondins de Bordeaux", "nun", "yu", "ya", "da", "dan", "yla"},
    {"Chelsea", "nin", "yi", "ye", "de", "den", "yle"},
    {"Newcastle", "ın", "ı", "a", "da", "dan", "la"},
    {"Juventus", "un", "u", "a", "ta", "tan", "la"},
    {"Monaco", "nun", "yu", "ya", "da", "dan", "yla"},
    {"Bayern München", "in", "i", "e", "de", "den", "le"},
    {"Atlético", "nun", "yu", "ya", "da", "dan", "yla"},
    {"PSV", "nin", "yi", "ye", "de", "den", "yle"},        /* read letter by letter */
    /* numbers, by their spoken form */
    {"3", "ün", "ü", "e", "te", "ten", "le"},
    {"5", "in", "i", "e", "te", "ten", "le"},
    {"6", "nın", "yı", "ya", "da", "dan", "yla"},
    {"9", "un", "u", "a", "da", "dan", "la"},
    {"10", "un", "u", "a", "da", "dan", "la"},
    {"20", "nin", "yi", "ye", "de", "den", "yle"},
    {"40", "ın", "ı", "a", "ta", "tan", "la"},
    {"100", "ün", "ü", "e", "de", "den", "le"},
    {"1000", "in", "i", "e", "de", "den", "le"},
    {"2026", "nın", "yı", "ya", "da", "dan", "yla"},
    {"5.", "nin", "yi", "ye", "de", "den", "yle"},          /* the ordinal, beşinci */
    {"Schalke 04", "ün", "ü", "e", "te", "ten", "le"},
    /* figures with separators: the whole figure is said */
    {"1,000", "in", "i", "e", "de", "den", "le"},
    {"1.000", "in", "i", "e", "de", "den", "le"},
    {"2,000,000", "un", "u", "a", "da", "dan", "la"},
    {"£14,500,000", "in", "i", "e", "de", "den", "le"},
    {"Lyn", "in", "i", "e", "de", "den", "le"},            /* y is the only vowel */
    {"Lille", "in", "i", "e", "de", "den", "le"},
    {"Le Havre", "ın", "ı", "a", "da", "dan", "la"},
    /* the game's text pass hands over the word with the letter and the space before it */
    {"r United", "ın", "ı", "a", "da", "dan", "la"},
    {"\"Arsenal", "in", "i", "e", "de", "den", "le"},
};

static void upper(const char *in, const char *want)
{
    char s[128];
    tr_from_utf8(s, sizeof s, in);
    tr_upper(s);
    check(in, s, want);
}

/* The markers that no grammar step took: the text before, the text after. */
static const char *const LEFT[][2] = {
    {"Thierry Henry{dat} gelen teklif reddedilsin mi?", "Thierry Henry'ye gelen teklif reddedilsin mi?"},
    {"Barcelona{gen} Henry{dat} teklifi", "Barcelona'nın Henry'ye teklifi"},
    {"Arsenal{acc} Arsenal{loc} Arsenal{abl} Arsenal{ins}", "Arsenal'i Arsenal'de Arsenal'den Arsenal'le"},
    {"Lens{loc}\nBeşiktaş{abl}.", "Lens'te\nBeşiktaş'tan."},
    {"(Liverpool){gen} (Ümit{dat})", "(Liverpool)'un (Ümit'e)"},
    {"£14,500,000{abl} fazla", "£14,500,000'den fazla"},
    /* an empty field leaves a marker with no word */
    {"{dat} gelen teklif", " gelen teklif"},
    {"Top {abl} geliyor", "Top  geliyor"},
    {"({gen})\n{ins}", "()\n"},
    {"- {dat} \"{gen}\"", "-  \"\""},
    /* a quote, a tab, a bracket or a slash before the name is not part of it */
    {"\"Arsenal{dat}\" [Chelsea{dat}]", "\"Arsenal'e\" [Chelsea'ye]"},
    {"Ad\tArsenal{dat} Lyon/Arsenal{loc}", "Ad\tArsenal'e Lyon/Arsenal'de"},
    /* other braces stay */
    {"Arsenal{s} {date} {dat", "Arsenal{s} {date} {dat"},
    {"Arsenal{dat}{dat}", "Arsenal'e'ye"},
    {"", ""},
};

/* A person is found by all of name and birth date; a place name changes only as a whole word. */
static void names(void)
{
    /* A person is found by all of name and birth date (the tables of every database: test_turkish_people.c). */
    static const uint32_t index[] = {0, 24};
    static const unsigned char records[] =
        "\x03\x00\xbc\x07" "Ali\0Kaya\0\0Ali\0Kaya\0\0"
        "\x28\x00\xbe\x07" "Yavuz\0Ibrahim\0\0Yavuz\0\x8f" "brahim\0\0";
    static const struct TurkishPeople table = {"test", index, records, 2};
    struct TurkishPerson who;
    check("person", tr_person(&table, "Yavuz", "Ibrahim", "", 40, 1982, &who) ? who.new_second : "", "\xc4\xb0" "brahim");
    if (tr_person(&table, "Yavuz", "Ibrahim", "", 41, 1982, &who) || tr_person(&table, "Yavuz", "Ibrahim", "Yavuz", 40, 1982, &who)) {
        printf("FAIL person: another birth date or common name matched\n");
        failures++;
    }

    static const struct TurkishPlace places[] = {
        {"Cebeci In\xf6n\xfc", "Cebeci \x8fn\xf6n\xfc"}, {"Besiktas", "Be\xa4ikta\xa4"},
        {"In\xf6n\xfc", "\x8fn\xf6n\xfc"},
    };
    char text[128];
    tr_from_utf8(text, sizeof text, "Besiktas'a, Cebeci Inönü, Besiktasli XBesiktas Inönü.");
    if (tr_places(text, places, 3) != 3) { printf("FAIL places: count\n"); failures++; }
    check("places", text, "Beşiktaş'a, Cebeci İnönü, Besiktasli XBesiktas İnönü.");

    static const struct TurkishPlace nations[] = {
        {"Czech Republic", "\xc7" "ek Cumhuriyeti"}, {"Friendly", "Haz\x90rl\x90k Ma\xe7\x90"}, {"Turkey", "T\xfcrkiye"},
    };
    tr_from_utf8(text, sizeof text, "Turkey v Czech Republic, Friendly, Turkeys, XTurkey.");
    if (tr_names(text, sizeof text, nations, 3) != 3) { printf("FAIL names: count\n"); failures++; }
    check("names", text, "Türkiye v Çek Cumhuriyeti, Hazırlık Maçı, Turkeys, XTurkey.");
    tr_from_utf8(text, sizeof text, "Turkey");
    if (tr_names(text, 7, nations, 3) != 0) { printf("FAIL names: room\n"); failures++; }
    check("names room", text, "Turkey");

    if (tr_plain(0xa4) != 's' || tr_plain(0x90) != 'i' || tr_plain(0xc7) != 'C' || tr_plain('x') != 'x' ||
        tr_plain(0xe9) != 0xe9) {
        printf("FAIL plain letters\n");
        failures++;
    }

    static const struct TurkishPlace sounds[] = {{"Kartali", "Kartal\x90"}};
    tr_sound_words(sounds, 1);
    tr_suffix("Konya Kartali", TR_DAT, text, sizeof text);
    check("sound word", text, "Konya Kartali'ya");
    tr_sound_words(NULL, 0);
    /* 0.8.16: a name of several words has its own sound ("Olimpiyat Oyunlar\x90", the last word ends in the
     * possessive, so a case suffix takes the buffer n); "^" at the end of the shown word marks it. */
    static const struct TurkishPlace comps[] = {{"Olympic Games", "Olimpiyat Oyunlar\x90^"},
                                               {"Football at the Summer Olympics", "Olimpiyat Oyunlar\x90 Futbol Turnuvas\x90^"},
                                               {"Spain", "\x8fspanya"}};
    tr_sound_words(comps, 3);
    tr_suffix("Olympic Games", TR_ACC, text, sizeof text);
    check("sound possessive acc", text, "Olympic Games'n\xc4\xb1");
    tr_suffix("Olympic Games", TR_DAT, text, sizeof text);
    check("sound possessive dat", text, "Olympic Games'na");
    tr_suffix("Olympic Games", TR_LOC, text, sizeof text);
    check("sound possessive loc", text, "Olympic Games'nda");
    tr_suffix("Olympic Games", TR_GEN, text, sizeof text);
    check("sound possessive gen", text, "Olympic Games'n\xc4\xb1n");
    tr_suffix("Football at the Summer Olympics", TR_ACC, text, sizeof text);
    check("sound long name", text, "Football at the Summer Olympics'n\xc4\xb1");
    tr_suffix("Spain", TR_ACC, text, sizeof text);
    check("sound nation", text, "Spain'y\xc4\xb1");
    tr_sound_words(NULL, 0);

    static const char *const words[] = {"Ali"};
    tr_upper_words(words, 1);
    upper("Ali Kaya", "ALİ KAYA");
    upper("Alison", "ALISON");
    upper("Liverpool", "LIVERPOOL");
    tr_upper_words(NULL, 0);
    upper("Ali Kaya", "ALI KAYA");
}

/* The Turkish screen texts: exact texts, formats, an ambiguous name, a Turkish text that stops before the last mark. */
static int era_now;
static int era_season(void) { return era_now; }
/* Addresses 100 to 199 are the record of competition "eng_prm", 200 to 299 that of "rus_prm". */
static int eng_loaded, rus_loaded;
static int era_loaded(const char *file) { return !strcmp(file, "eng_prm") ? eng_loaded : !strcmp(file, "rus_prm") && rus_loaded; }
static const char *era_file(unsigned addr) { return addr >= 100 && addr < 200 ? "eng_prm" : addr >= 200 && addr < 300 ? "rus_prm" : NULL; }

static void screen(void)
{
    static const struct TurkishScreen exact[] = {
        {"American Samoan", "Amerikan Samoal\x90", 4}, {"Central African Republic", "Orta Afrika Cumhuriyeti", 20}, {"Display mode", "G\x94r\x81nt\x81 modu", 0}, {"Fiji", "Fiji", 12}, {"Jordan", "\xdcrd\xfcn", 9}, {"Jul", "Tem", 0}, {"Nigerian", "Nijeryal\xfd", 4}, {"Oman", "Umman", 13},
        {"Turkey", "T\x81rkiye", 0}};
    static const struct TurkishScreen formats[] = {
        {"Edited save: changed by Bosman Editor %s, %u time%s\n", "D\xfczenlenmi\xfe %s %u kez\n", 0},
        {"Season %d/%02d \xb7 %s", "Sezon %d/%02d \xb7 %s", 0}, {"  %d online", "  %d \xe7" "evrimi\xe7" "i", 0},
        {", %d away", ", %d uzakta", 0}, {", password", ", \xfe" "ifreli", 0},
        {"%s may not go up from %s", "%s takimi %s liginden \xfcst lige \xe7\xfdkamaz", 0}};
    static const struct TurkishEra eras[] = {   /* sorted by the English, then the first season */
        {"Premier League", 2007, 2017, "Premier Lig", "eng_prm"}, {"Premier League", 2007, 2017, "Rusya Premier Ligi", "rus_prm"},
        {"Super League", 2001, 2004, "A"}, {"Super League", 2005, 2009, "Turkcell"}, {"Super League", 2010, 2027, "Trendyol"}};
    const struct TurkishScreenTable t = {exact, 10, formats, 6, eras, 5};
    char out[200];
    struct { const char *in; int person; const char *want; } rows[] = {
        {"Display mode", 0, "G\x94r\x81nt\x81 modu"}, {"  Display mode  ", 0, "  G\x94r\x81nt\x81 modu  "}, {"   ", 0, 0}, {"  Display mode x", 0, 0}, {"Turkey", 0, "T\x81rkiye"},
        {"Jordan", 0, "\xdcrd\xfcn"}, {"Jordan", 1, 0}, {"Season 7/02 \xb7 Fulham", 0, "Sezon 7/02 \xb7 Fulham"},
        {"Season x/02 \xb7 Fulham", 0, 0}, {"Edited save: changed by Bosman Editor 1.2, 3 times\n", 0,
         "D\xfczenlenmi\xfe 1.2 3 kez\n"},
        {"Edited save: changed by Bosman Editor 1.2, 1 time\n", 0, "D\xfczenlenmi\xfe 1.2 1 kez\n"},
        {"Arsenal may not go up from Turkey", 0, "Arsenal takimi T\x81rkiye liginden \xfcst lige \xe7\xfdkamaz"},
        {"Arsenal may not go up from Jordan", 0, "Arsenal takimi Jordan liginden \xfcst lige \xe7\xfdkamaz"}, {"Game  2005/06 3 Jul  2 online, 40 ms, 1 away, password (2)", 0,
         "Game  2005/06 3 Tem  2 \xe7" "evrimi\xe7" "i, 40 ms, 1 uzakta, \xfe" "ifreli (2)"},
        {"Game  2 online", 0, "Game  2 \xe7" "evrimi\xe7" "i"}, {"Game  2 online, bad", 0, 0}, {"", 0, 0}};
    for (size_t i = 0; i < sizeof rows / sizeof *rows; i++) {
        int got = tr_screen_text(&t, rows[i].in, out, sizeof out, rows[i].person);
        if (got != (rows[i].want != 0) || (got && strcmp(out, rows[i].want))) {
            printf("FAIL screen text %zu (%s)\n", i, rows[i].in);
            failures++;
        }
    }
    if (tr_screen_text(&t, "Turkey", out, 3, 0)) { printf("FAIL screen text too long\n"); failures++; }
    /* A nationality adjective inside a text that the game made: a whole word only, never a name of a person (Oman, bit 1). */
    static const struct { const char *in, *want; } demonyms[] = {
        {"Born 1. Nigerian (19 caps)", "Born 1. Nijeryal\xfd (19 caps)"}, {"Nigerian", "Nijeryal\xfd"}, {"Nigerians", NULL},
        {"Omani Oman Nigerian-born", NULL}, {"Oman", NULL}, {"Born 1 (Age: 24). Oman (3 caps)", "Born 1 (Age: 24). Ummanl\x90 (3 caps)"},
        {"Born (Age: 24). Fiji.", "Born (Age: 24). Fijili."}, {"Born (A: 2). Jordan", "Born (A: 2). \xdcrd\xfcnl\xfc"}, {"From Fiji", NULL}, {"Born (Age: 24). American Samoan (3 caps)", "Born (Age: 24). Amerikan Samoal\x90 (3 caps)"},
        {"Born (Age: 24). Central African Republic.", "Born (Age: 24). Orta Afrikal\x90."}, {"Central African Republic", NULL}, {"No adjective", NULL}};
    for (size_t i = 0; i < sizeof demonyms / sizeof *demonyms; i++) {
        char text[100];
        snprintf(text, sizeof text, "%s", demonyms[i].in);
        int got = tr_demonyms(&t, text, sizeof text);
        if (got != (demonyms[i].want != NULL) || (got && strcmp(text, demonyms[i].want))) {
            printf("FAIL demonym %zu (%s -> %s)\n", i, demonyms[i].in, text);
            failures++;
        }
    }
    /* The eras: the Turkish of "Super League" by season, none without a source or outside its seasons. */
    static const struct { int season; const char *want; } era_rows[] = {
        {2000, 0}, {2001, "A"}, {2004, "A"}, {2005, "Turkcell"}, {2009, "Turkcell"}, {2010, "Trendyol"}, {2027, "Trendyol"},
        {2028, 0}, {-1, 0}};
    tr_screen_season_source(NULL);
    if (tr_screen_text(&t, "Super League", out, sizeof out, 0)) { printf("FAIL era without a source\n"); failures++; }
    tr_screen_season_source(era_season);
    for (size_t i = 0; i < sizeof era_rows / sizeof *era_rows; i++) {
        era_now = era_rows[i].season;
        int got = tr_screen_text(&t, "Super League", out, sizeof out, 0);
        if (got != (era_rows[i].want != 0) || (got && strcmp(out, era_rows[i].want))) {
            printf("FAIL era in season %d\n", era_now);
            failures++;
        }
    }
    /* A text with a Turkish per competition: the file of the record that holds the drawn text picks the row. */
    tr_screen_file_source(era_file);
    static const struct { unsigned addr; int season; const char *want; } file_rows[] = {
        {100, 2010, "Premier Lig"}, {200, 2010, "Rusya Premier Ligi"}, {0, 2010, 0}, {300, 2010, 0},
        {100, 2006, 0}, {200, 2018, 0}};
    for (size_t i = 0; i < sizeof file_rows / sizeof *file_rows; i++) {
        era_now = file_rows[i].season;
        tr_screen_context(file_rows[i].addr);
        int got = tr_screen_text(&t, "Premier League", out, sizeof out, 0);
        if (got != (file_rows[i].want != 0) || (got && strcmp(out, file_rows[i].want))) {
            printf("FAIL era of file %u in season %d\n", file_rows[i].addr, era_now);
            failures++;
        }
    }
    /* A name that two nations share has a row per file and a neutral row: a competition whose file is not known gets the
     * neutral text, even when exactly one of the files is held, never the text of another nation. */
    {
        static const struct TurkishEra shared[] = {
            {"Premier Division", 2001, 2027, "Irish", "eng_prm"}, {"Premier Division", 2001, 2002, "Northern", "rus_prm"},
            {"Premier Division", 2001, 2027, "Neutral", 0}};
        const struct TurkishScreenTable t2 = {0, 0, 0, 0, shared, 3};
        static const struct { unsigned addr; int season; int eng, rus; const char *want; } rows2[] = {
            {100, 2001, 0, 0, "Irish"}, {200, 2001, 0, 0, "Northern"}, {200, 2003, 0, 0, "Neutral"}, {0, 2001, 0, 0, "Neutral"},
            {300, 2010, 0, 0, "Neutral"}, {500, 2001, 1, 0, "Neutral"}, {500, 2001, 0, 1, "Neutral"}, {0, 2030, 0, 0, 0}};
        tr_screen_loaded_source(era_loaded);
        for (size_t i = 0; i < sizeof rows2 / sizeof *rows2; i++) {
            era_now = rows2[i].season;
            eng_loaded = rows2[i].eng, rus_loaded = rows2[i].rus;
            tr_screen_context(rows2[i].addr);
            int got = tr_screen_text(&t2, "Premier Division", out, sizeof out, 0);
            if (got != (rows2[i].want != 0) || (got && strcmp(out, rows2[i].want))) {
                printf("FAIL shared name row %zu (file of address %u, season %d)\n", i, rows2[i].addr, era_now);
                failures++;
            }
        }
        eng_loaded = rus_loaded = 0;
    }
    /* A copy of the name in no record (a menu entry): the only file of the text that the game holds. */
    tr_screen_context(500);
    static const struct { int eng_loaded, rus_loaded; const char *want; } held_rows[] = {
        {1, 0, "Premier Lig"}, {0, 1, "Rusya Premier Ligi"}, {1, 1, 0}, {0, 0, 0}};
    tr_screen_loaded_source(era_loaded);
    era_now = 2010;
    for (size_t i = 0; i < sizeof held_rows / sizeof *held_rows; i++) {
        eng_loaded = held_rows[i].eng_loaded, rus_loaded = held_rows[i].rus_loaded;
        int got = tr_screen_text(&t, "     Premier League", out, sizeof out, 0);
        if (got != (held_rows[i].want != 0) || (got && strcmp(out + 5, held_rows[i].want))) {
            printf("FAIL era of a copy %zu\n", i);
            failures++;
        }
    }
    tr_screen_loaded_source(NULL);
    tr_screen_context(0);
    tr_screen_file_source(NULL);
    tr_screen_season_source(NULL);
}

/* 0.8.16: texts that the game keeps in saves stay English, and a save of 0.8.14 gets them back. */
static void keep_english(void)
{
    if (!tr_keep_english("Friendly Cup") || tr_keep_english("Friendly Cups") || tr_keep_english("Fixtures"))
        { printf("FAIL keep list\n"); failures++; }
    if (!tr_keep_english("Shooting<%s - COMMENT - max 11 characters>") || !tr_keep_english("Gk<%s - COMMENT - max 11 characters>")
        || !tr_keep_english("Unused<%s - COMMENT - unused training schedule, max 11 characters>"))
        { printf("FAIL keep list: the default schedule names\n"); failures++; }
    /* A save of 0.8.14 holds the texts of every club: 40 copies. A game with a few holds the texts of the player. */
    char turkish[64];
    static uint8_t mem[40 * 64 + 64];
    tr_from_utf8(turkish, sizeof turkish, "Hazırlık Kupası");
    for (int i = 0; i < 40; i++) memcpy(mem + 20 + i * 64, turkish, strlen(turkish) + 1);   /* whole texts */
    if (tr_repair_english(mem, sizeof mem) != 40 || strcmp((char *)mem + 20, "Friendly Cup")
        || mem[20 + 12] != 0 || mem[20 + 14] != 0)
        { printf("FAIL repair friendly cup\n"); failures++; }
    uint8_t few[256] = {0};                                              /* three copies: the player named them */
    tr_from_utf8(turkish, sizeof turkish, "Genel Bakış");
    for (int i = 0; i < 3; i++) memcpy(few + 8 + i * 32, turkish, strlen(turkish) + 1);
    if (tr_repair_english(few, sizeof few) != 0 || strcmp((char *)few + 8, turkish))
        { printf("FAIL repair leaves a few texts of the player\n"); failures++; }
    static uint8_t more[40 * 32 + 64];
    for (int i = 0; i < 40; i++) memcpy(more + 8 + i * 32, turkish, strlen(turkish) + 1);
    memcpy(more + 8 + 32 * 3 - 1, "x", 1);                              /* a letter before: stays */
    if (tr_repair_english(more, sizeof more) != 39 || strcmp((char *)more + 8, "Overview"))
        { printf("FAIL repair overview\n"); failures++; }
    {   /* A game begun in English and played in Turkish holds a few: the friendly cup is repaired at once (item 3). */
        uint8_t two[128] = {0};
        char cup[64], league[64];
        tr_from_utf8(cup, sizeof cup, "Hazırlık Kupası");
        tr_from_utf8(league, sizeof league, "Hazırlık Ligi");
        memcpy(two + 8, cup, strlen(cup) + 1);
        memcpy(two + 64, league, strlen(league) + 1);
        if (tr_repair_english(two, sizeof two) != 2 || strcmp((char *)two + 8, "Friendly Cup") || strcmp((char *)two + 64, "Friendly League"))
            { printf("FAIL repair of a few friendly texts\n"); failures++; }
        /* The default schedules of a 0.8.14 save: 33 texts of repair 2 in all (Overview, No Training, Short List), limit 4. */
        static uint8_t def[33 * 32 + 32];
        const char *const names[3] = {"Genel Bakış", "İdman Yok", "Kısa Liste"};
        char t[3][32];
        for (int k = 0; k < 3; k++) tr_from_utf8(t[k], sizeof t[k], names[k]);
        for (int i = 0; i < 33; i++) memcpy(def + 8 + i * 32, t[i % 3], strlen(t[i % 3]) + 1);
        if (tr_repair_english(def, sizeof def) != 33) { printf("FAIL repair of 33 default texts\n"); failures++; }
        static uint8_t four[4 * 32 + 32], three[3 * 32 + 32];
        for (int i = 0; i < 4; i++) memcpy(four + 8 + i * 32, t[0], strlen(t[0]) + 1);
        for (int i = 0; i < 3; i++) memcpy(three + 8 + i * 32, t[0], strlen(t[0]) + 1);
        if (tr_repair_english(four, sizeof four) != 4 || tr_repair_english(three, sizeof three) != 0)
            { printf("FAIL repair limit 4 and 3\n"); failures++; }
    }
    tr_from_utf8(turkish, sizeof turkish, "Oyuncu Arama");                /* English one byte longer, stale bytes after */
    static uint8_t m4[40 * 32 + 64];
    for (int i = 0; i < 40; i++) { memcpy(m4 + 8 + i * 32, turkish, strlen(turkish) + 1); m4[8 + i * 32 + 13] = 0xa3; }
    if (tr_repair_english(m4, sizeof m4) != 40 || strcmp((char *)m4 + 8, "Player Search") || m4[8 + 13] != 0)
        { printf("FAIL repair longer English\n"); failures++; }
    tr_from_utf8(turkish, sizeof turkish, "Genel");                       /* a name too: the repair leaves it */
    static uint8_t m3[40 * 16 + 32];
    for (int i = 0; i < 40; i++) memcpy(m3 + 4 + i * 16, turkish, 6);
    if (tr_repair_english(m3, sizeof m3) != 0) { printf("FAIL repair leaves names\n"); failures++; }
}

int main(void)
{
    for (size_t i = 0; i < sizeof LEFT / sizeof LEFT[0]; i++) {
        char s[256];
        tr_from_utf8(s, sizeof s, LEFT[i][0]);
        tr_fill_markers(s);
        check(LEFT[i][0], s, LEFT[i][1]);
    }
    char longname[200];
    memset(longname, 'x', 150);
    strcpy(longname + 150, "Arsenal{dat}");
    tr_fill_markers(longname);
    check("long word", longname + 150, "Arsenal'a");     /* one word of 157 letters: its end gives the harmony */

    for (size_t i = 0; i < sizeof ROWS / sizeof ROWS[0]; i++)
        for (int c = TR_GEN; c <= TR_INS; c++) {
            char name[128], got[160], want[160];
            tr_from_utf8(name, sizeof name, ROWS[i][0]);
            tr_suffix(name, (enum TrCase)c, got, sizeof got);
            snprintf(want, sizeof want, "%s'%s", ROWS[i][0], ROWS[i][c]);
            check(want, got, want);
        }

    char out[64];
    tr_suffix("", TR_DAT, out, sizeof out);
    check("empty name", out, "");
    tr_suffix("Arsenal", TR_DAT, out, 6);
    check("short room", out, "Arsen");
    tr_suffix("Arsenal", TR_NONE, out, sizeof out);
    check("no case", out, "Arsenal");
    if (tr_case("dat") != TR_DAT || tr_case("ins") != TR_INS || tr_case("s") != TR_NONE || tr_case("") != TR_NONE ||
        tr_case("date") != TR_NONE) { puts("FAIL tr_case"); failures++; }

    /* Turkish casing for Turkish words and names only. */
    upper("Liverpool'un", "LIVERPOOL'UN");
    upper("Arsenal'in", "ARSENAL'İN");
    upper("İbrahim'in", "İBRAHİM'İN");
    upper("Şükür", "ŞÜKÜR");
    upper("Yılmaz'ın", "YILMAZ'IN");
    upper("Liverpool", "LIVERPOOL");

    static const unsigned short want[6] = {0x11e, 0x11f, 0x130, 0x131, 0x15e, 0x15f};
    char six[16];
    tr_from_utf8(six, sizeof six, "ĞğİıŞş");
    if (strcmp(six, "\x81\x8d\x8f\x90\x9d\xa4")) { puts("FAIL slot bytes"); failures++; }
    for (int i = 0; i < 6; i++)
        if (tr_unicode((unsigned char)six[i]) != want[i]) { printf("FAIL code point %d\n", i); failures++; }
    if (tr_unicode('i') || tr_unicode(0xe7) || tr_unicode(0x9a)) { puts("FAIL other byte mapped"); failures++; }
    tr_from_utf8(six, sizeof six, "çÖü€Ж");
    if (strcmp(six, "\xe7\xd6\xfc\x80?")) { puts("FAIL 1252 bytes"); failures++; }

    /* The key of an English text: as the lookup 0x66fbb0, without braces and spaces. The hash is the one of
     * tools/turkish/export_batch.py (FNV-1a of "" and "a"). */
    char key[64];
    tr_lookup_key("{}Say \\\"Ok\\\" to %s ?\\n", key, sizeof key);
    if (strcmp(key, "Say\"Ok\"to%s?\n")) { puts("FAIL lookup key"); failures++; }
    if (tr_hash("") != 0xcbf29ce484222325u || tr_hash("a") != 0xaf63dc4c8601ec8cu) { puts("FAIL hash"); failures++; }

    char format[64], placed[64];
    int real[TR_FIELDS], numbers[TR_FIELDS];
    int fields = tr_field_format("<%s - COMMENT - x><%s - Club> bid <%d - fee> (50%% of %.2f) 100% .", format,
                                 sizeof format, real);
    if (fields != 3 || strcmp(format, "%s~%s~%d~%.2f~") || real[0] != 1 || real[2] != 3) {
        printf("FAIL field format %s %d\n", format, fields);
        failures++;
    }
    if (tr_field_format("No field<%s - COMMENT - single line>", format, sizeof format, real) || strcmp(format, "%s~")) {
        puts("FAIL comment only");
        failures++;
    }
    int two[2] = {1, 2};
    if (!tr_place_fields("[2] x [1] [case]", two, 2, placed, sizeof placed, numbers) || strcmp(placed, "\010 x \010 [case]")
        || numbers[0] != 2 || numbers[1] != 1 || numbers[2] != -1) { puts("FAIL place fields"); failures++; }
    if (tr_place_fields("[3]", two, 2, placed, sizeof placed, numbers)) { puts("FAIL no such field"); failures++; }

    char word[64];
    strcpy(word, "iki");
    tr_capital_first(word);
    check("capital i", word, "İki");
    strcpy(word, "Liverpool");
    tr_capital_first(word);
    check("capital name", word, "Liverpool");
    if (!tr_wants_capital("upper", "") || !tr_wants_capital("", "upper") || tr_wants_capital("the", "s")) {
        puts("FAIL wants capital");
        failures++;
    }
    strcpy(word, "{upper}{}iyi gun");
    tr_fill_markers(word);
    if (word[2] != (char)0x8f) { printf("FAIL upper before %s\n", word); failures++; }
    tr_from_utf8(word, sizeof word, "ligde ikinci{upper}.");
    tr_fill_markers(word);
    check("upper after", word, "ligde İkinci.");
    strcpy(word, "Sat\n14.7.01 AM");
    tr_long_date(word, sizeof word, 2001, 4);
    check("short date", word, "Sat\n14.07.2001 AM");
    strcpy(word, "3.1.75");
    tr_long_date(word, sizeof word, 1975, 4);
    check("birth date", word, "03.01.1975");
    strcpy(word, "3.1.75");
    tr_long_date(word, sizeof word, 1975, 2);
    check("printed date", word, "03.01.75");
    strcpy(word, "v 3.9.68");
    tr_long_date(word, sizeof word, 2001, 4);
    check("not a date", word, "v 3.9.68");
    if (!tr_turkish_keys('e', 'r', 0x131) || !tr_turkish_keys(0x11f, 0x131, 'n') || tr_turkish_keys('e', 'r', 'i')) {
        puts("FAIL keyboard");
        failures++;
    }

    /* Slice 5: the Turkish letters in file names, the sort and the letter table. */
    static const unsigned char plain_base[256] = {[0xc7] = 'C', [0xe7] = 'c', [0xe9] = 'e', [0xd6] = 'O', [0xf6] = 'o'};
    unsigned char base[256];
    for (int i = 0; i < 256; i++) base[i] = plain_base[i] ? plain_base[i] : (unsigned char)i;
    static const char *const sorted[] = {"Cz", "\xc7" "a", "Da", "Gz", "\x81" "a", "Ha", "Il\x90", "\x8f" "a", "Ira",
                                         "Ja", "Oz", "\xd6" "a", "Pa", "Sz", "\x9d" "a", "Ta", "ca", "\xe7" "a"};
    for (size_t i = 0; i + 1 < sizeof sorted / sizeof *sorted; i++)
        if (tr_compare(sorted[i], sorted[i + 1], 1, 0, base) != -1 ||
            tr_compare(sorted[i + 1], sorted[i], 1, 0, base) != 1) {
            printf("FAIL sort %zu\n", i);
            failures++;
        }
    if (tr_compare("R\xe9my", "Remy", 1, 0, base) || tr_compare("\x9d" "en", "\xa4" "EN", 0, 0, base) ||
        !tr_compare("\x9d" "a", "\xa4" "a", 1, 0, base) || tr_compare("Abc", "Abd", 1, 2, base)) {
        puts("FAIL sort equal");
        failures++;
    }

    char bytes[64], path[128];
    if (!tr_game_bytes("\xc4\x9e\xc4\x9f\xc4\xb0\xc4\xb1\xc5\x9e\xc5\x9f.sav", bytes, sizeof bytes) ||
        strcmp(bytes, "\x81\x8d\x8f\x90\x9d\xa4.sav")) {
        puts("FAIL game bytes");
        failures++;
    }
    /* No byte: the currency sign, whose slot is s with cedilla, and a Greek letter. */
    if (tr_game_bytes("\xc2\xa4", bytes, sizeof bytes) || tr_game_bytes("\xce\xb1", bytes, sizeof bytes)) {
        puts("FAIL no game byte");
        failures++;
    }
    tr_path_part("\x81\x8d\x8f\x90\x9d\xa4.sav", path, sizeof path);
    if (strcmp(path, "\xc4\x9e\xc4\x9f\xc4\xb0\xc4\xb1\xc5\x9e\xc5\x9f.sav")) { puts("FAIL path six letters"); failures++; }
    tr_path_part("\xc7\x90n", path, sizeof path);         /* valid UTF-8 (U+01D0) and also "C-cedilla dotless-i n" */
    if (strcmp(path, "\xc3\x87\xc4\xb1n")) { puts("FAIL path cedilla"); failures++; }
    tr_path_part("K\xc3\xb6ln", path, sizeof path);
    if (strcmp(path, "K\xc3\xb6ln")) { puts("FAIL path already utf8"); failures++; }
    tr_path_part("\xc5\x81ukasz", path, sizeof path);    /* a folder with a letter that the game does not have */
    if (strcmp(path, "\xc5\x81ukasz")) { puts("FAIL path foreign folder"); failures++; }
    tr_file_name(bytes, sizeof bytes, "\x9d" "en/: Spor ", 50);
    if (strcmp(bytes, "\x9d" "en Spor")) { puts("FAIL file name"); failures++; }
    tr_upper(strcpy(bytes, "Liverpool"));
    if (strcmp(bytes, "LIVERPOOL")) { puts("FAIL foreign capitals"); failures++; }

    /* The commentary lines by event, ">" block and kind. */
    static const struct TurkishEvent events[] = {{3, 0, 'G', "bir"}, {3, 1, 'R', "iki"}, {7, 0, 'R', "uc"}};
    static const struct { const char *line, *want; } file[] = {
        {"# EVENT_A", 0}, {"=3,1", 0}, {">1,2", 0}, {"G one", "bir"}, {"R two", 0}, {">1,2", 0}, {"R two", "iki"},
        {"=7,1", 0}, {">1", 0}, {"G three", 0}, {"R three", "uc"}, {">1", 0}, {"R four", 0}};
    struct TurkishLines at = {-1, -1};
    for (size_t i = 0; i < sizeof file / sizeof *file; i++) {
        const char *got = tr_event_line(&at, file[i].line, events, 3);
        if ((got == 0) != (file[i].want == 0) || (got && strcmp(got, file[i].want))) {
            printf("FAIL event line %zu\n", i);
            failures++;
        }
    }

    names();
    screen();
    keep_english();
    printf("%s (%d failures)\n", failures ? "FAIL" : "PASS", failures);
    return failures != 0;
}
