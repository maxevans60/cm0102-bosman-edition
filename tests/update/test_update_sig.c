/* Test of the update file signatures (src/recomp_rt/win/update_sig.c, game updates spec U1, Q658).
 *
 * Usage:
 *   update_sig_test                       the unit tests, with a test key pair made here from random bytes
 *   update_sig_test keygen <key-file>     writes a test private key in Sparkle's key file form (the base64 of a
 *                                         32-byte seed) and prints its public key in base64
 *   update_sig_test [-p] --ed-key-file <key-file> [--disable-signing-warning] <file>
 *                                         signs like Sparkle's sign_update: a .xml file gets the signature block at
 *                                         its end, any other file prints the base64 signature
 *
 * The last two forms let tests/update/test_update_files.py run tools/release/update_files.py without Sparkle and
 * without the real key. They are for tests only: the real key is made by Sparkle's generate_keys and stays in the
 * keychain (Q669). */
#include "update_sig.h"
#include "monocypher-ed25519.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(cond) do { if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); failures++; } } while (0)

static void random_bytes(uint8_t *out, size_t n)
{
    FILE *f = fopen("/dev/urandom", "rb");
    if (!f || fread(out, 1, n, f) != n) {
        fprintf(stderr, "update_sig_test: cannot read /dev/urandom\n");
        exit(2);
    }
    fclose(f);
}

static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static void b64_encode(const uint8_t *in, size_t n, char *out)
{
    size_t i, o = 0;
    for (i = 0; i + 2 < n; i += 3) {
        uint32_t v = (uint32_t)in[i] << 16 | (uint32_t)in[i + 1] << 8 | in[i + 2];
        out[o++] = B64[v >> 18 & 63]; out[o++] = B64[v >> 12 & 63];
        out[o++] = B64[v >> 6 & 63]; out[o++] = B64[v & 63];
    }
    if (n - i == 1) {
        uint32_t v = (uint32_t)in[i] << 16;
        out[o++] = B64[v >> 18 & 63]; out[o++] = B64[v >> 12 & 63]; out[o++] = '='; out[o++] = '=';
    } else if (n - i == 2) {
        uint32_t v = (uint32_t)in[i] << 16 | (uint32_t)in[i + 1] << 8;
        out[o++] = B64[v >> 18 & 63]; out[o++] = B64[v >> 12 & 63]; out[o++] = B64[v >> 6 & 63]; out[o++] = '=';
    }
    out[o] = 0;
}

static void hex_decode(const char *hex, uint8_t *out)
{
    size_t i;
    for (i = 0; hex[2 * i]; i++) {
        unsigned v;
        sscanf(hex + 2 * i, "%2x", &v);
        out[i] = (uint8_t)v;
    }
}

/* The signature block that Sparkle's sign_update puts at the end of a signed feed (common_cli/Signing.swift). */
static size_t sign_feed(uint8_t *buf, size_t len, size_t cap, const uint8_t sk[64])
{
    uint8_t sig[64];
    char sig64[100];
    crypto_ed25519_sign(sig, sk, buf, len);
    b64_encode(sig, 64, sig64);
    int n = snprintf((char *)buf + len, cap - len, "<!-- sparkle-signatures:\nedSignature: %s\nlength: %zu\n-->\n",
                     sig64, len);
    return len + (size_t)n;
}

static int read_file(const char *path, uint8_t **data, size_t *len)
{
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    *data = malloc((size_t)n + 4096);
    *len = fread(*data, 1, (size_t)n, f);
    fclose(f);
    return *len == (size_t)n ? 0 : -1;
}

static int load_key_file(const char *path, uint8_t sk[64], uint8_t pk[32])
{
    uint8_t *data, seed[32];
    size_t len, n = 0;
    if (read_file(path, &data, &len) != 0) return -1;
    while (len && (data[len - 1] == '\n' || data[len - 1] == '\r' || data[len - 1] == ' ')) len--;
    if (update_b64_decode((const char *)data, len, seed, sizeof seed, &n) != 0 || n != 32) return -1;
    crypto_ed25519_key_pair(sk, pk, seed);
    free(data);
    return 0;
}

