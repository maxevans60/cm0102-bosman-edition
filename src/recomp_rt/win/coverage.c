/* Function coverage of a game (test aid, speed track H10, 5 December 2026). RECOMP_COVERAGE=<file>: at exit the
 * runtime writes which translated functions and which runtime hooks (RT_REPLACE, RT_WRAP) ran in this program, one
 * line each: "f <address>" for a translation of the original (f_ or o_), "h <address>" for a hook of the runtime.
 * An @ in the value stands for the folder of RECOMP_RULES_REPORT, so every leg of a soak or fan-out writes into its
 * own folder (RECOMP_COVERAGE=@/coverage.txt). A %p stands for the process id, so the games of one smoke run that
 * share a folder (a network host and its joiners) write files of their own. tests/seasons/test_plan.py reads them.
 *
 * The marks: the first line of every translated function and of every hook stores 1 in the hit byte of its own
 * site in the section rt_cov (RT_COV in rt.h). The marks exist only in a coverage build (CMake
 * RECOMP_COVERAGE_BUILD=ON, its own build folder); in other builds this file is empty and RECOMP_COVERAGE does nothing.
 * The store touches no memory of the game, so the game is the same with and without it. None on Windows. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "rt.h"

#if defined(RT_COV_SECTION)
#if defined(__APPLE__)
extern RtCovSite rt_cov_begin __asm("section$start$__DATA$rt_cov");
extern RtCovSite rt_cov_end __asm("section$end$__DATA$rt_cov");
#define COV_BEGIN (&rt_cov_begin)
#define COV_END (&rt_cov_end)
#else
extern RtCovSite __start_rt_cov[], __stop_rt_cov[];
#define COV_BEGIN (__start_rt_cov)
#define COV_END (__stop_rt_cov)
#endif

static char cov_file[1024];

static void cov_dump(void)
{
    FILE *f = fopen(cov_file, "w");
    if (!f) {
        fprintf(stderr, "recomp: coverage: cannot write %s\n", cov_file);
        return;
    }
    unsigned n[3] = {0, 0, 0}, hit[3] = {0, 0, 0};
    for (const RtCovSite *s = COV_BEGIN; s < COV_END; s++) {
        unsigned k = s->kind == RT_COV_HOOK ? 2 : 1;
        n[k]++;
        if (s->hit) hit[k]++;
    }
    fprintf(f, "#bosman-coverage\t1\tfunctions %u of %u\thooks %u of %u\n", hit[1], n[1], hit[2], n[2]);
    for (const RtCovSite *s = COV_BEGIN; s < COV_END; s++)
        if (s->hit) fprintf(f, "%c %x\n", s->kind == RT_COV_HOOK ? 'h' : 'f', s->addr);
    fclose(f);
    fprintf(stderr, "recomp: coverage: %u of %u functions, %u of %u hooks ran, written to %s\n", hit[1], n[1], hit[2],
            n[2], cov_file);
}

__attribute__((constructor)) static void cov_start(void)
{
    const char *v = getenv("RECOMP_COVERAGE");
    if (!v || !*v) return;
    const char *report = getenv("RECOMP_RULES_REPORT");
    size_t dir = 0;
    if (report) {
        const char *slash = strrchr(report, '/');
        dir = slash ? (size_t)(slash - report) : 0;
    }
    size_t o = 0;
    for (const char *p = v; *p && o + 1 < sizeof cov_file; p++) {
        if (p[0] == '%' && p[1] == 'p') {
            o += (size_t)snprintf(cov_file + o, sizeof cov_file - o, "%d", (int)getpid());
            if (o >= sizeof cov_file) o = sizeof cov_file - 1;
            p++;
        } else if (*p == '@') {
            const char *d = dir ? report : ".";
            size_t len = dir ? dir : 1;
            for (size_t i = 0; i < len && o + 1 < sizeof cov_file; i++) cov_file[o++] = d[i];
        } else {
            cov_file[o++] = *p;
        }
    }
    cov_file[o] = 0;
    atexit(cov_dump);
}
#endif
