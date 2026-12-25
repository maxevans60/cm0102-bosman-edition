/* The host system under the runtime of the recompiled game: memory, files, folders, time and the folders of the
 * program and the user. host/posix.c serves macOS, host/win32.c serves 64-bit Windows. */
#ifndef RECOMP_HOST_H
#define RECOMP_HOST_H

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>
#include <time.h>

/* 1 when the host file system ignores case (Windows). The runtime then skips its own lookup of the
 * spelling of each part of a path. */
#ifdef _WIN32
#define HOST_FOLDS_CASE 1
#else
#define HOST_FOLDS_CASE 0
#endif

/* A block of size bytes that reads as zero and that the program can write anywhere. Pages may come
 * on first use. NULL on failure. */
void *host_reserve(size_t size);

/* Restart Game. host_restart_args keeps the arguments of this start; host_restart starts the program again with them
 * and returns 1 when the new copy started. */
void host_restart_args(int argc, char **argv);
int host_restart(void);

/* Files. host_open takes the O_ flags of <fcntl.h> and opens in binary mode. */
/* The primary language of the keyboard layout (0x1f Turkish), or 0 where the system is not asked: there the
 * keys of SDL tell. */
int host_keyboard_primary(void);

int host_open(const char *path, int flags, int mode);
long host_read(int fd, void *buf, uint32_t n);
long host_write(int fd, const void *buf, uint32_t n);
int64_t host_seek(int fd, int64_t off, int whence);
int host_truncate(int fd, int64_t size);     /* 0 on success */
int host_close(int fd);

/* fopen for a UTF-8 host path. */
FILE *host_fopen(const char *utf8_path, const char *mode);
FILE *host_freopen(const char *utf8_path, const char *mode, FILE *stream);   /* freopen with a UTF-8 path */

/* mtime_ns and ctime_ns: 0 to 999999999. dev, ino and the ctime are 0 on Windows (the folder cache does not
 * run there: HOST_FOLDS_CASE). */
typedef struct {
    int is_dir;
    uint64_t size;
    int64_t mtime, mtime_ns, ctime, ctime_ns;
    uint64_t dev, ino;
} HostStat;
int host_stat(const char *path, HostStat *st);   /* 0 on success */
int host_mkdir(const char *path);                /* 0 on success */
int host_unlink(const char *path);               /* 0 on success */
int host_rmdir(const char *path);                /* removes an empty folder; 0 on success */
int host_rename(const char *from, const char *to);
/* Moves from to to and fails when to exists, also when it appears at that moment (link and unlink on POSIX,
 * the Windows rename). 0 on success. */
int host_rename_new(const char *from, const char *to);
/* Moves from over to, and replaces to when it exists (also on Windows). 0 on success. */
int host_replace(const char *from, const char *to);
/* Flushes the file to the disk. 0 on success. Call fflush first. */
int host_sync(FILE *f);

/* Folder listing: each name, "." and ".." included, then NULL. */
typedef struct HostDir HostDir;
HostDir *host_opendir(const char *path);
const char *host_readdir(HostDir *d);
void host_closedir(HostDir *d);

/* The absolute form of a path that exists, with no "." or "..". 0 on failure. */
int host_realpath(const char *path, char *out, size_t room);
/* The path of the running program. 0 on failure. */
int host_program_path(char *out, size_t room);
/* The current folder. 0 on failure. */
int host_current_dir(char *out, size_t room);
/* The folder for every write of the game, not yet created: ~/Library/Application Support/cm0102 or %APPDATA%\cm0102.
 * 0 with a message on stderr when the system gives no base folder. */
int host_user_dir(char *out, size_t room);
/* The player's Documents folder, as the system names it now (a OneDrive redirect on Windows, XDG_DOCUMENTS_DIR
 * on Linux). 0 when there is none. */
int host_documents_dir(char *out, size_t room);
/* The home folder of the player, with "/" between parts. 0 when the system gives none. */
int host_home_dir(char *out, size_t room);

/* The drive letter of the CD drive that holds the player's cm0102.exe: D on macOS, a letter that the
 * system does not use on Windows. */
char host_cd_drive(void);
/* 1 when the host has this drive (Windows only; macOS has none). */
int host_has_drive(char letter);

/* The display report. */
void host_system_name(char *out, size_t room);
void host_display_notes(char *out, size_t room);

/* The computer's own folder picker. */
int host_pick_folder(const char *title, char *out, size_t room);
/* Opens a folder in the computer's file manager (0.6.1 item 5, the Open folder buttons of the options box and Load
 * Game). */
int host_open_folder(const char *path);

/* The cm0102. */
int host_link_handler(int on);

/* One copy of the game takes the invite links of a user. */
int host_link_pass(const char *user_dir, const char *link);
int host_link_listen(const char *user_dir);
int host_link_take(char *out, size_t room);

/* 1 when nothing reads the error output of this run (a start from the desktop): the game then writes it to game.log.
 * 0 for a terminal or a pipe. */
int host_stderr_unread(void);

/* Time. */
void host_gmtime(time_t t, struct tm *out);
void host_localtime(time_t t, struct tm *out);
int32_t host_bias_minutes(void);             /* minutes behind UTC now, as Windows gives it */
uint64_t host_unix_time_us(void);            /* microseconds since 1970 */

#endif
