#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../kernel/paging.h"

static uint64_t pml4[512] __attribute__((aligned(4096)));
static uint64_t pdpt[512] __attribute__((aligned(4096)));
static uint64_t pd[512] __attribute__((aligned(4096)));
static uint64_t pool[4][512] __attribute__((aligned(4096)));

static void reset_tables(void) {
    for (size_t i = 0U; i < 512U; ++i) {
        pml4[i] = 0U;
        pdpt[i] = 0U;
        pd[i] = 0U;
    }
    for (size_t i = 0U; i < 4U * 512U; ++i) ((uint64_t *)pool)[i] = 0U;
    pml4[0] = ((uint64_t)(uintptr_t)pdpt) | 0x3U;
    pdpt[0] = ((uint64_t)(uintptr_t)pd) | 0x3U;
    for (uint64_t i = 0U; i < 512U; ++i) pd[i] = (i * 0x200000ULL) | 0x83U;
}

int main(void) {
    uint64_t physical = 0U, flags = 0U;
    reset_tables();
    assert(nebula_paging_init(pml4, pdpt, pd, (uint64_t *)pool, 4U, false));
    assert(nebula_paging_nx_available());

    assert(nebula_paging_translate(0x00123456ULL, &physical));
    assert(physical == 0x00123456ULL);
    assert(nebula_paging_get_flags(0x00123456ULL, &flags));
    assert((flags & NEBULA_PAGE_WRITE) != 0U);
    assert((flags & NEBULA_PAGE_NO_EXECUTE) == 0U);

    /* A 4 KiB remap must split the original 2 MiB identity mapping. */
    assert(nebula_paging_map(0x00403000ULL, 0x08003000ULL,
                             NEBULA_PAGE_NO_EXECUTE));
    assert(nebula_paging_translate(0x00403123ULL, &physical));
    assert(physical == 0x08003123ULL);
    assert(nebula_paging_translate(0x00404000ULL, &physical));
    assert(physical == 0x00404000ULL);
    assert(nebula_paging_get_flags(0x00403000ULL, &flags));
    assert((flags & NEBULA_PAGE_WRITE) == 0U);
    assert((flags & NEBULA_PAGE_NO_EXECUTE) != 0U);
    assert(nebula_paging_get_flags(0x00404000ULL, &flags));
    assert((flags & NEBULA_PAGE_WRITE) != 0U);
    assert((flags & NEBULA_PAGE_NO_EXECUTE) == 0U);

    /* Remapping the page writable and executable changes only that leaf. */
    assert(nebula_paging_map(0x00403000ULL, 0x08003000ULL, NEBULA_PAGE_WRITE));
    assert(nebula_paging_get_flags(0x00403000ULL, &flags));
    assert((flags & NEBULA_PAGE_WRITE) != 0U);
    assert((flags & NEBULA_PAGE_NO_EXECUTE) == 0U);

    assert(nebula_paging_unmap(0x00403000ULL));
    assert(!nebula_paging_translate(0x00403000ULL, &physical));
    assert(nebula_paging_map(0x00403000ULL, 0x00403000ULL, NEBULA_PAGE_WRITE));
    assert(nebula_paging_translate(0x00403000ULL, &physical));
    assert(physical == 0x00403000ULL);

    assert(!nebula_paging_map(0x00403001ULL, 0x08003000ULL, 0U));
    assert(!nebula_paging_map(0x40000000ULL, 0x08003000ULL, 0U));
    assert(!nebula_paging_map(0x00403000ULL, 0x40000000ULL, 0U));
    assert(!nebula_paging_map(0x00403000ULL, 0x08003000ULL, 0x400ULL));
    assert(!nebula_paging_unmap(0x00403001ULL));
    assert(!nebula_paging_get_flags(0x00403001ULL, NULL));

    /* A fresh 2 MiB region can be unmapped and then re-created. */
    assert(nebula_paging_unmap(0x00600000ULL));
    assert(!nebula_paging_translate(0x00600000ULL, &physical));
    assert(nebula_paging_map(0x00600000ULL, 0x09000000ULL, NEBULA_PAGE_WRITE));
    assert(nebula_paging_translate(0x00600000ULL, &physical));
    assert(physical == 0x09000000ULL);

    /* The pool is finite; exhaustion must fail cleanly. */
    reset_tables();
    assert(nebula_paging_init(pml4, pdpt, pd, (uint64_t *)pool, 1U, false));
    assert(nebula_paging_map(0x00200000ULL, 0x02000000ULL, 0U));
    assert(!nebula_paging_map(0x00400000ULL, 0x04000000ULL, 0U));

    puts("Virtual memory paging permission and NX unit tests passed.");
    return 0;
}
