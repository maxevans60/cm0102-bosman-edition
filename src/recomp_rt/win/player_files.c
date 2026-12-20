/* The buttons "Report a problem" (issue 315) and "Import old files" (issue 316) of the options box, and the
 * tactics folder of a loaded save. */
#include "win.h"
#include "host.h"
#include "options.h"
#include "file_tools.h"
#include "setup_files.h"

#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---- the folders of a manager, stored in the save ----
 *
 * HUMAN_MANAGER::HUMAN_MANAGER 0x5fb430 and reset 0x5fb810 store the whole paths "<game folder>\tactics",
 * \search, \training and \print in each human record, and HUMAN_MANAGER::load 0x5fee50 reads them back from the
 * save. A save from another computer, a moved game, or the AppImage (a new mount folder on each start) then
 * points Load on the tactics screen at a folder that is not there. The folders belong to this computer, so after a
 * load each one is made again as the constructor makes it (0x90bea0), and the recent tactic files move with it. */
#define MAKE_FOLDER 0x90bea0u       /* cdecl (name, out 0x104): "<current folder>\<name>", made when missing */
#define RECORD 0xa6efu
#define SLOT 0x1ecdu

void o_005fee50(void);

static void copy_tactic(const char *name, const char *host, void *ctx)
{
    file_copy_new(host, ctx, name);
}

/* Tactic files that the old folder holds move to the new one: they were saved there after an earlier load. */
static void rescue(const char *old_folder)
{
    char dir[1200];
    win_player_subfolder("tactics", dir, sizeof dir);
    win_list_files(old_folder, "*.tct", copy_tactic, dir);
}

static void fix_folder(uint32_t field, uint32_t recents, int count, uint32_t out)
{
    static const uint32_t names[] = {0x9cf15cu, 0x9cf154u, 0x9898f4u, 0x9cf14cu};  /* tactics search training print */
    char old[0x104];
    snprintf(old, sizeof old, "%.259s", (const char *)(g_mem + field));
    const char *slash = strrchr(old, '\\');
    if (!slash) return;
    int which = -1;
    for (int i = 0; i < 4; i++)
        if (!strcasecmp(slash + 1, (const char *)(g_mem + names[i]))) which = i;
    if (which < 0) return;
    Cpu saved = cpu;
    uint32_t a[2] = {names[which], out};
    uint32_t made = rt_callback(MAKE_FOLDER, 2, a);
    cpu = saved;
    const char *now = (const char *)(g_mem + out);
    if (!made || !strcmp(old, now)) return;
    if (which == 0) rescue(old);
    size_t n = strlen(old);
    for (int i = 0; i < count; i++) {
        char *r = (char *)(g_mem + recents + (uint32_t)i * 0x104u);
        char path[0x208];
        if (strncasecmp(r, old, n) || r[n] != '\\') continue;
        if (snprintf(path, sizeof path, "%s%.259s", now, r + n) < 0x104) memcpy(r, path, strlen(path) + 1);
    }
    if (strlen(now) >= 0x104) return;
    fprintf(stderr, "recomp: folder of the save %s is now %s\n", old, now);
    memmove(g_mem + field, now, strlen(now) + 1);     /* out holds 0x104 bytes at most */
}

RT_WRAP(005fee50, load_human_managers)
{
    uint32_t self = cpu.ecx;
    o_005fee50();
    static uint32_t out;
    if (!out) out = win_static_alloc(0x104);
    uint32_t base = rd32(g_mem, self), count = rd32(g_mem, self + 4);
    for (uint32_t i = 0; base && i < count && i < 16; i++) {
        uint32_t r = base + i * RECORD;
        for (uint32_t s = 0; s < 5; s++)
            fix_folder(r + s * SLOT + 0x18f1u, r + s * SLOT + 0x19f5u, 4, out);
        fix_folder(r + 0x9ba8u, r + 0x9cacu, 4, out);
        fix_folder(r + 0xa0bcu, r + 0xa1c0u, 4, out);
        fix_folder(r + 0xa5d0u, r, 0, out);
    }
}

/* ---- the message of a button ---- */

void win_tell(const char *title, const char *msg)
{
    fprintf(stderr, "recomp: %s: %s\n", title, msg);
    if (getenv("RECOMP_SCRIPT") || getenv("RECOMP_NO_BOX")) return;
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title, msg, win_sdl_window());
}

/* ---- Report a problem ---- */

/* Adds the file at path to the zip as name. The home folder name goes out of a text file and of a save (whose
 * manager records hold the whole paths of the game folder, HUMAN_MANAGER 0x5fb430). 1 when added. */
