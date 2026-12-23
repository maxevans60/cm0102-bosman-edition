/* The files of the Windows setup (issue: an update must not lose the player's files). Host files only.
 *
 * <install>\game holds the files of the download, and a player can add or change files there: the game reads it as a
 * second layer below the user folder (files.c). So the setup never deletes the folder. It moves it aside, installs
 * the new one and then calls setup_merge. The only files that are ever deleted are files of an earlier setup that
 * nobody changed. */
#ifndef RECOMP_SETUP_FILES_H
#define RECOMP_SETUP_FILES_H

#define SETUP_STAGE "game being updated"
#define SETUP_LIST "installed-files.tsv"
#define SETUP_NOTE "Files kept by setup.txt"     /* the folder of the kept files, which the game tells the player once */
#define SETUP_STOPPED "Setup stopped.txt"        /* the stage of a setup that could not finish, told the same way */

/* <install>\game is the new install and <install>\SETUP_STAGE the old one. SETUP_LIST holds the files that the last
 * setup wrote; it is written again for the new ones. An old file that the new install does not have moves into game.
 * A copy of a new file, or a file of the last setup that is unchanged, goes. A file that the player changed where the
 * new install has another stays in <install>\<kept> (or "<kept> (2)"), and SETUP_NOTE names that folder. keep_zips:
 * season zips that this setup left out (the box is unticked) move into game too. 0 when done.
 *
 *
 * A run that stops or fails leaves SETUP_STAGE, and no file leaves game. The next setup calls setup_merge with resume
 * before it moves anything. A resume never lists the files of game, which holds files of the player's by then: it
 * takes the list that the stopped run wrote first (SETUP_LIST ".new"), else it leaves SETUP_LIST as it is. */
int setup_merge(const char *install, const char *kept, int keep_zips, int resume);

/* The uninstaller: deletes the files of the last setup that are unchanged, also the season zips that an earlier
 * setup left in "Seasons kept by setup", then the folders that are empty. */
int setup_remove(const char *install);

#endif
