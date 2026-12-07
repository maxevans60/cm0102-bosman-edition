/* Attribute groups (#43): the layout of the attribute table of the player profile, without game memory,
 * so that tests/groups/test_groups.c can test it (spec 2026-10-15-features-0.4.0, Q122 to Q129). */
#ifndef RECOMP_GROUPS_LAYOUT_H
#define RECOMP_GROUPS_LAYOUT_H

#define GROUP_COLUMNS 3
#define GROUP_COLUMNS_MAX 4      /* the fourth column of hidden_attributes = column (issue 232) */
#define GROUP_ROWS 13            /* the rows of a column with heading rows (the original has 12) */

/* The kinds of cell. 1 to 31 are the attribute numbers of the game's getter (names: 0x5428a0), in
 * alphabetical order of their English names. */
enum {
    CELL_BLANK = 0,
    ATTR_ACCELERATION = 1, ATTR_AGGRESSION, ATTR_AGILITY, ATTR_ANTICIPATION, ATTR_BALANCE, ATTR_BRAVERY,
    ATTR_CREATIVITY, ATTR_CROSSING, ATTR_DECISIONS, ATTR_DETERMINATION, ATTR_DRIBBLING, ATTR_FINISHING,
    ATTR_FLAIR, ATTR_HANDLING, ATTR_HEADING, ATTR_INFLUENCE, ATTR_JUMPING, ATTR_LONG_SHOTS, ATTR_MARKING,
    ATTR_OFF_THE_BALL, ATTR_PACE, ATTR_PASSING, ATTR_POSITIONING, ATTR_REFLEXES, ATTR_SET_PIECES,
    ATTR_STAMINA, ATTR_STRENGTH, ATTR_TACKLING, ATTR_TEAMWORK, ATTR_TECHNIQUE, ATTR_WORK_RATE,
    /* The five rows that the original adds after the sorted attributes, in its order. */
    CELL_FOOT = 32, CELL_FORM, CELL_MORALE, CELL_CONDITION, CELL_ON_LOAN,
    /* Heading rows. */
    CELL_HEAD_GOALKEEPING, CELL_HEAD_TECHNICAL, CELL_HEAD_MENTAL, CELL_HEAD_PHYSICAL,
    /* Goalkeeper attributes of the player data that the original does not show (Max, 2026-10-21). */
    CELL_ONE_ON_ONES, CELL_CONSISTENCY,
    /* The hidden attributes of the option hidden_attributes (0.8.0 slice 21, issue 122), as the groups_layout_hidden
     * list holds them. Consistency (above) is one of them for an outfield player. */
    CELL_INJURY_PRONENESS, CELL_ADAPTABILITY, CELL_AMBITION, CELL_LOYALTY, CELL_IMPORTANT_MATCHES,
    CELL_NATURAL_FITNESS, CELL_PROFESSIONALISM, CELL_PRESSURE, CELL_TEMPERAMENT, CELL_SPORTSMANSHIP,
    CELL_VERSATILITY, CELL_DIRTINESS, CELL_HEAD_HIDDEN, CELL_HEAD_PERSONALITY,
    /* The button cells of the two pages. */
    CELL_BUTTON_HIDDEN, CELL_BUTTON_ATTRIBUTES,
    /* Two more hidden attributes of the player data, for the fourth column (issue 232). */
    CELL_CORNERS, CELL_PENALTIES,
    /* The game's own cells in its table order (issue 227): CELL_TABLE + i is cell i of the build's table, which holds
     * the 31 attributes sorted by name in the chosen language, then the five rows. */
    CELL_TABLE
};

#define GROUP_TABLE_CELLS 36     /* the cells of the game's table */
#define GROUP_TABLE_ROWS 12      /* the original shares them out over three columns of 12 */

typedef struct {
    int cell[GROUP_COLUMNS_MAX][GROUP_ROWS];   /* blank cells fill each column to its rows */
    int fourth;                                /* 1 when the fourth column is in use (groups_layout_column) */
} GroupLayout;

/* Fills out for a goalkeeper (keeper 1) or an outfield player. Every column has its heading rows, in
 * classic mode too (Q125). */
void groups_layout(int keeper, GroupLayout *out);

/* The original's layout (issue 227): the game's 36 cells in table order, 12 in each column, and the last row of each
 * column blank. */
void groups_layout_original(GroupLayout *out);

/* The two pages of the option hidden_attributes. Page 0 is the base layout with a button in the last cell of the
 * first column, which is free. Page 1 has the hidden attributes in the first two columns (Hidden and Personality), the
 * button back in the same cell, and the third column of the base layout. The base layout is groups_layout when
 * grouped (the option attribute_groups), else groups_layout_original (issue 227). */
void groups_layout_hidden(int keeper, int page, int grouped, GroupLayout *out);

/* The option hidden_attributes = column (issue 232): the base layout (groups_layout when grouped, else
 * groups_layout_original) and a fourth column with eleven hidden attributes in alphabetical order of their names in the
 * column (groups_column_name), from Adaptability to Versatility. When grouped the column starts with the heading Hidden, and a goalkeeper's column leaves out One On
 * Ones and Consistency, which his Goalkeeping group shows. The last row of the fourth column stays blank in both
 * layouts: On Loan, the last cell of the third column, draws its text over it. No button. */
void groups_layout_column(int keeper, int grouped, GroupLayout *out);

/* The name of a cell of the fourth column: Big Matches for Important Matches, which is too wide for a column of four,
 * else groups_hidden_name. */
const char *groups_column_name(int cell);

/* The text of a button cell, or NULL for any other cell. */
const char *groups_button(int cell);

/* Where the value of a hidden attribute cell is: *where 0 the player data (the byte at +*offset), 1 the staff
 * record (+*offset), 2 the player data and converted to a rating as One On Ones. Returns 0 for any other cell. */
int groups_hidden_source(int cell, int *where, int *offset);

/* The position ratings of the player data that the positions text reads, +0x0f to +0x15 (1 to 20):
 * goalkeeper, sweeper, defender, defensive midfielder, midfielder, attacking midfielder, attacker. */
#define GROUP_RATINGS 7

/* 1 when the positions text of the player data starts with the goalkeeper, as the profile and the squad list
 * show it, in every language (database_format_player_positions 0x53ee50, style 1). ratings holds the bytes
 * +0x0f to +0x15 of the player data. */
int groups_is_keeper(const signed char ratings[GROUP_RATINGS]);

/* The text of a heading cell, or NULL for any other cell. */
const char *groups_heading(int cell);

/* The name of a hidden attribute cell (CELL_ONE_ON_ONES to CELL_DIRTINESS, CELL_CORNERS, CELL_PENALTIES), or NULL for
 * any other cell. */
const char *groups_hidden_name(int cell);

#endif
