global test_spinlock
global acquire_spinlock
global release_spinlock

; acquire_spinlock:
;   push eax
;   push ebx
;   mov eax, 0
;   mov ebx, [esp + 12]
;   spin_wait:
;     test dword [ebx], 1
;     jnz spin_wait

;   lock bts [ebx], eax
;   jc spin_wait
;   pop ebx
;   pop eax
;   ret

test_spinlock:
  push ebx
  mov ebx, [esp + 8]
  mov eax, 1
  lock xchg eax, [ebx]
  pop ebx
  ret

acquire_spinlock:
  push eax
  push ebx
  cli
  mov ebx, [esp + 12]
  lock_retry:
    mov eax, 1
    lock xchg eax, [ebx]
    test eax, eax
    jnz lock_retry

  pop ebx
  pop eax
  ret
  

release_spinlock:
  push eax
  push ebx
  mov eax, 0
  mov ebx, [esp + 12]
  lock xchg eax, [ebx]
  mfence
  sti
  pop ebx
  pop eax
  ret