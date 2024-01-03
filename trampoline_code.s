global ap_trampoline_start
global ap_trampoline_end

%define off(addr) ebx + addr - ap_trampoline_start

ap_trampoline_start:
[bits 16]
  cli
  jmp load_gdt
  gdt_start :
  gdt_null : 
  dd 0x0 
  dd 0x0
  gdt_code : 
  dw 0xffff 
  dw 0x0
  db 0x0
  db 10011010b
  db 11001111b 
  db 0x0 
  gdt_data : 
  dw 0xffff 
  dw 0x0 
  db 0x0 
  db 10010010b 
  db 11001111b
  db 0x0
  gdt_end :
  gdt_descriptor :
  dw gdt_end - gdt_start - 1
  dd gdt_start

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

  load_gdt:
  mov ebx, cs
  shl ebx, 4
  lgdt [dword gdt_descriptor]
  mov eax, cr0
  or eax, 0x1
  mov cr0, eax  
  ; lea eax, [off(ap_protected_mode)]
  db 0x9A, 0x00, 0x00, 0x08, 0x00
  ; mov dword [off(far_jump)], eax
  ; jmp dword CODE_SEG:ap_protected_mode
  ; o32 jmp far [off(far_jump)]
  ; mov ecx, ap_protected_mode
  ; stuck:
  ; jmp stuck
  ; jmp dword 0x08:ap_protected_mode

[bits 32]
STACK_SIZE equ 4096
stack:
  resb STACK_SIZE
extern ap_startup
far_jump:
  dd 0
  dd 0x8
ap_protected_mode:
  trysomething:
    jmp trysomething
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

  mov esp, stack + STACK_SIZE
  
  jmp [ebx + ap_startup - ap_trampoline_start]
ap_trampoline_end: