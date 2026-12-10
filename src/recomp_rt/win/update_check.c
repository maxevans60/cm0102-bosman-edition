/* The update check (update_check.h). */
#include "update_check.h"
#include "update_sig.h"
#include "lobby_http.h"
#include "../host.h"
#include "../host_net.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *update_state_name(UcState s)
{
    static const char *const names[] = {"idle", "running", "ok", "no network", "timeout", "bad signature",
                                        "bad form"};
    return (unsigned)s < sizeof names / sizeof *names ? names[s] : "?";
}

/* ---- versions ---- */

int update_version_parse(const char *s, int v[3])
{
    if (!s) return -1;
    for (int i = 0; i < 3; i++) {
        int n = 0, digits = 0;
        if (!isdigit((unsigned char)*s)) return -1;
        if (*s == '0' && isdigit((unsigned char)s[1])) return -1;     /* no leading zero */
        while (isdigit((unsigned char)*s)) {
            if (++digits > 4) return -1;
            n = n * 10 + (*s++ - '0');
        }
        v[i] = n;
        if (i < 2 && *s++ != '.') return -1;
    }
    return *s ? -1 : 0;
}

int update_version_cmp(const char *a, const char *b)
{
    int x[3], y[3];
    int ga = update_version_parse(a, x) == 0, gb = update_version_parse(b, y) == 0;
    if (!ga || !gb) return ga - gb;
    for (int i = 0; i < 3; i++)
        if (x[i] != y[i]) return x[i] < y[i] ? -1 : 1;
    return 0;
}

/* ---- a small JSON reader (update.json is ASCII JSON from Python's json.dumps) ---- */

typedef struct {
    const char *p, *end;
} Js;

static void ws(Js *j)
{
    while (j->p < j->end && (*j->p == ' ' || *j->p == '\n' || *j->p == '\r' || *j->p == '\t')) j->p++;
}

static int peek(Js *j)
{
    ws(j);
    return j->p < j->end ? (unsigned char)*j->p : -1;
}

static int hex4(const char *p, unsigned *out)
{
    unsigned v = 0;
    for (int i = 0; i < 4; i++) {
        int c = (unsigned char)p[i], d = isdigit(c) ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10
                                                             : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : -1;
        if (d < 0) return -1;
        v = v * 16 + (unsigned)d;
    }
    *out = v;
    return 0;
}

/* A string at j->p, into out (room bytes, cut when longer; NULL skips it). Code points above 0xff and control
 * characters become "?" (the game's text is code page 1252). -1 on a bad string. */
static int string(Js *j, char *out, size_t room)
{
    if (peek(j) != '"') return -1;
    j->p++;
    size_t n = 0;
    while (j->p < j->end && *j->p != '"') {
        unsigned c = (unsigned char)*j->p++;
        if (c < 0x20 || c >= 0x80) return -1;                     /* json.dumps(ensure_ascii=True) */
        if (c == '\\') {
            if (j->p >= j->end) return -1;
            char e = *j->p++;
            switch (e) {
            case '"': case '\\': case '/': c = (unsigned char)e; break;
            case 'b': case 'f': case 'n': case 'r': case 't': c = ' '; break;
            case 'u':
                if (j->end - j->p < 4 || hex4(j->p, &c)) return -1;
                j->p += 4;
                if (c >= 0xd800 && c <= 0xdbff && j->end - j->p >= 6 && j->p[0] == '\\' && j->p[1] == 'u') {
                    unsigned lo;
                    if (!hex4(j->p + 2, &lo) && lo >= 0xdc00 && lo <= 0xdfff) j->p += 6;
                }
                if (c < 0x20 || (c >= 0x7f && c < 0xa0) || c > 0xff) c = '?';
                break;
            default: return -1;
            }
        }
        if (out && n + 1 < room) out[n++] = (char)c;
    }
    if (j->p >= j->end) return -1;
    j->p++;
    if (out && room) out[n] = 0;
    return 0;
}

static int value(Js *j, int depth);

static int skip_container(Js *j, char open, char close, int depth)
{
    if (depth > 8) return -1;
    j->p++;
    if (peek(j) == close) {
        j->p++;
        return 0;
    }
    for (;;) {
        if (open == '{') {
            if (string(j, NULL, 0) || peek(j) != ':') return -1;
            j->p++;
        }
        if (value(j, depth + 1)) return -1;
        int c = peek(j);
        j->p++;
        if (c == close) return 0;
        if (c != ',') return -1;
    }
}

