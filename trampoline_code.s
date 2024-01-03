global ap_trampoline_start
global ap_trampoline_end


ap_trampoline_start:
[bits 16]
  cli
  jmp load_gdt

  gdt_start :
  gdt_null : ; the mandatory null descriptor
  dd 0 x0 ; ’dd ’ means define double word ( i.e. 4 bytes )
  dd 0 x0
  gdt_code : ; the code segment descriptor
  ; base =0x0 , limit =0 xfffff ,
  ; 1st flags : ( present )1 ( privilege )00 ( descriptor type )1 -> 1001 b
  ; type flags : ( code )1 ( conforming )0 ( readable )1 ( accessed )0 -> 1010 b
  ; 2nd flags : ( granularity )1 (32 - bit default )1 (64 - bit seg )0 ( AVL )0 -> 1100 b
  dw 0 xffff ; Limit ( bits 0 -15)
  dw 0 x0 ; Base ( bits 0 -15)
  db 0 x0 ; Base ( bits 16 -23)
  db 10011010 b ; 1st flags , type flags
  db 11001111 b ; 2nd flags , Limit ( bits 16 -19)
  db 0 x0 ; Base ( bits 24 -31)
  gdt_data : ; the data segment descriptor
  ; Same as code segment except for the type flags :
  ; type flags : ( code )0 ( expand down )0 ( writable )1 ( accessed )0 -> 0010 b
  dw 0 xffff ; Limit ( bits 0 -15)
  dw 0 x0 ; Base ( bits 0 -15)
  db 0 x0 ; Base ( bits 16 -23)
  db 10010010 b ; 1st flags , type flags
  db 11001111 b ; 2nd flags , Limit ( bits 16 -19)
  db 0 x0 ; Base ( bits 24 -31)
  gdt_end : ; The reason for putting a label at the end of the
  ; GDT is so we can have the assembler calculate
  ; the size of the GDT for the GDT decriptor ( below )
  ; GDT descriptior
  gdt_descriptor :
  dw gdt_end - gdt_start - 1 ; Size of our GDT , always less one
  ; of the true size
  dd gdt_start

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

  load_gdt:
  xor ax, ax
  mov ds, ax
  lgdt [dword gdt_descriptor]
  mov eax, cr0
  or eax, 0x1
  mov cr0, eax
  jmp dword CODE_SEG:ap_protected_mode

[bits 32]
STACK_SIZE equ 4096
stack:
  resb STACK_SIZE
extern ap_startup
ap_protected_mode:
  mov ax, DATA_SEG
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