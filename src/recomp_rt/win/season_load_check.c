/* A saved game that lacks a key competition name (0.6.1 item 10). set_key_ids 0x601a40 runs at every load of the
 * data, also of a saved game (0x52d8fa in database_load 0x528540). */
#include "season_load_check.h"

#include <string.h>
#include <strings.h>

int key_comp_entry_count(void);                     /* src/cm3/key_comp_names.c */
uint32_t key_comp_entry(int i, int *slot, int *slot2);
int key_id_reported(int slot);

#define MAX_SLOTS 2048

int season_key_comps_missing(const char *const *names, int count, const char *(*name_at)(uint32_t))
{
    static unsigned char wanted[MAX_SLOTS], found[MAX_SLOTS];
    memset(wanted, 0, sizeof wanted);
    memset(found, 0, sizeof found);
    int entries = key_comp_entry_count();
    for (int i = 0; i < entries; i++) {
        int slot, slot2;
        const char *key = name_at(key_comp_entry(i, &slot, &slot2));
        int ids[2] = {slot, slot2}, hit = 0;
        for (int r = 0; key && !hit && r < count; r++) hit = !strcasecmp(names[r], key);
        for (int k = 0; k < 2; k++) {
            if (ids[k] < 0 || ids[k] >= MAX_SLOTS || !key_id_reported(ids[k])) continue;
            wanted[ids[k]] = 1;
            if (hit) found[ids[k]] = 1;
        }
    }
    int missing = 0;
    for (int s = 0; s < MAX_SLOTS; s++) missing += wanted[s] && !found[s];
    return missing;
}
