#include "heap.h"
#include "pmm.h"
#include "vmm.h"

void *gHeapStartAddr = NULL;
unsigned long gTotalSize = 0;
unsigned long gTotalUsedSize = 0;
HEAP_BLOCK *gHead = NULL;

extern uint32 _KERNEL_END_; // from the linker file

uint8 increase_size()
{
  physical_addr block = pmm_alloc_block();
  if (!block)
  {
    return 1;
  }
  vmm_map_page(block, gHeapStartAddr + gTotalSize);
  gTotalSize += 4096;
  return 0;
}

int init_heap(void *start_addr)
{
  gHeapStartAddr = start_addr;
  gTotalUsedSize = 0;
  return increase_size();
}

void *brk(int size)
{
  void *addr = NULL;
  if (size <= 0)
  {
    return NULL;
  }
  // check memory is available or not
  while ((int)(gTotalSize - gTotalUsedSize) <= size)
  {
    uint8 error = increase_size();
    if (error)
    {
      return NULL;
    }
  }
  // add start addr with total previously used memory and difference between each data block pointer
  addr = gHeapStartAddr + gTotalUsedSize + size + sizeof(void *);
  gTotalUsedSize += size + sizeof(void *);
  return addr;
}

int isBlockFree(HEAP_BLOCK *block)
{
  if (!block)
    return FALSE;
  return (block->metadata.isFree == TRUE);
}

HEAP_BLOCK *worstFit(int size)
{
  HEAP_BLOCK *temp = gHead;
  while (temp != NULL)
  {
    if (isBlockFree(temp))
    {
      if ((int)temp->metadata.size >= size)
        return temp;
    }
    temp = temp->next;
  }
  return NULL;
}

HEAP_BLOCK *allocate_new_block(int size)
{
  HEAP_BLOCK *temp = gHead;
  while (temp->next != NULL)
  {
    temp = temp->next;
  }
  HEAP_BLOCK *newBlock = (HEAP_BLOCK *)brk(sizeof(HEAP_BLOCK));
  newBlock->metadata.isFree = FALSE;
  newBlock->metadata.size = size;
  newBlock->data = brk(size);
  newBlock->next = NULL;
  temp->next = newBlock;
  return newBlock;
}

void *malloc(unsigned int size)
{
  if (size <= 0)
    return NULL;
  if (gHead == NULL)
  {
    gHead = (HEAP_BLOCK *)brk(sizeof(HEAP_BLOCK));
    gHead->metadata.isFree = FALSE;
    gHead->metadata.size = size;
    gHead->next = NULL;
    gHead->data = brk(size);
    return gHead->data;
  }
  else
  {
    HEAP_BLOCK *worst = worstFit(size);
    if (worst == NULL)
    {
      HEAP_BLOCK *newBlock = allocate_new_block(size);
      newBlock->metadata.isFree = FALSE;
      newBlock->metadata.size = size;
      newBlock->data = brk(size);
      return newBlock->data;
    }
    else
    {
      worst->metadata.isFree = FALSE;
      return worst->data;
    }
  }
  return NULL;
}

void free(void *addr)
{
  HEAP_BLOCK *temp = gHead;
  while (temp != NULL)
  {
    if (temp->data == addr)
    {
      temp->metadata.isFree = TRUE;
      return;
    }
    temp = temp->next;
  }
}

// void heapPrintBlocks() {
//     HEAP_BLOCK *temp = gHead;
//     printf("Block Size: %d\n", sizeof(HEAP_BLOCK));
//     while (temp != NULL) {
//         printf("size:%d, free:%d, data: 0x%x, curr: 0x%x, next: 0x%x\n",
//                temp->metadata.size, temp->metadata.isFree, temp->data, temp, temp->next);
//         temp = temp->next;
//     }
// }