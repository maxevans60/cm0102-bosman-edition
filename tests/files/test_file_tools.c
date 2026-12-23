/* file_tools.c: the zip of "Report a problem", the home folder name and the copy of "Import old files". */
#include "file_tools.h"
#include "host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int fails;
#define CHECK(x) do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); fails++; } } while (0)

static void write_file(const char *path, const char *s)
{
    FILE *f = host_fopen(path, "wb");
    if (!f) { printf("cannot write %s\n", path); exit(1); }
    fputs(s, f);
    fclose(f);
}

/* A saved game: the 12 bytes of the archive header (save_order.h), then the text. */
static void write_save(const char *path, const char *s)
{
    static const unsigned char h[12] = {3, 0, 0, 0, 0x16, 0, 0, 0, 0, 0, 0, 0};
    FILE *f = host_fopen(path, "wb");
    if (!f) { printf("cannot write %s\n", path); exit(1); }
    fwrite(h, 1, sizeof h, f);
    fputs(s, f);
    fclose(f);
}

static int holds(const char *path, const char *s)
{
    size_t n;
    char *b = file_read_all(path, &n);
    int ok = b && !strcmp(b, s);
    free(b);
    return ok;
}

static int holds_save(const char *path, const char *s)
{
    size_t n;
    char *b = file_read_all(path, &n);
    int ok = b && n == 12 + strlen(s) && b[4] == 0x16 && !strcmp(b + 12, s);
    free(b);
    return ok;
}

