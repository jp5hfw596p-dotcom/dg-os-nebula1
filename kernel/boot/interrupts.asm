BITS 64

SECTION .text
global irq0_stub
global irq1_stub
extern irq0_handler
extern irq1_handler

%macro SAVE_CONTEXT 0
    push rax
    push rbx
    push rcx
    push rdx
    push rbp
    push rsi
    push rdi
    push r8
    push r9
    push r10
    push r11
    push r12
    push r13
    push r14
    push r15
    mov rbx, rsp
    and rsp, -16
%endmacro

%macro RESTORE_CONTEXT 0
    mov rsp, rbx
    pop r15
    pop r14
    pop r13
    pop r12
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdi
    pop rsi
    pop rbp
    pop rdx
    pop rcx
    pop rbx
    pop rax
    iretq
%endmacro

irq0_stub:
    cld
    SAVE_CONTEXT
    call irq0_handler
    RESTORE_CONTEXT

irq1_stub:
    cld
    SAVE_CONTEXT
    call irq1_handler
    RESTORE_CONTEXT
