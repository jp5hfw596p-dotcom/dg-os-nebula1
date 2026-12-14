BITS 32

SECTION .multiboot
align 8
mb2_header:
    dd 0xE85250D6
    dd 0
    dd mb2_header_end - mb2_header
    dd -(0xE85250D6 + (mb2_header_end - mb2_header))
    dw 0
    dw 0
    dd 8
mb2_header_end:

SECTION .text
global _start
extern kernel_main

_start:
    cli
    mov esp, stack_top
    mov [boot_magic], eax
    mov [boot_info], ebx

    ; Build a minimal 1 GiB identity map using 2 MiB pages.
    mov edi, page_directory
    xor ecx, ecx
.map_pd:
    mov eax, ecx
    shl eax, 21
    or eax, 0x83                 ; present | writable | huge page
    mov [edi + ecx * 8], eax
    mov dword [edi + ecx * 8 + 4], 0
    inc ecx
    cmp ecx, 512
    jne .map_pd

    mov eax, page_directory
    or eax, 0x3
    mov [page_directory_pointer], eax
    mov dword [page_directory_pointer + 4], 0

    mov eax, page_directory_pointer
    or eax, 0x3
    mov [pml4], eax
    mov dword [pml4 + 4], 0

    ; Enable PAE, long mode and paging.
    mov eax, cr4
    or eax, 1 << 5
    mov cr4, eax

    mov eax, pml4
    mov cr3, eax

    mov ecx, 0xC0000080          ; EFER MSR
    rdmsr
    or eax, 1 << 8               ; LME
    wrmsr

    mov eax, cr0
    or eax, 1 << 31              ; paging
    mov cr0, eax

    lgdt [gdt64.pointer]
    jmp 0x08:long_mode_start

BITS 64
long_mode_start:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov ss, ax
    xor ax, ax
    mov fs, ax
    mov gs, ax
    mov rsp, stack_top
    xor rbp, rbp
    mov edi, [boot_magic]
    mov esi, [boot_info]
    call kernel_main

.hang:
    cli
    hlt
    jmp .hang

align 8
gdt64:
    dq 0
    dq 0x00AF9A000000FFFF
    dq 0x00CF92000000FFFF
.pointer:
    dw $ - gdt64 - 1
    dq gdt64

SECTION .bss
alignb 16
boot_magic: resd 1
boot_info:  resd 1
alignb 4096
pml4: resb 4096
page_directory_pointer: resb 4096
page_directory: resb 4096
alignb 16
stack_bottom: resb 16384
stack_top:

SECTION .note.GNU-stack noalloc noexec nowrite progbits
