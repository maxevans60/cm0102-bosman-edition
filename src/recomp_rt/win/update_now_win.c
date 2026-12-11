/* Update now on Windows (game updates spec U4, Q654, Q663; update_now.h).
 *
 * The notice shows Update now when update.json has a Windows download in the form of update_files.py and this
 * program is the one that the installer put in place (the folder in HKLM\Software\CM0102BosmanEdition InstallDir).
 * A copy from a zip or a build folder shows Download only, because the installer would put a second copy in another
 * folder.
 *
 * The click (update_now_start, on the game thread, on the start screen only):
 *   1. The new Setup.exe comes from the address of update.json (WinHTTP, which follows GitHub's move to its file
 *      store, with the system's proxy settings) into a new folder %TEMP%\cm0102-update-<time>-<process>\, on a
 *      thread of its own. The game thread waits, keeps the window alive
 *      (win_work_pump) and shows the Windows progress box, whose Cancel stops the download.
 *   2. The file is opened again so that no program can write to it, and its size and SHA-256 must be those of the
 *      signed update.json. Any other file is deleted and the game says so (story 9).
 *   3. The mark <user folder>/update/pending.txt names the new version (no mark, no update: the installer starts
 *      the game again only for the user whose folder holds it). The installer runs with "/S /UPDATE"
 *      (ShellExecuteEx "runas"), so Windows asks the player for permission. On "No", Windows gives ERROR_CANCELLED:
 *      the mark goes, the old version stays and the game says so at once (story 11).
 *   4. On "Yes" the game quits. The installer waits until the program file is free, installs into the same folder
 *      and starts the game as the logged-in user (installer.nsi, /UPDATE).
 * At the next start (update_now_resume) the mark says whether the update ran. When the version did not change, the
 * game says so. The downloaded installer is deleted.
 *
 * Test only (Q668), and only with a local RECOMP_UPDATE_URL (update_url_local):
 *   RECOMP_UPDATE_FILES        a local address in place of the GitHub address of the download (+ its name)
 *   RECOMP_UPDATE_TEST_DENY=1  the installer run acts as a "No" at the permission prompt (wine has no prompt)
 * A scripted run (RECOMP_SCRIPT) logs each message and shows no box.
 *
 * Same game (Q152): nothing here reads or writes game memory. The download runs only after a click on the notice,
 * which shows only on the start screen. */
#ifdef _WIN32

#include "update_now.h"
#include "update_install.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <objbase.h>
#include <shellapi.h>

#include <SDL.h>
#include <SDL_syswm.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef CM0102_VERSION
#define CM0102_VERSION "dev"
#endif

/* win.h is the runtime's own Windows, which does not mix with <windows.h>: the three names used here. */
extern char win_user_dir[1024];
void win_work_pump(void);
void win_quit_now(void);

#define APP_KEY L"Software\\CM0102BosmanEdition"
#define TEMP_FOLDER L"cm0102-update"     /* + "-<time>-<process>", a new folder for each download */
#define CHUNK 65536

/* ---- small helpers ---- */

static struct {
    wchar_t url[600], path[MAX_PATH * 2];
    int64_t size;
    volatile LONG64 got;
    volatile LONG cancel;
    HINTERNET volatile request;     /* closed by whoever takes it first: the thread at its end, or a Cancel */
    int status;                     /* the HTTP status, 0 with no answer */
    UpdateSay fault;
    int ok;
} dl;


static int wide(const char *s, wchar_t *out, int room)
{
    return MultiByteToWideChar(CP_UTF8, 0, s, -1, out, room) > 0;
}

static int narrow(const wchar_t *s, char *out, int room)
{
    return WideCharToMultiByte(CP_UTF8, 0, s, -1, out, room, NULL, NULL) > 0;
}

static HWND game_window(void)
{
    SDL_Window *w = SDL_GetKeyboardFocus();
    SDL_SysWMinfo i;
    SDL_VERSION(&i.version);
    return w && SDL_GetWindowWMInfo(w, &i) && i.subsystem == SDL_SYSWM_WINDOWS ? i.info.win.window : NULL;
}

