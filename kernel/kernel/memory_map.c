#include "memory_map.h"

#define MB2_TAG_END 0U
#define MB2_TAG_MMAP 6U
#define MB2_MIN_MMAP_ENTRY_SIZE 24U

typedef struct __attribute__((packed)) {
    uint32_t total_size;
    uint32_t reserved;
} mb2_info_header_t;

typedef struct __attribute__((packed)) {
    uint32_t type;
    uint32_t size;
} mb2_tag_t;

typedef struct __attribute__((packed)) {
    uint32_t type;
    uint32_t size;
    uint32_t entry_size;
    uint32_t entry_version;
} mb2_mmap_tag_t;

typedef struct __attribute__((packed)) {
    uint64_t base_addr;
    uint64_t length;
    uint32_t type;
    uint32_t reserved;
} mb2_mmap_entry_t;

int nebula_parse_memory_map(const void *buffer, size_t buffer_size,
                            nebula_memory_map_stats_t *stats) {
    if (buffer == NULL || stats == NULL || buffer_size < 16U) return 0;

    const mb2_info_header_t *info = (const mb2_info_header_t *)buffer;
    const uint32_t total_size = info->total_size;
    if (total_size < 16U || (size_t)total_size > buffer_size) return 0;

    const uint8_t *base = (const uint8_t *)buffer;
    uint32_t offset = 8U;
    uint32_t usable_entries = 0U;
    uint64_t usable_bytes = 0U;
    int found_end = 0;
    int found_mmap = 0;

    while (offset <= total_size - 8U) {
        const mb2_tag_t *tag =
            (const mb2_tag_t *)(const void *)(base + offset);
        if (tag->size < 8U || tag->size > total_size - offset) return 0;

        if (tag->type == MB2_TAG_END) {
            if (tag->size != 8U) return 0;
            found_end = 1;
            break;
        }

        if (tag->type == MB2_TAG_MMAP) {
            if (found_mmap || tag->size < 16U) return 0;
            const mb2_mmap_tag_t *mmap =
                (const mb2_mmap_tag_t *)(const void *)tag;
            if (mmap->entry_size < MB2_MIN_MMAP_ENTRY_SIZE) return 0;

            const uint32_t entries_bytes = tag->size - 16U;
            if ((entries_bytes % mmap->entry_size) != 0U) return 0;
            const uint32_t count = entries_bytes / mmap->entry_size;
            const uint8_t *entry_ptr = (const uint8_t *)tag + 16U;

            for (uint32_t i = 0U; i < count; ++i) {
                const mb2_mmap_entry_t *entry =
                    (const mb2_mmap_entry_t *)(const void *)
                    (entry_ptr + ((size_t)i * mmap->entry_size));
                if (entry->length == 0U) continue;
                if (entry->base_addr + entry->length < entry->base_addr)
                    return 0;
                if (entry->type == 1U) {
                    if (UINT64_MAX - usable_bytes < entry->length) return 0;
                    if (usable_entries == UINT32_MAX) return 0;
                    usable_bytes += entry->length;
                    ++usable_entries;
                }
            }
            found_mmap = 1;
        }

        const uint64_t aligned =
            ((uint64_t)offset + tag->size + 7U) & ~UINT64_C(7);
        if (aligned <= offset || aligned > total_size) return 0;
        offset = (uint32_t)aligned;
    }

    if (!found_end || !found_mmap || usable_entries == 0U ||
        usable_bytes == 0U) return 0;

    stats->usable_entries = usable_entries;
    stats->usable_bytes = usable_bytes;
    return 1;
}
