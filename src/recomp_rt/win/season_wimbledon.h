/* Wimbledon becomes Milton Keynes Dons (GitHub issue 248). */
#ifndef RECOMP_SEASON_WIMBLEDON_H
#define RECOMP_SEASON_WIMBLEDON_H

#define WIMBLEDON_OLD "Wimbledon"
#define WIMBLEDON_NEW "Milton Keynes Dons"

/* Renames the club when `season` (a start year) is 2004 or later. 1 when it renamed it. */
int season_wimbledon_rename(int season);

#endif
