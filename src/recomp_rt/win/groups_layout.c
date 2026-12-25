/* Attribute groups (#43): the layout of the profile's attribute table (groups_layout.h). */
#include "groups_layout.h"

#include <stddef.h>
#include <string.h>

/* The groups of each column, as cells ended by -1. */
static const int outfield[GROUP_COLUMNS][GROUP_ROWS + 1] = {
    {CELL_HEAD_TECHNICAL, ATTR_CROSSING, ATTR_DRIBBLING, ATTR_FINISHING, ATTR_HEADING, ATTR_LONG_SHOTS,
     ATTR_MARKING, ATTR_PASSING, ATTR_SET_PIECES, ATTR_TACKLING, ATTR_TECHNIQUE, -1},
    {CELL_HEAD_MENTAL, ATTR_AGGRESSION, ATTR_ANTICIPATION, ATTR_BRAVERY, ATTR_CREATIVITY, ATTR_DECISIONS,
     ATTR_DETERMINATION, ATTR_FLAIR, ATTR_INFLUENCE, ATTR_OFF_THE_BALL, ATTR_POSITIONING, ATTR_TEAMWORK,
     ATTR_WORK_RATE, -1},
    {CELL_HEAD_PHYSICAL, ATTR_ACCELERATION, ATTR_AGILITY, ATTR_BALANCE, ATTR_JUMPING, ATTR_PACE, ATTR_STAMINA,
     ATTR_STRENGTH, CELL_FOOT, CELL_FORM, CELL_MORALE, CELL_CONDITION, CELL_ON_LOAN, -1},
};

/* A goalkeeper: one Goalkeeping group that also holds Set Pieces and Technique.
 * */
static const int keeper_first[GROUP_ROWS + 1] = {CELL_HEAD_GOALKEEPING, ATTR_HANDLING, ATTR_REFLEXES,
    CELL_ONE_ON_ONES, CELL_CONSISTENCY, ATTR_PASSING, ATTR_SET_PIECES, ATTR_TECHNIQUE, -1};

/* The one list of hidden attributes (issue 301), in the two parts that every view uses: the player data and the
 * personality of the staff record, each in alphabetical order of their names. */
static const int hidden_part[] = {CELL_IMPORTANT_MATCHES, CELL_CONSISTENCY, CELL_CORNERS, CELL_DIRTINESS,
    CELL_INJURY_PRONENESS, CELL_NATURAL_FITNESS, CELL_ONE_ON_ONES, CELL_PENALTIES, CELL_VERSATILITY, -1};
static const int personality_part[] = {CELL_ADAPTABILITY, CELL_AMBITION, CELL_LOYALTY, CELL_PRESSURE,
    CELL_PROFESSIONALISM, CELL_SPORTSMANSHIP, CELL_TEMPERAMENT, -1};

const char *groups_heading(int cell)
{
    switch (cell) {
    case CELL_HEAD_GOALKEEPING: return "Goalkeeping";
    case CELL_HEAD_TECHNICAL: return "Technical";
    case CELL_HEAD_MENTAL: return "Mental";
    case CELL_HEAD_PHYSICAL: return "Physical";
    case CELL_HEAD_HIDDEN: return "Hidden";
    case CELL_HEAD_PERSONALITY: return "Personality";
    default: return NULL;
    }
}

const char *groups_hidden_name(int cell)
{
    switch (cell) {
    case CELL_ONE_ON_ONES: return "One On Ones";
    case CELL_CONSISTENCY: return "Consistency";
    case CELL_INJURY_PRONENESS: return "Injury Proneness";
    case CELL_ADAPTABILITY: return "Adaptability";
    case CELL_AMBITION: return "Ambition";
    case CELL_LOYALTY: return "Loyalty";
    case CELL_IMPORTANT_MATCHES: return "Big Matches";
    case CELL_NATURAL_FITNESS: return "Natural Fitness";
    case CELL_PROFESSIONALISM: return "Professionalism";
    case CELL_PRESSURE: return "Pressure";
    case CELL_TEMPERAMENT: return "Temperament";
    case CELL_SPORTSMANSHIP: return "Sportsmanship";
    case CELL_VERSATILITY: return "Versatility";
    case CELL_DIRTINESS: return "Dirtiness";
    case CELL_CORNERS: return "Corners";
    case CELL_PENALTIES: return "Penalties";
    default: return NULL;
    }
}