/* sign_update's command line, for the tests of update_files.py. */
static int sign_like_sparkle(int argc, char **argv)
{
    const char *key = NULL, *file = NULL;
    int i;
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-p") || !strcmp(argv[i], "--disable-signing-warning")) continue;
        if (!strcmp(argv[i], "--ed-key-file") && i + 1 < argc) { key = argv[++i]; continue; }
        file = argv[i];
    }
    uint8_t sk[64], pk[32], *data;
    size_t len;
    if (!key || !file || load_key_file(key, sk, pk) != 0 || read_file(file, &data, &len) != 0) {
        fprintf(stderr, "update_sig_test: give --ed-key-file <key> <file>\n");
        return 2;
    }
    size_t flen = strlen(file);
    if (flen > 4 && !strcmp(file + flen - 4, ".xml")) {
        /* Like Sparkle, a block of an earlier signing goes first. */
        size_t k;
        static const char prefix[] = "<!-- sparkle-signatures:\n";
        for (k = len; k-- > 0;)
            if (len - k >= sizeof prefix - 1 && !memcmp(data + k, prefix, sizeof prefix - 1)) { len = k; break; }
        size_t n = sign_feed(data, len, len + 4096, sk);
        FILE *f = fopen(file, "wb");
        if (!f || fwrite(data, 1, n, f) != n || fclose(f) != 0) return 2;
        return 0;
    }
    uint8_t sig[64];
    char sig64[100];
    crypto_ed25519_sign(sig, sk, data, len);
    b64_encode(sig, 64, sig64);
    printf("%s\n", sig64);
    return 0;
}

static int keygen(const char *path)
{
    uint8_t seed[32], seed_copy[32], sk[64], pk[32];
    char s64[64], p64[64];
    random_bytes(seed, 32);
    memcpy(seed_copy, seed, 32);
    b64_encode(seed, 32, s64);
    crypto_ed25519_key_pair(sk, pk, seed_copy);
    b64_encode(pk, 32, p64);
    FILE *f = fopen(path, "wx");
    if (!f) { fprintf(stderr, "update_sig_test: %s exists or cannot be written\n", path); return 2; }
    fprintf(f, "%s\n", s64);
    fclose(f);
    printf("%s\n", p64);
    return 0;
}

static void test_file_signatures(void)
{
    uint8_t seed[32], sk[64], pk[32], other_sk[64], other_pk[32], sig[64];
    char sig64[100];
    random_bytes(seed, 32);
    crypto_ed25519_key_pair(sk, pk, seed);
    random_bytes(seed, 32);
    crypto_ed25519_key_pair(other_sk, other_pk, seed);

    uint8_t msg[] = "{\"schema\": 1, \"game\": {\"version\": \"0.8.4\"}}\n";
    size_t len = sizeof msg - 1;
    crypto_ed25519_sign(sig, sk, msg, len);
    b64_encode(sig, 64, sig64);

    /* A good file passes, with or without the newline at the end of the .sig file. */
    CHECK(update_sig_check(msg, len, sig64, strlen(sig64), pk) == UPDATE_SIG_OK);
    char with_nl[110];
    snprintf(with_nl, sizeof with_nl, "%s\n", sig64);
    CHECK(update_sig_check(msg, len, with_nl, strlen(with_nl), pk) == UPDATE_SIG_OK);
    /* A changed byte anywhere fails. */
    size_t i;
    for (i = 0; i < len; i++) {
        msg[i] ^= 0x01;
        CHECK(update_sig_check(msg, len, sig64, strlen(sig64), pk) == UPDATE_SIG_BAD);
        msg[i] ^= 0x01;
    }
    /* A byte more or less fails. */
    CHECK(update_sig_check(msg, len - 1, sig64, strlen(sig64), pk) == UPDATE_SIG_BAD);
    /* A missing signature fails. */
    CHECK(update_sig_check(msg, len, NULL, 0, pk) == UPDATE_SIG_MISSING);
    CHECK(update_sig_check(msg, len, "", 0, pk) == UPDATE_SIG_MISSING);
    CHECK(update_sig_check(msg, len, "\n", 1, pk) == UPDATE_SIG_MISSING);
    /* A changed signature fails, and so does one that is not 64 bytes of base64. */
    char bad[110];
    strcpy(bad, sig64);
    bad[10] = bad[10] == 'A' ? 'B' : 'A';
    CHECK(update_sig_check(msg, len, bad, strlen(bad), pk) == UPDATE_SIG_BAD);
    CHECK(update_sig_check(msg, len, sig64, strlen(sig64) - 4, pk) == UPDATE_SIG_FORMAT);
    strcpy(bad, sig64);
    bad[5] = '*';
    CHECK(update_sig_check(msg, len, bad, strlen(bad), pk) == UPDATE_SIG_FORMAT);
    snprintf(bad, sizeof bad, "%s\n\n", sig64);
    CHECK(update_sig_check(msg, len, bad, strlen(bad), pk) == UPDATE_SIG_FORMAT);
    snprintf(bad, sizeof bad, " %s", sig64);
    CHECK(update_sig_check(msg, len, bad, strlen(bad), pk) == UPDATE_SIG_FORMAT);
    /* The signature of another key fails. */
    CHECK(update_sig_check(msg, len, sig64, strlen(sig64), other_pk) == UPDATE_SIG_BAD);
    /* No key fails. */
    CHECK(update_sig_check(msg, len, sig64, strlen(sig64), NULL) == UPDATE_SIG_NO_KEY);
}

