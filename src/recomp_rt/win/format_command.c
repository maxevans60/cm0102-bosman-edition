/* The command line of the format check (Bosman Editor slice G4; contract docs/format-file.md, "The command line").
 *
 *   cm0102_recomp [--game <folder>] --check-formats <formats.tsv> --year <Y> [--database <folder>] [--out <report>]
 *       Checks a format file for a new game from the start year Y (season_format_check.h) and writes the report. With
 *       --database (the folder of the database's index.dat and .dat files) it also checks the names and the records of
 *       the created competitions (codes name and record, season_format_db.h). The report:
 *       "#bosman-format-check<TAB>1", a line "fault<TAB>line<TAB>id<TAB>code<TAB>text" for each fault, then
 *       "result<TAB>pass|refused<TAB><faults>". No window opens and nothing is written but the report.
 *
 *   cm0102_recomp [--game <folder>] --play-formats <database folder> --work <folder> [--nations all|england]
 *                 [--out <report>]
 *       Plays a test season on a copy of the database folder (its formats.tsv with it): a new game (Arsenal, all
 *       nations or England), on holiday at the test turbo (RECOMP_TURBO=6) with the daily checks on (RECOMP_CHECKS=1)
 *       for PLAY_DAYS game days, through the season change, then a save. No window opens. The work folder gets the
 *       user folder of the game (user/) and its log (game.log). The report: "#bosman-format-play<TAB>1", a line
 *       "format<TAB>text" for each log line of the format file, "box<TAB>text" for each message box, "check<TAB>text"
 *       for each line of the daily checks, then "result<TAB>pass|fail<TAB><boxes><TAB><checks><TAB>saved|nosave".
 *       Pass: a save, no box and no check line. A refused format file shows its box, so it fails.
 *
 * Exit code 0 for pass, 1 for refused or fail, 2 when the command cannot run (a missing file or folder, a bad
 * argument, no rules table); then the report holds "result<TAB>error<TAB>0" after the line "error<TAB>text". */
#include "win.h"
#include "format_command.h"
#include "native.h"
#include "season_format_check.h"
#include "season_format_db.h"
#include "season_formats.h"
#include "season_rules.h"
#include "../host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#else
#include <unistd.h>
#endif

/* The days of the test season: from the first human turn (14 July of the start year for the 3.9.68 data) past the
 * season change of July, into the next season. */
#define PLAY_DAYS 400
#define MAX_FILE (4u << 20)

/* The new game steps of tests/smoke/smoke_run.py in classic mode, then the holiday: Arsenal, with all nations
 * (Select All) or England, changing rules on. format_play_steps_check.py compares them with the smoke tools. */
const char *const format_play_steps_all =
    "wait screen:0x823950; 8200 click 522 272; 8500 click 662 524; wait setup; 2500 click 277 177; wait leagues; "
    "2000 click 592 155; 4500 click 705 572; wait screen:0x81e8d0; 2500 click 705 572; wait typing 3600000; "
    "1000 type Test; 3000 click 560 310; 4000 type Smoke; 7000 click 705 572; wait screen:0x821900; "
    "1000 click 705 572; wait screen:0x822260; 2000 click 155 188; wait screen:0x454900; 1000 click 722 14; "
    "wait screen:0x822aa0; 1000 click 705 572; wait screen:0x81ff10; 1000 click 705 572; wait first-news 3600000; "
    "2500 click 45 165; wait popup; 1000 click 150 427; wait screen:0x6b2d80; 1000 click 705 572";
const char *const format_play_steps_england =
    "wait screen:0x823950; 8200 click 522 272; 8500 click 662 524; wait setup; 2500 click 277 177; wait leagues; "
    "2500 click 705 572; wait typing; 1000 type Test; 3000 click 560 310; 4000 type Smoke; 7000 click 705 572; "
    "wait screen:0x821900; 1000 click 705 572; wait screen:0x822260; 1000 click 155 163; wait screen:0x454900; "
    "1000 click 722 14; wait screen:0x822aa0; 1000 click 705 572; wait screen:0x81ff10; 1000 click 705 572; "
    "wait first-news; 2500 click 45 165; wait popup; 1000 click 150 427; wait screen:0x6b2d80; 1000 click 705 572";

