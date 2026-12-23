/* File work of the two buttons of the options box (issues 315 and 316): a zip for "Report a problem" and the
 * copy of "Import old files". Host files only, no game state. */
#ifndef RECOMP_FILE_TOOLS_H
#define RECOMP_FILE_TOOLS_H

#include <stddef.h>

/* A zip being written. Entries are deflate (fixed codes) or stored, when that is smaller. */
typedef struct Zip Zip;
Zip *zip_create(const char *path);                                      /* NULL when path cannot be written */
int zip_add(Zip *z, const char *name, const void *data, size_t n);      /* 1 on success */
int zip_close(Zip *z);                                                  /* 1 when the whole zip was written */

/* The bytes of a file, with a 0 after them; free() them. NULL when it cannot be read or is over 512 MB. */
char *file_read_all(const char *path, size_t *n);

/* A copy of a text with "<user>" for each folder part that is the last part of the home folder, in any case and
 * with "/" or "\", and without the value of game_password. free() it. */
char *text_scrub(const char *text, const char *home);

/* The same in a saved game, in place and with no change of length: each folder part of a path that is the last part
 * of the home folder becomes "x" as many times. */
void bytes_scrub(char *b, size_t n, const char *home);

typedef struct {
    int saves, tactics, databases;          /* copied */
    int training;                           /* training files copied */
    int there;                              /* left out: the same file or database is there already */
    int renamed;                            /* copied under a new name: another file has its name */
    int failed;
    char names[512];                        /* the first names that were copied, one a line */
} Import;

/* Copies the saved games (*.sav), tactic files (*.tct) and database folders below from (four levels) into
 * save_dir, tactics_dir and databases_dir/Databases, and the files of a training folder into the training folder
 * beside tactics_dir (*.tsh, the training schedules). A Data folder counts as a database when it differs from
 * own_data, the game's own. Never writes over a file. pump (may be NULL) is called between copies. */
void import_old(const char *from, const char *save_dir, const char *tactics_dir, const char *databases_dir,
                const char *own_data, void (*pump)(void), Import *out);

/* Copies one file into dir under its name, else "name (2)" and so on. 1 copied, 2 copied under a new name,
 * 0 the same bytes are there, -1 failed. */
int file_copy_new(const char *from, const char *dir, const char *name);

/* ---- the player's folder (issue 286): saved games, tactics, training and databases ---- */

#define PLAYER_FOLDER_NAME "CM 01-02 Bosman Edition"

/* 1 when the folder holds a saved game, a tactic or training file, or a database: an install from before the
 * Documents folder, whose files stay in use where they are. */
int folder_has_files(const char *dir);

/* 1 when the folder itself holds a saved game. The game folder of an old install can: with a save_folder set, the
 * load list would no longer show them. */
int folder_has_saves(const char *dir);

/* Makes the folder when it is missing and writes, lists and deletes a file in it. 0 when the system refuses one of
 * these (macOS privacy settings, Windows controlled folder access, a drive that is not there). */
int folder_usable(const char *dir);

/* A folder with this mark keeps tactics and training files too, not only saved games and databases. */
int folder_mark(const char *dir);
int folder_marked(const char *dir);

/* 1 when a and b are one folder, however each path is spelled (case, links, a last slash). Writes a probe file in
 * a, so a folder that cannot be written is equal to none. */
int folder_same(const char *a, const char *b);

/* 1 when the folder holds a tactic file, a training file or a database. */
int folder_has_library(const char *dir);

/* "Do not copy": the saved games go to dir, and the tactics, training files and databases stay where they are. dir
 * keeps the two folders in a file: tactics_root holds tactics/ and training/, databases_root holds Databases/.
 * folder_link_read gives 1 when the file is there, and leaves a path empty when its folder is missing. */
int folder_link_write(const char *dir, const char *tactics_root, const char *databases_root);
int folder_link_read(const char *dir, char *tactics_root, char *databases_root, size_t room);
void folder_link_remove(const char *dir);

/* Adds the saved games of from, their backups and printouts to to, and counts in out (which is not cleared). */
void folder_copy_saves(const char *from, const char *to, void (*pump)(void), Import *out);

/* Copies the saved games, their backups, printouts, tactic and training files and databases into to. Never writes
 * over a file and leaves the old ones where they are. */
void folder_copy(const char *saves, const char *tactics, const char *training, const char *databases_root,
                 const char *to, void (*pump)(void), Import *out);

#endif
