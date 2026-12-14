#include "heap.h"

#define HEAP_MAGIC UINT64_C(0x4E4542554C414850)
#define HEAP_MIN_SPLIT NEBULA_HEAP_ALIGNMENT

typedef struct heap_block {
    size_t size;
    uint64_t magic;
    uint32_t is_free;
    uint32_t reserved;
    struct heap_block *previous;
    struct heap_block *next;
    uint64_t alignment_pad;
} heap_block_t;

_Static_assert(sizeof(heap_block_t) % NEBULA_HEAP_ALIGNMENT == 0U,
               "heap block header must preserve payload alignment");

static uint8_t *heap_start;
static uint8_t *heap_end;
static heap_block_t *first_block;
static bool heap_ready;

static bool align_size(size_t value, size_t *aligned) {
    if (aligned == NULL || value > SIZE_MAX - (NEBULA_HEAP_ALIGNMENT - 1U)) return false;
    *aligned = (value + (NEBULA_HEAP_ALIGNMENT - 1U)) & ~(size_t)(NEBULA_HEAP_ALIGNMENT - 1U);
    return true;
}

bool nebula_heap_init(void *arena, size_t arena_size) {
    heap_ready = false;
    first_block = NULL;
    heap_start = NULL;
    heap_end = NULL;
    if (arena == NULL || ((uintptr_t)arena & (NEBULA_HEAP_ALIGNMENT - 1U)) != 0U ||
        arena_size <= sizeof(heap_block_t) + HEAP_MIN_SPLIT) return false;

    heap_start = (uint8_t *)arena;
    heap_end = heap_start + arena_size;
    if (heap_end < heap_start) return false;

    first_block = (heap_block_t *)(void *)heap_start;
    first_block->size = arena_size - sizeof(heap_block_t);
    first_block->magic = HEAP_MAGIC;
    first_block->is_free = 1U;
    first_block->reserved = 0U;
    first_block->previous = NULL;
    first_block->next = NULL;
    first_block->alignment_pad = 0U;
    heap_ready = true;
    return true;
}

void *nebula_heap_alloc(size_t size) {
    if (!heap_ready || size == 0U) return NULL;
    size_t requested;
    if (!align_size(size, &requested)) return NULL;

    for (heap_block_t *block = first_block; block != NULL; block = block->next) {
        if (block->magic != HEAP_MAGIC) return NULL;
        if (block->is_free == 0U || block->size < requested) continue;

        const size_t remaining = block->size - requested;
        if (remaining >= sizeof(heap_block_t) + HEAP_MIN_SPLIT) {
            uint8_t *split_address = (uint8_t *)(void *)(block + 1) + requested;
            heap_block_t *split = (heap_block_t *)(void *)split_address;
            split->size = remaining - sizeof(heap_block_t);
            split->magic = HEAP_MAGIC;
            split->is_free = 1U;
            split->reserved = 0U;
            split->previous = block;
            split->next = block->next;
            split->alignment_pad = 0U;
            if (split->next != NULL) split->next->previous = split;
            block->next = split;
            block->size = requested;
        }
        block->is_free = 0U;
        return (void *)(block + 1);
    }
    return NULL;
}

static bool block_is_in_heap(const heap_block_t *block) {
    const uintptr_t address = (uintptr_t)block;
    return address >= (uintptr_t)heap_start &&
           address <= (uintptr_t)heap_end - sizeof(heap_block_t);
}

bool nebula_heap_free(void *pointer) {
    if (!heap_ready || pointer == NULL) return false;

    heap_block_t *block = first_block;
    while (block != NULL && (void *)(block + 1) != pointer) {
        if (!block_is_in_heap(block) || block->magic != HEAP_MAGIC) return false;
        block = block->next;
    }
    if (block == NULL || !block_is_in_heap(block) ||
        block->magic != HEAP_MAGIC || block->is_free != 0U) return false;

    block->is_free = 1U;
    if (block->next != NULL && block->next->is_free != 0U) {
        heap_block_t *next = block->next;
        if (!block_is_in_heap(next) || next->magic != HEAP_MAGIC) return false;
        block->size += sizeof(heap_block_t) + next->size;
        block->next = next->next;
        if (block->next != NULL) block->next->previous = block;
        next->magic = 0U;
    }
    if (block->previous != NULL && block->previous->is_free != 0U) {
        heap_block_t *previous = block->previous;
        if (!block_is_in_heap(previous) || previous->magic != HEAP_MAGIC) return false;
        previous->size += sizeof(heap_block_t) + block->size;
        previous->next = block->next;
        if (previous->next != NULL) previous->next->previous = previous;
        block->magic = 0U;
    }
    return true;
}

size_t nebula_heap_free_bytes(void) {
    size_t total = 0U;
    if (!heap_ready) return 0U;
    for (const heap_block_t *block = first_block; block != NULL; block = block->next) {
        if (!block_is_in_heap(block) || block->magic != HEAP_MAGIC) return 0U;
        if (block->is_free != 0U) total += block->size;
    }
    return total;
}

size_t nebula_heap_used_bytes(void) {
    size_t total = 0U;
    if (!heap_ready) return 0U;
    for (const heap_block_t *block = first_block; block != NULL; block = block->next) {
        if (!block_is_in_heap(block) || block->magic != HEAP_MAGIC) return 0U;
        if (block->is_free == 0U) total += block->size;
    }
    return total;
}

size_t nebula_heap_free_blocks(void) {
    size_t count = 0U;
    if (!heap_ready) return 0U;
    for (const heap_block_t *block = first_block; block != NULL; block = block->next) {
        if (!block_is_in_heap(block) || block->magic != HEAP_MAGIC) return 0U;
        if (block->is_free != 0U) ++count;
    }
    return count;
}
