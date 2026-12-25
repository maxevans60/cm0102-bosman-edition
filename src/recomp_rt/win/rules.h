/* The rule options of a game (0.8.0 slice 5). */
#ifndef RECOMP_RULES_H
#define RECOMP_RULES_H

#include <stdint.h>
#include "options.h"
#include "rules_list.h"

#define RULE_IDS 128
enum {
#define X(NAME, id, heading, key, values, first, label, desc) RULE_##NAME = id,
    RULE_LIST(X)
#undef X
};

int rule_on(int id);      /* 1 when the rule option of the running game is on; 0 with no game */
int rule_value(int id);   /* 0 = off/original; else the value of the row as listed in rules_list.h */

/* For code at the load of the database, which runs before the new game is made: the value of the game that runs or
 * loads, or with no game the value that the next new game gets. */
int rule_data_value(int id);

/* Marks of the running game: bytes of the part that have no row, so they are never a rule option and an older build
 * keeps them as an id that it does not know. */
#define RULE_MARK_STYLE_REFILL 126
int rules_mark(int id);       /* 1 when the mark is set in the running game */
int rules_set_mark(int id);   /* 1 when it was set now: a game runs, id is a mark, and it was not set */

/* The rule options that can go on in a running game. */
int rules_switch_on(int id);

/* ---- The Rules tab ---- */
typedef struct {
    int id;
    OptionId option;      /* the default of the next new game */
    int heading;
    const char *key, *values, *label;
    int first;
} RuleRow;

#define RULE_HEADINGS 7
extern const RuleRow rule_rows[];
extern const int rule_row_count;
extern const char *const rule_headings[RULE_HEADINGS];

int rule_words(const RuleRow *r);                             /* the count of words of a row */
void rule_word(const RuleRow *r, int n, char *out, int room); /* word n, as in settings.txt */
int rule_next_word(const RuleRow *r);                         /* the word that the next new game gets */
int rule_game_word(const RuleRow *r);                         /* the word of the running game, 0 with none */

/* ---- The game's life (season.c) ---- */
typedef struct {
    uint8_t value[RULE_IDS];
    uint32_t version;     /* of the part read, 0 for none */
    uint8_t *tail;        /* the bytes after the values: a part of a later version, kept for the next save */
    uint32_t tail_size;
} RuleSet;

void rules_reset(void);                                /* no game: every rule option off */
void rules_new_game(int data_loaded);                  /* the values of the options. */
int rules_read(const char *host, RuleSet *out);        /* 1 read, 0 no part (all off), -1 damaged */
void rules_take(RuleSet *set);                         /* the values of a loaded game; takes the tail over */
void rules_free(RuleSet *set);
int rules_part_needed(void);
int rules_write(const char *host);                     /* adds the part to a save: 0 on success */

/* The data in memory was loaded with other values of the rule options that act at its load (0x524d50). */
void rules_data_loaded(void);
int rules_data_stale(void);
void rules_data_forget(void);      /* the tables are freed: database_free_all_tables 0x528080, also before a save loads (0x82abf2) */

#endif