static int value(Js *j, int depth)
{
    int c = peek(j);
    if (c == '"') return string(j, NULL, 0);
    if (c == '{') return skip_container(j, '{', '}', depth);
    if (c == '[') return skip_container(j, '[', ']', depth);
    static const char *const words[] = {"true", "false", "null"};
    for (int i = 0; i < 3; i++) {
        size_t n = strlen(words[i]);
        if ((size_t)(j->end - j->p) >= n && !memcmp(j->p, words[i], n)) {
            j->p += n;
            return 0;
        }
    }
    if (c == '-' || isdigit(c)) {
        while (j->p < j->end && (isdigit((unsigned char)*j->p) || strchr("+-.eE", *j->p))) j->p++;
        return 0;
    }
    return -1;
}

/* The members of the object at o: each key must be one of keys (a list that ends with NULL) and appear once, and
 * each of keys must be there. at[i] gets the start of the value of keys[i]. */
static int members(Js o, const char *const *keys, const char **at)
{
    int count = 0, want = 0;
    while (keys[want]) at[want++] = NULL;
    if (peek(&o) != '{') return -1;
    o.p++;
    if (peek(&o) == '}') return want ? -1 : 0;
    for (;;) {
        char key[32];
        if (string(&o, key, sizeof key) || peek(&o) != ':') return -1;
        o.p++;
        int k = 0;
        while (keys[k] && strcmp(keys[k], key)) k++;
        if (!keys[k] || at[k]) return -1;
        ws(&o);
        at[k] = o.p;
        count++;
        if (value(&o, 1)) return -1;
        int c = peek(&o);
        o.p++;
        if (c == '}') break;
        if (c != ',') return -1;
    }
    return count == want ? 0 : -1;
}

static Js at_value(const char *p, const char *end) { return (Js){p, end}; }

int update_name_ok(const char *name)
{
    size_t n = strlen(name);
    if (!n || n >= sizeof ((UpdateDownload *)0)->name || name[0] == '.') return 0;
    for (size_t i = 0; i < n; i++)
        if (!isalnum((unsigned char)name[i]) && !strchr(".-_", name[i])) return 0;
    return 1;
}

/* A size: a whole number above 0 of at most 15 digits, then the end of the value. */
static int64_t size_value(const char *p, const char *end)
{
    int64_t v = 0;
    int digits = 0;
    if (p >= end || *p == '0') return -1;
    while (p < end && isdigit((unsigned char)*p)) {
        if (++digits > 15) return -1;
        v = v * 10 + (*p++ - '0');
    }
    return digits && p < end && *p && strchr(" \t\r\n,}", *p) ? v : -1;
}

/* The downloads of U3 and U4 (update_check.h UpdateDownload). An entry that is not in the form stays not ok; the
 * rest of update.json still counts, as in U2. */
static void downloads(Js d, const char *end, UpdateInfo *out)
{
    static const char *const platforms[] = {"mac", "windows", "linux", NULL};
    static const char *const keys[] = {"name", "url", "sha256", "size", NULL};
    const char *at[UPDATE_PLATFORMS], *k[4];
    if (members(d, platforms, at)) return;
    for (int p = 0; p < UPDATE_PLATFORMS; p++) {
        UpdateDownload e;
        memset(&e, 0, sizeof e);
        if (members(at_value(at[p], end), keys, k)) continue;
        Js s = at_value(k[0], end);
        char name[160], url[300], sha[80];
        if (string(&s, name, sizeof name) || !update_name_ok(name)) continue;
        s = at_value(k[1], end);
        if (string(&s, url, sizeof url)) continue;
        s = at_value(k[2], end);
        if (string(&s, sha, sizeof sha) || strlen(sha) != 64 || strspn(sha, "0123456789abcdef") != 64) continue;
        e.size = size_value(k[3], end);
        if (e.size <= 0) continue;
        snprintf(e.name, sizeof e.name, "%s", name);
        snprintf(e.url, sizeof e.url, "%s%s/%s", UPDATE_DOWNLOAD_PREFIX, out->version, e.name);
        if (strcmp(url, e.url)) continue;
        memcpy(e.sha256, sha, 65);
        e.ok = 1;
        out->downloads[p] = e;
    }
}

