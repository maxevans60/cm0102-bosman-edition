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
    check(save_loadable_name("C:\\CM\\", "Arsenal 2002-01-05.sav"), "normal save");
    check(!save_loadable_name("C:\\CM\\", "temp_save_file.sav"), "temp file");
    check(!save_loadable_name("C:\\CM\\", "TEMP_SAVE_FILE.SAV"), "temp file, upper case");
    check(!save_loadable_name("C:\\CM\\", "notes.txt"), "not a save");
    char longname[300];
    memset(longname, 'a', sizeof longname);
    memcpy(longname + 255, ".sav", 5);
    check(!save_loadable_name("C:\\CM\\", longname), "name too long for the path buffer");
    memset(longname, 'a', sizeof longname);
    memcpy(longname + 240, ".sav", 5);
    check(save_loadable_name("C:\\CM\\", longname), "name that fits");

    if (!failed) printf("save_order: ok\n");
    return failed;
}
