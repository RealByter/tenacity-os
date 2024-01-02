global ap_trampoline_start
global ap_trampoline_end


ap_trampoline_start:
[bits 16]
section .bss
align 4
STACK_SIZE equ 4096
stack:
  resb STACK_SIZE

section .text
align 4

  cli
  cld
  jmp load_gdt

  gdt_table_start:
    ; Null
    dd 0x00
    dd 0x00
    ; Code
    dw 0xffff
    dw 0x0000
    db 0x00
    db 0x9a
    db 0xcf
    db 0x00
    ; Data
    dw 0xffff
    dw 0x0000
    db 0x00
    db 0x92
    db 0xcf
    db 0x00
  gdt_table_end:

  gdt_descriptor:
    dw gdt_table_end - gdt_table_start - 1
    dd gdt_table_start

  load_gdt:
  mov ebx, 0xb8000
  mov [ebx], dword 48 ; indicates that we got to the trampoline
    xor ax, ax
    mov ds, ax
    lgdt [dword gdt_descriptor]
    mov eax, cr0
    or eax, 0x1
    mov cr0, eax
    jmp dword 0x08:ap_protected_mode

[bits 32]
extern ap_startup
ap_protected_mode:
  mov ax, 0x10
  mov ds, ax
  mov ss, ax
  mov es, ax
  mov fs, ax
  mov gs, ax
  ; getting the Local APIC ID (not crucial to do here)
  ;mov eax, 1
  ;cpuid
  ;shr ebx, 24
  ;mov edi, ebx

  mov esp, stack + STACK_SIZE
  push edi
  
  jmp ap_startup
ap_trampoline_end: