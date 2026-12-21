/* The reader of the settings file (options.h). */
#include "options.h"
#include "../host.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { KIND_SWITCH, KIND_TEXT, KIND_ENUM } Kind;

typedef struct {
    const char *name;
    Kind kind;
    const char *def;           /* the default, as written in the file */
    const char *values;        /* KIND_ENUM: the values, separated by "|" */
    int tab;                   /* the tab of its Options box row: 1 Graphics, 2 Game, 3 Network, 4 Squads, 5 Rules; 0 none */
    const char *label;         /* the label of its row (or the name of the screen that sets it) */
    const char *desc;          /* what it does (options_description) */
} OptionDef;

static const OptionDef defs[OPT_COUNT] = {
    [OPT_DISPLAY] = {"display", KIND_ENUM, "widescreen", "widescreen|classic", 1, "Display mode",
        "Widescreen draws the game at 1280x800, classic at 800x600. Applies at the next start."},
    [OPT_SPACE_TO_CONTINUE] = {"space_to_continue", KIND_SWITCH, "on", NULL, 2, "Space to continue",
        "The space bar presses Continue Game."},
    [OPT_SHORTCUTS] = {"shortcuts", KIND_SWITCH, "on", NULL, 2, "Shortcut keys",
        "Adds keys for Back, for closing a popup, for full screen and N for the next unread news. N does not work for a joiner of a network game."},
    [OPT_SHARP_PICTURE] = {"sharp_picture", KIND_SWITCH, "on", NULL, 1, "Sharp picture",
        "Keeps text crisp and even when the picture fills the window. Off gives a smoother, softer picture."},
    [OPT_SAVE_FOLDER] = {"save_folder", KIND_TEXT, "", NULL, 2, "Save folder",
        "For saves, tactics, training and databases. Empty: a new install uses Documents. Applies at the next start."},
    [OPT_SOUND] = {"sound", KIND_SWITCH, "on", NULL, 1, "All sound",
        "Off mutes the game. With it on, the game's own Sound setting still applies. Applies at the next start."},
    [OPT_CLICKABLE_NAMES] = {"clickable_names", KIND_SWITCH, "on", NULL, 2, "Clickable names",
        "Click a player or club name to open its profile."},
    [OPT_ATTRIBUTE_COLOURS] = {"attribute_colours", KIND_ENUM, "bosman", "off|bosman|classic", 1, "Attribute colours",
        "Bosman colours attribute numbers in four bands, red, amber, light green and bright green. Classic goes from dark red for 20 to grey for 1. Off gives no colours."},
    [OPT_FASTER_DAYS] = {"faster_days", KIND_SWITCH, "on", NULL, 2, "Faster holidays",
        "Days pass faster while you are on holiday."},
    [OPT_MATCH_COLUMNS] = {"match_columns", KIND_SWITCH, "on", NULL, 1, "Match columns",
        "Shows position, condition and match rating together on the match screens in widescreen, and position beside condition in the Condition view of the tactics screen."},
    [OPT_REMEMBER_WINDOW] = {"remember_window", KIND_SWITCH, "on", NULL, 1, "Keep window",
        "Opens the window with the size, place and full screen state that it had when you last quit."},
    [OPT_SAVE_BACKUPS] = {"save_backups", KIND_SWITCH, "on", NULL, 2, "Save backups",
        "Keeps the last three copies of each save in the folder backups next to the saves."},
    [OPT_CONDITION_COLOURS] = {"condition_colours", KIND_SWITCH, "on", NULL, 1, "Condition colours",
        "Colours condition percentages and morale words red, amber or green."},
    [OPT_DATABASE] = {"database", KIND_ENUM, "3.9.60", "3.9.68|3.9.60|3.9.65", 0, "Database",
        "The data set of a new game: 3.9.60, 3.9.65, 3.9.68 or folder:<name> for a folder in Databases. The Choose Season screen sets it."},
    [OPT_SQUAD_VIEWS] = {"squad_views", KIND_SWITCH, "on", NULL, 2, "Team views",
        "Adds Team views (best XI, squad depth, compare players) to the Assistant drop-down of a squad screen, and the polygon to the comparison of two players."},
    [OPT_ATTRIBUTE_GROUPS] = {"attribute_groups", KIND_SWITCH, "on", NULL, 1, "Attribute groups",
        "Shows the attributes of the player profile in Technical, Mental and Physical groups."},
    [OPT_FOREIGN_COLOURS] = {"foreign_colours", KIND_SWITCH, "on", NULL, 1, "Foreign colours",
        "Shows in light violet the players who count against the foreign player limit of the club's next match, on the squad and tactics screens."},
    [OPT_FULL_PLAYER_SEARCH] = {"full_player_search", KIND_SWITCH, "off", NULL, 2, "Full player search",
        "The player search lists every player, also players that your manager does not know. Applies from the next game day."},
    [OPT_CHANGING_RULES] = {"changing_rules", KIND_SWITCH, "on", NULL, 2, "Changing rules",
        "The rules of each league and cup change each July as a new game moves through the seasons. This is the default of a new game, and each game keeps the value it started with."},
    /* 0.6.0 slice 13: the Choose Season screen writes it together with database. */
    [OPT_SEASON] = {"season", KIND_ENUM, "2001/02",
        "2001/02|2002/03|2003/04|2004/05|2005/06|2006/07|2007/08|2008/09|2009/10|2010/11|2011/12|2012/13|2013/14|2014/15|2015/16|2016/17|2017/18|2018/19|2019/20|2020/21|2021/22|2022/23|2023/24|2024/25|2025/26|2026/27", 0, "Season",
        "The season of a new game, 2001/02 to 2026/27. The Choose Season screen sets it."},
    /* 0.7.0 slice 4: read at each lobby request (net_lobby.c). */
    [OPT_ONLINE_PLAY] = {"online_play", KIND_SWITCH, "on", NULL, 3, "Online play",
        "Shows online games in the game list and lists a network game that you host online. Off shows LAN games only and never contacts the online service."},
    /* 0.7.0 slice 6 (Q38): the Network tab of the Options box sets it; the join check reads it (net_lobby.c). */
    [OPT_GAME_PASSWORD] = {"game_password", KIND_TEXT, "", NULL, 3, "Game password",
        "The password that a human manager types to join a network game that you host. Empty means no password."},
    /* 0.7.3 slice 13 (issue 140): read at each new number (squad_numbers.c). */
    [OPT_SQUAD_NUMBERS_99] = {"squad_numbers_99", KIND_SWITCH, "off", NULL, 4, "Numbers 1 to 99",
        "A new game keeps database squad numbers from 51 to 99, and a signing gets a number up to 99 when 1 to 50 are taken. In a network game the host's setting applies."},
    /* 0.8.0 slice 15 (issue 123): read when a squad list is built (star_players.c). */
    [OPT_STAR_PLAYERS] = {"star_players", KIND_SWITCH, "on", NULL, 4, "Star players",
        "A star beside the three best players of a squad list, by the best XI rating from the attributes that your manager can see. It changes no game decision."},
    /* 0.8.5 (issue 249): read when a squad list is built (star_players.c). */
    [OPT_STAR_STYLE] = {"star_style", KIND_ENUM, "star", "star|asterisk", 4, "Star style",
        "Asterisk marks your own three best players with a white * after the name, as the original marks other clubs, and computer clubs show no star. Needs Star players on."},
    /* 0.8.0 slice 30 (issues 218, 222): read at each use. */
    [OPT_ANY_CLUB_FINANCES] = {"any_club_finances", KIND_SWITCH, "on", NULL, 2, "Any club finances",
        "Shows the finances of any club on its Info page. The club of another human manager stays private. It changes no money."},
    [OPT_PAUSE_MINOR_INJURY] = {"pause_minor_injury", KIND_SWITCH, "off", NULL, 2, "Pause on injury",
        "After a minor injury of one of your players, the match pauses at the next stop in play and opens your tactics."},
    /* 0.8.0 slice 20 (issues 75, 108, 79): display and planning views only. */
    [OPT_POSITION_COLOURS] = {"position_colours", KIND_SWITCH, "off", NULL, 4, "Position colours",
        "Colours the positions of your first eleven and the Best XI names by fit: green for 15 or more, amber for 10 to 14, red below 10. It changes no game decision."},
    [OPT_KEY_ATTRIBUTES] = {"key_attributes", KIND_SWITCH, "off", NULL, 4, "Key attributes",
        "Shows in light cyan on the profile the key attributes of a player's main position, the ones that the assistant uses to pick a team. It shows no hidden value."},
    [OPT_PLAN_INJURED] = {"plan_injured", KIND_SWITCH, "off", NULL, 4, "Plan with injured",
        "The Best XI screen counts injured players as fit, for planning. It changes no game decision and does not change Pick best team."},
    [OPT_HIDE_GREY] = {"hide_grey", KIND_SWITCH, "off", NULL, 4, "Hide unavailable",
        "The Best XI screen leaves out players who cannot play the next match for a reason other than injury, such as a ban, a loan or a national team."},
    /* 0.8.0 slice 18 (issues 60, 82, 83, 103, 105, 118): display only, each default is today's look. */
    [OPT_TEXT_SIZE] = {"text_size", KIND_ENUM, "normal", "normal|large", 1, "Text size",
        "Large draws the text of widescreen mode about 20 percent bigger. Applies at the next start. Classic mode and the Traditional font keep their size."},
    [OPT_SIDE_BAR_TEXT] = {"side_bar_text", KIND_ENUM, "normal", "normal|large", 1, "Side bar text",
        "Large draws the items of the side bar, such as the date, Continue Game and Find, in a bigger font. Widescreen only."},
    [OPT_RATING_COLOURS] = {"rating_colours", KIND_SWITCH, "off", NULL, 1, "Rating colours",
        "Colours the match ratings of the match screens: red below 5, amber for 5 and 6, light green for 7, bright green from 8."},
    [OPT_RATING_DECIMALS] = {"rating_decimals", KIND_SWITCH, "off", NULL, 1, "Rating decimals",
        "Shows the match ratings of a match you play with one decimal, such as 5.6, on the match screens."},
    [OPT_PLAIN_BACKGROUND] = {"plain_background", KIND_SWITCH, "off", NULL, 1, "Plain background",
        "Draws a black background in place of the pictures behind the screens, so that text is easier to read."},
    [OPT_CARD_ICONS] = {"card_icons", KIND_ENUM, "normal", "normal|small", 1, "Card icons",
        "Small draws the yellow and red card boxes of the Player Ratings view of the match screen narrower."},
    [OPT_ASSIST_ICONS] = {"assist_icons", KIND_SWITCH, "off", NULL, 1, "Assist icons",
        "Adds a column to the Player Ratings view of the match screen with an A for each assist."},
    [OPT_GOAL_DIFFERENCE] = {"goal_difference", KIND_SWITCH, "off", NULL, 4, "Goal difference",
        "Adds a GD column, goals for minus goals against, to the league tables."},
    [OPT_SQUAD_COLUMNS] = {"squad_columns", KIND_ENUM, "two", "two|three", 4, "Squad columns",
        "Three lists the players of the Position(s) squad view in three columns. Widescreen only."},
    /* 0.8.0 slice 21 (issue 122): read when a profile is built (groups.c). */
    [OPT_HIDDEN_ATTRIBUTES] = {"hidden_attributes", KIND_ENUM, "off", "off|page|column", 4, "Hidden attributes",
        "Page adds a button to the profile for a second page with the attributes that the original hides. Column shows them in a fourth column, with a button for the personality ones."},
    [OPT_CLEAN_SHEETS] = {"clean_sheets", KIND_SWITCH, "off", NULL, 4, "Clean sheets",
        "Counts the clean sheets of goalkeepers from now on and shows them in a CS column of their statistics, in place of the shots on target percentage. The counts go into the save."},
    [OPT_SCOUT_RATING] = {"scout_rating", KIND_SWITCH, "off", NULL, 4, "Last scout rating",
        "Keeps the stars of the last scout report on each player from now on and shows them on the profile. The ratings go into the save."},
    /* 0.8.4 (issue 231): read when a profile is built (ability.c). */
    [OPT_SHOW_ABILITY] = {"show_ability", KIND_SWITCH, "off", NULL, 4, "Ability",
        "Shows the current and potential ability of a player, 1 to 200, after the Born line of his profile. The original shows neither."},
    /* Issue 230: read when a table is built (table_places.c). */
    [OPT_TABLE_COLOURS] = {"table_colours", KIND_SWITCH, "off", NULL, 1, "Table colours",
        "Colours the position of each club in league tables by its European, promotion, play-off or relegation place, with a line under each European group. Overall view only."},
    [OPT_STAFF_ATTRIBUTES] = {"staff_attributes", KIND_SWITCH, "off", NULL, 4, "Staff attributes",
        "Gives human managers a Profile tab with their attributes, and club chairmen a profile with their views."},
    [OPT_HIDE_INTERNATIONAL_NEWS] = {"hide_international_news", KIND_SWITCH, "off", NULL, 2, "Hide call-up news",
        "Your players' national team news is not sent, except when one gets a first cap, scores or is man of the match."},
    /* Game updates U2: read at start (update_notice.c). skip_version is written by the notice, not by a row. */
    [OPT_CHECK_UPDATES] = {"check_updates", KIND_SWITCH, "on", NULL, 3, "Check for updates",
        "Looks once a day at start for a new Bosman Edition and shows a notice on the start screen. It sends no player data. Off never contacts the project site."},
    [OPT_SKIP_VERSION] = {"skip_version", KIND_TEXT, "", NULL, 0, "Skip this version",
        "The version that Skip this version of the update notice hides. The notice then names only a newer version. Empty means none is skipped."},
    /* 0.8.7 (issues 67 and 66): read at each build of the squad and tactics screens. Only the human's own pick. */
    [OPT_SAVED_TEAMS] = {"saved_teams", KIND_SWITCH, "off", NULL, 4, "Saved teams",
        "Save the eleven, subs and captain under a name and load them from the Assistant drop-down or Tactics menu. The assistant fills the place of a player who cannot play."},
    [OPT_TACTICS_PICK] = {"tactics_pick", KIND_SWITCH, "off", NULL, 4, "Pick on tactics",
        "On the tactics screen, click a number box or shirt to pick a player for that place, or drag a name onto another row to swap two players."},
    /* 0.8.12 (issues 264 and 263). */
    [OPT_HIDE_LINKED_NEWS] = {"hide_linked_news", KIND_SWITCH, "off", NULL, 2, "Hide linked players",
        "Leaves out the news that another club's player is linked with your club. It applies to news from then on."},
    [OPT_RIGHT_CLICK_MENU] = {"right_click_menu", KIND_SWITCH, "on", NULL, 2, "Right-click menu",
        "A right-click on a player or staff name opens that person's profile with the Action menu open."},
    /* 0.8.12 (issue 251): read when a profile is built (picker.c). */
    [OPT_POSITION_FIT] = {"position_fit", KIND_SWITCH, "off", NULL, 4, "Position fit",
        "Shows a pitch on the profile. A green, light green or yellow dot marks each position the player can take, rated from the attributes your manager can see. With it on, hidden attributes use their own button."},
    /* 0.8.12 (issue 299): read when the side bar and the holiday box are built (holiday_next.c). */
    [OPT_HOLIDAY_JOB_OFFER] = {"holiday_job_offer", KIND_SWITCH, "off", NULL, 2, "Job offer holiday",
        "With no club: Holiday until a job offer in the side bar, and grey holiday settings that need a club."},
    /* 0.8.0 slice 5: the Rules tab sets them on the start screen, and a new game takes them (rules.c). */
#define X(NAME, id, heading, key, values, first, label, desc) [OPT_RULE_##NAME] = {key, KIND_ENUM, "off", values, 5, \
        label, desc},
    RULE_LIST(X)
