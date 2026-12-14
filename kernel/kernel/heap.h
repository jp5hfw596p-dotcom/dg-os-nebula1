#ifndef NEBULA_HEAP_H
#define NEBULA_HEAP_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define NEBULA_HEAP_ALIGNMENT 16U
typedef void *(*nebula_heap_page_provider_t)(size_t minimum_size,size_t *region_size);
bool nebula_heap_init(void *arena,size_t arena_size);
void nebula_heap_set_page_provider(nebula_heap_page_provider_t provider);
bool nebula_heap_add_region(void *arena,size_t arena_size);
void *nebula_heap_alloc(size_t size);
bool nebula_heap_free(void *pointer);
size_t nebula_heap_free_bytes(void);
size_t nebula_heap_used_bytes(void);
size_t nebula_heap_free_blocks(void);
#endif
