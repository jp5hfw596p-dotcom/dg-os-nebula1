BITS 64

SECTION .text
global irq0_stub
global irq1_stub
extern irq0_handler
extern irq1_handler
extern exception_handler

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

; Exceptions without a CPU-pushed error code.
%macro EXCEPTION_NOERR 1
global exception_stub_%1
exception_stub_%1:
    push 0
    push %1
    jmp exception_common
%endmacro

; Exceptions for which the CPU already pushes an error code.
%macro EXCEPTION_ERR 1
global exception_stub_%1
exception_stub_%1:
    push %1
    jmp exception_common
%endmacro

EXCEPTION_NOERR 0
EXCEPTION_NOERR 1
EXCEPTION_NOERR 2
EXCEPTION_NOERR 3
EXCEPTION_NOERR 4
EXCEPTION_NOERR 5
EXCEPTION_NOERR 6
EXCEPTION_NOERR 7
EXCEPTION_ERR   8
EXCEPTION_NOERR 9
EXCEPTION_ERR   10
EXCEPTION_ERR   11
EXCEPTION_ERR   12
EXCEPTION_ERR   13
EXCEPTION_ERR   14
EXCEPTION_NOERR 15
EXCEPTION_NOERR 16
EXCEPTION_ERR   17
EXCEPTION_NOERR 18
EXCEPTION_NOERR 19
EXCEPTION_NOERR 20
EXCEPTION_ERR   21
EXCEPTION_NOERR 22
EXCEPTION_NOERR 23
EXCEPTION_NOERR 24
EXCEPTION_NOERR 25
EXCEPTION_NOERR 26
EXCEPTION_NOERR 27
EXCEPTION_NOERR 28
EXCEPTION_ERR   29
EXCEPTION_ERR   30
EXCEPTION_NOERR 31

exception_common:
    cld
    SAVE_CONTEXT
    ; The two values at the saved stack pointer are vector and error code.
    mov rdi, [rbx]
    mov rsi, [rbx + 8]
    call exception_handler
.hang:
    cli
    hlt
    jmp .hang

SECTION .rodata
align 8
global exception_stub_table
exception_stub_table:
%assign i 0
%rep 32
    dq exception_stub_%+i
%assign i i+1
%endrep
