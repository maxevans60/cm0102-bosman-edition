/* season_wimbledon.h. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_english.h"
#include "season_wimbledon.h"

#include <stdio.h>
#include <string.h>

#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define CLUB_NAME 4u                /* long name, 51 bytes and the gender byte */
#define CLUB_SHORT 0x38u            /* short name, 26 bytes and the gender byte */
#define CLUB_NATION 0x53u           /* nation pointer; a nation's long name is at +4 */
#define FIRST_SEASON 2004

int season_wimbledon_rename(int season)
{
    uint32_t base = rd32(g_mem, CLUBS);
    int32_t count = (int32_t)rd32(g_mem, CLUB_COUNT);
    if (season < FIRST_SEASON || !base || count <= 0) return 0;
    for (int32_t i = 0; i < count; i++) {
        uint32_t club = base + (uint32_t)i * CLUB_SIZE, nation = rd32(g_mem, club + CLUB_NATION);
        if (!nation || strcmp(season_english_field(club, CLUB_NAME), WIMBLEDON_OLD) ||
            strcmp(season_english_field(nation, CLUB_NAME), "England"))
            continue;
        memset(g_mem + club + CLUB_NAME, 0, 51);
        memcpy(g_mem + club + CLUB_NAME, WIMBLEDON_NEW, sizeof WIMBLEDON_NEW);
        memset(g_mem + club + CLUB_SHORT, 0, 26);
        memcpy(g_mem + club + CLUB_SHORT, "MK Dons", sizeof "MK Dons");
        fprintf(stderr, "recomp: club renamed: " WIMBLEDON_OLD " to " WIMBLEDON_NEW " (%d/%02d)\n", season,
                (season + 1) % 100);
        return 1;
    }
    return 0;
}

static void wimbledon_season(int season)
{
    if (season_changing_rules() && season_wimbledon_rename(season))
        season_change_news(WIMBLEDON_OLD " are now called " WIMBLEDON_NEW ".");
}

const SeasonRuleKind season_kind_wimbledon = {"wimbledon", NULL, NULL, wimbledon_season, NULL, NULL, NULL};
