#include "system_api.h"
#include "isr.h"
#include "user_interface.h"
#include "vfs.h"
#include "scheduler.h"
#include "ipc.h"

#define MAX_SYSTEM_CALLS 15

void *syscalls[MAX_SYSTEM_CALLS];
uint8 sysapi_debug_mode = 0;

uint32 service_dispatcher(registers_t *r)
{
  uint32 i = r->eax;
  vmm_flush_tlb_entry(0x900b8000); // not sure why it is needed and why specifically here but it fixes the issue
  // printf(""); // this was the alternative to the above
  if (i < MAX_SYSTEM_CALLS && syscalls[i] != 0)
  {
    void *syscall = syscalls[i];
    // printf("reached here\n");
    if (current_threads == NULL || current_threads[get_core_id()] == NULL || current_threads[get_core_id()]->parent->type == KERNEL_SPACE)
    {
      asm volatile("push %0\n\t"
                   "cld\n\t"
                   "call %1\n\t"
                   "add $4, %%esp\n\t" : : "r"((uint32)r + sizeof(registers_t) - 8), "r"(syscall) : "%esp"); // -8 because in kernel space, the user_esp and user_ss dont get pushed
    }
    else // meaning USER_SPACE
    {
      asm volatile("push %0\n\t"
                   "cld\n\t"
                   "call %1\n\t"
                   "add $4, %%esp\n\t" : : "r"(r->user_esp), "r"(syscall) : "%esp");
    }
    asm volatile("mov %%eax, %0" : "=r"(r->eax));
  }
}

sint32 open(void *params)
{
  char *path = *(char **)params;
  params += sizeof(char *);
  char *mode = *(char **)(params);
  return vfs_open_file(path, mode);
}

sint32 read(void *params)
{
  sint32 fd = *(sint32 *)params;
  params += sizeof(sint32);
  uint8 *buffer = *(uint8 **)params;
  params += sizeof(uint8 *);
  uint32 count = *(uint32 *)params;
  return vfs_read_file(fd, buffer, count);
}

sint32 write(void *params)
{
  sint32 fd = *(sint32 *)params;
  params += sizeof(sint32);
  uint8 *buffer = *(uint8 **)params;
  params += sizeof(uint8 *);
  uint32 count = *(uint32 *)params;
  return vfs_write_file(fd, buffer, count);
}

sint8 close(void *params)
{
  sint32 fd = *(sint32 *)params;
  return vfs_close_file(fd);
}

sint32 lseek(void *params)
{
  sint32 fd = *(sint32 *)params;
  params += sizeof(sint32);
  uint32 offset = *(uint32 *)offset;
  params += sizeof(uint32);
  uint32 whence = *(uint32 *)params;
  return vfs_seek_file(fd, offset, whence);
}

sint8 mkdir(void *params)
{
  char *path = *(char **)params;
  return vfs_mkdir(path);
}

sint8 unlink(void *params)
{
  char *path = *(char **)params;
  return vfs_unlink(path);
}

void print(void *params)
{
  char *str = *(char **)params;
  params += sizeof(char *);
  uint32 argc = *(uint32 *)params;

  for (uint32 i = 0; i < argc; i++)
  {
    params += sizeof(uint32);
    uint32 arg = *(uint32 *)params;
    asm volatile("push %0" : : "r"(arg));
  }
  printf_acquire_lock();
  if (sysapi_debug_mode)
  {
    printf("%d;%d: ", get_core_id(), current_threads[get_core_id()]->pid);
  }
  printf(str);
  printf_release_lock();
}

sint32 msgget(void *params)
{
  char *key = *(char **)params;
  return ipc_msgget(key);
}

sint32 msgsnd(void *params)
{
  sint32 id = *(sint32 *)params;
  params += sizeof(uint32);
  uint8 *data = *(uint8 **)params;
  params += sizeof(uint8 *);
  sint32 size = *(sint32 *)params;
  params += sizeof(sint32);
  uint32 type = *(uint32 *)params;
  return ipc_msgsnd(id, data, size, type);
}

sint32 msgrcv(void *params)
{
  sint32 id = *(sint32 *)params;
  params += sizeof(uint32);
  uint8 *data = *(uint8 **)params;
  params += sizeof(uint8 *);
  sint32 size = *(sint32 *)params;
  params += sizeof(sint32);
  uint32 type = *(uint32 *)params;
  return ipc_msgrcv(id, data, size, type);
}

void msgdel(void *params)
{
  sint32 id = *(sint32 *)params;
  ipc_msgdel(id);
}

void clone(void *params)
{
  void *entry_point = *(void **)params;
  create_thread(entry_point);
}

void scan(void *params)
{
  char *str = *(char **)params;
  params += sizeof(char *);
  char *buf = *(char **)params;
  scanf(str, buf);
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
  set_syscall(0, print);
  set_syscall(1, open);
  set_syscall(2, read);
  set_syscall(3, write);
  set_syscall(4, close);
  set_syscall(5, lseek);
  set_syscall(6, mkdir);
  set_syscall(7, unlink);
  set_syscall(8, terminate_process);
  set_syscall(9, msgget);
  set_syscall(10, msgsnd);
  set_syscall(11, msgrcv);
  set_syscall(12, msgdel);
  set_syscall(13, clone);
  set_syscall(14, scan);
  register_interrupt_handler(0x80, service_dispatcher);
}

void sysapi_toggle_debug(uint8 enable)
{
  sysapi_debug_mode = enable;
}