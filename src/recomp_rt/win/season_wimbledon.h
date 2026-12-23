/* Wimbledon becomes Milton Keynes Dons (GitHub issue 248).
 *
 * The club moved to Milton Keynes in 2003 and took its new name in June 2004. The data of 2001 holds both "Wimbledon"
 * (the first team) and "AFC Wimbledon" (a club of a lower division), so only the first one is renamed: in a new game
 * of 2004/05 or later, and with changing rules on at the season point of 2004/05 or later (a save that is already past
 * it takes the name at its next one). A database that has no "Wimbledon" club stays as it is. */
#ifndef RECOMP_SEASON_WIMBLEDON_H
#define RECOMP_SEASON_WIMBLEDON_H

#define WIMBLEDON_OLD "Wimbledon"
#define WIMBLEDON_NEW "Milton Keynes Dons"

/* Renames the club when `season` (a start year) is 2004 or later. 1 when it renamed it. */
int season_wimbledon_rename(int season);

#endif
