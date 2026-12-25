/* The update check. */
#ifndef UPDATE_CHECK_H
#define UPDATE_CHECK_H

#include <stddef.h>
#include <stdint.h>

#define UPDATE_SITE "https://maxevans60.github.io/cm0102-bosman-edition/"
#define UPDATE_TIMEOUT_MS 5000
#define UPDATE_CACHE_SECONDS (24 * 60 * 60)
#define UPDATE_CHANGES_MAX 6
#define UPDATE_GAME_PAGE "https://github.com/maxevans60/cm0102-bosman-edition/releases/tag/v"
/* The address of a download of the release (update_files.py download_url): this, the version, "/" and the name. */
#define UPDATE_DOWNLOAD_PREFIX "https://github.com/maxevans60/cm0102-bosman-edition/releases/download/v"

/* The downloads of update.json, in this order (update_files.py PLATFORMS). */
enum { UPDATE_MAC, UPDATE_WINDOWS, UPDATE_LINUX, UPDATE_PLATFORMS };

/* One download of update.json (U3, U4). ok is 1 only when the entry has the form of update_files.py: a plain file
 * name, the address UPDATE_DOWNLOAD_PREFIX + version + "/" + name, 64 lower-case hex digits and a size above 0. */
typedef struct {
    int ok;
    char name[96];
    char url[256];
    char sha256[65];
    int64_t size;
} UpdateDownload;

/* What update.json says, in code page 1252 (a character outside it becomes "?"). */
typedef struct {
    char version[16];
    char date[16];
    char summary[400];
    char changes[UPDATE_CHANGES_MAX][300];
    int change_count;
    char page[96];              /* the release page of the version (UPDATE_GAME_PAGE + version) */
    UpdateDownload downloads[UPDATE_PLATFORMS];
} UpdateInfo;

typedef enum {
    UC_IDLE,            /* no check started (off, or a test run without RECOMP_UPDATE_URL) */
    UC_RUNNING,
    UC_OK,              /* info holds a file whose signature passed */
    UC_NO_NETWORK,      /* no connection, or an answer that was not 200 */
    UC_TIMEOUT,         /* no whole answer in UPDATE_TIMEOUT_MS */
    UC_BAD_SIGNATURE,   /* a missing or bad signature, or no key */
    UC_BAD_FORM         /* the signature passed, the content is not in the form of update_files.py */
} UcState;

const char *update_state_name(UcState s);

/* Versions in the form 0.8.4 (no leading zero, at most 4 digits a part, as update_files.py VERSION_RE). 0 and the
 * three parts, or -1. */
int update_version_parse(const char *s, int v[3]);
/* <0, 0 or >0. A version that does not parse is lower than every version that does. */
int update_version_cmp(const char *a, const char *b);

/* Reads a checked update.json: 0 when it has the form of update_files.py check_update_json (schema 1 and the game
 * alone, the version, the release page of the game), else -1. */
int update_parse(const char *json, size_t len, UpdateInfo *out);

/* 1 for a download file name in the form of the release files: letters, digits, ".", "-" and "_", at most 95
 * characters, not starting with ".". */
int update_name_ok(const char *name);

/* 1 when the notice shows: info's version is newer than current and than skip (Skip this version). */
int update_decide(const UpdateInfo *info, const char *current, const char *skip);

/* A site address: "http://" or "https://" host [":" port] "/" path... with a "/" at its end. base gets the scheme,
 * host and port, prefix the path (with both "/"). 0 when the address is not in that form. */
int update_split_url(const char *url, char *base, size_t base_room, char *prefix, size_t prefix_room);
/* 1 for http://127.0.0.1:<port>/... and http://localhost:<port>/.... */
int update_url_local(const char *url);

/* Wraps text into lines of at most width characters at spaces (a longer word is cut), at most max_lines lines; the
 * last line ends with "..." when text did not fit. lines[i] holds at most room bytes. */
int update_wrap(const char *text, int width, char lines[][120], int max_lines);

/* One check, blocking: fetches update.json and its signature from site (a URL as update_split_url takes), checks the
 * signature with key and the form. */
UcState update_fetch(const char *site, const uint8_t key[32], int timeout_ms, UpdateInfo *info, char **json,
                     size_t *json_len, char **sig, size_t *sig_len);

/* Checks a kept copy in folder (update.json, update.json.sig, source.txt). */
UcState update_cache_read(const char *folder, const char *site, const uint8_t key[32], int64_t now, int64_t max_age,
                          UpdateInfo *info);
/* Writes the kept copy (each file through a temporary file and a rename). 0 on success. */
int update_cache_write(const char *folder, const char *site, const char *json, size_t json_len, const char *sig,
                       size_t sig_len);

/* The check of a start, on a thread of its own: the kept copy when it is fresh, else update_fetch, then a new kept
 * copy. site, key and folder are copied. 0 when the thread runs. */
int update_check_begin(const char *site, const uint8_t key[32], const char *folder, int64_t now);
/* The state of that check, and on UC_OK the file in info (when not NULL). Any thread. */
UcState update_check_poll(UpdateInfo *info);

#endif
