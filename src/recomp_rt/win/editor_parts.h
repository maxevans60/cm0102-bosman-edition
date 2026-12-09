/* The two save parts of Bosman Editor (spec lead-notes Bosman Editor, slice 2; GLOSSARY.md "Schema mark" and
 * "Edited part"). tools/schema/make_schema.c describes both in schema.json from the values here, so the game and the
 * file cannot differ.
 *
 * The schema mark, bosman_schema.dat: the game writes it into every save, from 0.8.4. All fields little endian.
 *   +0  u32 part version (1)
 *   +4  u32 length of the part in bytes (44)
 *   +8  u32 schema version of the game that wrote the save (the schema_version of its schema.json)
 *   +12 text[32] the game release that wrote the save, for example "0.8.4", windows-1252, ends at the first 0 byte
 * A save with no mark comes from 0.8.3 or earlier.
 *
 * The edited part, bosman_edited.dat: Bosman Editor adds it to each save it changes. The game never makes one. It
 * reads it at a load, shows it in the error box and the display report, and writes the same bytes into each save of
 * that game, so the mark stays when the player saves again. A part it cannot read (damaged, or above EDITOR_EDITED_MAX)
 * still marks the game as edited, and the next save gets a part of version 1 with app "unknown", count 1, schema 0.
 *   +0  u32 part version (1)
 *   +4  u32 length of the part in bytes (48)
 *   +8  text[32] the Bosman Editor release that made the last change, windows-1252, ends at the first 0 byte
 *   +40 u32 count of the times Bosman Editor wrote the save (1 or more)
 *   +44 u32 schema version that Bosman Editor used for the last change
 * A later version only adds fields after these and makes the length larger. Any part of this name marks the save as
 * edited, also a damaged one. A save that 0.8.3 or earlier writes again has neither part.
 *
 * Both names end in .dat, and the original opens a part only by its exact name and extracts only the parts that end in
 * .tmp (load_game_data 0x82a9c0 calls 0x933320 with "*.tmp" at 0x82acbc), so 0.8.3 and the original never read them.
 *
 * This header holds no code of the game: the tool make_schema includes it. */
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
