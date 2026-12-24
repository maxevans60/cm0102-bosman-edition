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
void turkish_save_repair(void);             /* 0.8.16: after a load */

/* The nationality of a new manager in a Turkish game. Called from the record reset (scout_rating.c). */
void turkish_new_manager(uint32_t return_to, uint32_t manager);

/* Runs fn as in an English game when the game is Turkish. */
void turkish_as_english(void (*fn)(void));

/* A call of a .lng step, whose first argument is a language: English names for Turkish. */
void turkish_names_call(void (*fn)(void));

/* The Turkish names (turkish_names_game.c). Start: at the start of a Turkish session. The record: a copy of a
 * staff record with the Turkish name, for a person of the list in a Turkish game; else staff itself. */
void turkish_names_start(void);
int turkish_names_shown(void);
#define TURKISH_DRAWN_ROOM 16384                /* a drawn text that holds a club or stadium name */
#define TURKISH_ARG_ROOMS 2                     /* rooms for the Turkish text that a text box or a width call gets */
#define TURKISH_ARG_ROOM 4096
unsigned turkish_lookup_hits(void);                     /* the count of texts that the language lookup 0x66fbb0 gave */
uint32_t turkish_arg_room(unsigned which);              /* game memory, 0 before the start */
/* The Turkish of the English text at guest address text, put in room number which: its address, or 0 when the text has
 * no Turkish. The text box and the width step wrap and measure the text, so they get it whole (turkish.c). */
uint32_t turkish_screen_arg(uint32_t text, unsigned which);
uint32_t turkish_drawn_room(void);                      /* game memory for that text, 0 before the start */
uint32_t turkish_person_record(uint32_t staff);
/* The Turkish screen texts (turkish_screen.h) are drawn in a Turkish game; RECOMP_TURKISH_SCREEN=0 takes them away.
 * A person text: the buffer that a name formatter filled lately, so that a name such as Jordan stays a name. */
int turkish_screen_shown(void);
/* GK, SW, D, DM, M, AM, F, L, C or R as the Turkish game writes it (the same word in an English game). */
const char *turkish_position(const char *english);
const char *turkish_word(const char *english);          /* a word of the screen table in a Turkish game, else as it is */
const char *turkish_bench_format(void);                 /* "SB%d", in a Turkish game "Y%d" */
void turkish_probe_plain(int on);                       /* the width dump measures the English text with no screen table */
int turkish_person_text(uint32_t text);
/* The Turkish of a text for a message box of the host (UTF-8), else the text itself (turkish.c). */
const char *turkish_box_text(const char *english);

/* The commentary of a Turkish game (turkish_events.c): the engine decides on the English lines, our line is drawn.
 * Enter before a call of the commentary 0x6d7b00 or the report 0x6d8d10 with its event record, leave after it. The width
 * text is the English part for the two width calls that decide (0x6d7d8c, 0x6d7f07), 0 for any other call. */
void turkish_event_enter(uint32_t event);
void turkish_event_leave(void);
uint32_t turkish_event_width_text(uint32_t ret);

/* "Report a bad line" (turkish_report.c). Drawn: a text in game bytes that a Turkish game draws. Reset: the
 * game builds the screen again. Key: saves the report and opens the form. */
void turkish_report_drawn(const char *text);
void turkish_report_reset(void);
void turkish_report_key(void);

#endif
