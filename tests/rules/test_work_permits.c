/* Test of work_permits.h: every call of 0x8c7560 in the .text of 3.9.68. Four keep the list of permits. */
#include "work_permits.h"

#include <stdio.h>

static const uint32_t calls[] = {
    0x45ccd4, 0x45eb85, 0x484bec, 0x4ceb41, 0x4d24bb, 0x6dcb32, 0x6e5d60, 0x6e5ebc, 0x6e834c, 0x6e8456,
    0x72639f, 0x7b4450, 0x7b495d, 0x7b4f43, 0x7b5095, 0x7b6e99, 0x7f97f9, 0x83fddd, 0x843249, 0x843a4d,
    0x87d9f2, 0x88939a, 0x8bf62a, 0x8c3902, 0x8c6eea, 0x8c74a9, 0x8c7539, 0x8c7704, 0x8c7872, 0x8c7e5d,
    0x8c7fa3, 0x8e2bb5, 0x8e2bfd
};
static const uint32_t list_calls[] = {0x8bf62a, 0x8c6eea, 0x8c7e5d, 0x8c7fa3};

int main(void)
{
    int failures = 0;
    for (unsigned i = 0; i < sizeof calls / sizeof calls[0]; i++) {
        int want = 0;
        for (int k = 0; k < 4; k++) want |= calls[i] == list_calls[k];
        if (work_permit_list_call(calls[i] + 5) != want) failures += printf("FAIL 0x%x\n", calls[i]) > 0;
    }
    printf("%d failures\n", failures);
    return failures != 0;
}
