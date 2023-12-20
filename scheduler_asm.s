global switch_to_task

switch_to_task:
  ;Notes:
  ;  For cdecl; EAX, ECX, and EDX are already saved by the caller and don't need to be saved again
  ;  EIP is already saved on the stack by the caller's "CALL" instruction
  ;  The task isn't able to change CR3 so it doesn't need to be saved
  ;  Segment registers are constants (while running kernel code) so they don't need to be saved

  ; Save previous task's state
  push ebx
  push esi
  push edi
  push ebp

  mov edi, [current_task_TCB]                         ; edi = address of the previous task's TCB
  mov [edi + TCB.ESP], esp  ; Save ESP for the previous task's kernel stack in the TCB 

  ; Load next task's state
  mov esi, [esp + (4 + 1) * 4] ; esi = address of the next task's TCB (parameter passed on stack)
  mov [current_task_TCB], esi  ; Current task's TCB is the next task's TCB

  mov esp, [esi + TCB.ESp]

