/* The two save parts of Bosman Editor. */
#ifndef RECOMP_EDITOR_PARTS_H
#define RECOMP_EDITOR_PARTS_H

#include <stddef.h>
#include <stdint.h>

/* The schema version of this game's schema.json. make_schema.c checks at build time that its SCHEMA_VERSION is this. */
#define EDITOR_SCHEMA_VERSION 1

#define EDITOR_MARK_PART "bosman_schema.dat"
#define EDITOR_MARK_VERSION 1u
#define EDITOR_MARK_SIZE 44u
#define EDITOR_MARK_SCHEMA_AT 8u
#define EDITOR_MARK_GAME_AT 12u
#define EDITOR_MARK_GAME_SIZE 32u

#define EDITOR_EDITED_PART "bosman_edited.dat"
#define EDITOR_EDITED_VERSION 1u
#define EDITOR_EDITED_SIZE 48u
#define EDITOR_EDITED_APP_AT 8u
#define EDITOR_EDITED_APP_SIZE 32u
#define EDITOR_EDITED_COUNT_AT 40u
#define EDITOR_EDITED_SCHEMA_AT 44u
#define EDITOR_EDITED_MAX (1u << 20)   /* the largest edited part that the game reads and carries */

/* The edited part of a save, as the game reads it. */
typedef struct {
    int edited;                 /* 1: the save holds the edited part */
    int damaged;                /* 1: its fields could not be read; app is "unknown" */
    char app[EDITOR_EDITED_APP_SIZE];   /* the app release, printable characters only */
    uint32_t count, schema;     /* 0 when not in the part */
} EditorEdited;

/* The bytes of the schema mark of a game of release game_version. */
void editor_mark_bytes(uint8_t out[EDITOR_MARK_SIZE], const char *game_version);

/* Reads an edited part of size bytes (data may be NULL for a part whose bytes could not be read). */
void editor_edited_parse(const uint8_t *data, uint32_t size, EditorEdited *out);

/* The text of an error box of an edited game: the original text and the mark. */
void editor_box_text(const char *text, const EditorEdited *e, char *out, size_t room);

/* The line of the display report of an edited game, with its line end. */
void editor_report_line(const EditorEdited *e, char *out, size_t room);

/* The game side (editor_parts.c, needs save_part.c). */

/* At a load, before the original runs: reads the edited part of the save at host path (NULL: no file). */
void editor_parts_load(const char *host);
/* A new game, a failed load and the end of a game: no edited part. */
void editor_parts_reset(void);
/* Adds the schema mark and, for an edited game, the edited part to the save at host. 0 on success, 1 when the mark
 * could not be added, 2 when the edited part could not. */
int editor_parts_write(const char *host);
/* The edited part of the game that runs (edited is 0 for a game that is not edited). */
const EditorEdited *editor_parts_edited(void);

#endif
