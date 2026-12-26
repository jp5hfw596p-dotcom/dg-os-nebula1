#include "scheduler.h"
#include "heap.h"
#define NEBULA_KERNEL_CODE_SELECTOR 0x08U
#define NEBULA_KERNEL_DATA_SELECTOR 0x10U
#define NEBULA_INITIAL_RFLAGS 0x202U

typedef struct { uint64_t *context; void *stack; bool active; } scheduler_task_t;

_Static_assert(sizeof(nebula_cpu_context_t) == NEBULA_CPU_CONTEXT_WORDS * sizeof(uint64_t),
               "scheduler context must match the 64-bit x86 IRETQ frame");
_Static_assert(offsetof(nebula_cpu_context_t, rip) == 15U * sizeof(uint64_t),
               "IRETQ RIP must immediately follow the 15 saved GPRs");
_Static_assert(offsetof(nebula_cpu_context_t, rsp) == 18U * sizeof(uint64_t),
               "IRETQ RSP must be the nineteenth context word");
_Static_assert(offsetof(nebula_cpu_context_t, ss) == 19U * sizeof(uint64_t),
               "IRETQ SS must be the twentieth context word");

static scheduler_task_t tasks[NEBULA_SCHEDULER_MAX_TASKS + 1U];
static size_t task_count;
static size_t current_task;
static bool initialized;

bool nebula_scheduler_init(void) {
    for (size_t i = 0U; i <= NEBULA_SCHEDULER_MAX_TASKS; ++i) {
        tasks[i].context = NULL; tasks[i].stack = NULL; tasks[i].active = false;
    }
    task_count = 0U; current_task = 0U; initialized = true; return true;
}

bool nebula_scheduler_create(void (*entry)(void)) {
    if (!initialized || entry == NULL || task_count >= NEBULA_SCHEDULER_MAX_TASKS) return false;
    size_t slot = 1U;
    while (slot <= NEBULA_SCHEDULER_MAX_TASKS && tasks[slot].active) ++slot;
    if (slot > NEBULA_SCHEDULER_MAX_TASKS) return false;

    void *stack = nebula_heap_alloc(NEBULA_SCHEDULER_STACK_SIZE);
    if (stack == NULL) return false;

    /*
     * IRETQ restores RSP and SS in 64-bit mode. Seed a SysV-compatible
     * function-entry stack (RSP % 16 == 8) with a defensive return address.
     */
    uintptr_t top = ((uintptr_t)stack + NEBULA_SCHEDULER_STACK_SIZE) & ~(uintptr_t)0xFULL;
    uint64_t *initial_stack = (uint64_t *)(top - sizeof(uint64_t));
    *initial_stack = 0U;
    nebula_cpu_context_t *context =
        (nebula_cpu_context_t *)((uintptr_t)initial_stack - sizeof(nebula_cpu_context_t));

    context->r15 = 0U; context->r14 = 0U; context->r13 = 0U; context->r12 = 0U;
    context->r11 = 0U; context->r10 = 0U; context->r9 = 0U; context->r8 = 0U;
    context->rdi = 0U; context->rsi = 0U; context->rbp = 0U; context->rdx = 0U;
    context->rcx = 0U; context->rbx = 0U; context->rax = 0U;
    context->rip = (uint64_t)(uintptr_t)entry;
    context->cs = NEBULA_KERNEL_CODE_SELECTOR;
    context->rflags = NEBULA_INITIAL_RFLAGS;
    context->rsp = (uint64_t)(uintptr_t)initial_stack;
    context->ss = NEBULA_KERNEL_DATA_SELECTOR;

    tasks[slot].context = (uint64_t *)context;
    tasks[slot].stack = stack;
    tasks[slot].active = true;
    ++task_count;
    return true;
}

uint64_t *nebula_scheduler_schedule(uint64_t *saved_context) {
    if (!initialized || saved_context == NULL || task_count == 0U) return saved_context;
    tasks[current_task].context = saved_context;
    size_t candidate = current_task;
    for (size_t attempt = 0U; attempt <= NEBULA_SCHEDULER_MAX_TASKS; ++attempt) {
        candidate = (candidate + 1U) % (NEBULA_SCHEDULER_MAX_TASKS + 1U);
        if (candidate == 0U || tasks[candidate].active) {
            current_task = candidate; return tasks[candidate].context;
        }
    }
    return saved_context;
}

size_t nebula_scheduler_task_count(void) { return initialized ? task_count : 0U; }