int update_parse(const char *json, size_t len, UpdateInfo *out)
{
    memset(out, 0, sizeof *out);
    const char *end = json + len;
    static const char *const top_keys[] = {"schema", "game", NULL};     /* the game only (Q655) */
    const char *top[2];
    Js all = at_value(json, end);
    if (members(all, top_keys, top)) return -1;
    /* Nothing after the object but white space. */
    Js rest = all;
    if (value(&rest, 0) || peek(&rest) != -1) return -1;
    /* The schema is the number 1 alone: not 1.5, 1e3 or 10. */
    if (end - top[0] < 2 || top[0][0] != '1' || !strchr(" \t\r\n,}", top[0][1])) return -1;

    static const char *const game_keys[] = {"version", "date", "summary", "changes", "release_page", "downloads",
                                            NULL};
    const char *g[6];
    if (members(at_value(top[1], end), game_keys, g)) return -1;
    Js s = at_value(g[0], end);
    if (string(&s, out->version, sizeof out->version) || update_version_parse(out->version, (int[3]){0}) != 0) return -1;
    s = at_value(g[1], end);
    if (string(&s, out->date, sizeof out->date)) return -1;
    s = at_value(g[2], end);
    if (string(&s, out->summary, sizeof out->summary)) return -1;
    s = at_value(g[4], end);
    char page[160];
    if (string(&s, page, sizeof page)) return -1;
    snprintf(out->page, sizeof out->page, "%s%s", UPDATE_GAME_PAGE, out->version);
    if (strcmp(page, out->page)) return -1;
    Js a = at_value(g[3], end);
    if (peek(&a) != '[') return -1;
    a.p++;
    if (peek(&a) == ']') a.p++;
    else
        for (;;) {
            char c[sizeof out->changes[0]];
            if (string(&a, c, sizeof c) || !c[0]) return -1;
            if (out->change_count >= UPDATE_CHANGES_MAX) return -1;
            memcpy(out->changes[out->change_count++], c, sizeof c);
            int ch = peek(&a);
            a.p++;
            if (ch == ']') break;
            if (ch != ',') return -1;
        }
    Js d = at_value(g[5], end);
    if (peek(&d) != '{') return -1;
    downloads(d, end, out);
    return 0;
}

int update_decide(const UpdateInfo *info, const char *current, const char *skip)
{
    int v[3];
    return update_version_parse(current, v) == 0 && update_version_cmp(info->version, current) > 0 &&
           update_version_cmp(info->version, skip) > 0;
}

/* ---- addresses ---- */

int update_split_url(const char *url, char *base, size_t base_room, char *prefix, size_t prefix_room)
{
    if (!url) return 0;
    size_t scheme = !strncmp(url, "https://", 8) ? 8 : !strncmp(url, "http://", 7) ? 7 : 0;
    if (!scheme) return 0;
    const char *slash = strchr(url + scheme, '/');
    if (!slash || slash == url + scheme) return 0;
    size_t n = (size_t)(slash - url), m = strlen(slash);
    if (n >= base_room || m >= prefix_room || slash[m - 1] != '/') return 0;
    if (strpbrk(slash, "?#\\ \"\r\n")) return 0;
    memcpy(base, url, n);
    base[n] = 0;
    memcpy(prefix, slash, m + 1);
    return lobby_http_usable(base);
}

int update_url_local(const char *url)
{
    char base[256], prefix[256], host[256];
    unsigned port;
    int tls;
    if (!update_split_url(url, base, sizeof base, prefix, sizeof prefix)) return 0;
    if (!lobby_http_parse(base, host, sizeof host, &port, &tls) || tls) return 0;
    return !strcmp(host, "127.0.0.1") || !strcmp(host, "localhost");
}

/* ---- text ---- */

