#include "../kernel/heap.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static uint8_t arena[8192] __attribute__((aligned(16)));

int main(void) {
    assert(!nebula_heap_init(NULL, sizeof(arena)));
    assert(!nebula_heap_init(arena + 1, sizeof(arena) - 1U));
    assert(nebula_heap_init(arena, sizeof(arena)));

    const size_t initial_free = nebula_heap_free_bytes();
    assert(initial_free > 8000U);
    assert(nebula_heap_alloc(0U) == NULL);

    uint8_t *a = (uint8_t *)nebula_heap_alloc(33U);
    uint8_t *b = (uint8_t *)nebula_heap_alloc(128U);
    uint8_t *c = (uint8_t *)nebula_heap_alloc(257U);
    assert(a != NULL && b != NULL && c != NULL);
    assert(((uintptr_t)a & 15U) == 0U);
    assert(((uintptr_t)b & 15U) == 0U);
    assert(((uintptr_t)c & 15U) == 0U);
    for (size_t i = 0U; i < 33U; ++i) a[i] = (uint8_t)i;
    for (size_t i = 0U; i < 128U; ++i) b[i] = (uint8_t)(i ^ 0x5AU);
    for (size_t i = 0U; i < 257U; ++i) c[i] = (uint8_t)(i + 3U);
    assert(nebula_heap_used_bytes() >= 432U);
    assert(nebula_heap_free_blocks() == 1U);

    assert(nebula_heap_free(b));
    assert(!nebula_heap_free(b));
    assert(!nebula_heap_free(arena));
    assert(nebula_heap_free(a));
    assert(nebula_heap_free(c));
    assert(nebula_heap_free_blocks() == 1U);
    assert(nebula_heap_used_bytes() == 0U);
    assert(nebula_heap_free_bytes() == initial_free);

    uint8_t *large = (uint8_t *)nebula_heap_alloc(initial_free);
    assert(large != NULL);
    assert(nebula_heap_alloc(16U) == NULL);
    assert(nebula_heap_free(large));
    assert(nebula_heap_free_bytes() == initial_free);

    puts("Kernel heap allocator unit tests passed.");
    return 0;
}
