/* League sizes, promotion and relegation in existing divisions. */
#ifndef RECOMP_SEASON_SIZES_H
#define RECOMP_SEASON_SIZES_H

#include <stdint.h>

/* The club count that create_table of a league stores (+0x3e): original in the base game, else the clubs that the
 * division holds (rt.h declares it for the translated code). */
uint32_t rt_league_clubs(uint32_t obj, uint32_t original);
uint32_t rt_league_dates(uint32_t obj, uint32_t original);

/* After set_up_rules of a league class: the promotion and relegation places of the season. */
void season_sizes_rules(uint32_t obj);

/* 1 in a season game with the size engine on (RECOMP_LEAGUE_SIZES=off turns it off). */
int season_sizes_on(void);

/* The most earlier starts of 7 days of a file's date template: 13 for the Brazilian Série A and B, else
 * SEASON_TEMPLATE_EARLIER (season_sizes_bra.c). */
int season_sizes_bra_earlier(const char *file);
/* 0.7.4 slice 21: the dates that the template keeps free for a second stage after the table (0: none). */
int season_sizes_bra_extra(uint32_t obj, const char *file);

/* After the places of season_sizes_rules, with the size engine on. */
void season_sizes_bra_rules(uint32_t obj, const char *file);

/* The meetings that the table of a league plays in a season, from the row's meetings. */
int season_sizes_asia_meetings(const char *file, int season, int meetings);

/* The most earlier starts of 7 days of the K League's date template (17, season_sizes_asia_rows.c); 0 for any other
 * file. */
int season_sizes_asia_earlier(const char *file);

/* After the places of season_sizes_rules, with the size engine on. */
void season_sizes_asia_rules(uint32_t obj, const char *file);

/* The places of Japan and Finland that the rows decide. */
int season_places_jap_cross(int season);
int season_places_jap_grows(int season, int direct);
/* 1 when a club of the databases played in the K League (the clubs of the rules table's lists, 2001 to 2026, with
 * their earlier names); no university, school, academy or city hall side. */
int season_places_kor_club(const char *name);
int season_places_jap_j2_down(int edition);
int season_places_fin_no_playoff(int edition);

/* After the class's rules of the Veikkausliiga: no relegation play-off place in a season with none (season_sizes_fin.c). */
void season_sizes_fin_rules(uint32_t obj, const char *file);

/* The season of the rules row of a league's edition (+0x40) of a year: the row whose real season begins with the year
 * (row Y first, then row Y - 1, the row of a calendar-year league), else the year. */
int season_sizes_edition(const char *file, int year);

/* The club count of a division of a league class in the row of the edition of a season. */
int season_sizes_clubs(const char *file, int season);

/* The Croatian South (season_sizes_cro.c, open item 255). */
void season_sizes_cro_rules(uint32_t obj, const char *file);
void season_sizes_cro_loaded(void);
int season_sizes_cro_behind(uint32_t comp, int year);
uint32_t season_sizes_gre_lower_record(void);
int season_sizes_gre_lower(uint32_t record);
int season_sizes_cro_south_before(uint32_t comp, int season);
void season_sizes_cro_new_game(int start);
int season_sizes_cro_empty(uint32_t obj, const char *file, int season);

/* The source files of the league classes of tools/recomp/league_sizes.py (season_size_wraps.c). */
extern const char *const season_size_files[];
extern const int season_size_file_count;
extern const int season_size_caps[];         /* the largest count of each file, 0: the class counts its data */
extern const int season_size_floors[];       /* the smallest count, 0: none (a cup of the nation needs it) */
extern const int season_size_fixed[];        /* the count whose exchange stays the class's, 0: none (FIXED_EXCHANGE) */

/* 1 in a season game with the sizes on (not RECOMP_LEAGUE_SIZES=off): the cups of season_cup_sizes_uk.c. */
int season_sizes_on(void);

/* 1 for League Two. */
int season_sizes_eng_below(const char *file);

/* The grown classes of tools/recomp/league_sizes.py GROWN. */
typedef struct {
    const char *file;
    int held;               /* the rows that the class allocates (its largest original count) */
    int cap;                /* the largest count of its rows */
    int mode;               /* SEASON_TEMPLATE_SHUFFLED, _SEQUENTIAL or _MIRRORED (league_next_schedule_round
                             * 0x68a030), or _HALVES (the class makes its own templates,
                             * season_sizes_arg.h). */
} SeasonGrown;
extern const SeasonGrown season_grown[];
extern const int season_grown_count;

/* 1 when a division of file's class plays with fewer clubs than its row (a size-table class with a cap and no floor,
 * with the sizes on): the club moves of a new game then take no reserve side for it (D12). */