int update_wrap(const char *text, int width, char lines[][120], int max_lines)
{
    if (width > 119) width = 119;
    if (width < 4 || max_lines < 1) return 0;
    int n = 0;
    const char *p = text;
    while (*p == ' ') p++;
    while (*p && n < max_lines) {
        size_t len = strlen(p), take = len;
        if ((int)len > width) {
            take = (size_t)width;
            while (take > 0 && p[take] != ' ') take--;
            if (!take) take = (size_t)width;                      /* a word longer than the line: cut it */
        }
        int last = n == max_lines - 1;
        if (last && take < len) {
            /* The last line: as much as fits with "...". */
            take = (size_t)width - 3;
            while (take > 0 && p[take] != ' ') take--;
            if (!take) take = (size_t)width - 3;
            while (take > 0 && p[take - 1] == ' ') take--;
            snprintf(lines[n++], 120, "%.*s...", (int)take, p);
            return n;
        }
        size_t keep = take;
        while (keep > 0 && p[keep - 1] == ' ') keep--;
        snprintf(lines[n++], 120, "%.*s", (int)keep, p);
        p += take;
        while (*p == ' ') p++;
    }
    return n;
}

/* ---- the fetch ---- */

static int left_ms(uint64_t until)
{
    uint64_t now = hn_ms();
    return now >= until ? 0 : (int)(until - now);
}

/* One GET of site + name. UC_OK with a 200 answer, else UC_NO_NETWORK or UC_TIMEOUT. */
static UcState get(const char *base, const char *prefix, const char *name, uint64_t until, LhAnswer *a)
{
    char path[512];
    snprintf(path, sizeof path, "%s%s", prefix, name);
    int ms = left_ms(until);
    if (!ms) return UC_TIMEOUT;
    lobby_http(base, "GET", path, NULL, NULL, ms, a);      /* not the lobby: the result word does not apply */
    if (a->status == 200) return UC_OK;
    if (left_ms(until) < 100) return UC_TIMEOUT;           /* lobby_http stops a little before the limit */
    fprintf(stderr, "recomp: update: %s%s: %s %d\n", base, path, a->status ? "status" : "no answer", a->status);
    return UC_NO_NETWORK;
}

static UcState check_bytes(const char *json, size_t json_len, const char *sig, size_t sig_len,
                           const uint8_t key[32], UpdateInfo *info)
{
    int r = update_sig_check((const uint8_t *)json, json_len, sig, sig_len, key);
    if (r != UPDATE_SIG_OK) {
        fprintf(stderr, "recomp: update: the signature of update.json fails (%d)\n", r);
        return UC_BAD_SIGNATURE;
    }
    if (update_parse(json, json_len, info)) {
        fprintf(stderr, "recomp: update: update.json is not in the right form\n");
        return UC_BAD_FORM;
    }
    return UC_OK;
}

UcState update_fetch(const char *site, const uint8_t key[32], int timeout_ms, UpdateInfo *info, char **json,
                     size_t *json_len, char **sig, size_t *sig_len)
{
    char base[256], prefix[256];
    *json = *sig = NULL;
    *json_len = *sig_len = 0;
    if (!update_split_url(site, base, sizeof base, prefix, sizeof prefix)) return UC_NO_NETWORK;
    uint64_t until = hn_ms() + (uint64_t)timeout_ms;
    LhAnswer *a = malloc(sizeof *a), *b = malloc(sizeof *b);
    UcState s = a && b ? UC_OK : UC_NO_NETWORK;
    if (s == UC_OK) s = get(base, prefix, "update.json", until, a);
    /* A missing signature file is a bad signature (404), not a network fault. */
    if (s == UC_OK) {
        s = get(base, prefix, "update.json.sig", until, b);
        if (s == UC_NO_NETWORK && b->status == 404) s = UC_BAD_SIGNATURE, fprintf(stderr, "recomp: update: no signature\n");
    }
    if (s == UC_OK) s = check_bytes(a->body, a->len, b->body, b->len, key, info);
    if (s == UC_OK) {
        *json = malloc(a->len + 1);
        *sig = malloc(b->len + 1);
        if (*json && *sig) {
            memcpy(*json, a->body, a->len + 1);
            memcpy(*sig, b->body, b->len + 1);
            *json_len = a->len;
            *sig_len = b->len;
        } else {
            free(*json);
            free(*sig);
            *json = *sig = NULL;
        }
    }
    free(a);
    free(b);
    return s;
}

/* ---- the kept copy ---- */

static char *read_all(const char *path, size_t max, size_t *len)
{
    FILE *f = host_fopen(path, "rb");
    if (!f) return NULL;
    char *b = malloc(max + 1);
    size_t n = b ? fread(b, 1, max + 1, f) : 0;
    fclose(f);
    if (!b || n > max) {
        free(b);
        return NULL;
    }
    b[n] = 0;
    *len = n;
    return b;
}

