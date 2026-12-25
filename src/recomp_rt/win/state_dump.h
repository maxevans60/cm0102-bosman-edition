/* State dump for the state audit (RECOMP_STATE_DUMP, state_dump.c). Test runs only; it only reads memory. */
#pragma once

void state_dump_loaded(void);   /* after the load of the database files 0x524d50, before the year shifts */
void state_dump_created(void);  /* at the creation of the game, after the year shifts and the history rows: the
                                 * careers still point at the staff rows here
                                 * (season_history_log_create). */
void state_dump_turn(void);     /* at each human turn, before the rules report (testrun.c) */