#undef X
};

#define TEXT_MAX 1100

/* The values of an option as its comment shows them: "on|off" for a switch, a word in <> for a text. */
static const char *shown_values(int id)
{
    if (defs[id].kind == KIND_SWITCH) return "on|off";
    if (defs[id].kind == KIND_ENUM) return defs[id].values;
    return id == OPT_SAVE_FOLDER ? "<folder>" : id == OPT_GAME_PASSWORD ? "<password>" : "<version>";
}

/* The comment line of an option in settings.txt: its values, its label and its description. A rule option adds that
 * a game keeps it, and long_game_repair that its line does nothing (a new game always starts with it off). */
static const char *comment_of(int id)
{
    static char comments[OPT_COUNT][TEXT_MAX];
    if (!comments[id][0]) {
        const char *more = id == OPT_RULE_LONG_GAME_REPAIR ? " This line does nothing: the Repair button of the Rules tab "
                                                             "turns it on in a running game."
                           : defs[id].tab == 5        ? " A rule option of a new game. Each game keeps the value it started with."
                           : id == OPT_ATTRIBUTE_COLOURS ? " An old on means bosman."
                           : id == OPT_HIDDEN_ATTRIBUTES ? " With attribute_groups = off the profile keeps the original's layout. "
                                                           "An old on means page."
                                                         : "";
        snprintf(comments[id], TEXT_MAX, "%s = %s (%s). %s%s", defs[id].name, shown_values(id), defs[id].label,
                 defs[id].desc, more);
    }
    return comments[id];
}