static FILE *report_to(const char *out)
{
    if (!out) return stdout;
    FILE *f = host_fopen(out, "wb");
    if (!f) fprintf(stderr, "cm0102_recomp: cannot write the report %s.\n", out);
    return f;
}

static int error(FILE *out, const char *head, const char *text)
{
    fprintf(stderr, "cm0102_recomp: %s\n", text);
    if (out) {
        fprintf(out, "%s\t1\nerror\t%s\nresult\terror\t0\n", head, text);
        if (out != stdout) fclose(out);
        else fflush(out);
    }
    return 2;
}

static const char *arg_of(int argc, char **argv, const char *name)
{
    for (int i = 0; i + 1 < argc; i++)
        if (!strcmp(argv[i], name)) return argv[i + 1];
    return NULL;
}

/* The arguments after the command: each a known name with its value. */
static int args_ok(int argc, char **argv, const char *const *names)
{
    for (int i = 2; i < argc; i += 2) {
        int known = 0;
        for (int k = 0; names[k] && !known; k++) known = !strcmp(argv[i], names[k]);
        if (!known || i + 1 >= argc) return 0;
    }
    return 1;
}

static char *read_file(const char *path, size_t *len)
{
    FILE *f = host_fopen(path, "rb");
    if (!f) return NULL;
    char *buf = malloc(MAX_FILE + 2);
    size_t got = buf ? fread(buf, 1, MAX_FILE + 1, f) : 0;
    int bad = !buf || ferror(f);
    fclose(f);
    if (bad) { free(buf); return NULL; }
    buf[got] = 0;
    *len = got;
    return buf;
}

/* cm0102.exe read as a file (the command runs before the game's memory exists): the text at an address of its image, for
 * the names of set_key_ids (season_formats_refuse_names). */
static uint8_t *exe_data;
static size_t exe_size;

static uint32_t le32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

static uint8_t *read_whole(const char *path, size_t *len)
{
    FILE *f = host_fopen(path, "rb");
    if (!f) return NULL;
    long n = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
    uint8_t *buf = n > 0 && n < (64L << 20) && !fseek(f, 0, SEEK_SET) ? malloc((size_t)n) : NULL;
    if (buf && fread(buf, 1, (size_t)n, f) != (size_t)n) { free(buf); buf = NULL; }
    fclose(f);
    if (buf) *len = (size_t)n;
    return buf;
}

static const char *exe_file_name(uint32_t address)
{
    if (!exe_data || exe_size < 0x40) return NULL;
    uint32_t pe = le32(exe_data + 0x3c);
    if (pe > exe_size - 0x78 || memcmp(exe_data + pe, "PE\0\0", 4)) return NULL;
    uint32_t count = (uint32_t)exe_data[pe + 6] | (uint32_t)exe_data[pe + 7] << 8;
    uint32_t optional = (uint32_t)exe_data[pe + 20] | (uint32_t)exe_data[pe + 21] << 8;
    uint32_t image_base = le32(exe_data + pe + 24 + 28);
    for (uint32_t i = 0; i < count; i++) {
        size_t at = (size_t)pe + 24 + optional + (size_t)i * 40;
        if (at + 40 > exe_size) return NULL;
        uint32_t vsize = le32(exe_data + at + 8), va = image_base + le32(exe_data + at + 12);
        uint32_t rsize = le32(exe_data + at + 16), rptr = le32(exe_data + at + 20);
        uint32_t len = vsize && vsize < rsize ? vsize : rsize;
        if (address < va || address - va >= len || (size_t)rptr + len > exe_size) continue;
        const char *text = (const char *)exe_data + rptr + (address - va);
        return memchr(text, 0, len - (address - va)) ? text : NULL;
    }
    return NULL;
}