static void say(UpdateSay what, const char *version)
{
    char text[400];
    update_say_text(what, version, CM0102_VERSION, text, sizeof text);
    fprintf(stderr, "recomp: update: say: %s\n", text);
    if (!getenv("RECOMP_SCRIPT"))
        SDL_ShowSimpleMessageBox(what == UPDATE_SAY_REFUSED ? SDL_MESSAGEBOX_INFORMATION : SDL_MESSAGEBOX_WARNING,
                                 "Bosman Edition update", text, SDL_GetKeyboardFocus());
}

/* A folder path without a "\" at its end, in full form, for a compare. */
static int full_folder(const wchar_t *in, wchar_t *out, DWORD room)
{
    DWORD n = GetFullPathNameW(in, room, out, NULL);
    if (!n || n >= room) return 0;
    while (n > 3 && (out[n - 1] == L'\\' || out[n - 1] == L'/')) out[--n] = 0;
    return 1;
}

/* 1 when this program sits in the folder of the installer's last install. */
static int installed_here(void)
{
    static int known = -1;
    if (known >= 0) return known;
    known = 0;
    wchar_t dir[MAX_PATH * 2], exe[MAX_PATH * 2], a[MAX_PATH * 2], b[MAX_PATH * 2];
    DWORD size = sizeof dir, type = 0;
    LSTATUS r = RegGetValueW(HKEY_LOCAL_MACHINE, APP_KEY, L"InstallDir", RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, &type,
                             dir, &size);
    DWORD n = GetModuleFileNameW(NULL, exe, MAX_PATH * 2);
    if (r != ERROR_SUCCESS || !n || n >= MAX_PATH * 2) {
        fprintf(stderr, "recomp: update: no install of the installer (%ld): Download only\n", (long)r);
        return known;
    }
    wchar_t *slash = wcsrchr(exe, L'\\');
    if (slash) *slash = 0;
    known = full_folder(dir, a, MAX_PATH * 2) && full_folder(exe, b, MAX_PATH * 2) &&
            CompareStringOrdinal(a, -1, b, -1, TRUE) == CSTR_EQUAL;
    char sa[MAX_PATH * 4], sb[MAX_PATH * 4];
    narrow(dir, sa, sizeof sa);
    narrow(exe, sb, sizeof sb);
    fprintf(stderr, "recomp: update: installed in %s, this program in %s: %s\n", sa, sb,
            known ? "Update now" : "Download only");
    return known;
}

/* %TEMP% with its long names and no "\\" at the end. */
static int temp_path(wchar_t *out, DWORD room)
{
    wchar_t t[MAX_PATH * 2];
    DWORD n = GetTempPathW(MAX_PATH * 2, t);
    if (!n || n >= MAX_PATH * 2) return 0;
    n = GetLongPathNameW(t, out, room);
    if (!n || n >= room) return 0;
    while (n > 3 && out[n - 1] == L'\\') out[--n] = 0;
    return 1;
}

/* A new, empty folder %TEMP%\cm0102-update-<time>-<process> for one download: no file that another program put
 * there before sits beside the installer, and the folder is no link to another place. */
static int temp_folder(wchar_t *out, DWORD room)
{
    if (!temp_path(out, room)) return 0;
    size_t n = wcslen(out);
    if (n + 64 >= room) return 0;
    _snwprintf(out + n, room - n, L"\\%ls-%llx-%lx", TEMP_FOLDER, (unsigned long long)GetTickCount64(),
               (unsigned long)GetCurrentProcessId());
    out[room - 1] = 0;
    if (!CreateDirectoryW(out, NULL)) return 0;
    DWORD a = GetFileAttributesW(out);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) && !(a & FILE_ATTRIBUTE_REPARSE_POINT);
}

/* The download and its folder. */
static void remove_download(void)
{
    DeleteFileW(dl.path);
    wchar_t folder[MAX_PATH * 2], *slash;
    wcscpy(folder, dl.path);
    if ((slash = wcsrchr(folder, L'\\'))) *slash = 0;
    RemoveDirectoryW(folder);
}