const char *options_label(OptionId id) { return (unsigned)id < OPT_COUNT ? defs[id].label : ""; }
const char *options_description(OptionId id) { return (unsigned)id < OPT_COUNT ? defs[id].desc : ""; }
int options_tab(OptionId id) { return (unsigned)id < OPT_COUNT ? defs[id].tab : 0; }
const char *options_default(OptionId id) { return (unsigned)id < OPT_COUNT ? defs[id].def : ""; }
const char *options_values(OptionId id) { return (unsigned)id < OPT_COUNT ? shown_values(id) : ""; }
const char *options_comment(OptionId id) { return (unsigned)id < OPT_COUNT ? comment_of(id) : ""; }

static char text_value[OPT_COUNT][TEXT_MAX];   /* the current text of each option */
static int present[OPT_COUNT];                 /* the file has a line for the option */
static int loaded;
static char file_path[TEXT_MAX];               /* the settings file of options_load */

static void lower(char *s)
{
    for (; *s; s++) *s = (char)tolower((unsigned char)*s);
}

/* 1 or 0 for a switch word, -1 for any other word. */
static int parse_switch(const char *v)
{
    static const char *const yes[] = {"on", "yes", "true"}, *const no[] = {"off", "no", "false"};
    for (int i = 0; i < 3; i++) {
        if (!strcmp(v, yes[i])) return 1;
        if (!strcmp(v, no[i])) return 0;
    }
    return -1;
}

