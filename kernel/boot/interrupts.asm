BITS 64

SECTION .text
global irq0_stub
global irq1_stub
extern irq0_handler
extern irq1_handler
extern exception_handler

global exception_gp_test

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
    mov rdi, rbx
    call irq0_handler
    mov rbx, rax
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
    ; SAVE_CONTEXT pushed 15 registers (120 bytes). The exception
    ; stub's vector and error code are immediately above that saved frame.
    mov rdi, [rbx + 120]
    mov rsi, [rbx + 128]
    mov rdx, rbx
    call exception_handler

    ; The diagnostic handler returns only for the expected INT3 test.
    ; Restore registers, discard vector/error, then resume after INT3.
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
    add rsp, 16
    iretq

; Trigger a controlled #GP by loading an invalid data-segment selector.
; The handler advances the saved RIP over the two-byte MOV DS instruction.
exception_gp_test:
    mov ax, 0xFFFF
    mov ds, ax
    ret

SECTION .rodata
align 8
global exception_stub_table
exception_stub_table:
    dq exception_stub_0
    dq exception_stub_1
    dq exception_stub_2
    dq exception_stub_3
    dq exception_stub_4
    dq exception_stub_5
    dq exception_stub_6
    dq exception_stub_7
    dq exception_stub_8
    dq exception_stub_9
    dq exception_stub_10
    dq exception_stub_11
    dq exception_stub_12
    dq exception_stub_13
    dq exception_stub_14
    dq exception_stub_15
    dq exception_stub_16
    dq exception_stub_17
    dq exception_stub_18
    dq exception_stub_19
    dq exception_stub_20
    dq exception_stub_21
    dq exception_stub_22
    dq exception_stub_23
    dq exception_stub_24
    dq exception_stub_25
    dq exception_stub_26
    dq exception_stub_27
    dq exception_stub_28
    dq exception_stub_29
    dq exception_stub_30
    dq exception_stub_31

SECTION .note.GNU-stack noalloc noexec nowrite progbits
