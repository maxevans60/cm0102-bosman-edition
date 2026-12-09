/* Test of the update check (src/recomp_rt/win/update_check.c, game updates spec U2).
 *
 *   update_check_test                          the pure parts: versions, the reader of update.json, the decision,
 *                                              the wrap, the addresses, the kept copy
 *   update_check_test fetch <site> <key> <state> [cache folder]
 *                                              one check against a site (tests/update/update_site.py): exit 0 when
 *                                              update_check_begin ends in <state> (ok, no-network, timeout,
 *                                              bad-signature, bad-form) within the limit, and the caller never
 *                                              waits (update_check_begin returns at once). With a cache folder, the
 *                                              copy is kept there.
 *   update_check_test cached <site> <key> <cache folder>
 *                                              exit 0 when the kept copy in the folder is used with no fetch */
#include "update_check.h"
#include "update_sig.h"
#include "../../src/recomp_rt/host.h"
#include "../../src/recomp_rt/host_net.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static const char *GOOD =
    "{\n  \"schema\": 1,\n  \"game\": {\n    \"version\": \"0.9.9\",\n    \"date\": \"2026-12-20\",\n"
    "    \"summary\": \"Fixes \\\"things\\\" \\u00e9 \\u4e2d.\",\n    \"changes\": [\"One.\", \"Two\"],\n"
    "    \"release_page\": \"https://github.com/maxevans60/cm0102-bosman-edition/releases/tag/v0.9.9\",\n"
    "    \"downloads\": {\"mac\": {\"name\": \"a\", \"url\": \"b\", \"sha256\": \"c\", \"size\": 1}}\n  },\n"
    "  \"editor\": {\"version\": \"1.1.0\", \"page\": \"https://github.com/maxevans60/bosman-editor/releases/tag/v1.1.0\"}\n}\n";

static int parse_text(const char *s, UpdateInfo *i) { return update_parse(s, strlen(s), i); }

/* GOOD with one piece replaced. */
static int parse_with(const char *from, const char *to)
{
    char buf[4096];
    const char *p = strstr(GOOD, from);
    if (!p) {
        printf("test: %s not in GOOD\n", from);
        failures++;
        return 0;
    }
    snprintf(buf, sizeof buf, "%.*s%s%s", (int)(p - GOOD), GOOD, to, p + strlen(from));
    UpdateInfo i;
    return parse_text(buf, &i);
}

static void test_versions(void)
{
    int v[3];
    CHECK(update_version_parse("0.8.4", v) == 0 && v[0] == 0 && v[1] == 8 && v[2] == 4);
    CHECK(update_version_parse("10.0.12", v) == 0);
    CHECK(update_version_parse("0.8", v) < 0);
    CHECK(update_version_parse("0.8.4-rc1", v) < 0);
    CHECK(update_version_parse("0.08.4", v) < 0);
    CHECK(update_version_parse("dev", v) < 0);
    CHECK(update_version_parse("", v) < 0);
    CHECK(update_version_parse("12345.0.0", v) < 0);
    CHECK(update_version_cmp("0.8.10", "0.8.9") > 0);
    CHECK(update_version_cmp("0.8.4", "0.8.4") == 0);
    CHECK(update_version_cmp("0.8.4", "0.9.0") < 0);
    CHECK(update_version_cmp("0.8.4", "") > 0);
    CHECK(update_version_cmp("", "0.0.0") < 0);
}