/* The index of word v in the list "a|b|c", or -1. */
static int parse_enum(const char *list, const char *v)
{
    size_t n = strlen(v);
    int index = 0;
    for (const char *p = list; ; index++) {
        const char *end = strchr(p, '|');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        if (len == n && !strncmp(p, v, n)) return index;
        if (!end) return -1;
        p = end + 1;
    }
}

/* A word of an option that was a switch before and is a choice now: on gives the old look. attribute_colours
 * was a switch up to 0.7.x, so its on, yes and true read as bosman and its off, no and false as off. hidden_attributes
 * was a switch up to 0.8.3: its on reads as page, the second page of 0.8.0. */
static void legacy_word(int id, char *word)
{
    if (id != OPT_ATTRIBUTE_COLOURS && id != OPT_HIDDEN_ATTRIBUTES) return;
    int on = parse_switch(word);
    if (on >= 0) snprintf(word, TEXT_MAX, "%s", !on ? "off" : id == OPT_HIDDEN_ATTRIBUTES ? "page" : "bosman");
}

/* A rule option of off and on takes the words of a switch too. */
static void rule_switch_word(const OptionDef *d, char *word)
{
    if (d->kind != KIND_ENUM || strcmp(d->values, "off|on")) return;
    int on = parse_switch(word);
    if (on >= 0) strcpy(word, on ? "on" : "off");
}