/* ---- the download thread ---- */


static void close_request(void)
{
    HINTERNET r = InterlockedExchangePointer((PVOID volatile *)&dl.request, NULL);
    if (r) WinHttpCloseHandle(r);
}

static DWORD WINAPI download_thread(LPVOID unused)
{
    (void)unused;
    dl.fault = UPDATE_SAY_NO_DOWNLOAD;
    wchar_t host[256], path[2048];
    URL_COMPONENTS uc;
    memset(&uc, 0, sizeof uc);
    uc.dwStructSize = sizeof uc;
    uc.lpszHostName = host;
    uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;
    uc.dwUrlPathLength = 2048;
    HINTERNET session = NULL, connect = NULL, request = NULL;
    int published = 0;
    HANDLE f = INVALID_HANDLE_VALUE;
    uint8_t *buf = malloc(CHUNK);
    if (!buf || !WinHttpCrackUrl(dl.url, 0, 0, &uc)) goto done;
    /* The proxy settings of the system with WPAD and PAC files (Windows 8.1 and later), else the plain ones. */
    session = WinHttpOpen(L"CM0102-Bosman-Edition-Update", 4 /* WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY */,
                          WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session)
        session = WinHttpOpen(L"CM0102-Bosman-Edition-Update", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                              WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) goto done;
    WinHttpSetTimeouts(session, 15000, 15000, 30000, 30000);
    connect = WinHttpConnect(session, host, uc.nPort, 0);
    if (!connect) goto done;
    request = WinHttpOpenRequest(connect, L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                 uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
    if (!request) goto done;
    InterlockedExchangePointer((PVOID volatile *)&dl.request, request);
    published = 1;
    if (dl.cancel) goto done;
    if (!WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request, NULL))
        goto done;
    DWORD status = 0, len = sizeof status;
    WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                        &status, &len, WINHTTP_NO_HEADER_INDEX);
    dl.status = (int)status;
    if (status != 200) goto done;
    /* No other program may open the file while it is written. */
    f = CreateFileW(dl.path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) goto done;
    for (;;) {
        DWORD n = 0, wrote = 0;
        if (dl.cancel || !WinHttpReadData(request, buf, CHUNK, &n)) goto done;
        if (!n) break;
        if (dl.got + (int64_t)n > dl.size) {            /* longer than update.json says: not the file */
            dl.fault = UPDATE_SAY_BAD_DOWNLOAD;
            goto done;
        }
        if (!WriteFile(f, buf, n, &wrote, NULL) || wrote != n) goto done;
        InterlockedExchangeAdd64(&dl.got, n);
    }
    if (dl.got != dl.size) {
        dl.fault = UPDATE_SAY_BAD_DOWNLOAD;
        goto done;
    }
    dl.ok = FlushFileBuffers(f) != 0;
done:
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    if (published) close_request();                    /* unless a Cancel closed it */
    else if (request) WinHttpCloseHandle(request);
    if (connect) WinHttpCloseHandle(connect);
    if (session) WinHttpCloseHandle(session);
    free(buf);
    return 0;
}

/* ---- the progress box ---- */

/* The shell's progress box (IProgressDialog). mingw-w64's shlobj.h declares its C table without the three methods
 * of IUnknown, so every call through it would land three places too early: the table here has them. */
