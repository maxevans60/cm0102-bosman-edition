/* Rule option "No foreign player limits" (RULE_NO_FOREIGN_LIMITS, 0.8.0 slice 7, issue 73).
 * Research: docs/research/2026-12-02-foreign-limits-0.8.0.md.
 *
 * - Match squads: season_kind_nation.c empties the foreign and non-EU slots of the record of 0x8cf6b0. Every reader
 *   (team sheet check, computer clubs' picks, Next Match tab, "Fgn" status, violet names) takes its limit from there.
 * - Clubs: in the signing and offer checks 0x53d980 (is this person foreign to the nation) answers 0, so no player
 *   is refused and none is counted. The transfer windows and the other tests of these checks stay. Everywhere else
 *   0x53d980 answers as the original.
 * Work permits, loan rules, age limits and the clubs of one region stay. */
#include "win.h"
#include "native.h"
#include "foreign_limits.h"
#include "rules.h"

/* database_is_staff_foreign 0x53d980, cdecl (person, nation, 1). It only reads. */
void o_0053d980(void);
RT_WRAP(0053d980, is_staff_foreign)
{
    if (foreign_limit_call(rd32(g_mem, cpu.esp)) && rule_on(RULE_NO_FOREIGN_LIMITS)) {
        rt_ret_cdecl(0);
        return;
    }
    NATIVE_OR(0053d980);
}