static void reset(void)
{
    for (int id = 0; id < OPT_COUNT; id++) {
        snprintf(text_value[id], TEXT_MAX, "%s", defs[id].def);
        present[id] = 0;
    }
    loaded = 1;
}

/* A custom data set: "folder:" and a name. The name keeps its case. */
static int is_custom_database(int id, const char *v)
{
    return id == OPT_DATABASE && !strncmp(v, "folder:", 7) && v[7];
}

/* Sets option id from the word in the file. A word that does not fit keeps the default. */
static void set_value(const char *path, int id, const char *value)
{
    const OptionDef *d = &defs[id];
    char word[TEXT_MAX];
    snprintf(word, sizeof word, "%s", value);
    if (d->kind == KIND_TEXT) {
        snprintf(text_value[id], TEXT_MAX, "%s", word);
        return;
    }
    if (is_custom_database(id, word)) {
        snprintf(text_value[id], TEXT_MAX, "%s", word);
        return;
    }
    lower(word);
    legacy_word(id, word);
    rule_switch_word(d, word);
    int ok = d->kind == KIND_SWITCH ? parse_switch(word) >= 0 : parse_enum(d->values, word) >= 0;
    if (ok) {
        snprintf(text_value[id], TEXT_MAX, "%s", word);
    } else {
        snprintf(text_value[id], TEXT_MAX, "%s", d->def);
        fprintf(stderr, "cm0102_recomp: %s: unknown value \"%s\" for %s, so the default %s is used.\n", path,
                value, d->name, d->def);
    }
}

/* Reads one line. Sets present[] and the value for a known option. Other lines have no effect. */
static void read_line(const char *path, char *line)
{
    char *p = line;
    while (isspace((unsigned char)*p)) p++;
    if (*p == '#' || !*p) return;
    char key[64];
    size_t n = 0;
    while (isalnum((unsigned char)*p) || *p == '_') {
        if (n < sizeof key - 1) key[n++] = (char)tolower((unsigned char)*p);
        p++;
    }
    key[n] = 0;
    while (*p == ' ' || *p == '\t') p++;
    if (!n || *p != '=') return;
    p++;
    while (isspace((unsigned char)*p)) p++;
    char *end = p + strlen(p);
    while (end > p && isspace((unsigned char)end[-1])) end--;
    *end = 0;
    for (int id = 0; id < OPT_COUNT; id++) {
        if (strcmp(key, defs[id].name)) continue;
        present[id] = 1;
        set_value(path, id, p);
        return;
    }
}

static void refresh_comments(const char *path);

