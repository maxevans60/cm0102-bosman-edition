/* The signatures of the update files (game updates spec U1, Q658): standard Ed25519 (RFC 8032), the same as
 * Sparkle's sign_update, checked with Monocypher.
 *
 * Two forms:
 *   update.json + update.json.sig   the .sig file holds the base64 signature of every byte of update.json, with
 *                                   one optional newline at its end (update_sig_check).
 *   appcast.xml                     Sparkle's signed feed: the feed, then one block
 *                                   "<!-- sparkle-signatures:\nedSignature: <base64>\nlength: <n>\n-->\n", where n is
 *                                   the byte count of the feed before the block (update_feed_check). The check is
 *                                   stricter than Sparkle's: the block must be the only one, end the file and name
 *                                   the exact length.
 *
 * A caller checks the signature before it reads anything in the file. */
#ifndef UPDATE_SIG_H
#define UPDATE_SIG_H

#include <stddef.h>
#include <stdint.h>

enum {
    UPDATE_SIG_OK = 0,
    UPDATE_SIG_MISSING = 1, /* no signature */
    UPDATE_SIG_FORMAT = 2,  /* a signature or key that is not in the right form */
    UPDATE_SIG_BAD = 3,     /* the signature does not match the bytes and the key */
    UPDATE_SIG_NO_KEY = 4,  /* no public key */
};

/* Strict base64 with padding. 0 on success, -1 on a bad character, bad padding or an output over cap. */
int update_b64_decode(const char *in, size_t len, uint8_t *out, size_t cap, size_t *out_len);

/* Decodes a public key in base64 (44 characters, 32 bytes). */
int update_key_decode(const char *b64, uint8_t key[32]);

/* The key built into the game (update_key.h). UPDATE_SIG_NO_KEY while it is empty. */
int update_key_builtin(uint8_t key[32]);

/* Checks a detached signature (the text of a .sig file) over data. */
int update_sig_check(const uint8_t *data, size_t len, const char *sig_text, size_t sig_len, const uint8_t key[32]);

/* Checks a feed signed by Sparkle. On UPDATE_SIG_OK, *content_len (when not NULL) is the length of the signed
 * feed before the block. */
int update_feed_check_len(const uint8_t *data, size_t len, const uint8_t key[32], size_t *content_len);
int update_feed_check(const uint8_t *data, size_t len, const uint8_t key[32]);

#endif
