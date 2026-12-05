/* Team selection speed (issue 76, speed track G): the scope of the memo of 0x6e2f20 (teamsel.c). It opens at the
 * outermost call of MATCH_MAN::pick_team 0x6dbc50 or match_man_assign_players_to_positions 0x6e2000 and closes when
 * that call returns. */
#ifndef TEAMSEL_H
#define TEAMSEL_H
void teamsel_scope_enter(void);
void teamsel_scope_leave(void);
#endif
