section .text

global switch_to_task
extern current_tasks_TCB
extern get_core_id


switch_to_task:
  mov ebp, esp

  ; The next 2 pushes are to fill the int_no and error_code in the struct. The values doesn't matter
  push eax
  push eax

  ; Save previous task's state
  pushad
  push ds

  call get_core_id ; result is put onto eax
  mov ebx, eax 

  mov edi, [current_tasks_TCB + ebx * 4]    ; edi = address of the previous task's TCB
  mov [edi], esp                 ; Save ESP for the previous task's kernel stack in the TCB 

  ; Load next task's state
  mov esi, [ebp + 4]    ; the address of the task's TCB pushed on the stack on function call
  mov [current_tasks_TCB + ebx * 4], esi     ; Current task's TCB is the next task's TCB

  mov esp, [esi]     ; Load ESP for the next task's kernel stack from the thread's TCB

  pop ebx ; ds
  mov ds, bx
  mov es, bx
  mov fs, bx
  mov gs, bx
  popad

  ret 4


; global get_core_id
; get_core_id:
; ; getting the Local APIC ID (not crucial to do here rn)
;   mov eax, 1
;   cpuid
;   shr ebx, 24
;   mov edi, ebx
;   mov [second_core_id], edi
;   ret