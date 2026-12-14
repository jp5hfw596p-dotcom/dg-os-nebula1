#include "../kernel/pmm.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define INFO_SIZE 80U
#define MMAP_OFFSET 8U
#define MMAP_SIZE 64U
typedef struct __attribute__((packed)) { uint32_t type, size; } tag_t;
typedef struct __attribute__((packed)) { uint32_t type, size, entry_size, entry_version; } mmap_tag_t;
typedef struct __attribute__((packed)) { uint64_t base, length; uint32_t type, reserved; } entry_t;
static void put_entry(uint8_t *buf, uint32_t i, uint64_t base, uint64_t length, uint32_t type) {
    entry_t e = {base, length, type, 0U}; memcpy(buf + MMAP_OFFSET + 16U + i * sizeof(e), &e, sizeof(e));
}
static void make_valid(uint8_t *buf) {
    memset(buf, 0, INFO_SIZE); uint32_t total = INFO_SIZE; memcpy(buf, &total, sizeof(total));
    mmap_tag_t mmap = {6U, MMAP_SIZE, 24U, 0U}; memcpy(buf + MMAP_OFFSET, &mmap, sizeof(mmap));
    put_entry(buf, 0U, 0U, 0x4000000U, 1U); put_entry(buf, 1U, 0x4000000U, 0x100000U, 2U);
    tag_t end = {0U, 8U}; memcpy(buf + 72U, &end, sizeof(end));
}
int main(void) {
    uint8_t info[INFO_SIZE]; make_valid(info);
    assert(nebula_pmm_init(info, sizeof(info), 0x100000U, 0x200000U, 0x300000U, 0x301000U));
    const uint64_t total = nebula_pmm_total_frames(), initial = nebula_pmm_free_frames();
    assert(total == 0x4000000U / NEBULA_PMM_PAGE_SIZE);
    assert(initial == total - 513U);
    const uint64_t frame = nebula_pmm_alloc_frame();
    assert(frame >= 0x200000U && frame && frame % NEBULA_PMM_PAGE_SIZE == 0U);
    assert(nebula_pmm_free_frames() == initial - 1U);
    assert(nebula_pmm_free_frame(frame)); assert(nebula_pmm_free_frames() == initial);
    const uint64_t run = nebula_pmm_alloc_frames(4U);
    assert(run && run % NEBULA_PMM_PAGE_SIZE == 0U);
    assert(nebula_pmm_free_frames() == initial - 4U);
    for (uint64_t i = 0U; i < 4U; ++i) assert(nebula_pmm_free_frame(run + i * NEBULA_PMM_PAGE_SIZE));
    assert(nebula_pmm_free_frames() == initial);
    assert(!nebula_pmm_free_frame(frame)); assert(!nebula_pmm_free_frame(0x100000U));
    assert(!nebula_pmm_free_frame(frame + 1U));
    make_valid(info); assert(!nebula_pmm_init(info, 12U, 0x100000U, 0x200000U, 0x300000U, 0x301000U));
    assert(nebula_pmm_free_frames() == 0U);
    puts("Physical memory manager unit tests passed."); return 0;
}
