global acquire_spinlock
global release_spinlock

acquire_spinlock:
  push eax
  push ebx
  mov eax, 0
  mov ebx, [esp + 4]
  spin_wait:
    test dword [ebx], 1
    jnz spin_wait

  lock bts [ebx], eax
  jc spin_wait
  pop ebx
  pop eax
  ret

release_spinlock:
  push ebx
  mov ebx, [esp + 8]
  mov [ebx], dword 0
  pop ebx
  ret