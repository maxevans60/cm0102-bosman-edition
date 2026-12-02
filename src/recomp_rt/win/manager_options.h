/* The manager rule options (0.8.0 slice 8, manager_options.c). */
#ifndef RECOMP_MANAGER_OPTIONS_H
#define RECOMP_MANAGER_OPTIONS_H

#include <stdint.h>

/* Around add_job_vacancy 0x69ba50 of a club (hot_loops.c wraps it). */
void manager_vacancy_begin(uint32_t club);
void manager_vacancy_end(void);

#endif
