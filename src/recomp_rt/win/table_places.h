/* League table colours and lines for the European, promotion and relegation places (issue 230, option
 * table_colours, table_places.c). This part reads no game memory, so tests/screens/test_table_places.c checks it. */
#ifndef RECOMP_TABLE_PLACES_H
#define RECOMP_TABLE_PLACES_H

typedef struct {
    int clubs;                  /* the rows of the table (league +0x3e) */
    int top;                    /* 1: a top division (European places), 0: a division with one above (promotion) */
    int cl, el, ecl;            /* league places of the Champions League, Europa League (UEFA Cup) and Conference
                                 * League, in that order from the top; 0 outside Europe */
    int up, po_up;              /* promotion places and promotion play-off places (league +0xbe, +0xbf) */
    int po_down, down;          /* relegation play-off places and relegation places (league +0xc0, +0xc1) */
    int champion_line;          /* the original's line under the first row (+0xbe 0 and bit 1 of +0xd9) */
} TablePlaces;

enum {
    TABLE_ZONE_NONE = 0,
    TABLE_ZONE_CL, TABLE_ZONE_EL, TABLE_ZONE_ECL,
    TABLE_ZONE_UP, TABLE_ZONE_PO_UP,
    TABLE_ZONE_PO_DOWN, TABLE_ZONE_DOWN,
    TABLE_ZONE_COUNT
};

/* The zone of the row of table index i (0 is the top). The relegation places come first, so a short table never
 * shows a club in two zones. */
int table_places_zone(const TablePlaces *p, int i);

/* 1 when the original's table build draws a line above the row of index i (0x491e82..0x491f18). */
int table_places_original_line(const TablePlaces *p, int i);

/* 1 when the option draws a line of its own above the row of index i: at the end of each European zone, where the
 * original draws none. */
int table_places_new_line(const TablePlaces *p, int i);

#endif
