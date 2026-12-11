/* Update now on Windows: the parts with no Windows call (update_install.h). */
#include "update_install.h"
#include "../host.h"

#include "mbedtls/sha256.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(mbedtls_sha256_context) <= sizeof(((UpdateSha *)0)->state), "UpdateSha is too small");

int update_download_source(const UpdateDownload *d, const char *test_base, char *out, size_t room)
{
    if (!d->ok || !update_name_ok(d->name)) return 0;
    int n;
    if (test_base) {
        size_t len = strlen(test_base);
        if (!update_url_local(test_base) || !len || test_base[len - 1] != '/') return 0;
        n = snprintf(out, room, "%s%s", test_base, d->name);
    } else {
        n = snprintf(out, room, "%s", d->url);
    }
    return n > 0 && (size_t)n < room;
}

const char *update_test_switch(const char *name)
{
    const char *site = getenv("RECOMP_UPDATE_URL"), *v = getenv(name);
    return site && *site && update_url_local(site) && v && *v ? v : NULL;
}

void update_sha_begin(UpdateSha *s)
{
    mbedtls_sha256_context *c = (mbedtls_sha256_context *)s->state;
    mbedtls_sha256_init(c);
    mbedtls_sha256_starts(c, 0);
}

void update_sha_add(UpdateSha *s, const void *data, size_t n)
{
    mbedtls_sha256_update((mbedtls_sha256_context *)s->state, data, n);
}

void update_sha_end(UpdateSha *s, char hex[65])
{
    mbedtls_sha256_context *c = (mbedtls_sha256_context *)s->state;
    uint8_t d[32];
    mbedtls_sha256_finish(c, d);
    mbedtls_sha256_free(c);
    for (int i = 0; i < 32; i++) snprintf(hex + 2 * i, 3, "%02x", d[i]);
}

int update_pending_write(const char *folder, const char *version, const char *setup_path)
{
    char path[1200], tmp[1210];
    host_mkdir(folder);
    snprintf(path, sizeof path, "%s/pending.txt", folder);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = host_fopen(tmp, "wb");
    if (!f) return -1;
    int ok = fprintf(f, "%s\n%s\n", version, setup_path) > 0;
    ok = fclose(f) == 0 && ok;
    if (!ok || host_replace(tmp, path) != 0) {
        remove(tmp);
        return -1;
    }
    return 0;
}

static void line(char **p, char *out, size_t room)
{
    char *e = strchr(*p, '\n');
    size_t n = e ? (size_t)(e - *p) : strlen(*p);
    if (n && (*p)[n - 1] == '\r') n--;
    if (out && room) snprintf(out, room, "%.*s", (int)n, *p);
    *p += e ? (size_t)(e - *p) + 1 : n;
}

UpdatePending update_pending_take(const char *folder, const char *current, char version[16], char *setup_path,
                                  size_t setup_room)
{
    char path[1200], buf[2048];
    snprintf(path, sizeof path, "%s/pending.txt", folder);
    FILE *f = host_fopen(path, "rb");
    if (!f) return UPDATE_PENDING_NONE;
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    remove(path);
    buf[n] = 0;
    char v[16], *p = buf;
    line(&p, v, sizeof v);
    line(&p, setup_path, setup_room);
    if (version) snprintf(version, 16, "%s", v);
    /* A mark that does not name a version counts as not done: the player hears of it once. */
    return update_version_cmp(current, v) >= 0 && update_version_parse(v, (int[3]){0}) == 0 ? UPDATE_PENDING_DONE
                                                                                         : UPDATE_PENDING_NOT_DONE;
}

void update_say_text(UpdateSay what, const char *version, const char *current, char *out, size_t room)
{
    switch (what) {
    case UPDATE_SAY_REFUSED:
        snprintf(out, room, "Windows did not get permission to install Bosman Edition %s. You still have version "
                 "%s. To update later, choose Update now again, or use Download.", version, current);
        break;
    case UPDATE_SAY_NOT_STARTED:
        snprintf(out, room, "The installer of Bosman Edition %s could not start. You still have version %s. Use "
                 "Download to get the new version from the release page.", version, current);
        break;
    case UPDATE_SAY_BAD_DOWNLOAD:
        snprintf(out, room, "The download of Bosman Edition %s is not the file that the update file names. The "
                 "game did not install it, and you still have version %s.", version, current);
        break;
    case UPDATE_SAY_NO_DOWNLOAD:
        snprintf(out, room, "The download of Bosman Edition %s did not finish. You still have version %s. Try "
                 "again later, or use Download.", version, current);
        break;
    case UPDATE_SAY_NOT_DONE:
        snprintf(out, room, "The update to Bosman Edition %s did not finish. You still have version %s. Your "
                 "saves and settings did not change.", version, current);
        break;
    }
}
