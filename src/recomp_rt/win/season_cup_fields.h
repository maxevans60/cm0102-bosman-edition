/* The real fields of the engine's cups (0.7.4, L33; season_cup_engine.c, "The field"). */
#ifndef RECOMP_SEASON_CUP_FIELDS_H
#define RECOMP_SEASON_CUP_FIELDS_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    const char *nation;      /* the nation part of the class file: den */
    const char *name;        /* the long name of a club in a database (code page 1252) */
} SeasonCupFieldClub;

typedef struct {
    int16_t club;            /* a number of season_cup_field_clubs */
    int16_t real;            /* the real club of the page: the names of one club have one number */
} SeasonCupFieldReal;

typedef struct {
    const char *file;
    int season;
    int count;
    const SeasonCupFieldReal *clubs;    /* by club */
} SeasonCupFieldNames;

typedef struct {
    const char *file;
    int season;              /* the first season of the row */
    const char *full;        /* the divisions whose clubs all enter, the strongest first (names in the data, ";"
                              * between levels, "/" between divisions of one level). */
    const char *near;        /* the divisions that fill the missing places first, or NULL */
} SeasonCupField;

extern const SeasonCupFieldClub season_cup_field_clubs[];       /* by nation and name */
extern const int season_cup_field_club_count;
extern const SeasonCupFieldNames season_cup_field_names[];      /* by file and season */
extern const int season_cup_field_names_count;
extern const SeasonCupField season_cup_fields[];                /* by file and season */
extern const int season_cup_field_count;

/* The latest row of the cup that is not later than the season, or NULL. */
const SeasonCupField *season_cup_field(const char *file, int season);
/* The named clubs of the cup's edition: the latest edition of the table that is not later than the season, or NULL. */
const SeasonCupFieldNames *season_cup_field_named(const char *file, int season);
/* The real club of the edition with this long name (1 the first), or 0. */
int season_cup_field_names_club(const SeasonCupFieldNames *names, const char *name);
/* The place of a division in a list of full or near (0 the first), or -1. */
int season_cup_field_division(const char *list, const char *division);

/* 1 for the name of a second team by a number in it (Rubin-2 Kazan, Enisey 2 Krasnoyarsk, Rodina-M Moscow, Club
 * Brugge KV II): season_clubs_reserve_name reads the last word only. */
int season_cup_field_second(const char *name);

/* A club of the nation that can enter. */
typedef struct {
    uint32_t club;
    int full, near;          /* its place in the lists of the row, -1 for none */
    int real;                /* season_cup_field_names_club */
    int level, reputation;
    int group, tier;         /* written: 0 a division that enters, 1 named, 2 a fill, 3 another name of a club of 0 or 1;
                              * the order in the list */
} SeasonCupFieldPick;

/* The field. */
int season_cup_field_pick(SeasonCupFieldPick *clubs, int n, int want);

#endif
