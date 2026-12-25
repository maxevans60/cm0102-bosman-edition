/* The files of the Windows setup (issue: an update must not lose the player's files). */
#ifndef RECOMP_SETUP_FILES_H
#define RECOMP_SETUP_FILES_H

#define SETUP_STAGE "game being updated"
#define SETUP_LIST "installed-files.tsv"
#define SETUP_NOTE "Files kept by setup.txt"     /* the folder of the kept files, which the game tells the player once */
#define SETUP_STOPPED "Setup stopped.txt"        /* the stage of a setup that could not finish, told the same way */

/* <install>\game is the new install and <install>\SETUP_STAGE the old one. */
int setup_merge(const char *install, const char *kept, int keep_zips, int resume);

/* The uninstaller: deletes the files of the last setup that are unchanged, also the season zips that an earlier setup
 * left in "Seasons kept by setup", then the folders that are empty. */
int setup_remove(const char *install);

#endif