static int check_formats(int argc, char **argv, const char *game_dir)
{
    static const char *const names[] = {"--year", "--out", "--database", NULL};
    FILE *out = report_to(arg_of(argc, argv, "--out"));
    const char *head = "#bosman-format-check";
    if (!out) return 2;
    const char *year_text = arg_of(argc, argv, "--year");
    if (!args_ok(argc, argv, names) || !year_text)
        return error(out, head, "usage: --check-formats <formats.tsv> --year <start year> [--database <folder>] "
                                "[--out <report>]");
    char *end;
    long year = strtol(year_text, &end, 10);
    if (*end || year < SEASON_RULE_FIRST || year > SEASON_RULE_LAST)
        return error(out, head, "the year must be a start year from 2001 to 2099");
    if (season_rules_init(game_dir) <= 0) return error(out, head, "the game has no rules table (Seasons/rules.tsv)");
    size_t len;
    char *text = read_file(argv[1], &len);
    if (!text) return error(out, head, "cannot read the format file");
    /* G6-2: the database of the created competitions' records, and the names they may not have. */
    SeasonFormatDb db, *use = NULL;
    const char *folder = arg_of(argc, argv, "--database");
    if (folder) {
        char why[300], what[400];
        if (season_format_db_read(folder, &db, why, sizeof why)) {
            free(text);
            snprintf(what, sizeof what, "the database: %s", why);
            return error(out, head, what);
        }
        use = &db;
        exe_data = read_whole(win_exe_path, &exe_size);
        int ok = exe_data && season_formats_refuse_names(use, exe_file_name);
        free(exe_data);
        exe_data = NULL;
        if (!ok) {
            season_format_db_free(use);
            free(text);
            return error(out, head, "cannot read the names of cm0102.exe");
        }
    }
    int faults = season_format_report(out, text, len, (int)year, use);
    if (use) season_format_db_free(use);
    free(text);
    if (out != stdout) fclose(out);
    return faults ? 1 : 0;
}

/* ---- the test season ---- */

static char play_work[1100], play_log[1200], play_out[2300], play_user[1200];
static int play_on;

