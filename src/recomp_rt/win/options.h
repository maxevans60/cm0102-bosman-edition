/* The options of the settings file settings.txt in the user folder.
 *
 * The file has one line "name = value" per option, and comment lines that start with "#". The runtime
 * reads every option once at start (options_load). At start it keeps every line as it is, and it adds a
 * line, with one comment line before it, for each option that the file lacks, at the end of the file.
 * A missing file is written with every option at its default. If the file is missing and
 * settings.txt.bak exists (a write that stopped half way), the .bak file is used. A file that exists but
 * cannot be opened is left alone.
 * Later, options_set rewrites the line of one option only. It keeps every other line, comment and
 * line end, and it refuses a file that is not plain text with LF or CRLF line ends.
 *
 * A switch accepts on/off, yes/no and true/false in any case. A value that does not fit the option
 * gets a message on stderr, and the option keeps its default. */
#ifndef RECOMP_OPTIONS_H
#define RECOMP_OPTIONS_H

#include "rules_list.h"

typedef enum {
    OPT_DISPLAY,               /* enum: widescreen (default), classic; an old hd gives the default */
    OPT_SPACE_TO_CONTINUE,     /* switch, on */
    OPT_SHORTCUTS,             /* switch, on */
    OPT_SHARP_PICTURE,         /* switch, on */
    OPT_SAVE_FOLDER,           /* text, empty: the normal save folder */
    OPT_SOUND,                 /* switch, on (the game's own Sound setting applies as well) */
    OPT_CLICKABLE_NAMES,       /* switch, on */
    OPT_ATTRIBUTE_COLOURS,     /* enum: off, bosman (default), classic; an old on gives bosman (columns.c) */
    OPT_FASTER_DAYS,           /* switch, on */
    OPT_MATCH_COLUMNS,         /* switch, on */
    OPT_REMEMBER_WINDOW,       /* switch, on */
    OPT_SAVE_BACKUPS,          /* switch, on */
    OPT_CONDITION_COLOURS,     /* switch, on */
    OPT_DATABASE,              /* enum: 3.9.68, 3.9.60 (default since 0.6.1), 3.9.65, or folder:<name>: the data set of a new game */
    OPT_SQUAD_VIEWS,           /* switch, on: the Team views screen (views.c) */
    OPT_ATTRIBUTE_GROUPS,      /* switch, on */
    OPT_FOREIGN_COLOURS,       /* switch, on: foreign player colour (foreign.c) */
    OPT_FULL_PLAYER_SEARCH,    /* switch, off: the player search lists every player (playersearch.c) */
    OPT_CHANGING_RULES,        /* switch, on: the default of changing rules for a new game (season.c) */
    OPT_SEASON,                /* enum: 2001/02 (default) to 2026/27: the season of a new game (season_screen.c) */
    OPT_ONLINE_PLAY,           /* switch, on: online games in the game list and a host in the lobby (net_lobby.c) */
    OPT_GAME_PASSWORD,         /* text, empty: the password of a network game that this computer hosts (net_lobby.c) */
    OPT_SQUAD_NUMBERS_99,      /* switch, off: squad numbers up to 99 (squad_numbers.c) */
    OPT_STAR_PLAYERS,          /* switch, on: a star beside the three best players of a squad list (star_players.c) */
    OPT_STAR_STYLE,            /* enum: star (default), asterisk: how star_players marks your own players (star_players.c) */
    OPT_ANY_CLUB_FINANCES,     /* switch, on: the finances of any club (club_finances.c) */
    OPT_PAUSE_MINOR_INJURY,    /* switch, off: a minor injury pauses the match (injury_pause.c) */
    OPT_POSITION_COLOURS,      /* switch, off: positions of the first eleven and Best XI names coloured by fit (position_views.c, best_xi.c) */
    OPT_KEY_ATTRIBUTES,        /* switch, off: the key attributes of a player's position stand out on his profile (position_views.c) */
    OPT_PLAN_INJURED,          /* switch, off: Best XI counts injured players as fit (picker.c planning) */
    OPT_HIDE_GREY,             /* switch, off: Best XI leaves out players who cannot play for a reason other than injury (picker.c planning) */
    /* 0.8.0 slice 18 (screen fixes). Display only; each default is today's look. */
    OPT_TEXT_SIZE,             /* enum: normal, large (widescreen only, read at start: text_size.c) */
    OPT_SIDE_BAR_TEXT,         /* enum: normal, large (the side bar items: side_bar.c) */
    OPT_RATING_COLOURS,        /* switch, off: colours match ratings (columns.c) */
    OPT_CARD_ICONS,            /* enum: normal, small (the card boxes of Player Ratings: columns.c) */
    OPT_ASSIST_ICONS,          /* switch, off: assists in Player Ratings (columns.c) */
    OPT_GOAL_DIFFERENCE,       /* switch, off: the GD column of league tables (table_gd.c) */
    OPT_SQUAD_COLUMNS,         /* enum: two, three (the squad list, widescreen only: squad_columns.c) */
    OPT_HIDDEN_ATTRIBUTES,     /* enum: off (default), page, column: the hidden attributes on the profile (groups.c); an old on gives page */
    OPT_CLEAN_SHEETS,          /* switch, off: clean sheets counted and shown for goalkeepers (clean_sheets.c) */
    OPT_SCOUT_RATING,          /* switch, off: the last scout rating kept and shown on the profile (scout_rating.c) */
    OPT_SHOW_ABILITY,          /* switch, off: current and potential ability on the profile (ability.c) */
    OPT_TABLE_COLOURS,         /* switch, off: colours and lines for the European, promotion and relegation places of
                                * league tables (issue 230, table_places.c) */
    OPT_STAFF_ATTRIBUTES,      /* switch, off: the profiles of human managers and the chairman's views (staff_attributes.c) */
    /* Game updates U2 (Q653, Q660, Q661): read at start (update_notice.c). */
    OPT_CHECK_UPDATES,         /* switch, on: the update check at start and the notice on the start screen */
    OPT_SKIP_VERSION,          /* text, empty: the version of the notice's Skip this version (no Options box row) */
    OPT_SAVED_TEAMS,           /* switch, off: save and load the XI and subs by name (saved_teams.c, issue 67) */
    OPT_TACTICS_PICK,          /* switch, off: pick the XI and subs on the tactics screen (tactics_pick.c, issue 66) */
    OPT_HIDE_INTERNATIONAL_NEWS, /* switch, off: routine national team news of your players is not sent (intl_news.c, issue 306) */
    OPT_RATING_DECIMALS,       /* switch, off: match ratings of the match screens with one decimal (columns.c, issue 250) */
    OPT_PLAIN_BACKGROUND,      /* switch, off: black in place of the background pictures (display.c, issue 246) */
    OPT_HIDE_LINKED_NEWS,      /* switch, off: no news of another club's player linked with yours (finding.c) */
    OPT_RIGHT_CLICK_MENU,      /* switch, on: a right-click on a name opens its Action menu (keys.c) */
    OPT_POSITION_FIT,          /* switch, off: ratings by position and side on the profile (picker.c, issue 251) */
    OPT_HOLIDAY_JOB_OFFER,     /* 0.8.12 (issue 299): holiday_next.c */
    /* 0.8.0 slice 5: the rule options, enums, off: the default of a new game (rules.c). Add no option after them. */
#define X(NAME, id, heading, key, values, first, label, desc) OPT_RULE_##NAME,
    RULE_LIST(X)
#undef X
    OPT_COUNT
} OptionId;