void options_load(const char *path)
{
    reset();
    snprintf(file_path, sizeof file_path, "%s", path);
    int missing_file = 0, ends_with_newline = 1;
    FILE *f = host_fopen(path, "r");
    int open_err = f ? 0 : errno;
    if (!f && open_err == ENOENT) {
        /* A write that stopped half way on Windows can leave the old file as settings.txt.bak. Use it. */
        char bak[TEXT_MAX + 8];
        snprintf(bak, sizeof bak, "%s.bak", path);
        if (host_rename(bak, path) == 0) f = host_fopen(path, "r");
    }
    if (!f) {
        if (open_err != ENOENT) return;      /* the file exists and cannot be opened: write nothing */
        missing_file = 1;
    } else {
        char line[TEXT_MAX + 128];
        int c, len = 0, too_long = 0;
        /* Read by character, so that a long line is cut and not read as two. */
        while ((c = fgetc(f)) != EOF) {
            ends_with_newline = c == '\n';
            if (c == '\n') {
                line[len] = 0;
                if (!too_long) read_line(path, line);
                len = 0;
                too_long = 0;
            } else if (len < (int)sizeof line - 1) {
                line[len++] = (char)c;
            } else {
                too_long = 1;
            }
        }
        if (len && !too_long) {
            line[len] = 0;
            read_line(path, line);
        }
        fclose(f);
        refresh_comments(path);
    }

    /* The test switch RECOMP_SEASON_CODE=off (Q342, season.c) writes no season line: the file stays as a
     * build without the season code leaves it. */
    const char *season_code = getenv("RECOMP_SEASON_CODE");
    int no_season_line = season_code && !strcmp(season_code, "off") && !present[OPT_SEASON];
    if (no_season_line) present[OPT_SEASON] = 1;
    int missing = 0;
    for (int id = 0; id < OPT_COUNT; id++) missing += !present[id];
    if (no_season_line) present[OPT_SEASON] = 0;
    if (!missing) return;

    /* A new file gets a header. A file of the player only gets the lines that it lacks, at the end. */
    f = host_fopen(path, missing_file ? "w" : "a");
    if (!f) return;
    if (missing_file) {
        fputs("# CM 01/02: Bosman Edition settings.\n"
              "# Each option has one line: name = value. A switch takes on or off. Yes, no, true and false work too.\n",
              f);
    } else if (!ends_with_newline) {
        fputc('\n', f);
    }
    for (int id = 0; id < OPT_COUNT; id++) {
        if (present[id] || (no_season_line && id == OPT_SEASON)) continue;
        fprintf(f, "# %s\n%s = %s\n", comment_of(id), defs[id].name, defs[id].def);
    }
    fclose(f);
}

int options_bool(OptionId id)
{
    if (!loaded) reset();
    return id < OPT_COUNT && defs[id].kind == KIND_SWITCH && parse_switch(text_value[id]) == 1;
}

const char *options_string(OptionId id)
{
    if (!loaded) reset();
    return (unsigned)id < OPT_COUNT ? text_value[id] : "";
}

int options_enum(OptionId id)
{
    if (!loaded) reset();
    if (id >= OPT_COUNT || defs[id].kind != KIND_ENUM) return 0;
    if (is_custom_database((int)id, text_value[id])) return DATABASE_CUSTOM;
    return parse_enum(defs[id].values, text_value[id]);
}

/* The option name of a line, in lower case, or "" for a comment or another line. */
static void option_key(const char *line, char *key, size_t room)
{
    const char *p = line;
    size_t n = 0;
    while (*p == ' ' || *p == '\t') p++;    /* not a line break: a blank line is not part of the next line */
    while (isalnum((unsigned char)*p) || *p == '_') {
        if (n < room - 1) key[n++] = (char)tolower((unsigned char)*p);
        p++;
    }
    while (*p == ' ' || *p == '\t') p++;
    key[*p == '=' ? n : 0] = 0;
}

/* The value to write for option id, from the word that the caller gives: switches become on or off,
 * enums become lower case, text loses the spaces at its ends. Returns 0 when the word does not fit. */
static int normalise(int id, const char *value, char *out)
{
    const OptionDef *d = &defs[id];
    if (!value || strlen(value) >= TEXT_MAX) return 0;
    snprintf(out, TEXT_MAX, "%s", value);
    /* A line break in a value would write a second line into the file. */
    for (const char *c = out; *c; c++)
        if ((unsigned char)*c < 0x20 && *c != '\t') return 0;
    char *end = out + strlen(out);
    while (end > out && isspace((unsigned char)end[-1])) *--end = 0;
    char *start = out;
    while (isspace((unsigned char)*start)) start++;
    memmove(out, start, strlen(start) + 1);
    if (d->kind == KIND_TEXT) return 1;
    if (is_custom_database(id, out)) return 1;
    lower(out);
    legacy_word(id, out);
    rule_switch_word(d, out);
    if (d->kind == KIND_SWITCH) {
        int on = parse_switch(out);
        if (on < 0) return 0;
        snprintf(out, TEXT_MAX, "%s", on ? "on" : "off");
        return 1;
    }
    return parse_enum(d->values, out) >= 0;
}

/* The whole file at path in one block (NUL at the end), or NULL with *missing set to 1 when the file
 * does not exist, or NULL with *missing 0 when it cannot be read. */
