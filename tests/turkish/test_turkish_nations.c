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
    if (tr_places(out, turkish_places, turkish_place_count)) changed = 1;
    if (tr_names(out, room, turkish_nations, turkish_nation_count)) changed = 1;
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
    /* 3. A drawn Turkish text is not drawn again: the text of a second pass is the same. */
    if (draw(in, once, sizeof once)) {
        draw(once, twice, sizeof twice);
        if (strcmp(once, twice)) fail("second lookup", in, once, twice);
    }
}

int main(void)
{
    for (size_t i = 0; i < turkish_nation_count; i++) {
        run(turkish_nations[i].stored);
        /* the shown name, as a text that has already been through the lookup */
        char again[1024];
        if (draw(turkish_nations[i].shown, again, sizeof again) && strcmp(again, turkish_nations[i].shown))
            fail("a shown name is looked up again", turkish_nations[i].shown, again, NULL);
    }
    for (size_t i = 0; i < turkish_screen_table.exact_count; i++) {
        run(turkish_screen_table.exact[i].english);
        char again[1024];
        if (draw(turkish_screen_table.exact[i].turkish, again, sizeof again)
            && strcmp(again, turkish_screen_table.exact[i].turkish))
            fail("a Turkish screen text is looked up again", turkish_screen_table.exact[i].turkish, again, NULL);
    }
    /* The Turkish of the language texts (text.tsv) comes into the game as a text and is drawn through the steps
     * above: none of them may take it for an English text of its own. */
    for (size_t i = 0; i < turkish_text_count; i++) {
        char drawn[1024];
        if (draw(turkish_texts[i].text, drawn, sizeof drawn) && strcmp(drawn, turkish_texts[i].text))
            fail("a Turkish language text is looked up again", turkish_texts[i].text, drawn, NULL);
        checked++;
    }
    printf("%d texts, %d in both tables, %d failures\n", checked, both, failures);
    return failures != 0;
}
