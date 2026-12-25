/* Self-test of the utils_random wrap with the draw guard's hook (fault F371, RECOMP_RANDOM_HOOK_TEST, ctest
 * random_hook). */
#include "native.h"
#include "win.h"

#include <stdio.h>

#define RND_PTR 0xde1f60u          /* the pointer into the pool */
#define RND_END 0xde2798u          /* the last word of the pool (0x90cfc0 refills past it) */
#define POOL 0xaa2454u

static int hook_calls;
static uint32_t hook_seen;

static uint32_t test_hook(uint32_t esp, uint32_t edi, uint32_t result)
{
    (void)esp;
    (void)edi;
    hook_calls++;
    hook_seen = result;
    return 1234u;
}

int random_hook_self_test(void)
{
    if (!native_mode || !native_ok[NI_0090cfc0]) {
        fprintf(stderr, "random hook test: the native utils_random is off (RECOMP_NATIVE), so the test proves nothing\n");
        return 1;
    }
    /* Before the game starts the pool state is empty: set it as the game has it, the pointer at the pool's first word
     * and the end at its last (51,000 words). */
    wr32(g_mem, RND_PTR, POOL);
    wr32(g_mem, RND_END, POOL + 4u * 50999u);
    uint32_t ptr = rd32(g_mem, RND_PTR), args[1] = {100u};
    win_random_hook = test_hook;
    uint32_t r = rt_callback(0x0090cfc0u, 1, args);
    win_random_hook = NULL;
    int fails = 0;
    if (hook_calls != 1 || hook_seen >= 100u) {
        fprintf(stderr, "random hook test: the hook saw %d calls, result %u\n", hook_calls, hook_seen);
        fails++;
    }
    if (rd32(g_mem, RND_PTR) != ptr + 4u) {
        fprintf(stderr, "random hook test: the pool pointer moved from %#x to %#x\n", ptr, rd32(g_mem, RND_PTR));
        fails++;
    }
    if (r != 1234u) {
        fprintf(stderr, "random hook test: the wrap gave %u, not the hook's 1234\n", r);
        fails++;
    }
    fprintf(stderr, "random hook test: %s\n", fails ? "FAILED" : "ok");
    return fails ? 1 : 0;
}
