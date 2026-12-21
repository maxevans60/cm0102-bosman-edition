/* "Report a bad line" (Turkish story 10): in a Turkish game, Ctrl+Shift+R (Cmd+Shift+R on a Mac) saves the
 * screen, the texts on it and the hashes of our lines among them to <user folder>/reports/<date and time>, then
 * opens the report form and that folder. The player attaches the files. user32.c takes the key, turkish.c
 * gives each drawn text and names.c tells when the game builds a screen again. Nothing here writes game memory.
 *
 * The report holds no folder path: a drawn text with one is left out, and then the screenshot too, because it
 * shows the same text.
 *
 * A test run (RECOMP_SCRIPT) saves the files and opens nothing. */
#include "win.h"
#include "cp1252.h"
#include "../host.h"
#include "turkish.h"
#include "turkish_data.h"
#include "turkish_report_text.h"
#include "turkish_text.h"

#include <SDL.h>

#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef CM0102_VERSION
#define CM0102_VERSION "dev"
#endif

/* The one place of the form's address. */
#define TURKISH_REPORT_FORM "https://github.com/maxevans60/cm0102-bosman-edition/issues/new?template=line-report.yml"

#define DRAWN_ROOM 65536
#define MATCHES 40
#define FILE_DIALOG_BUILD 0x58f7c0u

/* The texts drawn since the game last built the screen, each once, each ended by '\n'. */
static char drawn[DRAWN_ROOM];
static size_t drawn_used;
/* The hashes of those texts, so a draw does not search them all. 0 is a free place. */
#define SEEN 8192
static uint64_t seen[SEEN];
static size_t seen_used;

void turkish_report_reset(void)
{
    drawn_used = 0;
    drawn[0] = 0;
    seen_used = 0;
    memset(seen, 0, sizeof seen);
}

/* 1 when the text is held already, else 0, and it is in the set now. */
static int was_drawn(const char *text)
{
    uint64_t h = tr_hash(text) | 1;
    size_t i = (size_t)(h % SEEN);
    for (; seen[i]; i = (i + 1) % SEEN)
        if (seen[i] == h) return 1;
    seen[i] = h;
    seen_used++;
    return 0;
}

void turkish_report_drawn(const char *text)
{
    char one[2048];
    size_t n = 0;
    for (; text[n] && n + 2 < sizeof one; n++) one[n] = text[n] == '\n' || text[n] == '\r' ? ' ' : text[n];
    if (!n) return;
    one[n] = 0;
    if (was_drawn(one)) return;
    one[n++] = '\n';
    one[n] = 0;
    if (seen_used > SEEN / 2) {                             /* a long match: start the set again */
        turkish_report_reset();
        one[n - 1] = 0;
        was_drawn(one);
        one[n - 1] = '\n';
    }
    while (drawn_used + n >= DRAWN_ROOM) {                  /* a long match: the oldest half goes */
        const char *keep = strchr(drawn + drawn_used / 2, '\n');
        drawn_used = keep ? drawn_used - (size_t)(keep + 1 - drawn) : 0;
        if (keep) memmove(drawn, keep + 1, drawn_used);
        drawn[drawn_used] = 0;
    }
    memcpy(drawn + drawn_used, one, n + 1);
    drawn_used += n;
}

static void put_utf8(FILE *f, const char *s)
{
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        unsigned cp = tr_unicode(*p) ? tr_unicode(*p) : cp1252_glyph_code(*p);
        if (cp < 0x80) fputc((int)cp, f);
        else if (cp < 0x800) fprintf(f, "%c%c", 0xc0 | cp >> 6, 0x80 | (cp & 0x3f));
        else fprintf(f, "%c%c%c", 0xe0 | cp >> 12, 0x80 | ((cp >> 6) & 0x3f), 0x80 | (cp & 0x3f));
    }
}

struct Match { int fixed; uint64_t hash; const char *text; int event, block; char kind; };

static int longest_first(const void *a, const void *b)
{
    return ((const struct Match *)b)->fixed - ((const struct Match *)a)->fixed;
}

static void add_match(struct Match *m, int *count, struct Match one)
{
    if (!one.fixed) return;
    if (*count < MATCHES) m[(*count)++] = one;
    else if (one.fixed > m[MATCHES - 1].fixed) m[MATCHES - 1] = one;
    else return;
    qsort(m, (size_t)*count, sizeof *m, longest_first);
}

/* Our lines on the screen: the game texts by the hash of their English (column 1 of data/turkish/text.tsv), the
 * commentary by event, block and kind, with the hash of the Turkish. */
static void write_matches(FILE *f, const char *screen)
{
    static struct Match m[MATCHES];
    static char folded[DRAWN_ROOM];
    int count = 0;
    tr_report_fold(screen, folded, sizeof folded);
    for (size_t i = 0; i < turkish_text_count; i++) {
        const struct TurkishText *t = &turkish_texts[i];
        add_match(m, &count, (struct Match){tr_report_shows(t->text, folded), t->key, t->text, 0, 0, 0});
    }
    for (size_t i = 0; i < turkish_event_count; i++) {
        const struct TurkishEvent *e = &turkish_events[i];
        add_match(m, &count, (struct Match){tr_report_shows(e->text, folded), tr_hash(e->text), e->text, e->event,
                                            e->block, e->kind});
    }
    fputs("\nTurkish lines found in that text, longest first (hash, place, line). The hash of a game text is that of\n"
          "its English, as in data/turkish/text.tsv; the hash of a commentary line is that of the Turkish.\n", f);
    for (int i = 0; i < count; i++) {
        fprintf(f, "%016llx\t", (unsigned long long)m[i].hash);
        if (m[i].kind) fprintf(f, "commentary %d/%d %c\t", m[i].event, m[i].block, m[i].kind);
        else fputs("game text\t", f);
        put_utf8(f, m[i].text);
        fputc('\n', f);
    }
    if (!count) fputs("none found\n", f);
}

