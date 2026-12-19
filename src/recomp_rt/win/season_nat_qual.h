/* The qualifying of the CONCACAF Gold Cup and of the OFC Nations Cup (0.7.4 slice 28c, items C33 and C35, issue 193), of
 * the Africa Cup of Nations and of the Asian Cup (slice 29c, item C36): national teams in the steps of a chain
 * (season_club_chain.h). Research: docs/research/2026-12-02-concacaf-ofc.md, 2026-12-02-nations-finals.md section 4. */
#ifndef RECOMP_SEASON_NAT_QUAL_H
#define RECOMP_SEASON_NAT_QUAL_H

#include <stdint.h>

#include "season_club_chain.h"

#define NATQ_GOLD "new_goldcup_qual"
#define NATQ_OFC "new_ofc_qual"
#define NATQ_ACN "new_acn_qual"
#define NATQ_ASIAN "new_asian_qual"
#define NATQ_MAX 64                     /* nations of one edition, play-in and prelims */

/* The competition of a call (the first argument of most of them). */
enum { NATQ_C_OFC, NATQ_C_GOLD, NATQ_C_ACN, NATQ_C_ASIAN, NATQ_COMPS };

/* ---- Pure part (season_nat_qual_rules.c) ---- */

typedef struct {
    const char *file;
    int start;                          /* the object's year (+0x40): the year of the first match */
    int finals;                         /* the year of the finals */
    const char *teams;                  /* the real entrants in the order of the chain's list, names of nation.dat */
    const char *out;                    /* members that did not enter (and do not go straight to the finals) */
    const char *host;                   /* the host of a qualifying at one place, "" at home and away */
    int through;                        /* a last phase of groups: the places of each group that qualify */
    /* Slice 29c (Africa and Asia), NULL and 0 for the others. `teams` then holds the entrants of the phases before the
     * last groups; "-" is a place whose team withdrew before its first match. */
    const char *groups;                 /* the real groups of the last phase, "|" between them; NAME*2 is the second winner
                                           that the step's sources give. Each in the order of the real table. */
    const char *direct;                 /* the hosts and the other nations that qualified without the last phase */
    const char *more;                   /* the real best teams of the next place */
    int best;                           /* that many teams of the next place qualify */
    int best_full;                      /* they come from the groups of this many teams, 0 from every group */
    int two;                            /* the number of the group (from 1) with one place more, 0 none */
    int host_in;                        /* 1: a host plays in its group and has one of its places (the pages of 2019 to 2027) */
} NatQualEdition;

/* The editions whose qualifying was the World Cup qualifying of their confederation: `through` places of each group of
 * the last round, hosts left out. Not in season_nat_qual_editions: no object plays them. */
typedef struct { int comp, finals, groups, through; const char *direct, *real; } NatQualJoint;
const NatQualJoint *season_nat_qual_joint(int comp, int finals);

extern const NatQualEdition season_nat_qual_editions[];
extern const int season_nat_qual_edition_count;

/* The edition of the finals of a year, after the table the last row. gold: NATQ_C_ of the competition. NULL when those
 * finals have no qualifying of their own. */
const NatQualEdition *season_nat_qual_edition(int gold, int finals);
/* The object's year of the qualifying of those finals, 0 with none. */
int season_nat_qual_start(int gold, int finals);
/* The finals year of the first qualifying whose object's year is after `start`, 0 with none within 12 years. held(y):
 * the finals are held in year y. */
int season_nat_qual_next(int gold, int start, int (*held)(int));
const char *season_nat_qual_file(int comp);
/* Entrant i of the chain's list: the names of `teams`, then those of `groups` with no star. 1, or 0 at the end. */
int season_nat_qual_entrant(const NatQualEdition *e, int i, char *out, int room);
/* The group (from 0) of club i of a step of the last phase that holds the groups from first on, count of them: the club
 * of a star is numbered by its star, the others follow. -1 when there is no such club. */
int season_nat_qual_group(const NatQualEdition *e, int first, int count, int i);
/* The places of group g (from 0) that qualify. */
int season_nat_qual_places(const NatQualEdition *e, int g);        /* with the host's, when host_in */
/* 1 when a list of names holds one of the names of `name` (both can give names with "/"). */
int season_nat_qual_listed(const char *list, const char *name);
/* Real finalist i of an edition: the direct ones, the first places of each group, the best of the next place. */
int season_nat_qual_real(const NatQualEdition *e, int i, char *out, int room);
/* Name i of a ";" list into out: 1, or 0 at the end of the list. */
int season_nat_qual_name(const char *list, int i, char *out, int room);

