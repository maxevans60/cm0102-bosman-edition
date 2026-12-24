/* The Turkish screen texts of the Bosman Edition (data/turkish/texts.tsv): the texts of the game's C code, the
 * competitions, nations and nationalities. Pure: no game memory. All strings are game bytes (turkish_text.h).
 * Only the drawn text changes: no record, save or setting holds a Turkish text (rule Q152). */
#ifndef RECOMP_TURKISH_SCREEN_H
#define RECOMP_TURKISH_SCREEN_H

#include <stddef.h>

/* One English text and its Turkish. A text with format marks (%s %d %i %u %c, with flags and a width) is a
 * format: it matches a drawn text that the C code made from it, and the Turkish takes the same arguments in
 * the same order (it may stop before the last ones). ambiguous: the English text is also the name of a person. */
struct TurkishScreen { const char *english, *turkish; unsigned char ambiguous; };   /* ambiguous: bit 1 a person's name, bit 4 a nationality adjective, bit 32 a continent adjective that starts longer rows */

/* The Turkish name of a competition text in the game seasons first to last (data/turkish/comp_eras.tsv). The
 * rows of a text are in order of season. A text with a row for the season takes it before the exact texts. */
struct TurkishEra { const char *english; int first, last; const char *turkish; const char *file; };
/* file: the game file key of the competition (names.tsv: "eng_prm"), or NULL/"" for every competition with that
 * text. Rows with a file are for texts that two competitions share (Premier League of England and of Russia). */

/* The exact texts, sorted by strcmp of the English, then the formats (most literal text first), then the eras
 * (sorted by strcmp of the English, then the first season). */
struct TurkishScreenTable {
    const struct TurkishScreen *exact; size_t exact_count;
    const struct TurkishScreen *formats; size_t format_count;
    const struct TurkishEra *eras; size_t era_count;
};

/* The game season that the eras are looked up in: a function that gives it, or NULL for none (then the eras
 * are not used). It runs only for a text that has an era row. A negative result: no season. */
void tr_screen_season_source(int (*season)(void));

/* The file key of the competition whose record holds a drawn text, from the address of the text in game memory.
 * tr_screen_context(addr) says which text the next tr_screen_text call is for (0: unknown). A row with a file
 * is used only when the source gives that file for the address. */
void tr_screen_file_source(const char *(*file)(unsigned addr));
/* Whether the game holds a competition of a file key. A text whose address is in no record (a menu entry is a
 * copy) takes the row of the only file with a row for it that the game holds. */
void tr_screen_loaded_source(int (*loaded)(const char *file));
void tr_screen_context(unsigned addr);

/* The Turkish of a drawn text, in out (room bytes), or 0 when the text has none or does not fit. person: 1 when
 * the text is a name of a person, which keeps an ambiguous English text. A format takes an argument that is a
 * known text in its Turkish too, never an ambiguous one. */
int tr_screen_text(const struct TurkishScreenTable *t, const char *in, char *out, size_t room, int person);

/* The Turkish texts that the game holds in its memory and may draw or measure again (a text of the language
 * lookup, the Turkish text of a text box or width call): the lookup steps must not take such a text for an
 * English one ("On" is Turkish for 10 in text.tsv and an English key of texts.tsv). A text is noted with the
 * address of its first byte; tr_own_has says yes for that address or a later one inside it (a wrapped piece)
 * while the text at the address (current) still ends as the noted text does. 128 texts are kept. */
int tr_demonyms(const struct TurkishScreenTable *t, char *text, size_t room);   /* nationality adjectives in a text the game made */
void tr_own_note(unsigned addr, const char *text);
int tr_own_has(unsigned addr, const char *current);

#endif
