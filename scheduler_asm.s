section .text

global switch_to_task
extern current_task_TCB


switch_to_task:
  ; Save previous task's state
  push ebx
  push esi
  push edi
  push ebp

  mov edi, [current_task_TCB]    ; edi = address of the previous task's TCB
  mov [edi], esp                 ; Save ESP for the previous task's kernel stack in the TCB 

  ; Load next task's state
  mov esi, [esp + (4 + 1) * 4]    ; esi = address of the next task's TCB (parameter passed on stack)
  mov [current_task_TCB], esi     ; Current task's TCB is the next task's TCB

  mov esp, [esi]     ; Load ESP for the next task's kernel stack from the thread's TCB

.doneVAS:
  pop ebp
  pop edi
  pop esi
  pop ebx

  ret


; global get_core_id
; get_core_id:
; ; getting the Local APIC ID (not crucial to do here rn)
;   mov eax, 1
;   cpuid
;   shr ebx, 24
;   mov edi, ebx
;   mov [second_core_id], edi
;   ret