int season_sizes_plays_short(const char *file);

/* The row's count of a season for a grown class that counts the clubs of its data. */
int season_sizes_data_clubs(const char *file, int season);

/* The relegation places ("down") of the row of the object's edition, the direct places of the research; -1 with the
 * sizes off or no count (gap 43, season_sizes_irl.c). */
int season_sizes_row_down(uint32_t obj, const char *file);

/* The promotion places. */
int season_sizes_row_up(uint32_t obj, const char *file);

/* The play-off code of the row of the object's edition. */
const char *season_sizes_row_playoffs(uint32_t obj, const char *file);
const char *season_sizes_row_playoffs_text(uint32_t obj, const char *file);

/* Item 251 (season_sizes_irl.c): in the set_up_rules wrap of IrePrm and IreFirst, the season's play-off between the
 * divisions; and 1 when the create_table of an Irish class takes n clubs. */
void season_sizes_irl_rules(uint32_t obj, const char *file);
int season_sizes_irl_takes(const char *file, int n);

/* Items 271 and 272. */
void season_sizes_nir_rules(uint32_t obj, const char *file);
uint32_t season_sizes_nation_lower(const char *file);
int season_sizes_in_nation_lower(uint32_t record);
/* The relegation places that the size step will use for a lowest division with a nation's lower division: the row's
 * places as far as that division's clubs can replace them (as a lone division), -1 with changing rules off. */
int season_sizes_lower_shown(uint32_t obj, const char *file);

/* After create_schedule of a grown class. */
void season_sizes_schedule(uint32_t obj, int stage, uint32_t count_at);

/* 1 when the date template of a grown league object this edition is the engine's (a season game with the sizes on,
 * and the template had room for the count): its +0x3c then holds the meetings of the row (slice 13. */
int season_sizes_planned(uint32_t obj);

/* The meetings of a class that sets them by its count in create_table (slice 13, season_sizes_irl.c. */
int season_sizes_irl_class_meetings(const char *file, int n, int row_meetings);

/* The season of the rules row of a league object this edition (the row of the start season with changing rules off),
 * or -1. */
int season_sizes_row_season(uint32_t obj, const char *file);

/* Runs the size step of the pairs that the chains have noted now (season_divisions.c gre_swap). trigger: a league of
 * those pairs that has not made its new table. */
void season_sizes_step_now(uint32_t trigger);

/* The dates of a split league after its split. */
uint32_t season_sizes_split_dates(uint32_t obj, int meetings, int *count, uint32_t *code);

/* The periods of the Eerste Divisie and the Belgian Second Division. */
void season_periods_winners(uint32_t obj);
uint32_t season_periods_played_target(uint32_t obj, uint32_t original);

/* The row of the Belgian Second Division that the third tier's promotion play-off takes: the count less 3, row 15 in
 * the base game (slice 10, season_sizes_bel.c). */
int season_sizes_bel_third_row(uint32_t second);

/* A template of `rounds` dates from the class's `have` dates at old (D4, D5; season_template_plan in `mode`), in a
 * new block of the game's heap; 0 when the plan has no room (the log says why). */
uint32_t season_sizes_build_template(uint32_t obj, const char *file, uint32_t old, int have, int rounds, int mode);

/* The club count of a grown league this edition (the clubs of its division up to its cap), 0 outside a season game
 * with the sizes on. */
int season_sizes_count(uint32_t obj);
/* 1 when a human manages the club. */
int season_sizes_is_human(uint32_t club);

/* The objects whose template had no room this edition (D4) keep the class's count and form: on 1 marks the object, 0
 * clears it; season_sizes_kept gives the mark of the object's edition. */
void season_sizes_keep(uint32_t obj, int on);
int season_sizes_kept(uint32_t obj);

/* The game's malloc 0x944e46 (cleared) and free 0x9452ca. */
uint32_t season_sizes_game_malloc(uint32_t size);
void season_sizes_game_free(uint32_t p);

/* The size step of a division pair that a class's own chain moves (not league_promote_and_relegate 0x689c80): the
 * Argentine Primera and second division (ArgPrm::process_promotion_relegation_chain 0x4067f0). */
void season_sizes_step_note(uint32_t upper, uint32_t lower);
/* Item 286: the size step of this season change takes this club into no division: it has just gone down. */
void season_sizes_step_bar(uint32_t club);

/* The name of a period stage id that the original does not know (gap 33, season_sizes_periods.c), or NULL. */
const char *season_sizes_period_name(int id, int abbreviated);

#endif