static void put_env(const char *name, const char *value)
{
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

static int copy_file(const char *from, const char *to)
{
    FILE *a = host_fopen(from, "rb"), *b = a ? host_fopen(to, "wb") : NULL;
    int ok = a && b;
    char buf[65536];
    size_t n;
    while (ok && (n = fread(buf, 1, sizeof buf, a)) > 0) ok = fwrite(buf, 1, n, b) == n;
    ok = ok && !ferror(a);
    if (a) fclose(a);
    if (b && fclose(b)) ok = 0;
    return ok;
}

/* Copies the files (not the folders) of a folder into a new folder. The count of files, -1 on a failure. */
static int copy_folder(const char *from, const char *to)
{
    if (host_mkdir(to)) {
        HostStat st;
        if (host_stat(to, &st) || !st.is_dir) return -1;
    }
    HostDir *d = host_opendir(from);
    if (!d) return -1;
    int n = 0;
    const char *name;
    while ((name = host_readdir(d)) != NULL) {
        if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
        char a[2400], b[2400];
        HostStat st;
        snprintf(a, sizeof a, "%s/%s", from, name);
        snprintf(b, sizeof b, "%s/%s", to, name);
        if (host_stat(a, &st) || st.is_dir) continue;
        if (!copy_file(a, b)) { n = -1; break; }
        n++;
    }
    host_closedir(d);
    return n;
}

static int is_empty_dir_or_none(const char *path)
{
    HostStat st;
    if (host_stat(path, &st)) return 1;
    if (!st.is_dir) return 0;
    HostDir *d = host_opendir(path);
    if (!d) return 0;
    const char *name;
    int empty = 1;
    while (empty && (name = host_readdir(d)) != NULL) empty = !strcmp(name, ".") || !strcmp(name, "..");
    host_closedir(d);
    return empty;
}

static void put_text(FILE *out, const char *word, const char *text)
{
    fprintf(out, "%s\t", word);
    for (const char *p = text; *p && *p != '\n'; p++) fputc(*p == '\t' || *p == '\r' ? ' ' : *p, out);
    fputc('\n', out);
}

/* At the end of the test season (every exit of the program): reads the game's log and writes the report. */
static void play_report(void)
{
    if (!play_on) return;
    play_on = 0;
    fflush(stderr);
    FILE *out = play_out[0] ? host_fopen(play_out, "wb") : stdout;
    if (!out) _exit(2);
    fprintf(out, "#bosman-format-play\t1\n");
    FILE *log = host_fopen(play_log, "rb");
    int boxes = 0, checks = 0;
    char line[2048];
    int at_start = 1;                       /* the chunk starts a line: a line longer than line counts once */
    while (log && fgets(line, sizeof line, log)) {
        int start = at_start;
        at_start = strchr(line, '\n') != NULL;
        if (!start) continue;
        const char *p;
        if ((p = strstr(line, "recomp: format file"))) put_text(out, "format", p + 8);
        else if ((p = strstr(line, "recomp: message box from"))) { boxes++; put_text(out, "box", p + 8); }
        else if ((p = strstr(line, "recomp: check failed")) || (p = strstr(line, "load repair"))) {
            checks++;
            put_text(out, "check", p);
        }
    }
    if (log) fclose(log);
    char save[1300];
    HostStat st;
    snprintf(save, sizeof save, "%s/samesave.sav", play_user);
    int saved = !host_stat(save, &st) && !st.is_dir && st.size > 0;
    int pass = saved && !boxes && !checks;
    fprintf(out, "result\t%s\t%d\t%d\t%s\n", pass ? "pass" : "fail", boxes, checks, saved ? "saved" : "nosave");
    fflush(out);
    if (out != stdout) fclose(out);
    _exit(pass ? 0 : 1);
}

#ifdef _WIN32
/* A standard handle of this process for the child: a copy that the child inherits, or NUL when this process has none. */
static HANDLE child_handle(DWORD which, HANDLE nul)
{
    HANDLE h = GetStdHandle(which), dup;
    if (h == NULL || h == INVALID_HANDLE_VALUE ||
        !DuplicateHandle(GetCurrentProcess(), h, GetCurrentProcess(), &dup, 0, TRUE, DUPLICATE_SAME_ACCESS))
        return nul;
    return dup;
}

/* A GUI program started with no stderr handle (from Explorer, or a launcher that passes none) has no stderr
 * descriptor, and the CRT cannot freopen a stream with none (Wine's returns NULL). So the command runs again as a
 * child that keeps each handle this process has and gets NUL for each missing one, and the child sends stderr to the
 * log as usual. A job object ends the child when this process ends. Returns 0 and sets *code to the child's exit code
 * (2 for a crash code), or -1 when the child cannot start. RECOMP_PLAY_CHILD stops a second start. */
static int play_with_handles(int *code)
{
    SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
    HANDLE nul = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa,
                             OPEN_EXISTING, 0, NULL);
    if (nul == INVALID_HANDLE_VALUE) return -1;
    wchar_t exe[MAX_PATH * 4];
    DWORD n = GetModuleFileNameW(NULL, exe, sizeof exe / sizeof exe[0]);
    wchar_t *line = _wcsdup(GetCommandLineW());
    STARTUPINFOW si = {0};
    PROCESS_INFORMATION pi;
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = child_handle(STD_INPUT_HANDLE, nul);
    si.hStdOutput = child_handle(STD_OUTPUT_HANDLE, nul);
    si.hStdError = child_handle(STD_ERROR_HANDLE, nul);
    HANDLE job = CreateJobObjectW(NULL, NULL);
    if (job) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit = {0};
        limit.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limit, sizeof limit);
    }
    SetEnvironmentVariableW(L"RECOMP_PLAY_CHILD", L"1");
    BOOL ok = n > 0 && n < sizeof exe / sizeof exe[0] && line &&
              CreateProcessW(exe, line, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi);
    free(line);
    HANDLE mine[3] = {si.hStdInput, si.hStdOutput, si.hStdError};
    for (int i = 0; i < 3; i++)
        if (mine[i] != nul) CloseHandle(mine[i]);
    CloseHandle(nul);
    if (!ok) {
        if (job) CloseHandle(job);
        return -1;
    }
    if (job) AssignProcessToJobObject(job, pi.hProcess);    /* a refusal (a job with no breakaway) still plays */
    if (ResumeThread(pi.hThread) == (DWORD)-1) {     /* a child that stays suspended would never end */
        TerminateProcess(pi.hProcess, 2);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        if (job) CloseHandle(job);
        return -1;
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD rc = 2;
    GetExitCodeProcess(pi.hProcess, &rc);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    if (job) CloseHandle(job);
    *code = rc <= 2 ? (int)rc : 2;    /* the command's codes are 0, 1 and 2; a crash code is an error */
    return 0;
}
#endif

