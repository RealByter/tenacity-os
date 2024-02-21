#include "system_api.h"
#include "isr.h"
#include "user_interface.h"
#include "vfs.h"

#define MAX_SYSTEM_CALLS 8

void *syscalls[MAX_SYSTEM_CALLS];

uint32 service_dispatcher(registers_t *r)
{
  uint32 i = r->eax;
  if (i < MAX_SYSTEM_CALLS && syscalls[i] != 0)
  {
    void *syscall = syscalls[i];
    // asm volatile("ltr %0" : : "r"(sel));
    asm volatile("push %0\n\t"
                 "push %1\n\t"
                 "push %2\n\t"
                 "push %3\n\t"
                 "push %4\n\t"
                 "call %5\n\t"
                 "add $20, %%esp\n\t" : : "r"(r->edi), "r"(r->esi), "r"(r->edx), "r"(r->ecx), "r"(r->ebx), "r"(syscall) : "%esp");
    asm volatile("mov %%eax, %0" : "=r"(r->eax) : : "%eax");
  }
}

sint32 open(char* path, const char* mode)
{
  return vfs_open_file(path, mode);
}

sint32 read(sint32 fd, uint8* buffer, uint32 count)
{
  return vfs_read_file(fd, buffer, count);
}

sint32 write(sint32 fd, uint8* buffer, uint32 count)
{
  return vfs_write_file(fd, buffer, count);
}

sint8 close(sint32 fd)
{
  return vfs_close_file(fd);
}

sint32 lseek(sint32 fd, uint32 offset, uint8 whence)
{
  return vfs_seek_file(fd, offset, whence);
}

sint8 mkdir(char* path)
{
  return vfs_mkdir(path);
}

sint8 unlink(char* path)
{
  return vfs_unlink(path);
}

void print_hello_world()
{
  printf("Hello World!\n");
}

uint8 set_syscall(uint32 i, void *func)
{
  if (i < MAX_SYSTEM_CALLS)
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
  set_syscall(1, open);
  set_syscall(2, read);
  set_syscall(3, write);
  set_syscall(4, close);
  set_syscall(5, lseek);
  set_syscall(6, mkdir);
  set_syscall(7, unlink);
  register_interrupt_handler(0x80, service_dispatcher);
}