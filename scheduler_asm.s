section .text

global switch_to_task
global change_registers
global ret_to_user
global ret_to_kernel
extern current_tasks_TCB
extern get_core_id


switch_to_task:
  mov ebp, esp

  ; The next 2 pushes are to fill the int_no and error_code in the struct. The values doesn't matter
  push eax
  push eax

  ; Save previous task's state
  pushad

  call get_core_id ; result is put onto eax
  mov ebx, eax 

  mov edi, [current_tasks_TCB]    ; edi = address of the previous task's TCB
  mov [edi], esp                 ; Save ESP for the previous task's kernel stack in the TCB 

  ; Load next task's state
  mov esi, [ebp + 4]    ; the address of the task's TCB pushed on the stack on function call
  mov [current_tasks_TCB + ebx * 4], esi     ; Current task's TCB is the next task's TCB

  mov esp, [esi]     ; Load ESP for the next task's kernel stack from the thread's TCB

  popad
  add esp, 8
  ret 

change_registers:
  mov ebp, esp

  mov ax, [ebp + 4]
  mov ds, ax
  mov es, ax
  mov fs, ax
  mov gs, ax

  ret

ret_to_user:
  mov ebp, esp

  push 0x23
  mov eax, [ebp + 12]
  push eax
  push 0x200
  push 0x1b
  mov eax, [ebp + 16]
  push eax

  iretd

ret_to_kernel:
  mov ebp, esp

  push 0x10
  mov eax, [ebp + 12]
  push eax
  push 0x200
  push 0x08
  mov eax, [ebp + 16]
  push eax

  iretd

global kernel_process

kernel_process:
  mov eax, 0
  int 0x80
  looping:
    jmp looping
  mov eax, 8
  int 0x80
; global get_core_id
; get_core_id:
; ; getting the Local APIC ID (not crucial to do here rn)
;   mov eax, 1
;   cpuid
;   shr ebx, 24
;   mov edi, ebx
;   mov [second_core_id], edi
;   ret