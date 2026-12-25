/* Rule option "No foreign player limits" (RULE_NO_FOREIGN_LIMITS, 0.8.0 slice 7, issue 73). */
#include "win.h"
#include "season_english.h"
#include "native.h"
#include "foreign_limits.h"

#include <stdio.h>
#include <stdlib.h>
#include "rules.h"
#include "season.h"
#include "season_club_chain_game.h"

#define STAFF_NAT 0x1au               /* staff: nationality, nation pointer (0x53d9a0) */
#define STAFF_NAT2 0x1eu              /* staff: second nationality (0x53d9af) */
#define STAFF_CLUB 0x39u              /* staff: the club */
#define CLUB_NAME 0x4u               /* the long name; +0x38 the short name (season_con_champ.c has_name) */
#define CLUB_SHORT 0x38u
#define GAME_YEAR 0xae2c92u           /* s16: the year of today */

/* Issue 239: a Canadian player is no foreign player in the match squad of a Canadian MLS club (foreign_mls_canada),
 * with changing rules on. */
int foreign_canada_domestic(uint32_t person, uint32_t nation)
{
    if (!season_code_on() || !season_changing_rules() || !nation) return 0;
    uint32_t can = season_chain_nation("CAN");
    if (!can || nation != season_chain_nation("USA")) return 0;
    if (rd32(g_mem, person + STAFF_NAT) != can && rd32(g_mem, person + STAFF_NAT2) != can) return 0;
    uint32_t club = rd32(g_mem, person + STAFF_CLUB);
    if (club < 0x10000u || club >= 0xfff00000u || rd32(g_mem, club + 0x53u) != nation) return 0;
    int y = (int16_t)rd16(g_mem, GAME_YEAR);
    return foreign_mls_canada(season_english_field(club, CLUB_NAME), y) || foreign_mls_canada(season_english_field(club, CLUB_SHORT), y);
}

/* database_is_staff_foreign 0x53d980, cdecl (person, nation, 1). It only reads. */
void o_0053d980(void);
RT_WRAP(0053d980, is_staff_foreign)
{
    uint32_t ret = rd32(g_mem, cpu.esp);
    if (foreign_limit_call(ret) && rule_on(RULE_NO_FOREIGN_LIMITS)) {
        rt_ret_cdecl(0);
        return;
    }
    uint32_t person = rd32(g_mem, cpu.esp + 4u);
    if (foreign_squad_call(ret) && person >= 0x10000u && person < 0xfff00000u &&
        foreign_canada_domestic(person, rd32(g_mem, cpu.esp + 8u))) {
        static int logged;
        if (logged < 40 && getenv("RECOMP_FOREIGN_LOG") && ++logged)
            fprintf(stderr, "recomp: foreign: Canadian staff id %u of %.40s is domestic in the squad count (call 0x%x, %d)\n",
                    rd32(g_mem, person), win_str(rd32(g_mem, person + STAFF_CLUB) + CLUB_NAME), ret - 5u,
                    (int16_t)rd16(g_mem, GAME_YEAR));
        rt_ret_cdecl(0);
        return;
    }
    NATIVE_OR(0053d980);
}
