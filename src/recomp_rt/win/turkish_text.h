/* Turkish text rules (slice 1, the suffix proof). Pure: no game memory.
 *
 * A Turkish game holds its texts in code page 1252 with six letters in byte slots that no 1252 text of the game
 * data uses: Ğ 0x81, ğ 0x8d, İ 0x8f, ı 0x90, Ş 0x9d, ş 0xa4. The other Turkish letters keep their 1252 bytes. */
#ifndef RECOMP_TURKISH_TEXT_H
#define RECOMP_TURKISH_TEXT_H

#include <stddef.h>
#include <stdint.h>

enum TrCase { TR_NONE, TR_GEN, TR_ACC, TR_DAT, TR_LOC, TR_ABL, TR_INS };

/* The case that a marker word names ("gen", "acc", "dat", "loc", "abl", "ins"), else TR_NONE. */
enum TrCase tr_case(const char *marker);

/* The name (game bytes) with the apostrophe and the suffix of the case. The harmony comes from the last word. */
void tr_suffix(const char *name, enum TrCase c, char *out, size_t room);

/* Words whose spoken form is another spelling: the suffix follows shown, the text keeps stored. For a club or
 * stadium name, which the game holds in its stored spelling and draws in the Turkish one. The array stays. */
struct TurkishPlace;
void tr_sound_words(const struct TurkishPlace *words, size_t count);

/* Each case marker that is still in a text ("{dat}") becomes the suffix of the word before it, in place; with
 * no word before it, the marker goes. Other braces stay. The text never gets longer: a marker has 5 bytes, a
 * suffix with its apostrophe at most 4.
 * "{upper}" gives a capital to the word after it, or to the word before it when no letter follows. */
void tr_fill_markers(char *s);

/* Upper case in place: the suffix after the last apostrophe by the Turkish rule (i to İ), the name before it
 * by the Turkish rule when it holds a Turkish letter, so "Liverpool" never gets a dotted capital. A word of
 * tr_upper_words takes the Turkish rule too. */
void tr_upper(char *s);

/* The words of confirmed Turkish names with i, as the game holds them (turkish_name.h). The array stays. */
void tr_upper_words(const char *const *words, size_t count);

/* The {upper} modifier of the grammar step: the first letter in upper case by the Turkish rule (i to İ). The
 * game gives "upper" as the modifier before ("{upper}word", 0x670285); "word{upper}" gives it after. */
int tr_wants_capital(const char *before, const char *after);
void tr_capital_first(char *s);

/* A date "D.M.YY" in s becomes "DD.MM.YYYY" with the given year, or "DD.MM.YY" when figures is 2. Only a date whose YY is the year's counts.
 * room is the size of the buffer of s. */
void tr_long_date(char *s, size_t room, int year, int figures);

/* 1 if these are the characters of a Turkish keyboard at the places of E, R and I on a US keyboard: Turkish Q
 * has the dotless i at I, Turkish F has ğ and the dotless i at E and R. */
int tr_turkish_keys(uint32_t e, uint32_t r, uint32_t i);

/* The plain ASCII letter of a Turkish letter in game bytes (the six slots and c, o, u with their marks), else
 * the byte itself. */
unsigned char tr_plain(unsigned char b);

/* The code point of a slot byte, 0 for any other byte. */
unsigned short tr_unicode(unsigned char b);

/* The slot byte of a code point (U+011E and the five others), 0 for any other code point. */
unsigned char tr_byte(unsigned cp);

/* 1 once the player has had Turkish on in this session (turkish_lang.c sets it): from then on the game can hold
 * Turkish letters, so file names, printed pages and lobby text use the Turkish table. A session that never was
 * Turkish keeps the 1252 table, as before. */
void tr_session_start(void);
int tr_session(void);

/* A UTF-8 text as game bytes. 0, with out empty, when a character has no byte or out has no room. A letter stored
 * apart from its mark, as macOS or another program can store it, is not joined: such a name has no byte form. */
int tr_game_bytes(const char *utf8, char *out, size_t room);