static void test_parse(void)
{
    UpdateInfo i;
    CHECK(parse_text(GOOD, &i) == 0);
    CHECK(!strcmp(i.version, "0.9.9"));
    CHECK(!strcmp(i.summary, "Fixes \"things\" \xe9 ?."));
    CHECK(i.change_count == 2 && !strcmp(i.changes[1], "Two"));
    CHECK(!strcmp(i.page, "https://github.com/maxevans60/cm0102-bosman-edition/releases/tag/v0.9.9"));
    CHECK(!strcmp(i.editor_version, "1.1.0"));
    CHECK(!strcmp(i.editor_page, "https://github.com/maxevans60/bosman-editor/releases/tag/v1.1.0"));
    CHECK(parse_with("\"editor\": {\"version\": \"1.1.0\", \"page\": "
                     "\"https://github.com/maxevans60/bosman-editor/releases/tag/v1.1.0\"}", "\"editor\": null") == 0);
    /* Each of these breaks the form. */
    CHECK(parse_with("\"schema\": 1", "\"schema\": 2") < 0);
    CHECK(parse_with("\"schema\": 1", "\"schema\": 10") < 0);
    CHECK(parse_with("\"schema\": 1", "\"schema\": 1.5") < 0);
    CHECK(parse_with("\"schema\": 1", "\"schema\": 1e3") < 0);
    CHECK(parse_with("0.9.9\",\n    \"date", "0.9.9-rc1\",\n    \"date") < 0);
    CHECK(parse_with("tag/v0.9.9", "tag/v0.9.8") < 0);
    CHECK(parse_with("https://github.com/maxevans60/cm0102", "https://evil.example/maxevans60/cm0102") < 0);
    CHECK(parse_with("bosman-editor/releases/tag/v1.1.0", "bosman-editor/releases/tag/v1.0.0") < 0);
    CHECK(parse_with("\"date\"", "\"extra\": 1, \"date\"") < 0);
    CHECK(parse_with("\"changes\": [\"One.\", \"Two\"]", "\"changes\": [\"\"]") < 0);
    CHECK(parse_with("\"changes\": [\"One.\", \"Two\"]", "\"changes\": [\"1\",\"2\",\"3\",\"4\",\"5\",\"6\",\"7\"]") < 0);
    CHECK(parse_with("\"changes\": [\"One.\", \"Two\"]", "\"changes\": []") == 0);
    CHECK(parse_with("\"summary\"", "\"summary\": \"x\", \"summary\"") < 0);
    CHECK(parse_with("}\n}\n", "}\n}\nx") < 0);
    CHECK(parse_with("\"One.\"", "\"One.\xc3\xa9\"") < 0);
    CHECK(parse_text("", &i) < 0);
    CHECK(parse_text("[]", &i) < 0);
    CHECK(parse_text("{\"schema\": 1", &i) < 0);
}

static void test_decide(void)
{
    UpdateInfo i;
    int g, e;
    CHECK(parse_text(GOOD, &i) == 0);
    update_decide(&i, "0.8.4", "", "", &g, &e);
    CHECK(g == 1 && e == 1);
    update_decide(&i, "0.9.9", "", "1.1.0", &g, &e);
    CHECK(g == 0 && e == 0);
    update_decide(&i, "1.0.0", "", "1.0.9", &g, &e);
    CHECK(g == 0 && e == 1);                     /* no downgrade */
    update_decide(&i, "0.8.4", "0.9.9", "", &g, &e);
    CHECK(g == 0);                               /* Skip this version */
    update_decide(&i, "0.8.4", "0.9.8", "", &g, &e);
    CHECK(g == 1);                               /* a skip of an older version */
    update_decide(&i, "dev", "", "1.1.0", &g, &e);
    CHECK(g == 0 && e == 0);
    i.editor_version[0] = 0;
    update_decide(&i, "0.8.4", "", "", &g, &e);
    CHECK(e == 0);
}

static void test_text_and_urls(void)
{
    char lines[3][120];
    int n = update_wrap("one two three four five six seven", 10, lines, 3);
    CHECK(n == 3 && !strcmp(lines[0], "one two") && !strcmp(lines[1], "three four") && !strcmp(lines[2], "five..."));
    n = update_wrap("short", 10, lines, 3);
    CHECK(n == 1 && !strcmp(lines[0], "short"));
    n = update_wrap("abcdefghijklmnop", 10, lines, 2);
    CHECK(n == 2 && !strcmp(lines[0], "abcdefghij") && !strcmp(lines[1], "klmnop"));
    n = update_wrap("", 10, lines, 2);
    CHECK(n == 0);
    char base[256], prefix[256];
    CHECK(update_split_url(UPDATE_SITE, base, sizeof base, prefix, sizeof prefix) &&
          !strcmp(base, "https://maxevans60.github.io") && !strcmp(prefix, "/cm0102-bosman-edition/"));
    CHECK(update_split_url("http://127.0.0.1:8123/good/", base, sizeof base, prefix, sizeof prefix) &&
          !strcmp(base, "http://127.0.0.1:8123") && !strcmp(prefix, "/good/"));
    CHECK(!update_split_url("http://127.0.0.1:8123/good", base, sizeof base, prefix, sizeof prefix));
    CHECK(!update_split_url("ftp://x/", base, sizeof base, prefix, sizeof prefix));
    CHECK(!update_split_url("http://x/a?b/", base, sizeof base, prefix, sizeof prefix));
    CHECK(update_url_local("http://127.0.0.1:8123/good/"));
    CHECK(update_url_local("http://localhost:9/"));
    CHECK(!update_url_local("https://127.0.0.1:8123/good/"));
    CHECK(!update_url_local("http://127.0.0.2/"));
    CHECK(!update_url_local("http://127.0.0.1.evil.example/"));
    CHECK(!update_url_local(UPDATE_SITE));
}

