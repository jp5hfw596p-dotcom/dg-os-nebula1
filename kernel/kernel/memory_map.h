#ifndef NEBULA_MEMORY_MAP_H
#define NEBULA_MEMORY_MAP_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t usable_bytes;
    uint32_t usable_entries;
} nebula_memory_map_stats_t;

/* Parse a complete, bounded Multiboot2 information block. */
int nebula_parse_memory_map(const void *buffer, size_t buffer_size,
                            nebula_memory_map_stats_t *stats);

#endif