/* Values of OPT_DISPLAY for options_enum. */
enum { DISPLAY_WIDESCREEN = 0, DISPLAY_CLASSIC = 1 };

/* Values of OPT_TEXT_SIZE, OPT_SIDE_BAR_TEXT, OPT_CARD_ICONS and OPT_SQUAD_COLUMNS: 0 is today's look. */
enum { TEXT_NORMAL = 0, TEXT_LARGE = 1 };
enum { CARDS_NORMAL = 0, CARDS_SMALL = 1 };
enum { SQUAD_TWO_COLUMNS = 0, SQUAD_THREE_COLUMNS = 1 };
/* Values of OPT_STAR_STYLE. */
enum { STAR_STYLE_STAR = 0, STAR_STYLE_ASTERISK = 1 };
/* Values of OPT_ATTRIBUTE_COLOURS for options_enum (attr_scheme.h has the same numbers). Before 0.8.0 the option
 * was a switch: on in an old settings.txt reads as Bosman, off as Off. */
enum { ATTRIBUTE_COLOURS_OFF = 0, ATTRIBUTE_COLOURS_BOSMAN = 1, ATTRIBUTE_COLOURS_CLASSIC = 2 };
/* Values of OPT_HIDDEN_ATTRIBUTES for options_enum. Up to 0.8.3 the option was a switch: on in an old settings.txt
 * reads as page, off as off. */
enum { HIDDEN_OFF = 0, HIDDEN_PAGE = 1, HIDDEN_COLUMN = 2 };

/* Values of OPT_DATABASE for options_enum. */
enum { DATABASE_3968 = 0, DATABASE_3960 = 1, DATABASE_3965 = 2, DATABASE_CUSTOM = 3 };   /* custom: the value "folder:<name>", a folder in Databases */

/* Reads the settings file at path, or writes it when it is missing, and adds the lines that it lacks.
 * Call it once, at start. Before it, and when the file cannot be read, every getter gives the default. */
void options_load(const char *path);

/* The value of a switch option: 1 or 0. */
int options_bool(OptionId id);
/* The value of a text option. Never NULL. The text has no spaces at its ends. */
const char *options_string(OptionId id);
/* The value of an enum option: the index in its list of values. */
int options_enum(OptionId id);

/* Sets option id to value, for a switch (on/off, yes/no, true/false), a choice (one of its values, or
 * folder:<name> for database) or a text. The running game reads the new value at once through the getters.
 * The settings file gets it too: the option's line is replaced, or added with its comment when it is
 * missing. Every other line, comment, line end and unknown line stays. The file is written to
 * settings.txt.tmp and moved over the old file, so a failed write leaves the old file whole.
 * Returns 1 when the value is set and the file is written, 0 when the value does not fit the option (nothing
 * changes), and -1 when the value is set in memory but the file could not be written (a message is printed). */
int options_set(OptionId id, const char *value);

/* options_set for an enum option only: returns 0 for a switch or a text. */
int options_set_enum(OptionId id, const char *value);

/* The name of an option in the file, for messages. */
const char *options_name(OptionId id);

/* The texts of an option, written once here (and in rules_list.h for the rule options), so that the Options box
 * (option_help.c), settings.txt and the site (options_doc, ctest options_doc) say the same.
 * options_label: the label of its Options box row. options_description: what it does, in one or two sentences, fit
 * for two lines of the box in classic mode. options_tab: 1 Graphics, 2 Game, 3 Network, 4 Squads, 5 Rules, 0 no row.
 * options_default: the default as settings.txt writes it. options_values: "on|off", the words of a choice, or a word
 * in <> for a text. options_comment: the comment line of settings.txt, "<name> = <values> (<label>). <description>". */
const char *options_label(OptionId id);
const char *options_description(OptionId id);
int options_tab(OptionId id);
const char *options_default(OptionId id);
const char *options_values(OptionId id);
const char *options_comment(OptionId id);

#endif
