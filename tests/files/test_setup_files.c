/* The setup's file work (src/recomp_rt/win/setup_files.c): an update and an uninstall keep every file that the
 * player added or changed, and files of an earlier setup that nobody changed go. */
#include "host.h"
#include "setup_files.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); failed = 1; } } while (0)

static char root[1024];

static const char *at(const char *rel)
{
    static char p[2200];
    snprintf(p, sizeof p, "%s/%s", root, rel);
    return p;
}

static void put(const char *rel, const char *text)
{
    char p[2200];
    snprintf(p, sizeof p, "%s", at(rel));
    for (char *c = p + strlen(root) + 1; *c; c++)
        if (*c == '/') { *c = 0; host_mkdir(p); *c = '/'; }
    FILE *f = fopen(p, "wb");
    CHECK(f != NULL);
    if (f) { fputs(text, f); fclose(f); }
}

static int holds(const char *rel, const char *text)
{
    char b[256] = "";
    FILE *f = fopen(at(rel), "rb");
    if (!f) return 0;
    size_t n = fread(b, 1, sizeof b - 1, f);
    fclose(f);
    b[n] = 0;
    return !strcmp(b, text);
}

static int gone(const char *rel) { HostStat st; return host_stat(at(rel), &st) != 0; }

/* What the installer does: moves game aside and writes the files of one release. */
static void setup(const char *version, int zips)
{
    char from[1200], to[1200];
    snprintf(from, sizeof from, "%s", at("game"));
    snprintf(to, sizeof to, "%s", at(SETUP_STAGE));
    host_rename(from, to);
    put("game/cm0102.exe", "exe");
    put("game/Data/staff.dat", version);
    put("game/Seasons/rules.tsv", version);
    if (zips) put("game/Seasons/Summer 2002.zip", version);
    if (!strcmp(version, "v1")) put("game/Data/dropped.dat", "v1 only");
    CHECK(setup_merge(root, "kept", !zips) == 0);
}

int main(void)
{
    snprintf(root, sizeof root, "/tmp/setup-files-XXXXXX");
    if (!mkdtemp(root)) return 1;

    /* A first install, then the player adds and changes files. */
    setup("v1", 1);
    CHECK(!gone(SETUP_LIST) && gone(SETUP_STAGE) && gone("kept"));
    put("game/tactics/My 442.tct", "tactic");
    put("game/training/hard.tsh", "training");
    put("game/career.sav", "save");
    put("game/Data/extra.dat", "added");

    /* An update with the season zips unticked. */
    setup("v2", 0);
    CHECK(holds("game/tactics/My 442.tct", "tactic") && holds("game/training/hard.tsh", "training"));
    CHECK(holds("game/career.sav", "save") && holds("game/Data/extra.dat", "added"));
    CHECK(holds("game/Data/staff.dat", "v2") && holds("game/Seasons/rules.tsv", "v2"));
    CHECK(gone("game/Data/dropped.dat"));                       /* a file that v2 does not ship */
    CHECK(holds("game/Seasons/Summer 2002.zip", "v1"));         /* unticked: the old zip stays */
    CHECK(gone(SETUP_STAGE) && gone("kept"));                   /* nothing of the player's was in the way */

    /* A shipped file that the player changed is not overwritten and not lost. */
    put("game/Data/staff.dat", "patched by the player");
    setup("v3", 1);
    CHECK(holds("game/Data/staff.dat", "v3") && holds("kept/Data/staff.dat", "patched by the player"));
    CHECK(gone("kept/Data/extra.dat") && holds("game/Data/extra.dat", "added"));
    CHECK(gone("kept/Seasons/rules.tsv") && holds("game/Seasons/Summer 2002.zip", "v3"));

    /* The next update keeps the earlier kept folder as it is. */
    put("game/Data/staff.dat", "patched again");
    setup("v4", 1);
    CHECK(holds("kept/Data/staff.dat", "patched by the player") && holds("kept (2)/Data/staff.dat", "patched again"));

    /* No list (an install that an older setup made): nothing is deleted but copies of the new files. */
    host_unlink(at(SETUP_LIST));
    setup("v5", 1);
    CHECK(holds("kept (3)/Data/staff.dat", "v4") && gone("kept (3)/cm0102.exe"));
    CHECK(holds("game/tactics/My 442.tct", "tactic"));

    /* The uninstaller. */
    put("game/Seasons/rules.tsv", "changed rules");
    CHECK(setup_remove(root) == 0);
    CHECK(gone("game/cm0102.exe") && gone("game/Data/staff.dat") && gone("game/Seasons/Summer 2002.zip"));
    CHECK(holds("game/tactics/My 442.tct", "tactic") && holds("game/career.sav", "save"));
    CHECK(holds("game/Data/extra.dat", "added") && holds("game/Seasons/rules.tsv", "changed rules"));
    CHECK(!gone(SETUP_LIST));                                   /* the folder is still ours */

    /* A new install into that folder keeps them too. */
    setup("v6", 1);
    CHECK(holds("game/career.sav", "save") && holds("game/Data/staff.dat", "v6"));
    CHECK(holds("kept (4)/Seasons/rules.tsv", "changed rules"));

    char cmd[1200];
    snprintf(cmd, sizeof cmd, "rm -rf '%s'", root);
    if (system(cmd)) failed = 1;
    printf(failed ? "FAILED\n" : "all checks passed\n");
    return failed;
}