/* The folder reports/<date and time> in the user folder, made new. 0 on failure. */
static int new_folder(char *out, size_t room)
{
    char base[1100];
    snprintf(base, sizeof base, "%s/reports", win_user_dir);
    host_mkdir(base);
    time_t now = time(NULL);
    struct tm t;
    host_localtime(now, &t);
    for (int i = 1; i < 100; i++) {
        int n = snprintf(out, room, "%s/%04d%02d%02d-%02d%02d%02d", base, t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
                         t.tm_hour, t.tm_min, t.tm_sec);
        if (n < 0 || (size_t)n + 8 >= room) return 0;       /* room for "-99" */
        if (i > 1) snprintf(out + n, room - (size_t)n, "-%d", i);
        if (!host_mkdir(out)) return 1;
    }
    return 0;
}

static int write_screenshot(const char *folder)
{
    char path[1200];
    snprintf(path, sizeof path, "%s/screen.png", folder);
    SDL_Surface *s = win_screen_rgb();
    if (!s) return 0;
    FILE *f = host_fopen(path, "wb");
    int ok = f && !tr_report_png(f, s->pixels, s->w, s->h, s->pitch);
    if (f && fclose(f)) ok = 0;
    SDL_FreeSurface(s);
    return ok;
}

/* report.txt and screen.png. path_seen: a text with a folder path is on the screen. */
static int write_report(const char *folder, int *path_seen)
{
    static char screen[DRAWN_ROOM];
    char home[1024] = "", path[1200], system[256] = "";
    host_home_dir(home, sizeof home);
    const char *folders[] = {home, win_user_dir, win_game_dir, win_save_folder(), win_databases_root()};
    size_t used = 0;
    /* The game's file dialog lists folders and can cut a long path anywhere: no screen from it. */
    *path_seen = waits_polled_build() == FILE_DIALOG_BUILD;
    for (const char *at = drawn; *at; ) {
        const char *end = strchr(at, '\n');
        char one[2048];
        snprintf(one, sizeof one, "%.*s", (int)(end - at), at);
        if (tr_report_has_path(one, folders, sizeof folders / sizeof *folders)) *path_seen = 1;
        else if (waits_polled_build() != FILE_DIALOG_BUILD && used + strlen(one) + 2 < sizeof screen)
            used += (size_t)snprintf(screen + used, sizeof screen - used, "%s\n", one);
        at = end + 1;
    }
    screen[used] = 0;
    int shot = !*path_seen && write_screenshot(folder);
    if (!*path_seen && !shot) return 0;
    snprintf(path, sizeof path, "%s/report.txt", folder);
    FILE *f = host_fopen(path, "wb");
    if (!f) return 0;
    host_system_name(system, sizeof system);
    system[strcspn(system, "\r\n")] = 0;
    fprintf(f, "CM 01/02 Bosman Edition: Turkish line report\nVersion: %s\nSystem: %s\n", CM0102_VERSION, system);
    fprintf(f, "Screenshot: %s\n", shot ? "screen.png" : "none, the screen showed a folder path");
    write_matches(f, screen);
    fputs("\nText drawn since the screen opened:\n", f);
    put_utf8(f, screen);
    return !fclose(f);
}

/* One box with the button "Tamam". */
static void say(Uint32 kind, const char *text)
{
    const SDL_MessageBoxButtonData ok = {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT,
                                         0, "Tamam"};
    const SDL_MessageBoxData box = {kind, win_sdl_window(), "Çeviri hatası bildir", text, 1, &ok, NULL};
    int pressed;
    SDL_ShowMessageBox(&box, &pressed);
}

void turkish_report_key(void)
{
    char folder[1100];
    int path_seen = 0;
    int ok = new_folder(folder, sizeof folder) && write_report(folder, &path_seen);
    fprintf(stderr, "recomp: turkish report %s%s\n", ok ? "saved to " : "not saved", ok ? folder : "");
    if (getenv("RECOMP_SCRIPT")) return;        /* runs without a person get no box, browser or file window */
    if (!ok) {
        say(SDL_MESSAGEBOX_WARNING, "Rapor dosyaları kaydedilemedi.");
        return;
    }
    say(SDL_MESSAGEBOX_INFORMATION,
        path_seen ? "Rapor kaydedildi. Ekranda bir klasör yolu olabileceği için ekran görüntüsü alınmadı.\n\n"
                    "Tamam'a bastığınızda bildirim formu ve rapor klasörü açılacak. Klasördeki dosyayı forma "
                    "ekleyin. Form herkese açıktır."
                  : "Rapor kaydedildi.\n\nTamam'a bastığınızda bildirim formu ve rapor klasörü açılacak. "
                    "Klasördeki iki dosyayı forma ekleyin.\n\nForm herkese açıktır. Ekran görüntüsünde menajer "
                    "adınız görünebilir.");
    if (SDL_OpenURL(TURKISH_REPORT_FORM)) fprintf(stderr, "recomp: cannot open the report form: %s\n", SDL_GetError());
    host_open_folder(folder);
}
