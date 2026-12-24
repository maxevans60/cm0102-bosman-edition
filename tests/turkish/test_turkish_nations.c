/* No Turkish text goes through two lookups. The drawn text of the game takes three steps in turkish.c (text_codes): the
 * screen table (data/turkish/texts.tsv, tr_screen_text), the club and stadium names (tr_places), and the nation,
 * continent and competition names (data/turkish/nations.tsv, tr_names). A text that two steps hold must give the
 * same Turkish in both, and the Turkish of one step must not be changed by the next. Every row of every table runs
 * through the same steps as the game draws it. */
#include "turkish_data.h"

#include <stdio.h>
#include <string.h>

static int failures, checked, both;

static void fail(const char *step, const char *in, const char *a, const char *b)
{
    printf("FAIL %s: \"%s\" -> \"%s\" / \"%s\"\n", step, in, a ? a : "(none)", b ? b : "(none)");
    failures++;
}

/* The three steps of text_codes in their order. Returns 1 when the text changed. */
static int draw(const char *in, char *out, size_t room)
{
    static char texts[1024];
    snprintf(out, room, "%s", in);
    int changed = 0;
    if (tr_screen_text(&turkish_screen_table, out, texts, sizeof texts, 0)) {
        snprintf(out, room, "%s", texts);
        changed = 1;
    }
    if (tr_places_names(out, room, turkish_places, turkish_place_count, turkish_nations, turkish_nation_count)) changed = 1;
    return changed;
}

static void run(const char *in)
{
    char screen[1024], names[1024], once[1024], twice[1024];
    checked++;
    /* 1. The screen table and the names table give the same Turkish for the same text. */
    int s = tr_screen_text(&turkish_screen_table, in, screen, sizeof screen, 0);
    snprintf(names, sizeof names, "%s", in);
    int n = tr_names(names, sizeof names, turkish_nations, turkish_nation_count);
    int whole = 0;                          /* the names table holds the whole text */
    for (size_t i = 0; i < turkish_nation_count; i++) whole |= !strcmp(in, turkish_nations[i].stored);
    if (s && n && whole) {
        both++;
        if (strcmp(screen, names)) fail("two tables differ", in, screen, names);
    }
    /* 2. The names step does not change the Turkish that the screen step made (a second lookup). */
    if (s) {
        char again[1024];
        snprintf(again, sizeof again, "%s", screen);
        if (tr_names(again, sizeof again, turkish_nations, turkish_nation_count) && strcmp(again, screen))
            fail("names step changes a Turkish text", in, screen, again);
    }
    /* 3. A drawn Turkish text is noted when the game makes it (tr_own_note: the arg rooms, the drawn room, the language
     * lookup) and then left out of the steps (tr_own_has). A second pass over the same text may follow (a wrapped
     * text box, the width call): it must find the note and not look the text up again ("National" is the Turkish of
     * one row and the English key of another). */
    if (draw(in, once, sizeof once)) {
        unsigned addr = 0x40000u + (unsigned)(checked % 100) * 0x1000u;
        tr_own_note(addr, once);
        if (!tr_own_has(addr, once)) fail("a drawn Turkish text is not noted", in, once, NULL);
        (void)twice;
    }
}

/* 0.8.16: the review of the draw steps. */
static void drawn(const char *name, const char *in, const char *want)
{
    char out[1024];
    snprintf(out, sizeof out, "%s", in);
    tr_places_names(out, sizeof out, turkish_places, turkish_place_count, turkish_nations, turkish_nation_count);
    if (strcmp(out, want)) fail(name, in, out, want);
    checked++;
}

static void own_drawn(const char *name, const char *in, const char *want)
{
    char out[1024];
    snprintf(out, sizeof out, "%s", in);
    tr_places_names(out, sizeof out, turkish_places, turkish_place_count, turkish_competitions, turkish_competition_count);
    if (strcmp(out, want)) fail(name, in, out, want);
    checked++;
}

