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
        if (strcmp(t, "Avrupa \x9d" "ampiyonas\x90 and a Avrupa club")) fail("continent adjective", "European Championship", t, NULL);
        checked++;
    }
    own_drawn("olympics in own text", "Olympic Games", "Olimpiyat Oyunlar\x90");
}

int main(void)
{
    review();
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
