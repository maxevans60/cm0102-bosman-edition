/* Unit check of the order of saved games (src/recomp_rt/win/save_order.h, 0.8.0 slice 19). */
#include "save_order.h"

#include <stdio.h>
#include <stdlib.h>

static int failed;

static void check(int ok, const char *what)
{
    if (!ok) { printf("FAIL %s\n", what); failed = 1; }
}

static int cmp(const void *a, const void *b) { return save_order_cmp((const SaveEntry *)a, (const SaveEntry *)b); }

int main(void)
{
    SaveEntry list[] = {
        {"old.sav", 100, 0}, {"New.sav", 300, 5}, {"same b.sav", 200, 0}, {"Same A.sav", 200, 0},
        {"newer ns.sav", 300, 9}, {"\xc3\x89" "quipe 2002-01-05.sav", 250, 0},
    };
    qsort(list, 6, sizeof list[0], cmp);
    const char *want[] = {"newer ns.sav", "New.sav", "\xc3\x89" "quipe 2002-01-05.sav", "Same A.sav", "same b.sav", "old.sav"};
    for (int i = 0; i < 6; i++) check(!strcmp(list[i].name, want[i]), want[i]);

    /* Equal times and names that differ only by case still have one fixed order. */
    SaveEntry a = {"ab.sav", 5, 5}, b = {"AB.sav", 5, 5};
    check(save_order_cmp(&a, &b) == -save_order_cmp(&b, &a) && save_order_cmp(&a, &b) != 0, "case tie");
    check(save_order_cmp(&a, &a) == 0, "same entry");

    check(save_has_ending("a.sav") && save_has_ending("A.SAV") && !save_has_ending("a.qst") && !save_has_ending("sav")
              && !save_has_ending(".sa"), "ending");
    check(save_loadable_name("Arsenal 2002-01-05.sav"), "normal save");
    check(!save_loadable_name("temp_save_file.sav"), "temp file");
    check(!save_loadable_name("TEMP_SAVE_FILE.SAV"), "temp file, upper case");
    check(!save_loadable_name("notes.txt"), "not a save");

    char out[0x200];
    check(save_join(out, sizeof out, 0x104, "C:\\CM\\", "a.sav") && !strcmp(out, "C:\\CM\\a.sav"), "join, backslash");
    check(save_join(out, sizeof out, 0x104, "C:\\CM", "a.sav") && !strcmp(out, "C:\\CM\\a.sav"), "join, no backslash");
    check(save_join(out, sizeof out, 0x104, "/home/x/", "a.sav") && !strcmp(out, "/home/x/a.sav"), "join, slash");
    check(save_join(out, sizeof out, 0x104, "", "a.sav") && !strcmp(out, "a.sav"), "join, no folder");
    check(save_join(out, sizeof out, 0x200, "C:\\CM", "*.sav") && !strcmp(out, "C:\\CM\\*.sav"), "join, pattern");
    char name[300], folder[0x100];
    memset(name, 'a', sizeof name);
    memcpy(name + 250, ".sav", 5);
    check(save_join(out, sizeof out, 0x104, "C:\\", name) && strlen(out) == 3 + 254, "fits");
    memset(folder, 'f', 0x100 - 1);
    folder[0xff] = 0;
    memset(name, 'a', sizeof name);
    memcpy(name + 3, ".sav", 5);                              /* 255 + 1 + 7 = 263 bytes: over 0x103 */
    check(!save_join(out, sizeof out, 0x104, folder, name), "too long with the added backslash");
    memcpy(name + 3, "\0", 1);
    name[0] = 'a'; name[1] = 0;                                /* 255 + 1 + 1 = 257 */
    check(save_join(out, sizeof out, 0x104, folder, name) && strlen(out) == 257, "257 fits");
    folder[0xff] = 'f';
    folder[0xfe] = 0;                                          /* 254 + 1 + 1 + ... */
    check(!save_join(out, 100, 0x104, folder, "a.sav"), "room too small");

    unsigned char h[12] = {3, 0, 0, 0, 0x16, 0, 0, 0, 5, 0, 0, 0};
    check(save_header_ok(h, 12), "header form 3");
    h[0] = 1; check(save_header_ok(h, 12), "header form 1");
    h[0] = 4; check(save_header_ok(h, 12), "header form 4");
    h[0] = 0; check(!save_header_ok(h, 12), "header form 0");
    h[0] = 5; check(!save_header_ok(h, 12), "header form 5");
    h[0] = 3; h[4] = 0x17; check(!save_header_ok(h, 12), "quick start archive id 0x17");
    h[4] = 0x16; check(!save_header_ok(h, 11), "11 bytes");
    check(!save_header_ok(h, 0), "zero-byte file");
    h[1] = 1; check(!save_header_ok(h, 12), "form with a high byte");

    if (!failed) printf("save_order: ok\n");
    return failed;
}