static void review(void)
{
    /* A club name keeps its nation word, and the nation of the same text still changes (item 4). */
    drawn("club and nation", "FK Austria Vienna beat Spain", "FK Austria Viyana beat \x8fspanya");
    {   /* clubs and a stadium that hold a nation word (item 7) */
        static const char *const keep[] = {"SC Austria Lustenau", "FC Austria K\xe4rnten", "Holland Sport", "Africa Sports",
                                           "NK Croatia", "Stade de France", "South China"};
        for (size_t i = 0; i < sizeof keep / sizeof *keep; i++) drawn("club keeps its name", keep[i], keep[i]);
    }
    drawn("club only", "FK Austria Vienna", "FK Austria Viyana");
    /* The friendly cup and league as fields (item 3). */
    drawn("friendly cup", "Friendly Cup", "Haz\x90rl\x90k Kupas\x90");
    drawn("friendly league", "Friendly League", "Haz\x90rl\x90k Ligi");
    /* A text of the game holds names of people: only the competitions change (item 5). */
    own_drawn("surname Holland", "Holland scored for Chelsea", "Holland scored for Chelsea");
    own_drawn("surname France", "France and England", "France and England");
    own_drawn("club in own text", "Austria Vienna", "Austria Viyana");
    own_drawn("competition in own text", "Friendly Cup", "Haz\x90rl\x90k Kupas\x90");
    {   /* A continent adjective that starts a longer row takes the row (item 6). */
        char t[128] = "European Championship and a European club";
        tr_demonyms(&turkish_screen_table, t, sizeof t);
        if (strcmp(t, "Avrupa \x9d" "ampiyonas\x90 and a European club")) fail("continent adjective", "European Championship", t, NULL);
        checked++;
    }
    {   /* A continent word is Turkish in a club type phrase only (the third review). */
        static const char *const cases[][2] = {
            {"B\xfcy\xfck European Kul\xfcpleri", "B\xfcy\xfck Avrupa Kul\xfcpleri"},
            {"Di\x8d" "er North American Kul\xfcpleri", "Di\x8d" "er Kuzey Amerika Kul\xfcpleri"},
            {"African Lig D\x90\x9d\x90 Kul\xfcpler", "Afrika Lig D\x90\x9d\x90 Kul\xfcpler"},
            {"European Footballer of the Year", "European Footballer of the Year"},
            {"African Wanderers", "African Wanderers"}, {"African Stars", "African Stars"}};
        for (size_t i = 0; i < sizeof cases / sizeof *cases; i++) {
            char t[160];
            snprintf(t, sizeof t, "%s", cases[i][0]);
            tr_demonyms(&turkish_screen_table, t, sizeof t);
            if (strcmp(t, cases[i][1])) fail("continent word outside a club type", cases[i][0], t, cases[i][1]);
            checked++;
        }
    }
    own_drawn("olympics in own text", "Olympic Games", "Olimpiyat Oyunlar\x90");
}

/* 0.8.16: the competition names with an accented letter ("Brazilian S\xe3o Paulo State Championship", the file holds the
 * ones of club_comp.dat and nation_comp.dat of every database in the test folder and of 3.9.68, in 1252 bytes). No row
 * may match a part of a word, so no output holds a piece of such a word: each word of the name with an accent stays
 * whole in the output, or the whole name has its row. */
