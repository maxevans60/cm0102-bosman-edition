/* Test of the parts of Update now on Windows that need no Windows call (src/recomp_rt/win/update_install.c, game
 * updates spec U4): the download address (the test-only address of Q668 only when local), SHA-256, the mark of a
 * started update and the texts.
 *
 *   update_install_test [folder]     the folder for the mark (default: $TMPDIR) */
#include "update_install.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static UpdateDownload good(void)
{
    UpdateDownload d;
    memset(&d, 0, sizeof d);
    d.ok = 1;
    snprintf(d.name, sizeof d.name, "CM0102-Bosman-Edition-0.9.9-Setup.exe");
    snprintf(d.url, sizeof d.url, "%s0.9.9/%s", UPDATE_DOWNLOAD_PREFIX, d.name);
    memset(d.sha256, 'a', 64);
    d.size = 10;
    return d;
}

static void test_source(void)
{
    UpdateDownload d = good();
    char out[300];
    CHECK(update_download_source(&d, NULL, out, sizeof out) && !strcmp(out, d.url));
    CHECK(update_download_source(&d, "http://127.0.0.1:8123/files/", out, sizeof out) &&
          !strcmp(out, "http://127.0.0.1:8123/files/CM0102-Bosman-Edition-0.9.9-Setup.exe"));
    /* Q668: the test address is local http only. */
    CHECK(!update_download_source(&d, "http://127.0.0.1:8123/files", out, sizeof out));
    CHECK(!update_download_source(&d, "https://127.0.0.1:8123/files/", out, sizeof out));
    CHECK(!update_download_source(&d, "http://evil.example/files/", out, sizeof out));
    CHECK(!update_download_source(&d, "http://127.0.0.1.evil.example/", out, sizeof out));
    CHECK(!update_download_source(&d, "", out, sizeof out));
    CHECK(!update_download_source(&d, NULL, out, 10));                       /* no room */
    d.ok = 0;
    CHECK(!update_download_source(&d, NULL, out, sizeof out));
}

/* Q668: the test switches count only with a local RECOMP_UPDATE_URL. */
static void test_switches(void)
{
    unsetenv("RECOMP_UPDATE_URL");
    setenv("RECOMP_UPDATE_FILES", "http://127.0.0.1:9/files/", 1);
    setenv("RECOMP_UPDATE_TEST_DENY", "1", 1);
    CHECK(!update_test_switch("RECOMP_UPDATE_FILES") && !update_test_switch("RECOMP_UPDATE_TEST_DENY"));
    setenv("RECOMP_UPDATE_URL", UPDATE_SITE, 1);
    CHECK(!update_test_switch("RECOMP_UPDATE_FILES") && !update_test_switch("RECOMP_UPDATE_TEST_DENY"));
    setenv("RECOMP_UPDATE_URL", "http://evil.example/", 1);
    CHECK(!update_test_switch("RECOMP_UPDATE_TEST_DENY"));
    setenv("RECOMP_UPDATE_URL", "http://127.0.0.1:8123/good/", 1);
    CHECK(update_test_switch("RECOMP_UPDATE_TEST_DENY") && !strcmp(update_test_switch("RECOMP_UPDATE_TEST_DENY"), "1"));
    setenv("RECOMP_UPDATE_TEST_DENY", "", 1);
    CHECK(!update_test_switch("RECOMP_UPDATE_TEST_DENY"));
    unsetenv("RECOMP_UPDATE_URL");
    unsetenv("RECOMP_UPDATE_FILES");
    unsetenv("RECOMP_UPDATE_TEST_DENY");
}

static void test_sha(void)
{
    UpdateSha s;
    char hex[65];
    update_sha_begin(&s);
    update_sha_end(&s, hex);
    CHECK(!strcmp(hex, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    update_sha_begin(&s);
    update_sha_add(&s, "a", 1);
    update_sha_add(&s, "bc", 2);
    update_sha_end(&s, hex);
    CHECK(!strcmp(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
}

static void test_pending(const char *base)
{
    char folder[600], v[16], setup[512];
    snprintf(folder, sizeof folder, "%s/update-install-test-%d", base, (int)getpid());
    CHECK(update_pending_take(folder, "0.8.4", v, setup, sizeof setup) == UPDATE_PENDING_NONE);
    CHECK(update_pending_write(folder, "0.9.9", "C:\\Temp\\cm0102-update\\Setup.exe") == 0);
    /* The game did not change: not done, and the mark is gone after one start. */
    CHECK(update_pending_take(folder, "0.8.4", v, setup, sizeof setup) == UPDATE_PENDING_NOT_DONE);
    CHECK(!strcmp(v, "0.9.9") && !strcmp(setup, "C:\\Temp\\cm0102-update\\Setup.exe"));
    CHECK(update_pending_take(folder, "0.8.4", v, setup, sizeof setup) == UPDATE_PENDING_NONE);
    /* The new game: done. */
    CHECK(update_pending_write(folder, "0.9.9", "x") == 0);
    CHECK(update_pending_take(folder, "0.9.9", v, setup, sizeof setup) == UPDATE_PENDING_DONE);
    CHECK(update_pending_write(folder, "0.9.9", "x") == 0);
    CHECK(update_pending_take(folder, "1.0.0", NULL, NULL, 0) == UPDATE_PENDING_DONE);
    /* A dev build is older than every version. A mark with no version is not done. */
    CHECK(update_pending_write(folder, "0.9.9", "x") == 0);
    CHECK(update_pending_take(folder, "dev", v, setup, sizeof setup) == UPDATE_PENDING_NOT_DONE);
    char path[700];
    snprintf(path, sizeof path, "%s/pending.txt", folder);
    FILE *f = fopen(path, "wb");
    if (f) {
        fputs("junk\r\n", f);
        fclose(f);
    }
    CHECK(update_pending_take(folder, "0.9.9", v, setup, sizeof setup) == UPDATE_PENDING_NOT_DONE);
    CHECK(!strcmp(v, "junk") && !setup[0]);
    rmdir(folder);
}

static void test_texts(void)
{
    char t[400];
    for (int w = UPDATE_SAY_REFUSED; w <= UPDATE_SAY_NOT_DONE; w++) {
        t[0] = 0;
        update_say_text((UpdateSay)w, "0.9.9", "0.8.4", t, sizeof t);
        CHECK(strstr(t, "0.9.9") && strstr(t, "0.8.4"));
        CHECK(!strstr(t, "Editor"));                                          /* Q655 */
    }
}

int main(int argc, char **argv)
{
    const char *t = argc > 1 ? argv[1] : getenv("TMPDIR");
    test_source();
    test_switches();
    test_sha();
    test_pending(t && *t ? t : ".");
    test_texts();
    if (failures) printf("%d failures\n", failures);
    else printf("update_install: all passed\n");
    return failures ? 1 : 0;
}