static void test_feed_signatures(void)
{
    uint8_t seed[32], sk[64], pk[32], other_sk[64], other_pk[32];
    random_bytes(seed, 32);
    crypto_ed25519_key_pair(sk, pk, seed);
    random_bytes(seed, 32);
    crypto_ed25519_key_pair(other_sk, other_pk, seed);

    const char *xml = "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<rss version=\"2.0\"><channel>"
                      "<item><title>0.8.4</title></item></channel></rss>\n";
    size_t xlen = strlen(xml);
    uint8_t buf[2048], copy[2048];
    memcpy(buf, xml, xlen);
    size_t n = sign_feed(buf, xlen, sizeof buf, sk);

    /* A good feed passes. */
    CHECK(update_feed_check(buf, n, pk) == UPDATE_SIG_OK);
    /* A changed byte of the feed or of the signature block fails. */
    size_t i;
    for (i = 0; i < n; i++) {
        memcpy(copy, buf, n);
        copy[i] ^= 0x01;
        CHECK(update_feed_check(copy, n, pk) != UPDATE_SIG_OK);
    }
    /* A feed with no signature block fails. */
    CHECK(update_feed_check((const uint8_t *)xml, xlen, pk) == UPDATE_SIG_MISSING);
    /* A cut feed fails. */
    CHECK(update_feed_check(buf, n - 1, pk) != UPDATE_SIG_OK);
    CHECK(update_feed_check(buf, xlen, pk) == UPDATE_SIG_MISSING);
    /* Bytes after the signature block fail. */
    memcpy(copy, buf, n);
    memcpy(copy + n, "<x/>\n", 5);
    CHECK(update_feed_check(copy, n + 5, pk) != UPDATE_SIG_OK);
    /* Bytes put in front of the feed fail (the length no longer names the signed part). */
    memcpy(copy, " ", 1);
    memcpy(copy + 1, buf, n);
    CHECK(update_feed_check(copy, n + 1, pk) != UPDATE_SIG_OK);
    /* A feed signed by another key fails. */
    memcpy(copy, xml, xlen);
    size_t m = sign_feed(copy, xlen, sizeof copy, other_sk);
    CHECK(update_feed_check(copy, m, pk) == UPDATE_SIG_BAD);
    /* A second signed part after a signed feed: the block must be the only one. */
    memcpy(copy, buf, n);
    memcpy(copy + n, xml, xlen);
    m = sign_feed(copy, n + xlen, sizeof copy, sk);
    CHECK(update_feed_check(copy, m, pk) == UPDATE_SIG_FORMAT);
    CHECK(update_feed_check(buf, n, NULL) == UPDATE_SIG_NO_KEY);
    /* The length line: a leading zero or too many digits is the wrong form, a wrong number fails. */
    {
        char *len_at = strstr((char *)buf, "length: ") + 8;
        char text[64];
        const char *lens[] = {"0", "1", "99999999999999", NULL};
        snprintf(text, sizeof text, "0%zu\n-->\n", xlen);
        memcpy(copy, buf, (size_t)(len_at - (char *)buf));
        memcpy(copy + (len_at - (char *)buf), text, strlen(text));
        CHECK(update_feed_check(copy, (size_t)(len_at - (char *)buf) + strlen(text), pk) == UPDATE_SIG_FORMAT);
        for (i = 0; lens[i]; i++) {
            snprintf(text, sizeof text, "%s\n-->\n", lens[i]);
            memcpy(copy + (len_at - (char *)buf), text, strlen(text));
            CHECK(update_feed_check(copy, (size_t)(len_at - (char *)buf) + strlen(text), pk) != UPDATE_SIG_OK);
        }
    }
}