static int state_of(const char *name)
{
    static const char *const names[] = {"idle", "running", "ok", "no-network", "timeout", "bad-signature",
                                        "bad-form"};
    for (int i = 0; i < 7; i++)
        if (!strcmp(name, names[i])) return i;
    return -1;
}

static int run_check(const char *site, const char *key64, const char *want, const char *folder)
{
    uint8_t key[32];
    if (update_key_decode(key64, key) != 0) {
        printf("bad key\n");
        return 2;
    }
    char tmp[256];
    if (!folder) {
        const char *t = getenv("TMPDIR");
        snprintf(tmp, sizeof tmp, "%s/update-check-test-%d", t && *t ? t : ".", (int)getpid());
        folder = tmp;
    }
    uint64_t t0 = hn_ms();
    if (update_check_begin(site, key, folder, (int64_t)time(NULL)) != 0) {
        printf("FAIL: no thread\n");
        return 1;
    }
    uint64_t returned = hn_ms() - t0;
    UcState s;
    UpdateInfo info;
    while ((s = update_check_poll(&info)) == UC_RUNNING && hn_ms() - t0 < 20000) hn_sleep(20);
    uint64_t took = hn_ms() - t0;
    printf("state %s after %llu ms (begin returned after %llu ms)\n", update_state_name(s), (unsigned long long)took,
           (unsigned long long)returned);
    /* UPDATE_TEST_SLOW=k: k times the slack, for the Windows build under wine in an emulated container. */
    int slow = getenv("UPDATE_TEST_SLOW") ? atoi(getenv("UPDATE_TEST_SLOW")) : 1;
    if (slow < 1) slow = 1;
    int ok = (int)s == state_of(want) && returned < 100u * (unsigned)slow &&
             took < UPDATE_TIMEOUT_MS + 1500u * (unsigned)slow;
    if (s == UC_OK) {
        printf("game %s, %d changes, editor %s\n", info.version, info.change_count, info.editor_version);
        if (strcmp(info.version, "0.9.9")) ok = 0;
    }
    if (!ok) printf("FAIL: want %s\n", want);
    return ok ? 0 : 1;
}

static int run_cached(const char *site, const char *key64, const char *folder)
{
    uint8_t key[32];
    UpdateInfo info;
    if (update_key_decode(key64, key) != 0) return 2;
    UcState s = update_cache_read(folder, site, key, (int64_t)time(NULL), UPDATE_CACHE_SECONDS, &info);
    int ok = s == UC_OK && !strcmp(info.version, "0.9.9");
    /* Another site, or a copy over a day old, is not used. */
    ok = ok && update_cache_read(folder, "http://127.0.0.1:1/other/", key, (int64_t)time(NULL),
                                 UPDATE_CACHE_SECONDS, &info) == UC_IDLE;
    ok = ok && update_cache_read(folder, site, key, (int64_t)time(NULL) + UPDATE_CACHE_SECONDS + 5,
                                 UPDATE_CACHE_SECONDS, &info) == UC_IDLE;
    /* A changed kept copy fails its signature again. */
    char path[1200];
    snprintf(path, sizeof path, "%s/update.json", folder);
    FILE *f = fopen(path, "r+b");
    if (f) {
        fseek(f, 20, SEEK_SET);
        int c = fgetc(f);
        fseek(f, 20, SEEK_SET);
        fputc(c ^ 1, f);
        fclose(f);
    }
    ok = ok && update_cache_read(folder, site, key, (int64_t)time(NULL), UPDATE_CACHE_SECONDS, &info) == UC_IDLE;
    printf("%s: the kept copy\n", ok ? "ok" : "FAIL");
    return ok ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (argc >= 5 && !strcmp(argv[1], "fetch")) return run_check(argv[2], argv[3], argv[4], argc > 5 ? argv[5] : NULL);
    if (argc == 5 && !strcmp(argv[1], "cached")) return run_cached(argv[2], argv[3], argv[4]);
    test_versions();
    test_parse();
    test_decide();
    test_text_and_urls();
    if (failures) printf("%d failures\n", failures);
    else printf("update_check: all passed\n");
    return failures ? 1 : 0;
}
