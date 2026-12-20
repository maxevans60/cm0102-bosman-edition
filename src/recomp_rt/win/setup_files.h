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

/* <install>\game is the new install and <install>\SETUP_STAGE the old one. SETUP_LIST holds the files that the last
 * setup wrote; it is written again for the new ones. An old file that the new install does not have moves into game.
 * A copy of a new file, or a file of the last setup that is unchanged, goes. A file that the player changed where the
 * new install has another stays in <install>\<kept> (or "<kept> (2)"). keep_zips: season zips that this setup left
 * out (the box is unticked) move into game too. 0 when done. */
int setup_merge(const char *install, const char *kept, int keep_zips);

/* The uninstaller: deletes the files of the last setup that are unchanged, then the folders that are empty. */
int setup_remove(const char *install);

#endif