typedef struct Progress Progress;
typedef struct {
    HRESULT(STDMETHODCALLTYPE *QueryInterface)(Progress *, REFIID, void **);
    ULONG(STDMETHODCALLTYPE *AddRef)(Progress *);
    ULONG(STDMETHODCALLTYPE *Release)(Progress *);
    HRESULT(STDMETHODCALLTYPE *StartProgressDialog)(Progress *, HWND, IUnknown *, DWORD, LPCVOID);
    HRESULT(STDMETHODCALLTYPE *StopProgressDialog)(Progress *);
    HRESULT(STDMETHODCALLTYPE *SetTitle)(Progress *, PCWSTR);
    HRESULT(STDMETHODCALLTYPE *SetAnimation)(Progress *, HINSTANCE, UINT);
    BOOL(STDMETHODCALLTYPE *HasUserCancelled)(Progress *);
    HRESULT(STDMETHODCALLTYPE *SetProgress)(Progress *, DWORD, DWORD);
    HRESULT(STDMETHODCALLTYPE *SetProgress64)(Progress *, ULONGLONG, ULONGLONG);
    HRESULT(STDMETHODCALLTYPE *SetLine)(Progress *, DWORD, PCWSTR, BOOL, LPCVOID);
    HRESULT(STDMETHODCALLTYPE *SetCancelMsg)(Progress *, PCWSTR, LPCVOID);
    HRESULT(STDMETHODCALLTYPE *Timer)(Progress *, DWORD, LPCVOID);
} ProgressVtbl;
struct Progress {
    const ProgressVtbl *lpVtbl;
};
static const GUID CLSID_PROGRESS = {0xf8383852, 0xfcd3, 0x11d1, {0xa6, 0xb9, 0x00, 0x60, 0x97, 0xdf, 0x5b, 0xd4}};
static const GUID IID_PROGRESS = {0xebbc7c04, 0x315e, 0x11d2, {0xb6, 0x2f, 0x00, 0x60, 0x97, 0xdf, 0x5b, 0xd4}};
#define PROGRESS_NORMAL 0x0u
#define PROGRESS_AUTOTIME 0x2u

static Progress *progress_open(const char *version)
{
    Progress *p = NULL;
    if (FAILED(CoCreateInstance(&CLSID_PROGRESS, NULL, CLSCTX_INPROC_SERVER, &IID_PROGRESS, (void **)&p)) || !p)
        return NULL;
    wchar_t title[80];
    char t[80];
    snprintf(t, sizeof t, "Bosman Edition %s", version);
    wide(t, title, 80);
    p->lpVtbl->SetTitle(p, title);
    p->lpVtbl->SetLine(p, 1, L"Downloading the update", FALSE, NULL);
    p->lpVtbl->SetCancelMsg(p, L"Stopping the download", NULL);
    if (FAILED(p->lpVtbl->StartProgressDialog(p, game_window(), NULL, PROGRESS_NORMAL | PROGRESS_AUTOTIME, NULL))) {
        p->lpVtbl->Release(p);
        return NULL;
    }
    return p;
}

static void progress_line(Progress *p, const wchar_t *text)
{
    if (p) p->lpVtbl->SetLine(p, 1, text, FALSE, NULL);
}

static void progress_close(Progress *p)
{
    if (!p) return;
    p->lpVtbl->StopProgressDialog(p);
    p->lpVtbl->Release(p);
}

/* ---- the check of the file ---- */

/* Opens the downloaded file so that no program can write to it or delete it while it is checked and run, and checks
 * its size and SHA-256. The open handle on success (the caller closes it after the installer started). */