/* The bytes. */
int groups_hidden_source(int cell, int *where, int *offset)
{
    static const struct { int cell, where, offset; } t[] = {
        {CELL_ONE_ON_ONES, 2, 0x35}, {CELL_CONSISTENCY, 0, 0x21}, {CELL_INJURY_PRONENESS, 0, 0x2d},
        {CELL_IMPORTANT_MATCHES, 0, 0x2c}, {CELL_NATURAL_FITNESS, 0, 0x34}, {CELL_VERSATILITY, 0, 0x42},
        {CELL_DIRTINESS, 0, 0x25}, {CELL_ADAPTABILITY, 1, 0x56}, {CELL_AMBITION, 1, 0x57}, {CELL_LOYALTY, 1, 0x59},
        {CELL_PRESSURE, 1, 0x5a}, {CELL_PROFESSIONALISM, 1, 0x5b}, {CELL_SPORTSMANSHIP, 1, 0x5c},
        {CELL_TEMPERAMENT, 1, 0x5d}, {CELL_CORNERS, 0, 0x22}, {CELL_PENALTIES, 2, 0x38}};
    for (size_t i = 0; i < sizeof t / sizeof t[0]; i++)
        if (t[i].cell == cell) {
            *where = t[i].where;
            *offset = t[i].offset;
            return 1;
        }
    return 0;
}

/* The positions text 0x53ee50 adds a position when its rating is at least a threshold. */
int groups_is_keeper(const signed char ratings[GROUP_RATINGS])
{
    int keeper = ratings[0];
    if (keeper >= 15) return 1;
    if (keeper < 10) return 0;
    for (int i = 1; i < GROUP_RATINGS; i++)
        if (i != 5 && ratings[i] > keeper) return 0;
    return 1;
}

void groups_layout(int keeper, int hidden, GroupLayout *out)
{
    memset(out, 0, sizeof *out);
    for (int c = 0; c < GROUP_COLUMNS; c++) {
        const int *src = keeper && c == 0 ? keeper_first : outfield[c];
        int to = 0;
        for (int r = 0; src[r] >= 0; r++) {
            if (!hidden && (src[r] == CELL_ONE_ON_ONES || src[r] == CELL_CONSISTENCY)) continue;
            out->cell[c][to++] = src[r];
        }
    }
}

void groups_layout_original(GroupLayout *out)
{
    memset(out, 0, sizeof *out);
    for (int c = 0; c < GROUP_COLUMNS; c++)
        for (int r = 0; r < GROUP_TABLE_ROWS; r++) out->cell[c][r] = CELL_TABLE + c * GROUP_TABLE_ROWS + r;
}

/* A part of the hidden list into column c from row r, after its heading when heading is not 0. */
static void put_part(GroupLayout *out, int c, int heading, const int *part, int skip_keeper)
{
    int r = 0;
    if (heading) out->cell[c][r++] = heading;
    for (int i = 0; part[i] >= 0; i++) {
        if (skip_keeper && (part[i] == CELL_ONE_ON_ONES || part[i] == CELL_CONSISTENCY)) continue;
        out->cell[c][r++] = part[i];
    }
}

void groups_layout_hidden(int keeper, int page, int grouped, GroupLayout *out)
{
    if (grouped) groups_layout(keeper, 1, out);
    else groups_layout_original(out);
    if (page) {
        memset(out->cell[0], 0, sizeof out->cell[0]);
        memset(out->cell[1], 0, sizeof out->cell[1]);
        put_part(out, 0, CELL_HEAD_HIDDEN, hidden_part, 0);
        put_part(out, 1, CELL_HEAD_PERSONALITY, personality_part, 0);
    }
    out->cell[0][GROUP_ROWS - 1] = page ? CELL_BUTTON_ATTRIBUTES : CELL_BUTTON_HIDDEN;
}

void groups_layout_column(int keeper, int page, int grouped, GroupLayout *out)
{
    if (grouped) groups_layout(keeper, 1, out);
    else groups_layout_original(out);
    out->fourth = 1;
    if (page) put_part(out, 3, grouped ? CELL_HEAD_PERSONALITY : 0, personality_part, 0);
    else put_part(out, 3, grouped ? CELL_HEAD_HIDDEN : 0, hidden_part, grouped && keeper);
    out->cell[3][GROUP_ROWS - 3] = page ? CELL_BUTTON_COLUMN_HIDDEN : CELL_BUTTON_PERSONALITY;
}

const char *groups_button(int cell)
{
    return cell == CELL_BUTTON_HIDDEN ? "Hidden attributes" : cell == CELL_BUTTON_ATTRIBUTES ? "All attributes"
        : cell == CELL_BUTTON_PERSONALITY ? "Personality" : cell == CELL_BUTTON_COLUMN_HIDDEN ? "Hidden" : NULL;
}
