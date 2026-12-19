/* The Turkish game (turkish_lang.c). */
#ifndef RECOMP_TURKISH_H
#define RECOMP_TURKISH_H

int turkish_on(void);      /* 1 when the language of the game is Turkish */

/* Runs fn as in an English game when the game is Turkish. */
void turkish_as_english(void (*fn)(void));

/* A call of a .lng step, whose first argument is a language: English names for Turkish. */
void turkish_names_call(void (*fn)(void));

#endif
