/* A saved game that lacks a key competition name (0.6.1 item 10, season_load_check.c). */
#ifndef RECOMP_SEASON_LOAD_CHECK_H
#define RECOMP_SEASON_LOAD_CHECK_H

#include <stdint.h>

int season_key_comps_missing(const char *const *names, int count, const char *(*name_at)(uint32_t));

#endif
