#include "system_api.h"
#include "isr.h"
#include "user_interface.h"

#define MAX_SYSTEM_CALLS 1

void *syscalls[MAX_SYSTEM_CALLS];

uint32 service_dispatcher(registers_t *r)
{
  uint32 i = r->eax;
  if (i < MAX_SYSTEM_CALLS && syscalls[i] != 0)
  {
    void* syscall = syscalls[i];
    // asm volatile("ltr %0" : : "r"(sel));
    asm volatile("push %0\n\t"
                 "push %1\n\t"
                 "push %2\n\t"
                 "push %3\n\t"
                 "push %4\n\t"
                 "call %5\n\t"
                 "add $20, %%esp\n\t" : : "r"(r->ebx), "r"(r->ecx), "r"(r->edx), "r"(r->esi), "r"(r->edi), "r"(syscall) : "%esp");
  }
}

void print_hello_world()
{
  printf("Hello World!\n");
}

uint8 set_syscall(uint32 i, void* func)
{
  if(i < MAX_SYSTEM_CALLS)
  {
    syscalls[i] = func;
    return 0;
  }
  else
  {
    return 1;
  }
}

void init_system_api()
{
  set_syscall(0, print_hello_world);
  register_interrupt_handler(0x80, service_dispatcher);
}