static HANDLE check_file(const UpdateDownload *d, Progress *p)
{
    HANDLE f = CreateFileW(dl.path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return f;
    LARGE_INTEGER size;
    uint8_t *buf = malloc(1 << 20);
    UpdateSha sha;
    char hex[65];
    int ok = buf && GetFileSizeEx(f, &size) && size.QuadPart == d->size;
    update_sha_begin(&sha);
    for (int64_t left = ok ? d->size : 0; ok && left > 0;) {
        DWORD n = 0;
        if (!ReadFile(f, buf, 1 << 20, &n, NULL) || !n) ok = 0;
        else update_sha_add(&sha, buf, n), left -= n;
        win_work_pump();
        if (p) p->lpVtbl->SetProgress64(p, (ULONGLONG)(d->size - left), (ULONGLONG)d->size);
    }
    update_sha_end(&sha, hex);
    free(buf);
    if (ok && strcmp(hex, d->sha256)) {
        fprintf(stderr, "recomp: update: SHA-256 %s, update.json says %s: refused\n", hex, d->sha256);
        ok = 0;
    }
    if (!ok) {
        CloseHandle(f);
        return INVALID_HANDLE_VALUE;
    }
    fprintf(stderr, "recomp: update: SHA-256 and size (%lld) as update.json\n", (long long)d->size);
    return f;
}

/* ---- update_now.h ---- */

/* The Windows download is an installer: a name that ends with "-Setup.exe" (never a device name such as CON). */
static int setup_name(const char *name)
{
    size_t n = strlen(name), k = strlen("-Setup.exe");
    return n > k && !_stricmp(name + n - k, "-Setup.exe");
}

int update_now_available(const UpdateInfo *info)
{
    return info->downloads[UPDATE_WINDOWS].ok && setup_name(info->downloads[UPDATE_WINDOWS].name) && installed_here();
}

int update_now_start(const UpdateInfo *info)
{
    const UpdateDownload *d = &info->downloads[UPDATE_WINDOWS];
    char url[600], path8[MAX_PATH * 4];
    wchar_t folder[MAX_PATH * 2], name[200];
    const char *test_files = update_test_switch("RECOMP_UPDATE_FILES");
    memset(&dl, 0, sizeof dl);
    if (!update_now_available(info) || !update_download_source(d, test_files, url, sizeof url) ||
        !wide(url, dl.url, 600) || !wide(d->name, name, 200) || !temp_folder(folder, MAX_PATH * 2)) {
        fprintf(stderr, "recomp: update: Update now cannot start\n");
        say(UPDATE_SAY_NOT_STARTED, info->version);
        return 0;
    }
    _snwprintf(dl.path, MAX_PATH * 2, L"%ls\\%ls", folder, name);
    dl.path[MAX_PATH * 2 - 1] = 0;
    dl.size = d->size;
    narrow(dl.path, path8, sizeof path8);
    fprintf(stderr, "recomp: update: download %s (%lld bytes) to %s\n", url, (long long)d->size, path8);

    HRESULT com = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    Progress *p = progress_open(info->version);
    HANDLE t = CreateThread(NULL, 0, download_thread, NULL, 0, NULL);
    int cancelled = 0;
    while (t && WaitForSingleObject(t, 50) == WAIT_TIMEOUT) {
        win_work_pump();
        if (p) {
            p->lpVtbl->SetProgress64(p, (ULONGLONG)dl.got, (ULONGLONG)dl.size);
            wchar_t line[120];
            _snwprintf(line, 120, L"%lld of %lld MB", (long long)(dl.got >> 20), (long long)(dl.size >> 20));
            line[119] = 0;
            p->lpVtbl->SetLine(p, 2, line, FALSE, NULL);
            if (!cancelled && p->lpVtbl->HasUserCancelled(p)) {
                cancelled = 1;
                InterlockedExchange(&dl.cancel, 1);
                close_request();
            }
        }
    }
    if (t) CloseHandle(t);
    fprintf(stderr, "recomp: update: download %s, %lld bytes, status %d\n",
            cancelled ? "cancelled" : dl.ok ? "done" : "failed", (long long)dl.got, dl.status);

    HANDLE f = INVALID_HANDLE_VALUE;
    if (dl.ok && !cancelled) {
        progress_line(p, L"Checking the download");
        f = check_file(d, p);
        if (f == INVALID_HANDLE_VALUE) dl.fault = UPDATE_SAY_BAD_DOWNLOAD;
    }
    progress_close(p);
    if (f == INVALID_HANDLE_VALUE) {
        remove_download();
        if (!cancelled) say(dl.fault, info->version);
        if (SUCCEEDED(com)) CoUninitialize();
        return 0;
    }

    /* The mark first: the game quits as soon as the installer runs, and the installer starts the game again only
     * for the user whose folder holds the mark (installer.nsi). With no mark there is no update. */
    char mark_folder[1100];
    snprintf(mark_folder, sizeof mark_folder, "%s/update", win_user_dir);
    if (update_pending_write(mark_folder, info->version, path8) != 0) {
        fprintf(stderr, "recomp: update: cannot write the mark in %s\n", mark_folder);
        CloseHandle(f);
        remove_download();
        if (SUCCEEDED(com)) CoUninitialize();
        say(UPDATE_SAY_NOT_STARTED, info->version);
        return 0;
    }
    SHELLEXECUTEINFOW se;
    memset(&se, 0, sizeof se);
    se.cbSize = sizeof se;
    se.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC;
    se.hwnd = game_window();
    se.lpVerb = L"runas";
    se.lpFile = dl.path;
    se.lpParameters = L"/S /UPDATE";
    se.nShow = SW_SHOWNORMAL;
    BOOL ran;
    DWORD err;
    if (update_test_switch("RECOMP_UPDATE_TEST_DENY") && !strcmp(update_test_switch("RECOMP_UPDATE_TEST_DENY"), "1")) {
        ran = FALSE;
        err = ERROR_CANCELLED;
        fprintf(stderr, "recomp: update: test: the permission prompt answers No\n");
    } else {
        ran = ShellExecuteExW(&se);
        err = ran ? 0 : GetLastError();
    }
    CloseHandle(f);
    if (SUCCEEDED(com)) CoUninitialize();
    if (!ran) {
        update_pending_take(mark_folder, CM0102_VERSION, NULL, NULL, 0);
        remove_download();
        fprintf(stderr, "recomp: update: the installer did not run (%lu)\n", (unsigned long)err);
        say(err == ERROR_CANCELLED ? UPDATE_SAY_REFUSED : UPDATE_SAY_NOT_STARTED, info->version);
        return 0;
    }
    if (se.hProcess) CloseHandle(se.hProcess);
    fprintf(stderr, "recomp: update: the installer of %s runs: the game quits\n", info->version);
    fflush(stderr);
    win_quit_now();
    return 1;
}

/* The installer of the last update may still run when the new game starts (installer.nsi starts the game at its
 * end), so the delete of the file and its folder tries again for two minutes on a thread of its own. */
static DWORD WINAPI delete_later(LPVOID arg)
{
    wchar_t *path = arg;
    for (int i = 0; i < 120 && !DeleteFileW(path) && GetLastError() != ERROR_FILE_NOT_FOUND; i++) Sleep(1000);
    wchar_t *slash = wcsrchr(path, L'\\');
    if (slash) *slash = 0;
    RemoveDirectoryW(path);                     /* only when it is empty */
    free(path);
    return 0;
}

void update_now_resume(void)
{
    char folder[1100], version[16], setup[MAX_PATH * 4];
    snprintf(folder, sizeof folder, "%s/update", win_user_dir);
    UpdatePending r = update_pending_take(folder, CM0102_VERSION, version, setup, sizeof setup);
    if (r == UPDATE_PENDING_NONE) return;
    fprintf(stderr, "recomp: update: the mark of the update to %s: %s\n", version,
            r == UPDATE_PENDING_DONE ? "done" : "not done");
    if (r == UPDATE_PENDING_NOT_DONE) say(UPDATE_SAY_NOT_DONE, version);
    /* The installer of the mark, only %TEMP%\cm0102-update-<...>\<name>. */
    wchar_t tmp[MAX_PATH * 2], *path = malloc(sizeof(wchar_t) * MAX_PATH * 2), *sub;
    size_t n, k = wcslen(TEMP_FOLDER);
    if (path && temp_path(tmp, MAX_PATH * 2) && wide(setup, path, MAX_PATH * 2) && (n = wcslen(tmp)) &&
        !_wcsnicmp(path, tmp, n) && path[n] == L'\\' && !_wcsnicmp(path + n + 1, TEMP_FOLDER, k) &&
        path[n + 1 + k] == L'-' && (sub = wcschr(path + n + 1, L'\\')) && sub[1] && !wcschr(sub + 1, L'\\') &&
        !wcsstr(path, L"..")) {
        HANDLE t = CreateThread(NULL, 0, delete_later, path, 0, NULL);
        if (t) {
            CloseHandle(t);
            return;
        }
    }
    free(path);
}

#endif
