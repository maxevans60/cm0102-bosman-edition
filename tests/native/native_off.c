/* The native switch for unit tests that link a runtime wrapper file without the game (native.h): native code off,
 * so every NATIVE_OR takes the recompiled path. The adapters exist only for the link. */
#include "native.h"

#include <stdlib.h>

int native_mode, native_in_child, native_depth, native_tracking, native_rand_rec;
uint8_t native_ok[NI_COUNT];
uint8_t native_direct[NI_COUNT];
void native_run(uint32_t idx, RtFn orig, RtFn adapter) { (void)idx; (void)adapter; orig(); }
void native_rand_log(uint32_t n, uint32_t r) { (void)n; (void)r; }
void native_touch(uint32_t a, uint32_t n) { (void)a; (void)n; }
void native_file_undo_note(const char *path, int fd, int64_t at, uint32_t n) { (void)path; (void)fd; (void)at; (void)n; }
void native_fatal(uint32_t addr, const char *why) { (void)addr; (void)why; abort(); }
#define NFN(hex, k, pops, kind, wrapped) __attribute__((weak)) void a_##hex(void) { abort(); }
#include "native_set.h"
#undef NFN
