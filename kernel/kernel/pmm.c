#include "pmm.h"
#define MB2_TAG_END 0U
#define MB2_TAG_MMAP 6U
#define MB2_MIN_MMAP_ENTRY_SIZE 24U
#define NEBULA_MAX_PHYS_ADDR (1ULL << 30)
#define NEBULA_MAX_FRAMES (NEBULA_MAX_PHYS_ADDR / NEBULA_PMM_PAGE_SIZE)
#define BITMAP_BYTES (NEBULA_MAX_FRAMES / 8U)
#define RESERVED_LOW_MEMORY (1ULL << 20)
typedef struct __attribute__((packed)) { uint32_t total_size, reserved; } mb2_info_header_t;
typedef struct __attribute__((packed)) { uint32_t type, size; } mb2_tag_t;
typedef struct __attribute__((packed)) { uint32_t type, size, entry_size, entry_version; } mb2_mmap_tag_t;
typedef struct __attribute__((packed)) { uint64_t base_addr, length; uint32_t type, reserved; } mb2_mmap_entry_t;
static uint8_t used_bitmap[BITMAP_BYTES], reserved_bitmap[BITMAP_BYTES];
static uint64_t free_frames, total_frames;
static bool initialized;
volatile uint32_t nebula_pmm_debug_stage;
static bool bit_is_set(const uint8_t *map, uint64_t frame) {
    return (map[frame >> 3U] & (uint8_t)(1U << (frame & 7U))) != 0U;
}
static void bit_set(uint8_t *map, uint64_t frame) { map[frame >> 3U] |= (uint8_t)(1U << (frame & 7U)); }
static void bit_clear(uint8_t *map, uint64_t frame) { map[frame >> 3U] &= (uint8_t)~(1U << (frame & 7U)); }
static void reserve_range(uint64_t start, uint64_t end) {
    if (end <= start || start >= NEBULA_MAX_PHYS_ADDR) return;
    if (end > NEBULA_MAX_PHYS_ADDR) end = NEBULA_MAX_PHYS_ADDR;
    const uint64_t first = start / NEBULA_PMM_PAGE_SIZE;
    const uint64_t last = (end + NEBULA_PMM_PAGE_SIZE - 1U) / NEBULA_PMM_PAGE_SIZE;
    for (uint64_t f = first; f < last; ++f) {
        if (!bit_is_set(used_bitmap, f)) { bit_set(used_bitmap, f); if (free_frames) --free_frames; }
        bit_set(reserved_bitmap, f);
    }
}
static bool mark_usable_range(uint64_t start, uint64_t length) {
    if (!length) return true;
    if (UINT64_MAX - start < length) return false;
    uint64_t end = start + length;
    if (start >= NEBULA_MAX_PHYS_ADDR) return true;
    if (end > NEBULA_MAX_PHYS_ADDR) end = NEBULA_MAX_PHYS_ADDR;
    const uint64_t first = (start + NEBULA_PMM_PAGE_SIZE - 1U) / NEBULA_PMM_PAGE_SIZE;
    const uint64_t last = end / NEBULA_PMM_PAGE_SIZE;
    for (uint64_t f = first; f < last; ++f) {
        if (bit_is_set(reserved_bitmap, f)) {
            bit_clear(reserved_bitmap, f); bit_clear(used_bitmap, f);
            ++total_frames; ++free_frames;
        }
    }
    return true;
}
bool nebula_pmm_init(const void *mb2_info, size_t buffer_size,
                     uint64_t kernel_start, uint64_t kernel_end,
                     uint64_t boot_info_start, uint64_t boot_info_end) {
    nebula_pmm_debug_stage = 1U;
    initialized = false; free_frames = total_frames = 0U;
    for (uint64_t i = 0; i < BITMAP_BYTES; ++i) used_bitmap[i] = reserved_bitmap[i] = 0xFFU;
    nebula_pmm_debug_stage = 2U;
    if (!mb2_info || buffer_size < 16U || kernel_end < kernel_start || boot_info_end < boot_info_start) return false;
    const mb2_info_header_t *info = (const mb2_info_header_t *)mb2_info;
    if (info->total_size < 16U || (size_t)info->total_size > buffer_size) return false;
    nebula_pmm_debug_stage = 3U;
    const uint8_t *base = (const uint8_t *)mb2_info;
    uint32_t offset = 8U; bool found_mmap = false, found_end = false;
    while (offset <= info->total_size - 8U) {
        const mb2_tag_t *tag = (const mb2_tag_t *)(const void *)(base + offset);
        if (tag->size < 8U || tag->size > info->total_size - offset) return false;
        if (tag->type == MB2_TAG_END) { if (tag->size != 8U) return false; found_end = true; break; }
        if (tag->type == MB2_TAG_MMAP) {
            if (found_mmap || tag->size < 16U) return false;
            const mb2_mmap_tag_t *mmap = (const mb2_mmap_tag_t *)(const void *)tag;
            if (mmap->entry_size < MB2_MIN_MMAP_ENTRY_SIZE) return false;
            const uint32_t bytes = tag->size - 16U;
            if (bytes % mmap->entry_size) return false;
            const uint32_t count = bytes / mmap->entry_size;
            const uint8_t *entries = (const uint8_t *)tag + 16U;
            for (uint32_t i = 0; i < count; ++i) {
                const mb2_mmap_entry_t *e = (const mb2_mmap_entry_t *)(const void *)(entries + (size_t)i * mmap->entry_size);
                if (e->type == 1U && !mark_usable_range(e->base_addr, e->length)) return false;
            }
            found_mmap = true;
            nebula_pmm_debug_stage = 4U;
        }
        const uint64_t next = ((uint64_t)offset + tag->size + 7U) & ~UINT64_C(7);
        if (next <= offset || next > info->total_size) return false;
        offset = (uint32_t)next;
    }
    nebula_pmm_debug_stage = 5U;
    if (!found_mmap || !found_end || !total_frames) return false;
    reserve_range(0U, RESERVED_LOW_MEMORY);
    reserve_range(kernel_start, kernel_end);
    reserve_range(boot_info_start, boot_info_end);
    nebula_pmm_debug_stage = 6U;
    initialized = true;
    nebula_pmm_debug_stage = 7U; return true;
}
uint64_t nebula_pmm_alloc_frame(void) {
    if (!initialized || !free_frames) return 0U;
    for (uint64_t f = RESERVED_LOW_MEMORY / NEBULA_PMM_PAGE_SIZE; f < NEBULA_MAX_FRAMES; ++f) {
        if (!bit_is_set(used_bitmap, f)) { bit_set(used_bitmap, f); --free_frames; return f * NEBULA_PMM_PAGE_SIZE; }
    }
    return 0U;
}
bool nebula_pmm_free_frame(uint64_t address) {
    if (!initialized || address % NEBULA_PMM_PAGE_SIZE) return false;
    const uint64_t f = address / NEBULA_PMM_PAGE_SIZE;
    if (f >= NEBULA_MAX_FRAMES || !bit_is_set(used_bitmap, f) || bit_is_set(reserved_bitmap, f)) return false;
    bit_clear(used_bitmap, f); ++free_frames; return true;
}
uint64_t nebula_pmm_free_frames(void) { return initialized ? free_frames : 0U; }
uint64_t nebula_pmm_total_frames(void) { return initialized ? total_frames : 0U; }
