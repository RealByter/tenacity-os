#include "common.h"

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
      "add $8, %%esp\n\t"
      :
      : "r"(argc), "r"(str)
      : "%eax", "%esp");

  for (uint32 i = 0; i < argc; i++)
  {
    asm volatile("pop %%ebx" : : : "%ebx");
  }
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

void suicide()
{
  asm volatile(
      "mov $8, %%eax\n\t"
      "int $0x80\n\t"
      :
      :
      : "%eax");
}