/* The path converter: a part of a path as UTF-8 (at most room - 1 bytes). A part that is valid UTF-8
 * stays, unless it holds C, O or U with a mark before one of the six letters in game bytes: "\xc7\x90" (C with
 * cedilla and dotless i) is valid UTF-8 too, but for a character that no game text holds. */
void tr_path_part(const char *part, char *out, size_t room);

/* The rows of the six letters in the game's letter table 0xaa2154: for each byte its letter without the mark,
 * its capital and its small letter. rows gets 3 bytes for each of the six, in the order of bytes. */
void tr_letter_rows(unsigned char bytes[6], unsigned char rows[6][3]);

/* Compares two names in Turkish alphabet order: a b c c-cedilla d e f g g-breve h dotless-i i j ... In a name
 * with a Turkish letter, I is the dotless i; in any other name it is i. base is the game's letter without the
 * mark for each byte, for the letters that Turkish does not have (e with acute sorts as e). With case_sensitive
 * capitals sort before small letters, as the game's byte compare does. max is the number of letters to compare,
 * 0 for all. Returns -1, 0 or 1. */
int tr_compare(const char *a, const char *b, int case_sensitive, size_t max, const unsigned char base[256]);

/* The first max characters of a name in game bytes, without the characters that a file name cannot hold on
 * Windows and without trailing spaces (cp1252_file_name for a Turkish session, which keeps the game's bytes). */
void tr_file_name(char *out, size_t size, const char *in, int max);

/* UTF-8 to game bytes; a character without a byte becomes '?'. */
void tr_from_utf8(char *out, size_t room, const char *in);

/* One text of language.ldb: the hash of its lookup key and our Turkish, with 0x08 where each field goes. */
struct TurkishText { uint64_t key; const char *text; };

/* One commentary line, by event id, the number of its ">" block in the event and its kind ('G' or 'R'). */
struct TurkishEvent { int event, block; char kind; const char *text; };

/* The key of an English text as the lookup 0x66fbb0 makes it: without braces and spaces, with "\n" and
 * "\\\"" as the characters. */
void tr_lookup_key(const char *english, char *out, size_t room);

#define TR_FIELDS 10                            /* the field numbers that a lookup result holds */

/* The field format of a text as language.ldb holds it: each printf conversion of the English text, in order,
 * with '~' after it ("%s~%d~"). The format call 0x66f4e0 prints its arguments with it (0x66f63a) and splits the
 * result at '~'. real[n] is the place among them of field n+1: a conversion inside a <... COMMENT ...> mark is
 * not a field. Returns the number of fields. */
int tr_field_format(const char *english, char *out, size_t room, int real[TR_FIELDS]);

/* A Turkish text with "[1]", "[2]" in any order, as the game holds a translation: 0x08 for each, and in
 * numbers the place of its field. numbers ends with -1. 0 if the English text has no such field. */
int tr_place_fields(const char *text, const int *real, int fields, char *out, size_t room, int numbers[TR_FIELDS]);

/* FNV-1a, 64 bits. tools/turkish/export_batch.py makes the same. */
uint64_t tr_hash(const char *s);

/* The place in events_*.cfg: {-1, -1} before the first line. */
struct TurkishLines { int event, block; };

/* Takes the next line of the file. Returns our text for a G or R line that has one, else NULL. */
const char *tr_event_line(struct TurkishLines *at, const char *line, const struct TurkishEvent *events, size_t count);

#endif

/* Texts that the game formats (0x66f4e0) and then keeps in a record of the save: the names of the training
 * categories, of the scout manager and of the friendly competitions. A Turkish game keeps them English (the lookup
 * gives no Turkish for them, turkish_lang.c) and draws the Turkish (texts.tsv), so a save holds English. 0.8.14 wrote
 * the Turkish into saves. tr_keep_english: 1 when the English format text is one of them. */
int tr_keep_english(const char *english_format);

/* The repair of such a save, in place in a block of memory (the game's heap after a load): each Turkish text of
 * the list, between two bytes that are not text, becomes its English text, if the English is at most two bytes longer. Returns the count of texts changed. */
size_t tr_repair_english(uint8_t *mem, size_t size);