int main(void)
{
    char *s = text_scrub("a /Users/Ann/x C:\\users\\ann\\y /Users/Annie /home/ann\ngame_password = secret\nann\n",
                         "/Users/Ann/");
    CHECK(!strcmp(s, "a /Users/<user>/x C:\\users\\<user>\\y /Users/Annie /home/<user>\ngame_password =\nann\n"));
    free(s);
    char bin[] = "C:\\Users\\ANN\\x\0/home/ann\0/annie/ ann\\";
    bytes_scrub(bin, sizeof bin - 1, "/Users/Ann");
    CHECK(!memcmp(bin, "C:\\Users\\xxx\\x\0/home/xxx\0/annie/ ann\\", sizeof bin));
    s = text_scrub("x = 1\n  Game_Password\t= secret\r\ngame_passwords = kept\n", NULL);
    CHECK(!strcmp(s, "x = 1\ngame_password =\r\ngame_passwords = kept\n"));
    free(s);

    char root[64], p[600];
    snprintf(root, sizeof root, "files-test-%ld", (long)time(NULL));
    const char *dirs[] = {"", "/old", "/old/tactics", "/old/Databases", "/old/Databases/May 2026", "/new", "/own"};
    for (int i = 0; i < 7; i++) { snprintf(p, sizeof p, "%s%s", root, dirs[i]); host_mkdir(p); }
    snprintf(p, sizeof p, "%s/old/Career.sav", root); write_save(p, "save one");
    snprintf(p, sizeof p, "%s/old/Other game.sav", root); write_file(p, "a save of another game");
    snprintf(p, sizeof p, "%s/old/temp_save_file.sav", root); write_file(p, "no");
    snprintf(p, sizeof p, "%s/old/tactics/Mine.tct", root); write_file(p, "tactic");
    char from[600], saves[600], tactics[600], db[600], own[600];
    snprintf(from, sizeof from, "%s/old", root);
    snprintf(saves, sizeof saves, "%s/new", root);
    snprintf(tactics, sizeof tactics, "%s/new/tactics", root);
    snprintf(db, sizeof db, "%s/new", root);
    snprintf(own, sizeof own, "%s/own", root);
    Import r;
    import_old(from, saves, tactics, db, own, NULL, &r);
    CHECK(r.saves == 1 && r.tactics == 1 && !r.there && !r.failed);
    snprintf(p, sizeof p, "%s/new/Career.sav", root); CHECK(holds_save(p, "save one"));
    import_old(from, saves, tactics, db, own, NULL, &r);
    CHECK(!r.saves && !r.tactics && r.there == 2);
    snprintf(p, sizeof p, "%s/old/Career.sav", root); write_save(p, "save two");
    import_old(from, saves, tactics, db, own, NULL, &r);
    CHECK(r.saves == 1 && r.renamed == 1);
    snprintf(p, sizeof p, "%s/new/Career.sav", root); CHECK(holds_save(p, "save one"));
    snprintf(p, sizeof p, "%s/new/Career (2).sav", root); CHECK(holds_save(p, "save two"));

    /* A database folder, and a Data folder that is the game's own with one file more. */
    static const char *const data[] = {"city", "club", "club_comp", "club_comp_history", "colour", "common_names",
        "continent", "first_names", "index", "nat_club", "nation", "nation_comp", "nation_comp_history", "officials",
        "second_names", "stadium", "staff", "staff_comp", "staff_comp_history", "staff_history"};
    snprintf(p, sizeof p, "%s/old/Data", root); host_mkdir(p);
    for (int i = 0; i < 20; i++) {
        snprintf(p, sizeof p, "%s/old/Databases/May 2026/%s.dat", root, data[i]); write_file(p, "new data");
        snprintf(p, sizeof p, "%s/old/Data/%s.dat", root, data[i]); write_file(p, "plain");
        snprintf(p, sizeof p, "%s/own/%s.dat", root, data[i]); write_file(p, "plain");
    }
    snprintf(p, sizeof p, "%s/old/Data/extra.dat", root); write_file(p, "extra");
    import_old(from, saves, tactics, db, own, NULL, &r);
    CHECK(r.databases == 1 && !r.failed);
    snprintf(p, sizeof p, "%s/new/Databases/May 2026/staff.dat", root); CHECK(holds(p, "new data"));
    import_old(from, saves, tactics, db, own, NULL, &r);
    CHECK(!r.databases);
    snprintf(p, sizeof p, "%s/own/staff.dat", root); write_file(p, "other");
    import_old(from, saves, tactics, db, own, NULL, &r);
    CHECK(r.databases == 1);
    snprintf(p, sizeof p, "%s/new/Databases/old/staff.dat", root); CHECK(holds(p, "plain"));
    /* The Data folder picked itself: the database takes the name of its game folder. */
    snprintf(p, sizeof p, "%s/game2", root); host_mkdir(p);
    snprintf(p, sizeof p, "%s/game2/Data", root); host_mkdir(p);
    for (int i = 0; i < 20; i++) { snprintf(p, sizeof p, "%s/game2/Data/%s.dat", root, data[i]); write_file(p, "two"); }
    snprintf(from, sizeof from, "%s/game2/Data/", root);
    import_old(from, saves, tactics, db, own, NULL, &r);
    CHECK(r.databases == 1);
    snprintf(p, sizeof p, "%s/new/Databases/game2/staff.dat", root); CHECK(holds(p, "two"));

    /* A .part folder left by a failed import does not block the next one. "C:" stands for a Windows drive root. */
    snprintf(p, sizeof p, "%s/C:", root); host_mkdir(p);
    snprintf(p, sizeof p, "%s/C:/Data", root); host_mkdir(p);
    for (int i = 0; i < 20; i++) { snprintf(p, sizeof p, "%s/C:/Data/%s.dat", root, data[i]); write_file(p, "drive"); }
    snprintf(p, sizeof p, "%s/new/Databases/Old game.part", root); host_mkdir(p);
    snprintf(p, sizeof p, "%s/new/Databases/Old game.part/staff.dat", root); write_file(p, "cut short");
    snprintf(p, sizeof p, "%s/new/Databases/Old game.part/stale.dat", root); write_file(p, "stale");
    snprintf(from, sizeof from, "%s/C:/Data", root);
    import_old(from, saves, tactics, db, own, NULL, &r);
    CHECK(r.databases == 1 && !r.failed);
    snprintf(p, sizeof p, "%s/new/Databases/Old game/staff.dat", root); CHECK(holds(p, "drive"));
    snprintf(p, sizeof p, "%s/new/Databases/Old game/stale.dat", root); CHECK(!holds(p, "stale"));
    /* A whole database in a .part folder stays: Setup Game lists it, so an import does not delete its files. */
    snprintf(p, sizeof p, "%s/new/Databases/game2.part", root); host_mkdir(p);
    for (int i = 0; i < 20; i++) { snprintf(p, sizeof p, "%s/new/Databases/game2.part/%s.dat", root, data[i]); write_file(p, "kept"); }
    snprintf(p, sizeof p, "%s/other", root); host_mkdir(p);
    snprintf(p, sizeof p, "%s/other/game2", root); host_mkdir(p);
    for (int i = 0; i < 20; i++) { snprintf(p, sizeof p, "%s/other/game2/%s.dat", root, data[i]); write_file(p, "new"); }
    snprintf(p, sizeof p, "%s/other/training", root); host_mkdir(p);
    snprintf(p, sizeof p, "%s/other/training/a.tsh", root); write_file(p, "schedule");
    snprintf(p, sizeof p, "%s/other/training/notes.txt", root); write_file(p, "private");
    snprintf(from, sizeof from, "%s/other", root);
    import_old(from, saves, tactics, db, own, NULL, &r);
    CHECK(r.databases == 1 && r.training == 1 && !r.failed);
    snprintf(p, sizeof p, "%s/new/Databases/game2.part/staff.dat", root); CHECK(holds(p, "kept"));
    snprintf(p, sizeof p, "%s/new/Databases/game2 (2)/staff.dat", root); CHECK(holds(p, "new"));
    /* The player's folder (issue 286): what counts as files, the mark, and the copy that writes over nothing. */
    char u[1100], d[1200];
    snprintf(u, sizeof u, "%s/user", root); host_mkdir(u);
    snprintf(p, sizeof p, "%s/settings.txt", u); write_file(p, "x");
    snprintf(p, sizeof p, "%s/tactics", u); host_mkdir(p);
    CHECK(!folder_has_files(u) && !folder_has_saves(u));
    snprintf(p, sizeof p, "%s/tactics/a.tct", u); write_file(p, "tac");
    CHECK(folder_has_files(u));
    snprintf(p, sizeof p, "%s/career.sav", u); write_save(p, "one");
    snprintf(p, sizeof p, "%s/training", u); host_mkdir(p);
    snprintf(p, sizeof p, "%s/training/hard.tsh", u); write_file(p, "run");
    snprintf(d, sizeof d, "%s/docs/" PLAYER_FOLDER_NAME, root);
    CHECK(folder_has_saves(u));
    CHECK(folder_usable(d) && !folder_marked(d) && !folder_has_files(d));
    CHECK(folder_mark(d) && folder_marked(d) && !folder_has_files(d));
    snprintf(p, sizeof p, "%s/career.sav", d); write_save(p, "two");
    char tdir[1200], rdir[1200];
    snprintf(tdir, sizeof tdir, "%s/tactics", u);
    snprintf(rdir, sizeof rdir, "%s/training", u);
    folder_copy(u, tdir, rdir, u, d, NULL, &r);
    CHECK(r.saves == 1 && r.tactics == 1 && r.renamed == 1 && !r.failed);
    CHECK(holds_save(p, "two"));
    snprintf(p, sizeof p, "%s/career (2).sav", d); CHECK(holds_save(p, "one"));
    snprintf(p, sizeof p, "%s/career.sav", u); CHECK(holds_save(p, "one"));
    snprintf(p, sizeof p, "%s/training/hard.tsh", d); CHECK(holds(p, "run"));
    snprintf(p, sizeof p, "%s/tactics/a.tct", d); CHECK(holds(p, "tac"));
    snprintf(p, sizeof p, "%s/career.sav/x", u); CHECK(!folder_usable(p));

    /* One folder, however it is spelled. */
    snprintf(p, sizeof p, "%s/", u); CHECK(folder_same(u, p) && !folder_same(u, d));
    snprintf(p, sizeof p, "%s/nowhere", root); CHECK(!folder_same(u, p));
    /* "Do not copy": the new folder names where the other files stay. A folder that is gone reads as empty. */
    char linked[1200], troot[1100], droot[1100];
    snprintf(linked, sizeof linked, "%s/linked", root);
    CHECK(!folder_link_read(linked, troot, droot, sizeof troot));
    snprintf(p, sizeof p, "%s/gone", root);
    CHECK(folder_link_write(linked, u, p) && folder_link_read(linked, troot, droot, sizeof troot));
    CHECK(!strcmp(troot, u) && !*droot && !folder_has_library(linked));
    folder_link_remove(linked);
    CHECK(!folder_link_read(linked, troot, droot, sizeof troot));
    /* The saved games of one more folder, added to the counts. */
    int before = r.saves;
    snprintf(p, sizeof p, "%s/more", root); host_mkdir(p);
    snprintf(p, sizeof p, "%s/more/game folder.sav", root); write_save(p, "three");
    snprintf(from, sizeof from, "%s/more", root);
    folder_copy_saves(from, d, NULL, &r);
    CHECK(r.saves == before + 1);
    snprintf(p, sizeof p, "%s/game folder.sav", d); CHECK(holds_save(p, "three"));

    snprintf(p, sizeof p, "%s/t.zip", root);
    Zip *z = zip_create(p);
    CHECK(z != NULL);
    static char big[200000];
    for (size_t i = 0; i < sizeof big; i++) big[i] = (char)(i % 251 < 200 ? i / 700 : rand());
    CHECK(zip_add(z, "big.bin", big, sizeof big));
    CHECK(zip_add(z, "empty.txt", "", 0));
    CHECK(zip_close(z));
    FILE *f = fopen("zip-path.txt", "w");
    fprintf(f, "%s\n", p);
    fclose(f);
    f = fopen("zip-big.bin", "wb");
    fwrite(big, 1, sizeof big, f);
    fclose(f);
    printf(fails ? "%d FAILED\n" : "file tools ok\n", fails);
    return fails != 0;
}
