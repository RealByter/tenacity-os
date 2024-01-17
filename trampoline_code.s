global ap_trampoline_start
global ap_trampoline_end
extern ap_startup

%define off(addr) addr - ap_trampoline_start - ebx

ap_trampoline_start:
[bits 16]
  cli
  ; stuck:
  ; jmp stuck
  jmp load_gdt
  gdt_start:
  gdt_null: 
  dd 0x0 
  dd 0x0
  gdt_code: 
  dw 0xffff 
  dw 0x0
  db 0x0
  db 10011010b
  db 11001111b 
  db 0x0 
  gdt_data: 
  dw 0xffff 
  dw 0x0 
  db 0x0 
  db 10010010b 
  db 11001111b
  db 0x0
  gdt_end:
  gdt_descriptor:
  dw gdt_end - gdt_start - 1 
  dd gdt_start - ap_trampoline_start + 0x8000

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

  load_gdt:
  mov bx, 0
  mov es, bx
  lgdt es:[gdt_descriptor - ap_trampoline_start + 0x8000]
  mov eax, cr0
  or eax, 0x1
  mov cr0, eax
  jmp dword 0x08:ap_protected_mode
  

[bits 32]
section .bss
align 4
AP_STACK_SIZE equ 4096
ap_stack:
  resb AP_STACK_SIZE
; far_jump:
;   dd 0
;   dd 0x8
section .text
align 4
  ap_protected_mode:
  mov ax, DATA_SEG
  mov ds, ax
  mov ss, ax
  mov es, ax
  mov fs, ax
  mov gs, ax
  ; getting the Local APIC ID (not crucial to do here rn)
  ;mov eax, 1
  ;cpuid
  ;shr ebx, 24
  ;mov edi, ebx

  mov esp, ap_stack + AP_STACK_SIZE
  jmp ap_startup
ap_trampoline_end: