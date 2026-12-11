/* Checks the signatures of the update files with the game's own code (src/recomp_rt/win/update_sig.c) and the
 * key built into the game (src/recomp_rt/win/update_key.h). tools/release/update_files.py calls it.
 *
 * Usage:
 *   update_sig_tool key                                       prints the built-in public key (exit 4 while empty)
 *   update_sig_tool verify-file <file> <sig-file> [--key <base64>]
 *   update_sig_tool verify-feed <appcast.xml> [--key <base64>]
 *
 * --key checks against another public key, for tests. Exit 0 when the signature is good, 1 when it is not,
 * 2 on a usage or read error, 4 when there is no key. It never signs: signing is Sparkle's sign_update with the
 * key in the keychain. */
#include "update_key.h"
#include "update_sig.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* The largest file the tool reads: well above the downloads (0.8.4: 446 to 521 MB). The buffer is sized from the
 * file, so a download of the real size is read whole (Ed25519 signs the whole file). Before 0.8.4 the cap was 4 MB
 * for every file, and the release dry run failed on the .dmg. */
#define MAX_FILE ((unsigned long long)8 << 30)

static const char *const NAMES[] = {"good", "no signature", "signature or key in the wrong form",
                                    "signature does not match", "no public key"};

/* Reads a whole regular file. NULL with a reason in *why when it cannot. */
static uint8_t *read_all(const char *path, size_t *len, const char **why)
{
    struct stat st;
    FILE *f = fopen(path, "rb");
    *why = "cannot open";
    if (!f) return NULL;
    uint8_t *buf = NULL;
    size_t want = 0, n = 0;
    if (fstat(fileno(f), &st) != 0 || !S_ISREG(st.st_mode)) {
        *why = "not a file";
    } else if (st.st_size < 0 || (unsigned long long)st.st_size > MAX_FILE ||
               (unsigned long long)st.st_size >= (unsigned long long)SIZE_MAX) {
        *why = "larger than 8 GB";
    } else {
        want = (size_t)st.st_size;
        buf = malloc(want + 1);
        *why = "out of memory";
        if (buf) {
            /* One byte more than the size: a file that grows while it is read is refused. */
            n = fread(buf, 1, want + 1, f);
            *why = ferror(f) ? "cannot read" : n != want ? "changed while it was read" : NULL;
        }
    }
    fclose(f);
    if (*why) {
        free(buf);
        return NULL;
    }
    *len = n;
    return buf;
}

static int report(const char *what, int r)
{
    printf("%s: %s\n", what, NAMES[r >= 0 && r <= 4 ? r : 2]);
    return r == UPDATE_SIG_OK ? 0 : r == UPDATE_SIG_NO_KEY ? 4 : 1;
}

int main(int argc, char **argv)
{
    uint8_t key[32];
    int argn = argc, r;
    if (argc >= 2 && !strcmp(argv[1], "key")) {
        if (update_key_builtin(key) != UPDATE_SIG_OK) {
            fprintf(stderr, "update_sig_tool: the game has no update key (src/recomp_rt/win/update_key.h)\n");
            return 4;
        }
        printf("%s\n", UPDATE_PUBLIC_KEY_B64);
        return 0;
    }
    if (argc >= 4 && !strcmp(argv[argc - 2], "--key")) {
        r = update_key_decode(argv[argc - 1], key);
        argn = argc - 2;
    } else {
        r = update_key_builtin(key);
    }
    if (r != UPDATE_SIG_OK) return report("key", r);

    size_t len = 0, slen = 0;
    if (argn == 4 && !strcmp(argv[1], "verify-file")) {
        const char *why, *swhy;   /* an unreadable .sig file counts as no signature */
        uint8_t *data = read_all(argv[2], &len, &why), *sig = read_all(argv[3], &slen, &swhy);
        if (!data) { fprintf(stderr, "update_sig_tool: cannot read %s (%s)\n", argv[2], why); return 2; }
        r = update_sig_check(data, len, sig ? (const char *)sig : NULL, sig ? slen : 0, key);
        return report(argv[2], r);
    }
    if (argn == 3 && !strcmp(argv[1], "verify-feed")) {
        const char *why;
        uint8_t *data = read_all(argv[2], &len, &why);
        if (!data) { fprintf(stderr, "update_sig_tool: cannot read %s (%s)\n", argv[2], why); return 2; }
        return report(argv[2], update_feed_check(data, len, key));
    }
    fprintf(stderr, "usage: update_sig_tool key | verify-file <file> <sig-file> [--key <base64>] |"
                    " verify-feed <appcast.xml> [--key <base64>]\n");
    return 2;
}
