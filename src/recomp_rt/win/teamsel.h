/* Team selection speed (issue 76, speed track G): the scope of the memo of 0x6e2f20 (teamsel.c). It opens at the
 * outermost call of MATCH_MAN::pick_team 0x6dbc50 or match_man_assign_players_to_positions 0x6e2000 and closes when
 * that call returns. */
#ifndef TEAMSEL_H
#define TEAMSEL_H
void teamsel_scope_enter(void);
void teamsel_scope_leave(void);
/* The match that CM3_MATCH_ENGINE::init_match 0x6b7f20 sets up, with its quick argument (arg 2, 0x6b4ae3..0x6b4af2):
 * at test turbo level 4 a quick match gets an instant result (turbo.c), and its picks use a cheap score. */
void teamsel_match_enter(uint32_t quick);
void teamsel_match_leave(void);
#endif
