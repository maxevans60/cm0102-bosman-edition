/* Attribute groups (#43): the layout of the profile's attribute table (groups_layout.h). */
#include "groups_layout.h"

#include <stddef.h>
#include <string.h>

/* The groups of each column, as cells ended by -1. Inside a group the attributes are in alphabetical
 * order, the five rows of the original stay in its order after Physical (Q122, Q124). */
static const int outfield[GROUP_COLUMNS][GROUP_ROWS + 1] = {
    {CELL_HEAD_TECHNICAL, ATTR_CROSSING, ATTR_DRIBBLING, ATTR_FINISHING, ATTR_HEADING, ATTR_LONG_SHOTS,
     ATTR_MARKING, ATTR_PASSING, ATTR_SET_PIECES, ATTR_TACKLING, ATTR_TECHNIQUE, -1},
    {CELL_HEAD_MENTAL, ATTR_AGGRESSION, ATTR_ANTICIPATION, ATTR_BRAVERY, ATTR_CREATIVITY, ATTR_DECISIONS,
     ATTR_DETERMINATION, ATTR_FLAIR, ATTR_INFLUENCE, ATTR_OFF_THE_BALL, ATTR_POSITIONING, ATTR_TEAMWORK,
     ATTR_WORK_RATE, -1},
    {CELL_HEAD_PHYSICAL, ATTR_ACCELERATION, ATTR_AGILITY, ATTR_BALANCE, ATTR_JUMPING, ATTR_PACE, ATTR_STAMINA,
     ATTR_STRENGTH, CELL_FOOT, CELL_FORM, CELL_MORALE, CELL_CONDITION, CELL_ON_LOAN, -1},
};

/* A goalkeeper: one Goalkeeping group that also holds Set Pieces and Technique (Max, 2026-10-21: no
 * Technical group). Crossing, Dribbling, Finishing, Heading, Long Shots, Marking and Tackling are not shown
 * (Q129). One On Ones and Consistency come from the player data, which the original does not show (Max,
 * 2026-10-21). */
static const int keeper_first[GROUP_ROWS + 1] = {CELL_HEAD_GOALKEEPING, ATTR_HANDLING, ATTR_REFLEXES,
    CELL_ONE_ON_ONES, CELL_CONSISTENCY, ATTR_PASSING, ATTR_SET_PIECES, ATTR_TECHNIQUE, -1};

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
    case CELL_IMPORTANT_MATCHES: return "Important Matches";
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

/* The bytes: the player data (record +0x61 of the staff) at the offsets of the editor's field order, and the staff
 * record's eight personality bytes, which follow the order of the editor's fields (Adaptability +0x56, Ambition
 * +0x57, Determination +0x58 as the getter 0x543540 reads it, Loyalty +0x59, Pressure +0x5a, Professionalism +0x5b,
 * Sportsmanship +0x5c, Temperament +0x5d; the daily AWOL pass 0x4190d0 reads +0x5b and +0x57 as the training
 * attitude). docs/research/2026-12-02-hidden-attributes-0.8.0.md. */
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

/* The positions text 0x53ee50 adds a position when its rating is at least a threshold. The threshold starts at
 * 15 (0x53ef62). The goalkeeper (+0x0f) comes first (0x53ef9e). The others that add text are the sweeper
 * (+0x10, 0x53f0b0), the defender (+0x11, 0x53f1c2), the defensive midfielder (+0x12, 0x53f2d4), the midfielder
 * (+0x13, alone or with the attacking midfielder, 0x53f3af and 0x53f496) and the attacker (+0x15, 0x53f5a8).
 * The attacking midfielder alone adds no text. When the goalkeeper rating is below the threshold (0x53f7b1),
 * the text is empty and the threshold is 10 or more, the threshold goes down by 1 and the text is made again
 * (0x53f7b9..0x53f7da). So the text starts with the goalkeeper when his rating is 15 or more, or when it is
 * 10 or more and no other position of the text has a higher rating. */
int groups_is_keeper(const signed char ratings[GROUP_RATINGS])
{
    int keeper = ratings[0];
    if (keeper >= 15) return 1;
    if (keeper < 10) return 0;
    for (int i = 1; i < GROUP_RATINGS; i++)
        if (i != 5 && ratings[i] > keeper) return 0;
    return 1;
}

void groups_layout(int keeper, GroupLayout *out)
{
    memset(out, 0, sizeof *out);
    for (int c = 0; c < GROUP_COLUMNS; c++) {
        const int *src = keeper && c == 0 ? keeper_first : outfield[c];
        for (int r = 0; src[r] >= 0; r++) out->cell[c][r] = src[r];
    }
}

void groups_layout_original(GroupLayout *out)
{
    memset(out, 0, sizeof *out);
    for (int c = 0; c < GROUP_COLUMNS; c++)
        for (int r = 0; r < GROUP_TABLE_ROWS; r++) out->cell[c][r] = CELL_TABLE + c * GROUP_TABLE_ROWS + r;
}

void groups_layout_hidden(int keeper, int page, int grouped, GroupLayout *out)
{
    static const int hidden[] = {CELL_HEAD_HIDDEN, CELL_CONSISTENCY, CELL_DIRTINESS, CELL_IMPORTANT_MATCHES,
        CELL_INJURY_PRONENESS, CELL_NATURAL_FITNESS, CELL_ONE_ON_ONES, CELL_VERSATILITY, -1};
    static const int personality[] = {CELL_HEAD_PERSONALITY, CELL_ADAPTABILITY, CELL_AMBITION, CELL_LOYALTY,
        CELL_PRESSURE, CELL_PROFESSIONALISM, CELL_SPORTSMANSHIP, CELL_TEMPERAMENT, -1};
    if (grouped) groups_layout(keeper, out);
    else groups_layout_original(out);
    if (page) {
        memset(out->cell[0], 0, sizeof out->cell[0]);
        memset(out->cell[1], 0, sizeof out->cell[1]);
        for (int r = 0; hidden[r] >= 0; r++) out->cell[0][r] = hidden[r];
        for (int r = 0; personality[r] >= 0; r++) out->cell[1][r] = personality[r];
    }
    out->cell[0][GROUP_ROWS - 1] = page ? CELL_BUTTON_ATTRIBUTES : CELL_BUTTON_HIDDEN;
}

void groups_layout_column(int keeper, int grouped, GroupLayout *out)
{
    static const int column[] = {CELL_ADAPTABILITY, CELL_IMPORTANT_MATCHES, CELL_CONSISTENCY, CELL_CORNERS,
        CELL_DIRTINESS, CELL_INJURY_PRONENESS, CELL_LOYALTY, CELL_NATURAL_FITNESS, CELL_ONE_ON_ONES,
        CELL_PENALTIES, CELL_VERSATILITY, -1};
    if (grouped) groups_layout(keeper, out);
    else groups_layout_original(out);
    out->fourth = 1;
    int r = 0;
    if (grouped) out->cell[3][r++] = CELL_HEAD_HIDDEN;
    for (int i = 0; column[i] >= 0; i++) {
        if (grouped && keeper && (column[i] == CELL_ONE_ON_ONES || column[i] == CELL_CONSISTENCY)) continue;
        out->cell[3][r++] = column[i];
    }
}

const char *groups_column_name(int cell)
{
    return cell == CELL_IMPORTANT_MATCHES ? "Big Matches" : groups_hidden_name(cell);
}

const char *groups_button(int cell)
{
    return cell == CELL_BUTTON_HIDDEN ? "Hidden attributes" : cell == CELL_BUTTON_ATTRIBUTES ? "All attributes" : NULL;
}
