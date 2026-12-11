/* The parts of Update now on Windows (game updates spec U4, Q654, Q663) that need no Windows call, so that ctest
 * tests them on every platform: where the download comes from, its SHA-256, and the mark of an update that was
 * started (update_now_win.c has the download, the run of the installer and the quit). */
#ifndef UPDATE_INSTALL_H
#define UPDATE_INSTALL_H

#include "update_check.h"

#include <stddef.h>
#include <stdint.h>

/* The address of the download d. Normally d->url (update_parse checked it). Test only (Q668): test_base, a local
 * address with a "/" at its end (update_url_local), gives test_base + d->name; any other test_base gives nothing.
 * 1 with the address in out, else 0. */
int update_download_source(const UpdateDownload *d, const char *test_base, char *out, size_t room);

/* A test-only switch of Update now (Q668): the value of the environment variable name, only when RECOMP_UPDATE_URL
 * is a local address (update_url_local). NULL otherwise, and for an empty value. */
const char *update_test_switch(const char *name);

/* SHA-256 in parts, as lower-case hex (65 bytes with the end). */
typedef struct {
    uint8_t state[128];         /* an mbedtls_sha256_context (update_install.c checks the size) */
} UpdateSha;
void update_sha_begin(UpdateSha *s);
void update_sha_add(UpdateSha *s, const void *data, size_t n);
void update_sha_end(UpdateSha *s, char hex[65]);

/* The mark of a started update, <folder>/pending.txt: the version it installs and the downloaded installer.
 * Update now writes it just before the installer runs. The next start of the game takes it (update_pending_take). */
int update_pending_write(const char *folder, const char *version, const char *setup_path);

typedef enum {
    UPDATE_PENDING_NONE,        /* no mark */
    UPDATE_PENDING_DONE,        /* this game is the version of the mark or newer: the update ran */
    UPDATE_PENDING_NOT_DONE     /* this game is older: the installer did not run or did not end */
} UpdatePending;

/* Reads and removes the mark. version and setup_path get its lines (when not NULL). */
UpdatePending update_pending_take(const char *folder, const char *current, char version[16], char *setup_path,
                                  size_t setup_room);

/* The text that the game shows for a result: the update could not start (Windows said no, or the installer could
 * not run), the download failed its check, or the mark of the last start says the update did not end. */
typedef enum {
    UPDATE_SAY_REFUSED,         /* the player said No to Windows */
    UPDATE_SAY_NOT_STARTED,     /* the installer could not run */
    UPDATE_SAY_BAD_DOWNLOAD,    /* size or SHA-256 differ from update.json */
    UPDATE_SAY_NO_DOWNLOAD,     /* no connection, or the download stopped */
    UPDATE_SAY_NOT_DONE         /* next start: the version did not change */
} UpdateSay;
void update_say_text(UpdateSay what, const char *version, const char *current, char *out, size_t room);

#endif
