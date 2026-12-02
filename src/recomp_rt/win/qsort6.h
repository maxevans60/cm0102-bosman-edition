/* The qsort of the original's CRT (MSVC 6, 0x945333) in host code. qsort6.c has the details. */
#ifndef QSORT6_H
#define QSORT6_H

#include <stdint.h>

/* The game stack that the original's qsort writes: mem is the game memory, q its ebp (esp at entry
 * minus 4), rows the game address of the rows, then the caller's ebp, ebx, esi and edi and the compare. */
typedef struct {
    uint8_t *mem;
    uint32_t q, rows, ebp, ebx, esi, edi, cmp;
    int sorted;         /* item 151b: 1 when the rows are already in strict order (qsort6_strict), so the
                           steps are known without a compare */
    uint32_t *regs;     /* ecx and edx: the values at entry, and then those that 0x945333 leaves */
} qsort6_stack;

/* The stack bytes that the original's qsort can write: from esp - QSORT6_BELOW to esp + QSORT6_ABOVE. */
#define QSORT6_BELOW 0x144u
#define QSORT6_ABOVE 0xcu

/* A compare of the original in host code, on two rows. */
typedef int qsort6_cmp(const uint8_t *a, const uint8_t *b);

/* The host copy of the compare at the address cmp, or NULL when there is none or rows of width bytes are too
 * short for it. 0x4b0810 reads the game memory g_mem; the others read the rows only. */
qsort6_cmp *qsort6_host_cmp(uint32_t cmp, uint32_t width);

/* The edx that the compare cmp leaves, for the rows a and b at the game addresses a_at and b_at. */
uint32_t qsort6_cmp_edx(uint32_t cmp, const uint8_t *a, uint32_t a_at, const uint8_t *b, uint32_t b_at);

/* ecx and edx after the last compare and swap of the short sort 0x945487 of rows from lo on: swapped is 1 when the
 * two rows at lo changed places. They are then (0x9454e2..0x9454fc) the row after the second and width - 1 with the last
 * byte of the second row in dl, else the second row and the edx of its compare. */
void qsort6_short_regs(const qsort6_stack *st, const uint8_t *lo, uint32_t lo_at, uint32_t width, int swapped);

/* Sorts num rows of width bytes at base with the compare st->cmp (one that qsort6_host_cmp knows), exactly as 0x945333 sorts them:
 * the same compares in the same order and the same swaps, so rows that compare equal end in the same
 * order. It also writes the game stack st as 0x945333 does. Gives back the row that 0x945333 leaves in
 * eax, or NULL when it leaves eax unchanged (fewer than 2 rows). */
uint8_t *qsort6(uint8_t *base, uint32_t num, uint32_t width, const qsort6_stack *st);

/* The compare of the player history lists, 0x7c6d40: the id at +0, then the signed byte at +4, where
 * 0xff in either row counts as equal. */
int qsort6_history_cmp(const uint8_t *a, const uint8_t *b);

/* 1 when every id is below 0x80000000 and each row compares below the next: then the compare 0x7c6d40 is a
 * strict order of the rows (item 151b, qsort6.c). */
int qsort6_strict(const uint8_t *base, uint32_t num, uint32_t width);

/* Item 151b (qsort6_insert.c): the sort of rows whose first num - 1 are in strict order and whose last row
 * compares strictly with its neighbours at its place (the caller tests both). before holds a copy of the rows
 * as they are. Sets *done and gives back eax as qsort6 would, with the same rows and stack words; when it
 * gives up (*done 0) the rows are as they were and the caller sorts with qsort6. */
uint8_t *qsort6_insert(uint8_t *base, uint32_t num, uint32_t width, const qsort6_stack *st, const uint8_t *before,
                       int *done);
extern int qsort6_insert_max_visit;     /* the parts a walk may visit; the self-test lowers it */

/* bsearch 0x946464 in host code (bsearch6.c): the arguments, and the registers and esp at entry. Gives 1 with
 * eax, regs (ecx, edx) set and the stack written as 0x946464 does, or 0 with nothing written: the original must run. */
typedef struct {
    uint8_t *mem;
    uint32_t esp, ebp, ebx, esi, edi, key, base, num, width, cmp;
    uint32_t *regs;
} bsearch6_call;
int bsearch6(const bsearch6_call *c, uint32_t *eax);

/* RECOMP_QSORT_TEST (crt.c): qsort6 against the recompiled qsort; the exit code, 0 when all are equal. */
int qsort6_self_test(void);

#endif