static int play_formats(int argc, char **argv)
{
    static const char *const names[] = {"--work", "--nations", "--out", NULL};
    const char *head = "#bosman-format-play";
    const char *work = arg_of(argc, argv, "--work"), *nations = arg_of(argc, argv, "--nations"),
               *out_path = arg_of(argc, argv, "--out");
    if (!nations) nations = "all";
    if (!args_ok(argc, argv, names) || !work || (strcmp(nations, "all") && strcmp(nations, "england"))) {
        FILE *out = report_to(out_path);
        return error(out, head, "usage: --play-formats <database folder> --work <empty folder> "
                                "[--nations all|england] [--out <report>]");
    }
#ifdef _WIN32
    if (_fileno(stderr) < 0 && !getenv("RECOMP_PLAY_CHILD")) {
        int code;
        if (play_with_handles(&code) == 0) return code;
        return error(report_to(out_path), head, "cannot start the test season with standard handles");
    }
#endif
    char db[1100];
    HostStat st;
    if (!host_realpath(argv[1], db, sizeof db) || host_stat(db, &st) || !st.is_dir)
        return error(report_to(out_path), head, "cannot find the database folder");
    if (!is_empty_dir_or_none(work))
        return error(report_to(out_path), head, "the work folder must be new or empty");
    host_mkdir(work);
    if (!host_realpath(work, play_work, sizeof play_work))
        return error(report_to(out_path), head, "cannot create the work folder");
    /* The user folder: settings.txt and Databases/<name>, a copy of the folder. */
    const char *base = db;
    for (const char *c = db; *c; c++)
        if ((*c == '/' || *c == '\\') && c[1]) base = c + 1;
    char path[2400];
    snprintf(play_user, sizeof play_user, "%s/user", play_work);
    snprintf(path, sizeof path, "%s/home", play_work);
    host_mkdir(path);
    if (host_mkdir(play_user)) return error(report_to(out_path), head, "cannot create the user folder");
    snprintf(path, sizeof path, "%s/Databases", play_user);
    host_mkdir(path);
    snprintf(path, sizeof path, "%s/Databases/%s", play_user, base);
    int files = copy_folder(db, path);
    if (files <= 0) return error(report_to(out_path), head, "cannot copy the database folder");
    snprintf(path, sizeof path, "%s/settings.txt", play_user);
    FILE *s = host_fopen(path, "wb");
    if (!s) return error(report_to(out_path), head, "cannot write settings.txt");
    fprintf(s, "display = classic\nchanging_rules = on\nfaster_days = on\nsound = off\ndatabase = folder:%s\n", base);
    fclose(s);
    if (out_path) {
        /* the report goes to a file: a path of the caller's current folder, before the game changes folder */
        /* Until the test season ends, the report says error: a game that crashes or stops without the exit handler
         * (an abort of a check, a fault) leaves this report, never an empty file. */
        FILE *probe = host_fopen(out_path, "wb");
        if (!probe) return error(NULL, head, "cannot write the report");
        fprintf(probe, "%s\t1\nerror\tthe game ended before the test season finished: game.log in the work folder "
                "says why\nresult\terror\t0\n", head);
        fclose(probe);
        const char *slash = NULL;
        for (const char *c = out_path; *c; c++)
            if (*c == '/' || *c == '\\') slash = c;
        char dir[1100];
        if (slash) snprintf(dir, sizeof dir, "%.*s", (int)(slash - out_path), out_path);
        else snprintf(dir, sizeof dir, ".");
        char real[1100];
        if (!host_realpath(dir, real, sizeof real)) return error(NULL, head, "cannot find the folder of the report");
        if (snprintf(play_out, sizeof play_out, "%s/%s", real, slash ? slash + 1 : out_path) >= (int)sizeof play_out)
            return error(NULL, head, "the report path is too long");
    }
    /* The log: stderr of the game goes to work/game.log. */
    snprintf(play_log, sizeof play_log, "%s/game.log", play_work);
    FILE *log = host_fopen(play_log, "wb");
    if (!log) return error(report_to(out_path), head, "cannot write the log");
    fflush(stderr);
#ifdef _WIN32
    /* The game is a GUI program, and a _dup2 to 2 does not reach the stderr stream. So the stream itself opens the
     * log, and descriptor 2 follows it. The stream has a descriptor here: play_with_handles gave it one. */
    fclose(log);
    if (!host_freopen(play_log, "ab", stderr)) return error(report_to(out_path), head, "cannot write the log");
    if (_fileno(stderr) != 2) _dup2(_fileno(stderr), 2);
#else
    if (dup2(fileno(log), 2) < 0) return error(report_to(out_path), head, "cannot write the log");
    fclose(log);
#endif
    setvbuf(stderr, NULL, _IONBF, 0);
    char days[16];
    snprintf(days, sizeof days, "%d", PLAY_DAYS);
    snprintf(path, sizeof path, "%s/home", play_work);
    put_env("HOME", path);
    put_env("RECOMP_USER_DIR", play_user);
    put_env("SDL_VIDEODRIVER", "dummy");
    put_env("SDL_AUDIODRIVER", "dummy");
    put_env("RECOMP_NO_BOX", "1");
    put_env("RECOMP_SCREEN_LOG", "1");
    put_env("RECOMP_TURBO", "6");
    native_off();   /* native_init ran before main and saw no RECOMP_TURBO; the turbo wraps need the recompiled code */
    put_env("RECOMP_CHECKS", "1");
    put_env("RECOMP_SAVE_AFTER_DAYS", days);
    /* The steps, then a quit two hours after the holiday starts: a game that never reaches the save ends unsaved. */
    static char script[2048];
    snprintf(script, sizeof script, "%s; 7200000 quit",
             strcmp(nations, "all") ? format_play_steps_england : format_play_steps_all);
    put_env("RECOMP_SCRIPT", script);
    fprintf(stderr, "recomp: format play: %s, %s, %d days\n", db, nations, PLAY_DAYS);
    play_on = 1;
    atexit(play_report);
    return -2;
}

