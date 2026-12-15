#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../kernel/heap.h"
#include "../kernel/scheduler.h"

static uint8_t arena[65536] __attribute__((aligned(16)));
static void task_one(void) { for (;;) { } }
static void task_two(void) { for (;;) { } }

static void verify_initial_context(uint64_t *context, void (*entry)(void)) {
    nebula_cpu_context_t *frame = (nebula_cpu_context_t *)context;
    assert(frame->rip == (uint64_t)(uintptr_t)entry);
    assert(frame->cs == 0x08U && frame->rflags == 0x202U);
    assert(frame->ss == 0x10U);
    assert((frame->rsp & 0xFU) == 8U);
    assert(*(const uint64_t *)(uintptr_t)frame->rsp == 0U);
}

int main(void) {
    assert(nebula_heap_init(arena, sizeof(arena)));
    assert(nebula_scheduler_init());
    assert(nebula_scheduler_task_count() == 0U);
    assert(nebula_scheduler_create(task_one));
    assert(nebula_scheduler_create(task_two));
    assert(nebula_scheduler_task_count() == 2U);

    uint64_t idle_context[NEBULA_CPU_CONTEXT_WORDS] = {0U};
    uint64_t *first = nebula_scheduler_schedule(idle_context);
    assert(first != NULL && first != idle_context);
    verify_initial_context(first, task_one);

    uint64_t first_saved[NEBULA_CPU_CONTEXT_WORDS] = {0U};
    uint64_t *second = nebula_scheduler_schedule(first_saved);
    assert(second != NULL && second != first && second != idle_context);
    verify_initial_context(second, task_two);

    uint64_t second_saved[NEBULA_CPU_CONTEXT_WORDS] = {0U};
    assert(nebula_scheduler_schedule(second_saved) == idle_context);
    uint64_t idle_saved_again[NEBULA_CPU_CONTEXT_WORDS] = {0U};
    assert(nebula_scheduler_schedule(idle_saved_again) == first_saved);

    /* Exercise 10,000 round-robin decisions; this is a host scheduler test. */
    uint64_t saved_a[NEBULA_CPU_CONTEXT_WORDS] = {0U};
    uint64_t saved_b[NEBULA_CPU_CONTEXT_WORDS] = {0U};
    for (uint32_t i = 0U; i < 10000U; ++i) {
        uint64_t *selected = nebula_scheduler_schedule((i & 1U) ? saved_a : saved_b);
        assert(selected != NULL);
    }

    puts("64-bit 20-word IRETQ frame and 10,000-decision host test passed.");
    return 0;
}
