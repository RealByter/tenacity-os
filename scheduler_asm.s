global switch_to_task
[extern current_task_TCB]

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

  mov edi, [current_task_TCB]  ; edi = address of the previous task's TCB
  ; mov [edi + TCB.ESP], esp     ; Save ESP for the previous task's kernel stack in the TCB 
  mov [edi], esp 

  ; Load next task's state
  mov esi, [esp + (4 + 1) * 4] ; esi = address of the next task's TCB (parameter passed on stack)
  mov [current_task_TCB], esi  ; Current task's TCB is the next task's TCB

  mov esp, [esi]     ; Load ESP for next task's kernel stack from the thread's TCB
  ; mov eax, [esi + TCP.CR3]     ; eax = address of page directory for next task
  ; mov ebx, [esi + TCP.ESP0]    ; ebx = address for the top of the next task's kernel stack
  ; mov [TSS.ESP0], ebx          ; Adjust the ESP0 field in the TSS (used by CPU for for CPL=3 -> CPL=0 privilege level changes)
  ; mov ecx, cr3                 ; ecx = previous task's virtual address space

  ; cmp eax, ecx                 ; Does the virtual address space need to being changed?
  cmp eax, eax                 ; replacement for now
  je .doneVAS                  ; no, virtual address space is the same, so don't reload it and cause TLB flushes
  ; mov cr3, eax                 ; yes, load the next task's virtual address space
.doneVAS:
  pop ebp
  pop edi
  pop esi
  pop ebx

  ret

