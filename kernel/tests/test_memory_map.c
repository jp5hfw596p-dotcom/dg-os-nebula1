#include "../kernel/memory_map.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define INFO_SIZE 80U
#define MMAP_OFFSET 8U
#define MMAP_SIZE 56U

typedef struct __attribute__((packed)) {
    uint32_t type, size;
} tag_t;
typedef struct __attribute__((packed)) {
    uint32_t type, size, entry_size, entry_version;
} mmap_tag_t;
typedef struct __attribute__((packed)) {
    uint64_t base, length;
    uint32_t type, reserved;
} entry_t;

static void put_entry(uint8_t *buf, uint32_t index, uint64_t base,
                      uint64_t length, uint32_t type) {
    entry_t e = {base, length, type, 0U};
    memcpy(buf + MMAP_OFFSET + 16U + index * sizeof(e), &e, sizeof(e));
}

static void make_valid(uint8_t *buf) {
    memset(buf, 0, INFO_SIZE);
    uint32_t total = INFO_SIZE;
    memcpy(buf, &total, sizeof(total));
    mmap_tag_t mmap = {6U, MMAP_SIZE, 24U, 0U};
    memcpy(buf + MMAP_OFFSET, &mmap, sizeof(mmap));
    put_entry(buf, 0U, 0x100000U, 0x3F00000U, 1U);
    put_entry(buf, 1U, 0x4000000U, 0x100000U, 2U);
    tag_t end = {0U, 8U};
    memcpy(buf + 64U, &end, sizeof(end));
}

int main(void) {
    uint8_t buf[INFO_SIZE];
    nebula_memory_map_stats_t stats = {0U, 0U};

    make_valid(buf);
    assert(nebula_parse_memory_map(buf, sizeof(buf), &stats) == 1);
    assert(stats.usable_entries == 1U);
    assert(stats.usable_bytes == 0x3F00000U);

    assert(nebula_parse_memory_map(buf, 12U, &stats) == 0);

    make_valid(buf);
    ((mmap_tag_t *)(void *)(buf + MMAP_OFFSET))->entry_size = 8U;
    assert(nebula_parse_memory_map(buf, sizeof(buf), &stats) == 0);

    make_valid(buf);
    ((mmap_tag_t *)(void *)(buf + MMAP_OFFSET))->size = 55U;
    assert(nebula_parse_memory_map(buf, sizeof(buf), &stats) == 0);

    make_valid(buf);
    put_entry(buf, 0U, UINT64_MAX - 7U, 16U, 1U);
    assert(nebula_parse_memory_map(buf, sizeof(buf), &stats) == 0);

    make_valid(buf);
    put_entry(buf, 0U, 0x100000U, 0U, 1U);
    assert(nebula_parse_memory_map(buf, sizeof(buf), &stats) == 0);

    make_valid(buf);
    ((tag_t *)(void *)(buf + 64U))->type = 9U;
    assert(nebula_parse_memory_map(buf, sizeof(buf), &stats) == 0);

    puts("Memory-map parser unit tests passed.");
    return 0;
}
