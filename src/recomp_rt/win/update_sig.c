/* The signatures of the update files (game updates spec U1, Q658). The forms are in update_sig.h. */
#include "update_sig.h"
#include "update_key.h"

#include "monocypher-ed25519.h"

#include <string.h>

static int b64_value(unsigned char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

int update_b64_decode(const char *in, size_t len, uint8_t *out, size_t cap, size_t *out_len)
{
    size_t i, o = 0;
    if (!in || len % 4 != 0) return -1;
    for (i = 0; i < len; i += 4) {
        int v[4], k, pad = 0;
        for (k = 0; k < 4; k++) {
            unsigned char c = (unsigned char)in[i + k];
            if (c == '=' && i + 4 == len && k >= 2) {
                v[k] = 0;
                pad++;
                continue;
            }
            if (pad) return -1; /* a character after '=' */
            v[k] = b64_value(c);
            if (v[k] < 0) return -1;
        }
        uint32_t w = (uint32_t)v[0] << 18 | (uint32_t)v[1] << 12 | (uint32_t)v[2] << 6 | (uint32_t)v[3];
        size_t n = 3 - (size_t)pad;
        /* The bits that the padding drops must be zero, so that each byte string has one text. */
        if ((pad == 1 && (w & 0xff)) || (pad == 2 && (w & 0xffff))) return -1;
        if (o + n > cap) return -1;
        out[o++] = (uint8_t)(w >> 16);
        if (n > 1) out[o++] = (uint8_t)(w >> 8);
        if (n > 2) out[o++] = (uint8_t)w;
    }
    if (out_len) *out_len = o;
    return 0;
}

int update_key_decode(const char *b64, uint8_t key[32])
{
    uint8_t buf[33];
    size_t n = 0;
    if (!b64 || !*b64) return UPDATE_SIG_NO_KEY;
    if (strlen(b64) != 44 || update_b64_decode(b64, 44, buf, sizeof buf, &n) != 0 || n != 32)
        return UPDATE_SIG_FORMAT;
    memcpy(key, buf, 32);
    return UPDATE_SIG_OK;
}

int update_key_builtin(uint8_t key[32])
{
    return update_key_decode(UPDATE_PUBLIC_KEY_B64, key);
}

/* 88 characters of base64 that decode to the 64 bytes of a signature. */
static int decode_sig(const char *text, size_t len, uint8_t sig[64])
{
    uint8_t buf[66];
    size_t n = 0;
    if (len != 88 || update_b64_decode(text, len, buf, sizeof buf, &n) != 0 || n != 64) return UPDATE_SIG_FORMAT;
    memcpy(sig, buf, 64);
    return UPDATE_SIG_OK;
}

int update_sig_check(const uint8_t *data, size_t len, const char *sig_text, size_t sig_len, const uint8_t key[32])
{
    uint8_t sig[64];
    if (!key) return UPDATE_SIG_NO_KEY;
    if (!data && len) return UPDATE_SIG_FORMAT;
    if (sig_text && sig_len && sig_text[sig_len - 1] == '\n') sig_len--;
    if (!sig_text || sig_len == 0) return UPDATE_SIG_MISSING;
    if (decode_sig(sig_text, sig_len, sig) != UPDATE_SIG_OK) return UPDATE_SIG_FORMAT;
    return crypto_ed25519_check(sig, key, data, len) == 0 ? UPDATE_SIG_OK : UPDATE_SIG_BAD;
}

static const char FEED_PREFIX[] = "<!-- sparkle-signatures:\nedSignature: ";

static int find_last(const uint8_t *data, size_t len, const char *needle, size_t *at)
{
    size_t n = strlen(needle), i;
    if (len < n) return 0;
    for (i = len - n + 1; i-- > 0;)
        if (!memcmp(data + i, needle, n)) {
            *at = i;
            return 1;
        }
    return 0;
}

int update_feed_check_len(const uint8_t *data, size_t len, const uint8_t key[32], size_t *content_len)
{
    size_t at, p, other;
    uint8_t sig[64];
    if (!key) return UPDATE_SIG_NO_KEY;
    if (!data || !find_last(data, len, "<!-- sparkle-signatures:", &at)) return UPDATE_SIG_MISSING;
    /* The only block: the signed part holds none. */
    if (find_last(data, at, "<!-- sparkle-signatures:", &other)) return UPDATE_SIG_FORMAT;
    p = at + sizeof FEED_PREFIX - 1;
    if (len < p || memcmp(data + at, FEED_PREFIX, sizeof FEED_PREFIX - 1) != 0) return UPDATE_SIG_FORMAT;
    if (len - p < 89 || data[p + 88] != '\n' || decode_sig((const char *)data + p, 88, sig) != UPDATE_SIG_OK)
        return UPDATE_SIG_FORMAT;
    p += 89;
    if (len - p < 8 || memcmp(data + p, "length: ", 8) != 0) return UPDATE_SIG_FORMAT;
    p += 8;
    /* The length in decimal, with no sign and no leading zero, then "\n-->\n" and the end of the file. */
    size_t start = p, n = 0;
    while (p < len && data[p] >= '0' && data[p] <= '9' && p - start < 12) n = n * 10 + (size_t)(data[p++] - '0');
    if (p == start || (data[start] == '0' && p - start > 1)) return UPDATE_SIG_FORMAT;
    if (len - p != 5 || memcmp(data + p, "\n-->\n", 5) != 0) return UPDATE_SIG_FORMAT;
    if (n != at) return UPDATE_SIG_BAD;
    if (crypto_ed25519_check(sig, key, data, at) != 0) return UPDATE_SIG_BAD;
    if (content_len) *content_len = at;
    return UPDATE_SIG_OK;
}

int update_feed_check(const uint8_t *data, size_t len, const uint8_t key[32])
{
    return update_feed_check_len(data, len, key, NULL);
}
