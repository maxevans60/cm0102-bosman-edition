/* Custom data sets: folders in Databases, in the save folder. */
#ifndef RECOMP_DBFOLDERS_H
#define RECOMP_DBFOLDERS_H

#include <stddef.h>

#define DBFOLDER_MAX 128     /* the most folders that are listed: the Update Team zips hold 49 */
#define DBFOLDER_NAME 128    /* the longest folder name in bytes, with the end */

/* 1 when the folder holds every database file. */
int dbfolders_valid(const char *dir);

/* The folder that holds the files: dir itself, else one or two levels below it (a zip often unpacks to Name/Name or
 * Name/Data; a folder called Data is preferred). */
int dbfolders_find(const char *dir, char *out, size_t room);

/* A folder of Databases that dbfolders_find rejects, for the screen: the folder with the most database files, as text
 * ("Feb 08 holds 17 of the 20 database files."). */
int dbfolders_problem(const char *save_dir, char *out, size_t room);

/* Lists the usable folders of <save_dir>/Databases in the order of dbfolders_sort. */
int dbfolders_list(const char *save_dir, char names[][DBFOLDER_NAME], int max);

/* The host path of the folder name in <save_dir>/Databases. Returns 0 when the name has a path part,
 * the folder is missing or it is not usable. */
int dbfolders_path(const char *save_dir, const char *name, char *out, size_t room);

/* The name as button text in code page 1252: a letter that the code page lacks becomes '?'. */
void dbfolders_label(const char *utf8, char *out, size_t room);

/* The room for dbfolders_label on the Setup Game button, for a screen screen_w pixels wide. */
size_t dbfolders_label_room(unsigned screen_w);

/* The date in a folder name: 1 when the name holds a month and a four-digit year as words, for example "May
 * 2026" or "October 2003 Extra". */
int dbfolders_date(const char *name, int *year, int *month);

/* The season of a dated folder name, as "2025/26". */
int dbfolders_season(const char *name, char *out, size_t room);

/* Sorts the names: the dated names first, oldest first, two names of one month by name; then the names with no date,
 * by name without regard to case. */
void dbfolders_sort(char names[][DBFOLDER_NAME], int n);

/* The button text of a folder, at most room - 1 bytes in code page 1252: "2025/26 (May 2026)", or the season alone
 * when that does not fit, or the name (shortened) when it has no date. */
void dbfolders_button_text(const char *name, char *out, size_t room);

#endif
