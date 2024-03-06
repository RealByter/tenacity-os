global acquire_spinlock
global release_spinlock

acquire_spinlock:
  mov ebp, esp
  push ebx
  push eax
  mov eax, 0
  mov ebx, [ebp + 4]
  try:
    lock bts [ebx], eax
    pause
    jc try
  pop eax
  pop ebx
  ret

release_spinlock:
  mov ebp, esp
  push ebx
  mov ebx, [ebp + 4]
  mov [ebx], dword 0
  pop ebx
  ret