static char *read_whole(const char *path, size_t *size, int *missing)
{
    *missing = 0;
    FILE *f = host_fopen(path, "rb");
    if (!f) { *missing = errno == ENOENT; return NULL; }
    size_t cap = 65536, n = 0;
    char *text = malloc(cap + 1);
    while (text) {
        size_t got = fread(text + n, 1, cap - n, f);
        n += got;
        if (n < cap) break;
        char *bigger = realloc(text, cap * 2 + 1);
        if (!bigger) { free(text); text = NULL; break; }
        text = bigger;
        cap *= 2;
    }
    int ok = text && !ferror(f);
    fclose(f);
    if (!ok) { free(text); return NULL; }
    text[n] = 0;
    *size = n;
    return text;
}

/* Puts the new file in place of the old one. The old file stays whole when this fails. */
static int replace_file(const char *tmp_path, const char *path)
{
    if (host_replace(tmp_path, path) == 0) return 1;
    /* Fallback: move the old file aside, then restore it if the second move fails. */
    char bak_path[TEXT_MAX + 8];
    snprintf(bak_path, sizeof bak_path, "%s.bak", path);
    host_unlink(bak_path);
    if (host_rename(path, bak_path) != 0) return 0;
    if (host_rename(tmp_path, path) != 0) {
        host_rename(bak_path, path);
        return 0;
    }
    host_unlink(bak_path);
    return 1;
}

/* An option line whose comment line above it is an older text of its own comment ("# <name> = ..."): that comment
 * gets the text of this version, so the file keeps saying what each option does. Every other line, comment and line
 * end stays. Comments that the player wrote stay too: only a comment that starts with "# <name> = " is replaced. The
 * file is written only when a comment changed, through a temporary file as options_set does. */
static void refresh_comments(const char *path)
{
    size_t size = 0;
    int missing = 0;
    char *text = read_whole(path, &size, &missing);
    if (!text) return;
    if (strlen(text) != size) { free(text); return; }       /* not plain text: leave it */
    size_t room = size * 2 + 65536, o = 0;
    char *out = malloc(room);
    if (!out) { free(text); return; }
    int changed = 0;
    const char *prev = NULL;                                 /* the line before, and its length without its end */
    size_t prev_len = 0, prev_out = 0;
    for (const char *line = text; *line;) {
        const char *nl = strchr(line, '\n');
        size_t full = nl ? (size_t)(nl - line + 1) : strlen(line), len = full;
        if (len && line[len - 1] == '\n') len--;
        if (len && line[len - 1] == '\r') len--;
        size_t at = o;
        memcpy(out + o, line, full);
        o += full;
        /* The key of an option line. */
        const char *p = line;
        while (p < line + len && (*p == ' ' || *p == '\t')) p++;
        char key[64];
        size_t n = 0;
        while (p < line + len && (isalnum((unsigned char)*p) || *p == '_')) {
            if (n < sizeof key - 1) key[n++] = (char)tolower((unsigned char)*p);
            p++;
        }
        key[n] = 0;
        while (p < line + len && (*p == ' ' || *p == '\t')) p++;
        if (n && p < line + len && *p == '=' && prev) {
            for (int id = 0; id < OPT_COUNT; id++) {
                if (strcmp(key, defs[id].name)) continue;
                char head[80], want[TEXT_MAX + 4];
                snprintf(head, sizeof head, "# %s = ", defs[id].name);
                snprintf(want, sizeof want, "# %s", comment_of(id));
                if (prev_len >= strlen(head) && !strncmp(prev, head, strlen(head)) &&
                    (prev_len != strlen(want) || strncmp(prev, want, prev_len))) {
                    /* Put the new comment in place of the old one, before this line. */
                    size_t w = strlen(want), tail = o - (prev_out + prev_len);
                    if (prev_out + w + tail + 1 > room) break;
                    memmove(out + prev_out + w, out + prev_out + prev_len, tail);
                    memcpy(out + prev_out, want, w);
                    o = prev_out + w + tail;
                    at = o - full;
                    changed = 1;
                }
                break;
            }
        }
        prev = line;
        prev_len = len;
        prev_out = at;
        line += full;
        if (o + TEXT_MAX * 2 > room) break;                  /* cannot happen: room is twice the file and more */
    }
    if (changed && o + TEXT_MAX * 2 <= room) {
        char tmp_path[TEXT_MAX + 8];
        snprintf(tmp_path, sizeof tmp_path, "%s.tmp", path);
        FILE *f = host_fopen(tmp_path, "wb");
        int ok = f && fwrite(out, 1, o, f) == o;
        if (f && fclose(f)) ok = 0;
        if (!ok || !replace_file(tmp_path, path)) {
            host_unlink(tmp_path);
            fprintf(stderr, "cm0102_recomp: cannot write %s, so its comments keep their old text\n", path);
        }
    }
    free(out);
    free(text);
}

