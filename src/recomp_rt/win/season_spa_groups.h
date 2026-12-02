/* The five groups of the Segunda División B 2020/21 (0.7.4 item S14; season_spa_groups.c). Spain's own code. */
#ifndef RECOMP_SEASON_SPA_GROUPS_H
#define RECOMP_SEASON_SPA_GROUPS_H

#include <stdint.h>

#define SPA_GROUPS 5                    /* the groups of the season */
#define SPA_GROUPS_REAL 102             /* the clubs of the real season */

/* A real club of the season (season_spa_groups_table.c): its group (0 to 4), its subgroup (0 A, 1 B) and the long names
 * that a database gives it, with "|" between them (Windows-1252, the text of the data files). */
typedef struct {
    signed char group, sub;
    const char *names;
} SpaRealClub;

extern const SpaRealClub season_spa_groups_real[SPA_GROUPS_REAL];

/* The real club of the season that a club record is (an index of the table), or -1. */
int season_spa_groups_real_of(uint32_t club);
/* The real clubs of the season with a club in the game's club table. */
int season_spa_groups_present(void);
/* The subgroup of a club in the real season (0 A, 1 B), -1 for a club that did not play there. */
int season_spa_groups_sub(uint32_t club);

/* The stage slot of the fifth group: slots 0 to 2 hold groups 2 to 4 as in the original, slot 3 the fifth. */
#define SPA_GROUPS_SLOT 3
/* The fifth group's League_Stage when the third tier's object (0: the one of [0x9cf7b8]) plays the five groups, else 0. */
uint32_t season_spa_groups_stage(uint32_t obj);

/* The clubs of a group division at a new game of that season: 20, 21, 21, 20, 20 (the fifth: the parent record
 * "Spanish Second Division B"), -1 for another division or season. */
int season_spa_groups_class_size(const char *division, int season);

/* The wrap of SpaSecondB::load_group_clubs 0x856cd0: 1 when this file made the table of group 1. */
int season_spa_groups_load(uint32_t obj);
/* The wrap of SpaSecondB::create_group_stage 0x857210: 1 when this file made the stage of the slot (with slot 2, the
 * fifth group's too). */
int season_spa_groups_build(uint32_t obj, int slot);
/* The group deal of the tier's clubs (0x850530): the real groups, others by latitude where there is room. The count. */
int season_spa_groups_deal(void);
/* SpaSecondB::get_club_array 0x8581a0 (&array, &count): 1 when done. */
int season_spa_groups_clubs(uint32_t obj, uint32_t array_at, uint32_t count_at);

/* Around SpaFirst::resolve_b_team_clashes 0x850970, which knows four group tags: hide takes the tag from the clubs of
 * the fifth group, show gives it back. */
void season_spa_groups_tags(uint32_t stage, int show);

#endif