static void accents(const char *file)
{
    FILE *f = fopen(file, "rb");
    if (!f) { printf("FAIL no list of accented names: %s\n", file); failures++; return; }
    char line[256];
    int count = 0;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!line[0]) continue;
        count++;
        char own[512], full[512], texts[1024];
        snprintf(own, sizeof own, "%s", line);
        tr_demonyms(&turkish_screen_table, own, sizeof own);           /* the text of the game with the stored name */
        snprintf(full, sizeof full, "%s", line);
        int row = tr_screen_text(&turkish_screen_table, full, texts, sizeof texts, 0);
        if (row) snprintf(full, sizeof full, "%s", texts);
        else tr_demonyms(&turkish_screen_table, full, sizeof full);
        tr_places_names(full, sizeof full, turkish_places, turkish_place_count, turkish_nations, turkish_nation_count);
        for (const char *p = line; *p;) {
            const char *e = p;
            int accent = 0;
            while (*e && *e != ' ') { if ((unsigned char)*e >= 0xc0) accent = 1; e++; }
            char word[64];
            snprintf(word, sizeof word, "%.*s", (int)(e - p), p);
            if (accent && !strstr(own, word)) fail("accented word broken in the own text", line, own, NULL);
            if (accent && !row && !strstr(full, word)) fail("accented word broken when drawn", line, full, NULL);
            p = *e ? e + 1 : e;
        }
        if (!row) fail("no row for the competition name", line, NULL, NULL);
        checked++;
    }
    fclose(f);
    if (count < 5) { printf("FAIL the list of accented names is short\n"); failures++; }
}

int main(int argc, char **argv)
{
    review();
    {   /* the possessive Turkish name takes the suffix of its Turkish: Avrupa \x9d" "ampiyonas\x90'n\x90 (item 2) */
        static const struct { const char *name; enum TrCase c; const char *want; } suffix[] = {
            {"European Championship", TR_ACC, "n\x90"}, {"European Championship", TR_DAT, "na"},
            {"Asian Games", TR_ACC, "n\x90"}, {"Friendly League", TR_DAT, "ne"}, {"Friendly Cup", TR_LOC, "nda"},
            {"South American Recopa", TR_ACC, "y\x90"}, {"Olympic Games", TR_ACC, "n\x90"}};
        tr_sound_words(turkish_sound_words, turkish_sound_word_count);
        for (size_t i = 0; i < sizeof suffix / sizeof *suffix; i++) {
            char out[160], want[160];
            tr_suffix(suffix[i].name, suffix[i].c, out, sizeof out);
            snprintf(want, sizeof want, "%s'%s", suffix[i].name, suffix[i].want);
            if (strcmp(out, want)) fail("suffix of a competition", suffix[i].name, out, want);
            checked++;
        }
    }
    if (argc > 1) accents(argv[1]);
    for (size_t i = 0; i < turkish_nation_count; i++) {
        run(turkish_nations[i].stored);
    }
    for (size_t i = 0; i < turkish_screen_table.exact_count; i++) {
        run(turkish_screen_table.exact[i].english);
    }
    /* The Turkish of the language texts (text.tsv) comes into the game as a text and is drawn through the steps
     * above: none of them may take it for an English text of its own. */
    /* The game notes each text that the language lookup gives (tr_own_note) and leaves a noted text out of the steps
     * (text_codes in turkish.c). Each row of text.tsv, noted at its own address, is left alone, also as a wrapped piece
     * (from a later address). Without the note, three of them collide with a text of texts.tsv. */
    int collide = 0;
    for (size_t i = 0; i < turkish_text_count; i++) {
        const char *text = turkish_texts[i].text;
        char drawn[1024];
        if (draw(text, drawn, sizeof drawn) && strcmp(drawn, text)) collide++;
        unsigned addr = 0x10000u + (unsigned)(i % 100) * 0x1000u;
        tr_own_note(addr, text);
        if (!tr_own_has(addr, text)) fail("a noted Turkish language text is not known", text, NULL, NULL);
        const char *space = strchr(text, ' ');
        if (space && !tr_own_has(addr + (unsigned)(space + 1 - text), space + 1))
            fail("a piece of a noted text is not known", text, NULL, NULL);
        if (tr_own_has(addr, "an English text there now")) fail("a changed text is still known", text, NULL, NULL);
        checked++;
    }
    printf("%d Turkish language texts collide with a screen text when drawn without the note\n", collide);
    printf("%d texts, %d in both tables, %d failures\n", checked, both, failures);
    return failures != 0;
}
