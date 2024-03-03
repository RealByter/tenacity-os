#include "heap.h"
#include "string.h"
#include "pmm.h"
#include "vmm.h"
#include "user_interface.h"

#define USED 1
#define FREE 0

void *heap_start = NULL;
uint32 heap_size = 0;
uint32 size_used = 0;
heap_block_t *head_block = NULL;

uint8 increase_size()
{
  physical_addr block = pmm_alloc_block();
  printf("increasing block: %x, size: %d, heap_size: %d\n", block, size_used, heap_size);
  if (!block)
  {
    printf("Failed to allocate a block for the heap\n");
    return 1;
  }
  uint32 general_flags = PTE_PRESENT | PTE_WRITABLE | PTE_DONT_UNMAP;
  vmm_map_page_with_flags(block, heap_start + heap_size, general_flags, general_flags);
  // printf("inc virt to phys: %x\n", heap_start);
  heap_size += 4096;
  return 0;
}

void init_heap(void *start_addr)
{
  heap_start = start_addr;
}

void *brk(uint32 size)
{
  void *addr = NULL;
  while (heap_size - size_used <= size + sizeof(heap_block_t))
  {
    printf("from brk: heap_size: %d, size_used: %d, size: %d, left_size: %d, right side: %d\n", heap_size, size_used, size, heap_size - size_used, size + sizeof(heap_block_t));
    uint8 error = increase_size();
    if (error)
    {
      return NULL;
    }
  }

  addr = heap_start + size_used;
  size_used += size + sizeof(heap_block_t);
  printf("increasing size: %d\n", size_used);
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
  printf("heap block: %x, %x, size used: %d\n", &head_block->next, vmm_virtual_to_physical(head_block), size_used);
  heap_print_blocks();
  if (heap_size <= 0)
  {
    uint8 error = increase_size();
    if (error)
    {
      return NULL;
    }
  }

  if (head_block == NULL)
  {
    head_block = (heap_block_t *)brk(size);
    head_block->metadata.used = USED;
    head_block->metadata.size = size;
    head_block->next = NULL;
    head_block->prev = NULL;
    head_block->data = (uint8 *)head_block + sizeof(heap_block_t);
    heap_print_blocks();
    printf("size after first malloc: %d\n", size_used);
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
      heap_print_blocks();
      return new_block->data;
    }
    else
    {
      heap_print_blocks();
      return worst->data;
    }
  }
  return NULL;
}

void free(void *ptr)
{
  heap_block_t *heap_block = (uint8 *)ptr - sizeof(heap_block_t);
  if (heap_block->metadata.used)
  {
    heap_block->metadata.used = FREE;
  }

  if (heap_block->prev != NULL && heap_block->prev->metadata.used == FREE)
  {
    heap_block_t *prev_node = heap_block->prev;
    prev_node->metadata.size += heap_block->metadata.size + sizeof(heap_block_t);
    prev_node->next = heap_block->next;

    if (heap_block->next != NULL)
    {
      heap_block->next->prev = prev_node;
      if (heap_block->next != NULL && heap_block->next->metadata.used == FREE)
      {
        heap_block_t *next_block = heap_block->next;
        prev_node->metadata.size += next_block->metadata.size + sizeof(heap_block_t);
        prev_node->next = next_block->next;
        if (next_block->next != NULL)
        {
          next_block->next->prev = prev_node;
        }
      }
    }
  }
  else if (heap_block->next != NULL && heap_block->next->metadata.used == FREE)
  {
    heap_block_t *next_block = heap_block->next;
    heap_block->metadata.size += next_block->metadata.size + sizeof(heap_block_t);
    heap_block->next = next_block->next;
    if (next_block->next != NULL)
    {
      next_block->next->prev = heap_block;
    }
  }
}

void heap_print_blocks()
{
  heap_block_t *temp = head_block;
  while (temp != NULL)
  {
    printf("size:%d;%x, used:%d, data: %x, curr: %x, prev: %x, next: %x\n",
           temp->metadata.size, temp->metadata.size, temp->metadata.used, temp->data, temp, temp->prev, temp->next);
    temp = temp->next;
  }
}