static int write_file(const char *folder, const char *name, const char *data, size_t len)
{
    char path[1200], tmp[1210];
    snprintf(path, sizeof path, "%s/%s", folder, name);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = host_fopen(tmp, "wb");
    if (!f) return -1;
    int ok = fwrite(data, 1, len, f) == len;
    ok = fclose(f) == 0 && ok;
    if (!ok || host_rename(tmp, path) != 0) {
        remove(tmp);
        return -1;
    }
    return 0;
}

int update_cache_write(const char *folder, const char *site, const char *json, size_t json_len, const char *sig,
                       size_t sig_len)
{
    host_mkdir(folder);
    /* source.txt last: a copy without it, or from another site, is never used. */
    char path[1200];
    snprintf(path, sizeof path, "%s/source.txt", folder);
    remove(path);
    if (write_file(folder, "update.json", json, json_len) || write_file(folder, "update.json.sig", sig, sig_len))
        return -1;
    return write_file(folder, "source.txt", site, strlen(site));
}

UcState update_cache_read(const char *folder, const char *site, const uint8_t key[32], int64_t now, int64_t max_age,
                          UpdateInfo *info)
{
    char path[1200];
    size_t n = 0, jn = 0, sn = 0;
    snprintf(path, sizeof path, "%s/source.txt", folder);
    char *source = read_all(path, 1024, &n);
    HostStat st;
    int fresh = source && !strcmp(source, site) && !host_stat(path, &st) && st.mtime <= now &&
                now - st.mtime < max_age;
    free(source);
    if (!fresh) return UC_IDLE;
    snprintf(path, sizeof path, "%s/update.json", folder);
    char *json = read_all(path, LH_BODY_MAX, &jn);
    snprintf(path, sizeof path, "%s/update.json.sig", folder);
    char *sig = read_all(path, 1024, &sn);
    UcState s = json && sig ? check_bytes(json, jn, sig, sn, key, info) : UC_IDLE;
    free(json);
    free(sig);
    return s == UC_OK ? UC_OK : UC_IDLE;
}

/* ---- the thread ---- */

static struct {
    char site[512], folder[1100];
    uint8_t key[32];
    int64_t now;
} job;
static UcState state = UC_IDLE;        /* under hn_lock */
static UpdateInfo result;              /* under hn_lock, set once with UC_OK */

static void check_thread(void *unused)
{
    (void)unused;
    UpdateInfo info;
    uint64_t started = hn_ms();
    UcState s = update_cache_read(job.folder, job.site, job.key, job.now, UPDATE_CACHE_SECONDS, &info);
    if (s == UC_OK) {
        fprintf(stderr, "recomp: update: the kept copy of today: game %s\n", info.version);
    } else {
        char *json, *sig;
        size_t jn, sn;
        s = update_fetch(job.site, job.key, UPDATE_TIMEOUT_MS, &info, &json, &jn, &sig, &sn);
        if (s == UC_OK && json && update_cache_write(job.folder, job.site, json, jn, sig, sn))
            fprintf(stderr, "recomp: update: cannot keep a copy in %s\n", job.folder);
        free(json);
        free(sig);
        fprintf(stderr, "recomp: update: check %s in %llu ms", update_state_name(s),
                (unsigned long long)(hn_ms() - started));
        if (s == UC_OK)
            fprintf(stderr, ": game %s", info.version);
        fprintf(stderr, "\n");
    }
    hn_lock();
    if (s == UC_OK) result = info;
    state = s;
    hn_unlock();
}

int update_check_begin(const char *site, const uint8_t key[32], const char *folder, int64_t now)
{
    hn_lock();
    int busy = state != UC_IDLE;
    if (!busy) state = UC_RUNNING;
    hn_unlock();
    if (busy) return -1;
    snprintf(job.site, sizeof job.site, "%s", site);
    snprintf(job.folder, sizeof job.folder, "%s", folder);
    memcpy(job.key, key, 32);
    job.now = now;
    if (hn_start() < 0 || hn_thread(check_thread, NULL) < 0) {
        hn_lock();
        state = UC_NO_NETWORK;
        hn_unlock();
        return -1;
    }
    return 0;
}

UcState update_check_poll(UpdateInfo *info)
{
    hn_lock();
    UcState s = state;
    if (s == UC_OK && info) *info = result;
    hn_unlock();
    return s;
}
