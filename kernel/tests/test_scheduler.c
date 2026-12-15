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
    uint64_t idle_context[20] = {0U};
    uint64_t *first = nebula_scheduler_schedule(idle_context);
    assert(first != NULL && first != idle_context);
    nebula_cpu_context_t *first_frame = (nebula_cpu_context_t *)first;
    assert(first_frame->rip == (uint64_t)(uintptr_t)task_one);
    assert(first_frame->cs == 0x08U && first_frame->rflags == 0x202U);
    assert(first_frame->rsp != 0U && first_frame->ss == 0x10U);
    uint64_t first_saved[20] = {0U};
    uint64_t *second = nebula_scheduler_schedule(first_saved);
    assert(second != NULL && second != first && second != idle_context);
    assert(((nebula_cpu_context_t *)second)->rip == (uint64_t)(uintptr_t)task_two);
    uint64_t second_saved[20] = {0U};
    assert(nebula_scheduler_schedule(second_saved) == idle_context);
    uint64_t idle_saved_again[20] = {0U};
    assert(nebula_scheduler_schedule(idle_saved_again) == first_saved);
    puts("Round-robin scheduler context unit tests passed.");
    return 0;
}
