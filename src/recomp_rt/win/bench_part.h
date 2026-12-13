/* The part files of the bench: a container of named parts, the layout that the game writes with ZOPEN and ZWRITE
 * (zopen 0x9326e0, zwrite 0x932e10). The header is a version, a row count and rows of BENCH_PART_ROW bytes: the name
 * of a part at BENCH_PART_ROW_NAME (NAME_SIZE bytes), its offset and its size. A part is stored raw, or in runs for
 * versions 2 and 4 (decode, as tools/save/savfile.py). Shared by bench_record.c (bosman_match_rows.dat) and
 * bench_selection.c (bosman_bench.dat). */
#ifndef RECOMP_BENCH_PART_H
#define RECOMP_BENCH_PART_H

#include <stdint.h>
#include <string.h>

#define BENCH_PART_HEAD 12u                 /* bytes before the rows: version, 0, row count */
#define BENCH_PART_HEADER_ROWS 1000u        /* rows the header can name */
#define BENCH_PART_ROW 0x10cu               /* bytes a row takes */
#define BENCH_PART_ROW_NAME 8u              /* the name's offset in a row */
#define BENCH_PART_NAME_SIZE 260u           /* the name's size in a row */

static inline uint32_t bench_get32(const uint8_t *p)
{
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}

/* Reads the part called name from the container at host: its data (malloc'd) and its size. A part whose size in the
 * header is more than max_n is refused. Returns 1 when read, 0 when the file or the part is not there or is bad. */
int bench_part_read(const char *host, const char *name, uint32_t max_n, uint8_t **data, uint32_t *size);

#endif