/* RFC 8032, section 7.1, test 1 and test 2: the game's check is standard Ed25519, the same as Sparkle's. */
static void test_rfc8032(void)
{
    uint8_t pk[32], sig[64], msg[1];
    char sig64[100];
    hex_decode("d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a", pk);
    hex_decode("e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e065224901555fb8821590a33bacc61e39701cf9b46bd25bf5f05"
               "95bbe24655141438e7a100b", sig);
    b64_encode(sig, 64, sig64);
    CHECK(update_sig_check(msg, 0, sig64, strlen(sig64), pk) == UPDATE_SIG_OK);
    hex_decode("3d4017c3e843895a92b70aa74d1b7ebc9c982ccf2ec4968cc0cd55f12af4660c", pk);
    hex_decode("92a009a9f0d4cab8720e820b5f642540a2b27b5416503f8fb3762223ebdb69da085ac1e43e15996e458f3613d0f11d8c387b2eaeb"
               "4302aeeb00d291612bb0c00", sig);
    b64_encode(sig, 64, sig64);
    msg[0] = 0x72;
    CHECK(update_sig_check(msg, 1, sig64, strlen(sig64), pk) == UPDATE_SIG_OK);
    msg[0] = 0x73;
    CHECK(update_sig_check(msg, 1, sig64, strlen(sig64), pk) == UPDATE_SIG_BAD);
}

static void test_keys(void)
{
    uint8_t pk[32], seed[32], sk[64], made[32];
    char p64[64];
    size_t n = 0;
    /* A key of 32 bytes in base64 decodes; any other size or text does not. */
    random_bytes(seed, 32);
    crypto_ed25519_key_pair(sk, made, seed);
    b64_encode(made, 32, p64);
    CHECK(update_key_decode(p64, pk) == UPDATE_SIG_OK && memcmp(pk, made, 32) == 0);
    CHECK(update_key_decode("", pk) == UPDATE_SIG_NO_KEY);
    CHECK(update_key_decode(NULL, pk) == UPDATE_SIG_NO_KEY);
    CHECK(update_key_decode("AAAA", pk) == UPDATE_SIG_FORMAT);
    p64[3] = '!';
    CHECK(update_key_decode(p64, pk) == UPDATE_SIG_FORMAT);
    /* base64: padding, bad characters, a bad last character. */
    uint8_t out[8];
    CHECK(update_b64_decode("TWFu", 4, out, sizeof out, &n) == 0 && n == 3 && !memcmp(out, "Man", 3));
    CHECK(update_b64_decode("TWE=", 4, out, sizeof out, &n) == 0 && n == 2 && !memcmp(out, "Ma", 2));
    CHECK(update_b64_decode("TQ==", 4, out, sizeof out, &n) == 0 && n == 1 && out[0] == 'M');
    CHECK(update_b64_decode("TWF", 3, out, sizeof out, &n) != 0);
    CHECK(update_b64_decode("T=E=", 4, out, sizeof out, &n) != 0);
    CHECK(update_b64_decode("TR==", 4, out, sizeof out, &n) != 0);
    CHECK(update_b64_decode("TWFuTWFuTWFu", 12, out, sizeof out, &n) != 0);
    /* The built-in key (update_key.h) is empty or a valid key: never a broken one. */
    int built_in = update_key_builtin(pk);
    CHECK(built_in == UPDATE_SIG_OK || built_in == UPDATE_SIG_NO_KEY);
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "keygen")) return keygen(argv[2]);
    if (argc > 1) return sign_like_sparkle(argc, argv);
    test_rfc8032();
    test_keys();
    test_file_signatures();
    test_feed_signatures();
    if (failures) {
        printf("update_sig: %d failures\n", failures);
        return 1;
    }
    printf("update_sig: all passed\n");
    return 0;
}
