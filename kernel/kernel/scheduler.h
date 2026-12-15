#ifndef NEBULA_SCHEDULER_H
#define NEBULA_SCHEDULER_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define NEBULA_SCHEDULER_MAX_TASKS 8U
#define NEBULA_SCHEDULER_STACK_SIZE (16U * 1024U)

/*
 * x86-64 interrupt return frame used by this kernel: 15 saved GPRs,
 * followed by RIP, CS, RFLAGS, RSP and SS. Keep this layout identical
 * to the stack frame consumed by IRETQ.
 */
#define NEBULA_CPU_CONTEXT_WORDS 20U
typedef struct {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rdi, rsi, rbp, rdx, rcx, rbx, rax;
    uint64_t rip, cs, rflags, rsp, ss;
} nebula_cpu_context_t;

bool nebula_scheduler_init(void);
bool nebula_scheduler_create(void (*entry)(void));
uint64_t *nebula_scheduler_schedule(uint64_t *saved_context);
size_t nebula_scheduler_task_count(void);
#endif
