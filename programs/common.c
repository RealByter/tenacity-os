#include "common.h"

sint32 call_system_api(uint32 idx, uint32 argc, ...);

void printf(char *str, uint32 argc, ...)
{
  void **argv = (void **)&argc + 1;
  for (uint32 i = 0; i < argc; i++)
  {
    asm volatile("push %0" : : "r"(argv[i]));
  }

  asm volatile(
      "push %0\n\t"
      "push %1\n\t"
      "mov $0, %%eax\n\t"
      "int $0x80\n\t"
      "add %2, %%esp\n\t"
      :
      : "r"(argc), "r"(str), "r"((argc + 2) * sizeof(void*))
      : "%eax", "%esp");
}

extern unsigned int _PROG_END_;
void *heap_start = NULL;
uint32 size_used = 0;
heap_block_t *head_block = NULL;

void *brk(uint32 size)
{
  void *addr = 0;

  addr = heap_start + size_used;
  size_used += size + sizeof(heap_block_t);
  return addr;
}

heap_block_t *worst_fit(int size)
{
  heap_block_t *fit = head_block;
  while (fit != NULL)
  {
    if (!fit->metadata.used && fit->metadata.size >= size)
    {
      if (fit->metadata.size > size + sizeof(heap_block_t))
      {
        heap_block_t *next = (uint8 *)fit + sizeof(heap_block_t) + size;
        next->metadata.used = FREE;
        next->metadata.size = fit->metadata.size - size - sizeof(heap_block_t);
        next->next = fit->next;
        next->prev = fit;
        next->data = (uint8 *)next + sizeof(heap_block_t);
        fit->next = next;
        if (next->next != NULL)
        {
          next->next->prev = next;
        }
      }
      fit->metadata.size = size;
      fit->metadata.used = USED;
      return fit;
    }

    fit = fit->next;
  }

  return NULL;
}

heap_block_t *allocate_new_block(uint32 size)
{
  heap_block_t *temp = head_block;
  while (temp->next != NULL)
  {
    temp = temp->next;
  }
  heap_block_t *new_block = (heap_block_t *)brk(size);
  if (!new_block)
  {
    return NULL;
  }
  new_block->metadata.used = USED;
  new_block->metadata.size = size;
  new_block->data = (uint8 *)new_block + sizeof(heap_block_t);
  new_block->next = NULL;
  new_block->prev = temp;
  temp->next = new_block;
  return new_block;
}

void *malloc(uint32 size)
{ 
  if (head_block == NULL)
  {
    head_block = (heap_block_t *)brk(size);
    head_block->metadata.used = USED;
    head_block->metadata.size = size;
    head_block->next = NULL;
    head_block->prev = NULL;
    head_block->data = (uint8 *)head_block + sizeof(heap_block_t);
    return head_block->data;
  }
  else
  {
    heap_block_t *worst = worst_fit(size);
    if (worst == NULL)
    {
      heap_block_t *new_block = allocate_new_block(size);
      if (!new_block)
      {
        return NULL;
      }
      return new_block->data;
    }
    else
    {
      return worst->data;
    }
  }
  return NULL;
}

void init_heap()
{
  heap_start = &_PROG_END_;
  for(uint8* i = heap_start; i < heap_start + HEAP_SIZE; i += 4096)
  {
    // printf("i: %x\n", 1, i);
    *i = 0;
  }
  // size_used = 0;
  // head_block = NULL;
}

sint32 call_system_api(uint32 idx, uint32 argc, ...)
{
  sint32 result = 0;
  sint32* argv = (sint32*)&argc + 1;
  for(sint32 i = argc - 1; i >= 0; i--)
  {
    asm volatile("push %0" : : "r"(argv[i]));
  }
  asm volatile(
        "mov %1, %%eax\n\t"
        "int $0x80\n\t"
        "mov %%eax, %0\n\t"
        "add %2, %%esp\n\t"
        : "=r"(result)
        : "r"(idx), "r"(argc * sizeof(sint32))
        : "%eax", "%esp"
  );
  return result;
}

void suicide()
{
  call_system_api(8, 0);
  // asm volatile(
  //     "mov $8, %%eax\n\t"
  //     "int $0x80\n\t"
  //     :
  //     :
  //     : "%eax");
}

sint32 msgget(char* key)
{
  // sint32 id = 0;
  // asm volatile(
  //         "push %1\n\t"
  //         "mov $9, %%eax\n\t"
  //         "int $0x80\n\t"
  //         "mov %%eax, %0\n\t"
  //         "add $4, %%esp\n\t"
  //         : "=r"(id)
  //         : "r"(key)
  //         : "%eax", "esp");
  // return id;
  return call_system_api(9, 1, key);
}