static int add_file(Zip *z, const char *path, const char *name, int text)
{
    size_t n;
    char *b = file_read_all(path, &n);
    if (!b) return 0;
    if (!text) {
        char home[1024];
        if (host_home_dir(home, sizeof home)) bytes_scrub(b, n, home);
    } else {
        /* A log of a long session can hold hundreds of MB: the last 8 MB, from the start of a line. */
        const size_t most = 8u << 20;
        if (n > most) {
            char *from = b + n - most, *line = strchr(from, '\n');
            memmove(b, line ? line + 1 : from, strlen(line ? line + 1 : from) + 1);
        }
        char home[1024];
        char *clean = text_scrub(b, host_home_dir(home, sizeof home) ? home : NULL);
        free(b);
        if (!(b = clean)) return 0;
        n = strlen(b);
    }
    int ok = zip_add(z, name, b, n);
    free(b);
    return ok;
}

void player_report(void)
{
    char dir[1100], zip[1200], path[2300], report[1100], stamp[32], save[256] = "", msg[900];
    time_t t = time(NULL);
    struct tm tm;
    host_localtime(t, &tm);
    strftime(stamp, sizeof stamp, "%Y-%m-%d-%H%M%S", &tm);
    snprintf(dir, sizeof dir, "%s/reports", win_user_dir);
    host_mkdir(dir);
    snprintf(zip, sizeof zip, "%s/report-%s.zip", dir, stamp);
    Zip *z = zip_create(zip);
    if (!z) {
        win_tell("Report a problem", "The report could not be written. Check that the disk is not full.");
        return;
    }
    win_work_pump();
    char folder[1100];
    win_windows_path(win_save_folder(), folder, sizeof folder);
    if (win_newest_save(folder, save, sizeof save, NULL)) {
        snprintf(path, sizeof path, "%s/%s", win_save_folder(), save);
        if (!add_file(z, path, save, 0)) save[0] = 0;
    }
    win_work_pump();
    snprintf(path, sizeof path, "%s/settings.txt", win_user_dir);
    add_file(z, path, "settings.txt", 1);
    fflush(stderr);
    snprintf(path, sizeof path, "%s/game.log", win_user_dir);
    add_file(z, path, "game.log", 1);
    snprintf(path, sizeof path, "%s/game-previous.log", win_user_dir);
    add_file(z, path, "game-previous.log", 1);
    if (display_report_write("for a problem report", report, sizeof report, NULL))
        add_file(z, report, "display-report.txt", 1);
    if (!zip_close(z)) {
        host_unlink(zip);
        win_tell("Report a problem", "The report could not be written. Check that the disk is not full.");
        return;
    }
    fprintf(stderr, "recomp: problem report %s\n", zip);
    host_open_folder(dir);
    if (save[0])
        snprintf(msg, sizeof msg,
                 "The report is report-%s.zip, in the folder that just opened.\n\n"
                 "It holds your newest saved game (%.200s), your settings, the game log and the display report. "
                 "Nothing was sent. Attach the file to your forum post or GitHub issue.", stamp, save);
    else
        snprintf(msg, sizeof msg,
                 "The report is report-%s.zip, in the folder that just opened.\n\n"
                 "No saved game was found, so it holds your settings, the game log and the display report. "
                 "Nothing was sent. Attach the file to your forum post or GitHub issue.", stamp);
    win_tell("Report a problem", msg);
}

/* ---- the files that the Windows setup kept (setup_files.c) ---- */

/* A note beside the game folder names a folder. It is told once: the user folder keeps the text that was told, as
 * the install folder is not the player's to write. */
static void tell_note(const char *file, const char *told, const char *format)
{
    char note[1200], seen[1200], msg[2000];
    size_t n, m;
    snprintf(note, sizeof note, "%s/../%s", win_game_dir, file);
    char *text = file_read_all(note, &n);
    if (!text) return;
    snprintf(seen, sizeof seen, "%s/%s", win_user_dir, told);
    char *old = file_read_all(seen, &m);
    if (!old || strcmp(old, text)) {
        FILE *f = host_fopen(seen, "wb");
        if (f) {
            fputs(text, f);
            fclose(f);
        }
        text[strcspn(text, "\r\n")] = 0;
        snprintf(msg, sizeof msg, format, text);
        win_tell("Your files", msg);
    }
    free(old);
    free(text);
}

void player_kept_files(void)
{
    tell_note(SETUP_NOTE, "setup-note-seen.txt",
              "The setup put in a new game folder. Some files of the old one are not the same as the new ones, for "
              "example a game file that you changed. They are kept here:\n\n%s\n\nThe game does not use them from "
              "that folder.");
    tell_note(SETUP_STOPPED, "setup-stopped-seen.txt",
              "The setup could not put all your files back. Nothing is deleted. The rest are here:\n\n%s\n\nClose "
              "any program that uses the game folder and run the setup again.");
}

/* ---- Import old files ---- */

