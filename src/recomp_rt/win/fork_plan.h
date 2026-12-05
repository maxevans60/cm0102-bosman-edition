/* Fork branching for test runs (RECOMP_FORK, fork.c): the parts that do not need the game, so that ctest can check
 * them (tests/fork/test_fork_plan.c). */
#ifndef RECOMP_FORK_PLAN_H
#define RECOMP_FORK_PLAN_H

#include <stddef.h>
#include <stdint.h>

#define FORK_MAX_CHILDREN 64

typedef struct {
    int days;          /* game days from the first human turn to the fork */
    int children;      /* 1 to FORK_MAX_CHILDREN */
    int keep;          /* 1: the children keep the random state of the parent (no reseed) */
    uint32_t seed;     /* the seed of child 1 */
    uint32_t step;     /* child k (from 1) has seed + (k - 1) * step; 0 gives every child the same seed */
} ForkPlan;

/* "<days>:<children>[:<seed>[:<step>]]" or "<days>:<children>:keep". Seed 1 and step 1 when not given.
 * 1 when the text is valid. */
int fork_parse(const char *spec, ForkPlan *plan);

/* The seed of child k, from 1. */
uint32_t fork_child_seed(const ForkPlan *plan, int k);

/* The random state of the game for a seed: the pool pointer [0xde1f60] (pool 0xaa2454, 51,000 words), the offset
 * [0xde1f5c] (at most 0x7fff, as rand() & 0xffff at 0x90cff1 gives) and the seed of the C library's rand()
 * [0xad6c30]. */
void fork_seed_state(uint32_t seed, uint32_t *ptr, uint32_t *off, uint32_t *crt);

/* The path in the child's folder for a path in the parent's folder `root`: 1 and the new path in out when path
 * is root or below it, else 0 and out unchanged. */
int fork_map_path(const char *root, const char *child, const char *path, char *out, size_t room);

/* Copies the folder `from` to `to` (which must not exist), every file and folder below it except the entry whose
 * full path is `skip` (may be NULL). Clones on APFS. 0 on success. */
int fork_copy_tree(const char *from, const char *to, const char *skip);

/* Opens every open regular file of this process again at the same place, so that a child does not share the file
 * offsets of its parent and of the other children: a file below `root` at its path below `child`, any other file
 * at its own path. The descriptor numbers stay. Gives the count of files opened again; *failed counts the files
 * that could not be opened again (they stay shared). */
int fork_reopen_files(const char *root, const char *child, int *failed);

#endif
