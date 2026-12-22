/* The Turkish game (turkish_lang.c). */
#ifndef RECOMP_TURKISH_H
#define RECOMP_TURKISH_H

#include <stdint.h>

/* 1 while a printout writer makes its page (print_pdf.c). */
int print_writer_runs(void);

/* Puts the Turkish letters of the Traditional fonts in their byte slots, or takes them out (cp1252_glyphs.c). */
/* A font has loaded: the letter table and the file names follow the language (turkish_lang.c). */
void turkish_font_loaded(void);
void fnt_turkish_letters(int on);

/* 1 when the language of the game is Turkish. */
int turkish_on(void);

/* The nationality of a new manager in a Turkish game. Called from the record reset (scout_rating.c). */
void turkish_new_manager(uint32_t return_to, uint32_t manager);

/* Runs fn as in an English game when the game is Turkish. */
void turkish_as_english(void (*fn)(void));

/* A call of a .lng step, whose first argument is a language: English names for Turkish. */
void turkish_names_call(void (*fn)(void));

#endif