sint32 msgsnd(sint32 id, uint8* data, sint32 size, uint32 type)
{
  // sint32 size_sent = 0;
  // asm volatile(
  //         "push %1\n\t"
  //         "push %2\n\t"
  //         "push %3\n\t"
  //         "push %4\n\t"
  //         "mov $10, %%eax\n\t"
  //         "int $0x80\n\t"
  //         "mov %%eax, %0\n\t"
  //         "add $16, %%esp\n\t"
  //         : "=r"(size)
  //         : "r"(type), "r"(size_sent), "r"(data), "r"(id)
  //         : "%eax", "%esp");
  // return size_sent;
  return call_system_api(10, 4, id, data, size, type);
}

sint32 msgrcv(sint32 id, uint8* buffer, sint32 size, uint32 type)
{
  // sint32 size_read = 0;
  //  asm volatile(
  //         "push %1\n\t"
  //         "push %2\n\t"
  //         "push %3\n\t"
  //         "push %4\n\t"
  //         "mov $11, %%eax\n\t"
  //         "int $0x80\n\t"
  //         "mov %%eax, %0\n\t"
  //         "add $16, %%esp\n\t"
  //         : "=r"(size)
  //         : "r"(type), "r"(size_read), "r"(buffer), "r"(id)
  //         : "%eax", "%esp");
  // return size_read;
  return call_system_api(11, 4, id, buffer, size, type);
}

void msgdel(sint32 id)
{
  // asm volatile(
  //         "push %0\n\t"
  //         "mov $12, %%eax\n\t"
  //         "int $0x80\n\t"
  //         "add $4, %%esp\n\t"
  //         : "=r"(id)
  //         :
  //         : "%eax", "%esp");
  call_system_api(12, 1, id);
}

sint32 open(char* path, const char* mode)
{
  // sint32 result = 0;
  // asm volatile(
  //       "push %1\n\t"
  //       "push %2\n\t"
  //       "mov $1, %%eax\n\t"
  //       "int $0x80\n\t"
  //       "mov %%eax, %0\n\t"
  //       "add $8, %%esp\n\t"
  //       : "=r"(result)
  //       : "r"(path), "r"(mode)
  //       : "%eax", "%esp"
  // );
  // return result;
  return call_system_api(1, 2, path, mode);
}

sint32 read(sint32 fd, uint8* buffer, uint32 count)
{
  // sint32 result = 0;
  // asm volatile(
  //         "push %1\n\t"
  //         "push %2\n\t"
  //         "push %3\n\t"
  //         "mov $2, %%eax\n\t"
  //         "int $0x80\n\t"
  //         "mov %%eax, %0\n\t"
  //         "add $12, %%esp\n\t"
  //         : "=r"(result)
  //         : "r"(fd), "r"(buffer), "r"(count)
  //         : "%eax", "%esp"
  // );
  // return result;
  return call_system_api(2, 3, fd, buffer, count);
}

sint32 write(sint32 fd, uint8* buffer, uint32 count)
{
  // sint32 result = 0;
  // asm volatile(
  //         "push %1\n\t"
  //         "push %2\n\t"
  //         "push %3\n\t"
  //         "mov $3, %%eax\n\t"
  //         "int $0x80\n\t"
  //         "mov %%eax, %0\n\t"
  //         "add $12, %%esp\n\t"
  //         : "=r"(result)
  //         : "r"(fd), "r"(buffer), "r"(count)
  //         : "%eax", "%esp"
  // );
  // return result;
  return call_system_api(3, fd, buffer, count);
}

sint8 close(sint32 fd)
{
  // sint32 result = 0;
  // asm volatile(
  //         "push %1\n\t"
  //         "mov $4, %%eax\n\t"
  //         "int $0x80\n\t"
  //         "mov %%eax, %0\n\t"
  //         "add $4, %%esp\n\t"
  //         : "=r"(result)
  //         : "r"(fd)
  //         : "%eax", "%esp"
  // );
  // return result;
  return call_system_api(4, 1, fd);
}

sint32 lseek(sint32 fd, uint32 offset, uint32 whence)
{
  // sint32 result = 0;
  // asm volatile(
  //         "push %1\n\t"
  //         "push %2\n\t"
  //         "push %3\n\t"
  //         "mov $5, %%eax\n\t"
  //         "int $0x80\n\t"
  //         "mov %%eax, %0\n\t"
  //         "add $12, %%esp\n\t"
  //         : "=r"(result)
  //         : "r"(fd), "r"(offset), "r"(whence)
  //         : "%eax", "%esp"
  // );
  // return result;
  return call_system_api(5, 3, fd, offset, whence);
}

sint8 mkdir(char* path)
{
  // sint32 result = 0;
  // asm volatile(
  //         "push %1\n\t"
  //         "mov $6, %%eax\n\t"
  //         "int $0x80\n\t"
  //         "mov %%eax, %0"
  // );
  return call_system_api(6, 1, path);
}

sint8 unlink(char* path)
{
  return call_system_api(7, 1, path);
}

void scanf(char* str, void* buf)
{
  call_system_api(14, 2, str, buf);
}

void clone(void* entry_point)
{
  call_system_api(13, 1, entry_point);
}