/* Writes the option to the settings file. 1 when the file is written or already has the value. */
static int write_option(int id, const char *value)
{
    if (!file_path[0]) return 1;
    size_t n = 0;
    int missing = 0;
    char *text = read_whole(file_path, &n, &missing);
    if (!text) {
        if (!missing) {
            fprintf(stderr, "cm0102_recomp: cannot read %s, so %s is not saved\n", file_path, defs[id].name);
            return 0;
        }
        text = calloc(1, 1);      /* the file is gone: write a new one with this option */
        if (!text) return 0;
    }
    /* Refuse a file that is not plain text: a NUL (UTF-16) or a bare CR (old Mac line ends). */
    int plain = strlen(text) == n;
    for (size_t k = 0; plain && k < n; k++)
        if (text[k] == '\r' && (k + 1 >= n || text[k + 1] != '\n')) plain = 0;
    if (!plain) {
        free(text);
        fprintf(stderr, "cm0102_recomp: %s is not plain text with LF or CRLF line ends, so %s is not saved\n",
                file_path, defs[id].name);
        return 0;
    }
    /* Build the new text in memory: the old text, with the option's lines replaced. */
    size_t matches = 0;
    for (char *line = text; *line;) {
        char *end = strchr(line, '\n');
        char key[64];
        option_key(line, key, sizeof key);
        matches += !strcmp(key, defs[id].name);
        line += end ? (size_t)(end - line) + 1 : strlen(line);
    }
    size_t room = n + matches * (strlen(defs[id].name) + strlen(value) + 8) + strlen(comment_of(id)) +
                  strlen(defs[id].name) + strlen(value) + 64;
    char *out = malloc(room);
    if (!out) { free(text); return 0; }
    const char *nl = strchr(text, '\n');
    const char *eol = nl && nl > text && nl[-1] == '\r' ? "\r\n" : "\n";   /* the file's own line end for added lines */
    size_t o = 0;
    int found = 0;
    for (char *line = text; *line;) {
        char *end = strchr(line, '\n');
        size_t len = end ? (size_t)(end - line) + 1 : strlen(line);
        char key[64];
        option_key(line, key, sizeof key);
        if (!strcmp(key, defs[id].name)) {
            const char *own = end ? (len > 1 && end[-1] == '\r' ? "\r\n" : "\n") : "";
            o += (size_t)snprintf(out + o, room - o, "%s = %s%s", defs[id].name, value, own);
            found = 1;
        } else {
            memcpy(out + o, line, len);
            o += len;
        }
        line += len;
    }
    if (!found) {
        if (n && text[n - 1] != '\n') { memcpy(out + o, eol, strlen(eol)); o += strlen(eol); }
        o += (size_t)snprintf(out + o, room - o, "# %s%s%s = %s%s", comment_of(id), eol, defs[id].name, value, eol);
    }
    int same = o == n && !memcmp(out, text, n);
    free(text);
    if (same) { free(out); return 1; }

    char tmp_path[TEXT_MAX + 8];
    snprintf(tmp_path, sizeof tmp_path, "%s.tmp", file_path);
    FILE *f = host_fopen(tmp_path, "wb");
    if (!f) {
        free(out);
        fprintf(stderr, "cm0102_recomp: cannot write %s, so %s is not saved\n", tmp_path, defs[id].name);
        return 0;
    }
    int write_ok = fwrite(out, 1, o, f) == o && fflush(f) == 0 && host_sync(f) == 0 && !ferror(f);
    if (fclose(f) != 0) write_ok = 0;
    free(out);
    if (write_ok) write_ok = replace_file(tmp_path, file_path);
    if (!write_ok) {
        host_unlink(tmp_path);
        fprintf(stderr, "cm0102_recomp: cannot write %s, so %s is not saved\n", file_path, defs[id].name);
    }
    return write_ok;
}

int options_set(OptionId id, const char *value)
{
    if (!loaded) reset();
    char word[TEXT_MAX];
    if (id >= OPT_COUNT || !normalise((int)id, value, word)) return 0;
    snprintf(text_value[id], TEXT_MAX, "%s", word);       /* the running game has the value now */
    int saved = write_option((int)id, word);
    if (saved) present[id] = 1;
    return saved ? 1 : -1;
}

int options_set_enum(OptionId id, const char *value)
{
    if (id >= OPT_COUNT || defs[id].kind != KIND_ENUM) return 0;
    return options_set(id, value);
}

const char *options_name(OptionId id)
{
    return (unsigned)id < OPT_COUNT ? defs[id].name : "";
}