int format_command_refuse(int argc, char **argv, const char *text)
{
    if (argc < 1 || (strcmp(argv[0], "--check-formats") && strcmp(argv[0], "--play-formats"))) return -1;
#ifdef _WIN32
    if (_fileno(stdout) >= 0) _setmode(_fileno(stdout), _O_BINARY);
#endif
    const char *head = !strcmp(argv[0], "--check-formats") ? "#bosman-format-check" : "#bosman-format-play";
    return error(report_to(arg_of(argc, argv, "--out")), head, text);
}

int format_command(int argc, char **argv, const char *game_dir)
{
    if (argc < 1) return -1;
    if (!strcmp(argv[0], "--check-formats") || !strcmp(argv[0], "--play-formats")) {
#ifdef _WIN32
        /* a report on stdout has LF line ends, as one in a file; a GUI program started with no handles has no stdout
         * descriptor, and _setmode of -2 calls the invalid parameter handler */
        if (_fileno(stdout) >= 0) _setmode(_fileno(stdout), _O_BINARY);
#endif
        if (argc < 2 || argv[1][0] == '-') {
            const char *head = !strcmp(argv[0], "--check-formats") ? "#bosman-format-check" : "#bosman-format-play";
            return error(report_to(arg_of(argc, argv, "--out")), head, "the command needs a file or folder");
        }
        return !strcmp(argv[0], "--check-formats") ? check_formats(argc, argv, game_dir) : play_formats(argc, argv);
    }
    return -1;
}