/* The quarter-finals of a Gold Cup of three groups: 8 places in pair order, place and group ("1A" the winner of A, "3B"
 * the third of B). thirds: the groups of the two best thirds, in any order. Returns 1. */
int season_gold_bracket12(int year, const char thirds[2], char out[8][3]);
/* The draw of n teams in order of rank into g groups: at[i] is the group of team i. The first g go to the groups in
 * order, each further pot by chance. Returns 1. */
int season_gold_pots(int n, int g, ChainRandom rnd, void *ctx, int *at);
/* F139: the places of the Gold Cup qualifying that a Nations League gives after its play-in: the first `places` teams of
 * cand (in order) that are not 0, not in taken (the teams of the play-in) and not chosen already, into out; the rest of
 * out is 0. Returns the teams placed. */
int season_gold_prelim_fill(const uint32_t *cand, int nc, const uint32_t *taken, int nt, uint32_t *out, int places);

/* ---- Game part (season_nat_qual.c) ---- */

int season_nat_qual_is(uint32_t obj);
/* The second host of the OFC qualifying of 2004, around the making of a group (from 0). */
uint32_t season_nat_qual_group_host(uint32_t cup, int group, uint32_t *nation);
void season_nat_qual_group_host_end(uint32_t row, uint32_t nation);
void season_nat_qual_new_game(void);     /* F461: a 2001 start with changing rules makes the qualifying of its start season */
int season_nat_qual_record(uint32_t rec);
/* The chain's list of national teams (season_club_chain_game.c collect); a place with no team is 0. */
int season_nat_qual_list(uint32_t obj, const SeasonChain *c, int phase, uint32_t *out);
int season_nat_qual_through(uint32_t obj);
/* Slice 29c. The group of club i of a step of groups (season_club_chain_game.c draw_groups); NATQ_NO_SEATS: the edition
 * has no real groups (after the table). */
#define NATQ_NO_SEATS -2
int season_nat_qual_seat(uint32_t obj, int phase, int first, int count, const int *size, int i);
int season_nat_qual_head(uint32_t obj);         /* 1: level teams of a group by their matches */
int season_nat_qual_draw_before(uint32_t obj, int days);        /* the days from the draw of a phase to its first match */
/* The teams of the finals of a year in no order, the hosts too: from the qualifying that the game played, else the real
 * ones. 0: no rule gives them (changing rules off, no such edition). */
int season_nat_qual_finalists(int comp, int finals, uint32_t *out, int max);
/* The piece of the form for the format-row check: q: and the qualifying, "q:real" when it began before the game. */
void season_nat_qual_note(int comp, int finals, char *out, int room);
/* After the set-up of the finals: the draw the day after the last match of the qualifying, when that is later. */
void season_nat_qual_draw_day(uint32_t finals_obj, int comp);
/* The teams that qualified for the finals of a year, in the order of the ties or groups (0: an empty place): the count, 0
 * when this game does not play the qualifying or it is not over. */
int season_nat_qual_winners(int gold, int finals, uint32_t *out, int max);
/* The teams that went straight to the Gold Cup of a year by the Nations League, as the object kept them, and the same from
 * the Nations League now (season_gold_cup.c). The count. */
int season_nat_qual_direct(int finals, uint32_t *out, int max);
int season_gold_cup_direct(int finals, uint32_t *out, int max);
/* The losers of its last ties, in the order of the ties. */
int season_nat_qual_losers(int gold, int finals, uint32_t *out, int max);
/* The last match day of the qualifying of those finals (days since 1970), 0 when this game does not play it. */
long season_nat_qual_last_day(int gold, int finals);
/* 1 when the nation entered that qualifying or left it, so that it does not go straight to the finals. */
int season_nat_qual_enters(int gold, int finals, uint32_t nation);
/* The form of the played qualifying for the format-row check, with ">" after it, or "". */
void season_nat_qual_form(int gold, int finals, char *out, int room);
/* 1, and the two teams of the base cup, when the Eur_Super_Cup constructor runs for an object of this file. */
int season_nat_qual_base(uint32_t obj, uint32_t two[2]);

#endif