void player_import(void)
{
    char from[1100], tactics[1200], data[1200], msg[1200];
    const char *test = getenv("RECOMP_IMPORT_FOLDER");
    int got = test ? (snprintf(from, sizeof from, "%s", test), *test ? 1 : 0)
                   : host_pick_folder("Choose your old game folder", from, sizeof from);
    if (got < 0) {
        win_tell("Import old files", "This computer has no folder picker. Install zenity or kdialog, then try again.");
        return;
    }
    if (!got) return;
    win_player_subfolder("tactics", tactics, sizeof tactics);
    snprintf(data, sizeof data, "%s/Data", win_game_dir);
    Import r;
    import_old(from, win_save_folder(), tactics, win_databases_root(), data, win_work_pump, &r);
    if (!r.saves && !r.tactics && !r.databases && !r.training)
        snprintf(msg, sizeof msg, "%s", r.there ? "Everything in that folder is here already. Nothing was copied."
                                                : "No saved games, tactics, training files or databases were found in that folder.");
    else
        snprintf(msg, sizeof msg, "Copied %d saved game%s, %d tactic%s and %d database%s:\n\n%s%s", r.saves,
                 r.saves == 1 ? "" : "s", r.tactics, r.tactics == 1 ? "" : "s", r.databases,
                 r.databases == 1 ? "" : "s", r.names,
                 r.saves + r.tactics + r.databases > 8 ? "and more.\n" : "");
    size_t n = strlen(msg);
    if (r.training)
        n += (size_t)snprintf(msg + n, sizeof msg - n, "\nTraining files copied: %d.", r.training);
    if (r.renamed)
        n += (size_t)snprintf(msg + n, sizeof msg - n,
                              "\n%d had the name of a different file here, so the copy has a number in its name.", r.renamed);
    if (r.failed && n < sizeof msg)
        snprintf(msg + n, sizeof msg - n, "\n%d could not be copied.", r.failed);
    win_tell("Import old files", msg);
}

/* ---- the folder that the player chose with Change (issue 286) ---- */

int player_copy_files(const char *to)
{
    char tactics[1200], training[1200], databases[1100], msg[900];
    win_player_subfolder("tactics", tactics, sizeof tactics);
    win_player_subfolder("training", training, sizeof training);
    snprintf(databases, sizeof databases, "%s", win_databases_root());
    /* RECOMP_COPY_FILES: 1 Copy, 0 Do not copy, c Cancel. Escape and a box that fails are a Cancel. */
    enum { CANCEL, KEEP, COPY } answer = KEEP;
    const char *test = getenv("RECOMP_COPY_FILES");
    if (test) {
        answer = *test == '1' ? COPY : *test == 'c' ? CANCEL : KEEP;
    } else if (!getenv("RECOMP_SCRIPT") && !getenv("RECOMP_NO_BOX")) {
        const SDL_MessageBoxButtonData buttons[] = {
            {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, CANCEL, "Cancel"},
            {0, KEEP, "Do not copy"},
            {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, COPY, "Copy"},
        };
        const SDL_MessageBoxData box = {SDL_MESSAGEBOX_INFORMATION, win_sdl_window(), "Your files",
            "Copy your saved games, tactics, training files and databases to the new folder?\n\n"
            "The old files stay where they are. Nothing is written over.", 3, buttons, NULL};
        int pressed = CANCEL;
        answer = !SDL_ShowMessageBox(&box, &pressed) && (pressed == KEEP || pressed == COPY) ? pressed : CANCEL;
    }
    if (answer == CANCEL) return 0;
    if (answer == KEEP) {
        if (folder_marked(to) && folder_has_library(to)) {
            folder_link_remove(to);     /* an earlier "Do not copy" must not hide the files of this folder */
            snprintf(msg, sizeof msg, "The game uses the new folder from the next start, with the tactics, training "
                                      "files and databases that are in it. The old files stay where they are.");
        } else {
            char root[1200];
            snprintf(root, sizeof root, "%.*s", (int)(strlen(tactics) - strlen("/tactics")), tactics);
            if (!folder_link_write(to, root, databases)) {
                win_tell("Your files", "The game cannot write to that folder. The folder did not change.");
                return 0;
            }
            snprintf(msg, sizeof msg, "The game lists saved games from the new folder from the next start. It still "
                                      "reads your tactics, training files and databases where they are now.");
        }
    } else {
        Import r;
        folder_copy(win_save_folder(), tactics, training, databases, to, win_work_pump, &r);
        /* Saved games of the user folder and of the game folder are listed now, and would not be after the change. */
        folder_copy_saves(win_user_dir, to, win_work_pump, &r);
        folder_copy_saves(win_game_dir, to, win_work_pump, &r);
        folder_link_remove(to);
        folder_mark(to);
        snprintf(msg, sizeof msg, "Copied %d saved game%s, %d tactic%s and %d database%s.%s\n\nQuit and start the game "
                 "again. A game that you save before then stays in the old folder.", r.saves, r.saves == 1 ? "" : "s",
                 r.tactics, r.tactics == 1 ? "" : "s", r.databases, r.databases == 1 ? "" : "s",
                 r.failed ? " Some files could not be copied." : "");
    }
    win_tell("Your files", msg);
    return 1;
}
