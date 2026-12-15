#ifndef NEBULA_SCHEDULER_H
#define NEBULA_SCHEDULER_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define NEBULA_SCHEDULER_MAX_TASKS 8U
#define NEBULA_SCHEDULER_STACK_SIZE (16U * 1024U)

/*
 * A same-privilege-level x86-64 interrupt pushes only RIP, CS and RFLAGS.
 * The assembly stub saves 15 GPRs before this CPU frame. IRETQ therefore
 * consumes exactly 18 qwords; RSP resumes immediately after those words.
 */
#define NEBULA_CPU_CONTEXT_WORDS 18U
typedef struct {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rdi, rsi, rbp, rdx, rcx, rbx, rax;
    uint64_t rip, cs, rflags;
} nebula_cpu_context_t;

bool nebula_scheduler_init(void);
bool nebula_scheduler_create(void (*entry)(void));
uint64_t *nebula_scheduler_schedule(uint64_t *saved_context);
size_t nebula_scheduler_task_count(void);
#endif
