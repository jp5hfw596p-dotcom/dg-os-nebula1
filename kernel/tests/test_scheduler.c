#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../kernel/heap.h"
#include "../kernel/scheduler.h"

static uint8_t arena[65536] __attribute__((aligned(16)));
static void task_one(void) { for (;;) { } }
static void task_two(void) { for (;;) { } }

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
    nebula_cpu_context_t *first_frame = (nebula_cpu_context_t *)first;
    assert(first_frame->rip == (uint64_t)(uintptr_t)task_one);
    assert(first_frame->cs == 0x08U && first_frame->rflags == 0x202U);
    uint64_t *first_initial_rsp = first + NEBULA_CPU_CONTEXT_WORDS;
    assert(((uintptr_t)first_initial_rsp & 0xFU) == 8U);
    assert(*first_initial_rsp == 0U);

    uint64_t first_saved[NEBULA_CPU_CONTEXT_WORDS] = {0U};
    uint64_t *second = nebula_scheduler_schedule(first_saved);
    assert(second != NULL && second != first && second != idle_context);
    nebula_cpu_context_t *second_frame = (nebula_cpu_context_t *)second;
    assert(second_frame->rip == (uint64_t)(uintptr_t)task_two);
    assert(second_frame->cs == 0x08U && second_frame->rflags == 0x202U);
    uint64_t *second_initial_rsp = second + NEBULA_CPU_CONTEXT_WORDS;
    assert(((uintptr_t)second_initial_rsp & 0xFU) == 8U);
    assert(*second_initial_rsp == 0U);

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

    puts("Same-ring 18-word IRETQ frame and 10,000-decision host test passed.");
    return 0;
}
