#include "pmm.h"
#include "string.h"
#include "user_interface.h"
#include "heap.h"

#define BLOCKS_PER_BYTE 8
#define BLOCKS_PER_BIT 32
#define BLOCK_SIZE 4096
#define BLOCK_ALIGN BLOCK_SIZE

uint32 memory_size = 0;
uint32 used_blocks = 0;
uint32 max_blocks = 0;
uint32 *memory_bitmap = NULL;

void set_bit(uint32 bit)
{
  memory_bitmap[bit / BLOCKS_PER_BIT] |= (1 << (bit % BLOCKS_PER_BIT));
  used_blocks++;
}

void unset_bit(uint32 bit)
{
  memory_bitmap[bit / BLOCKS_PER_BIT] &= ~(1 << (bit % BLOCKS_PER_BIT));
  used_blocks--;
}

uint8 test_bit(uint32 bit)
{
  return memory_bitmap[bit / BLOCKS_PER_BIT] & (1 << (bit % BLOCKS_PER_BIT));
}

uint32 block_align(uint32 num)
{
  uint32 remainder = num % BLOCK_ALIGN;

  if (remainder)
  {
    return num + BLOCK_ALIGN - remainder;
  }

  return num;
}

sint32 first_free_bit()
{
  for (uint32 i = 0; i < max_blocks / 32; i++)
  {
    if (memory_bitmap[i] != 0xFFFFFFFF)
    {
      for (uint8 j = 0; j < BLOCKS_PER_BIT; j++)
      {
        if (!(memory_bitmap[i] & (1 << j)))
        {
          return i * BLOCKS_PER_BIT + j;
        }
      }
    }
  }

  return -1;
}

sint32 first_free_bits(uint32 num)
{
  if (num == 0)
  {
    return -1;
  }

  if (num == 1)
  {
    return first_free_bit();
  }

  for (uint32 i = 0; i < max_blocks; i++)
  {
    if (memory_bitmap[i] != 0xffffffff)
    {
      for (uint8 j = 0; j < BLOCKS_PER_BIT; j++)
      {
        uint32 bit = 1 << j;
        if (!(memory_bitmap[i] & bit))
        {
          uint32 starting_bit = i * BLOCKS_PER_BIT + j;
          uint32 free = 0;

          for (uint32 count = 0; count < num; count++)
          {
            if (!test_bit(starting_bit + count))
            {
              free++;
            }

            if (free == num)
            {
              return i * BLOCKS_PER_BIT + j;
            }
          }
        }
      }
    }
  }

  return -1;
}

void init_pmm(uint32 size, physical_addr bitmap)
{
  memory_size = size;
  memory_bitmap = (uint32 *)block_align(bitmap);
  max_blocks = size / BLOCK_SIZE + 1; // to be sure
  used_blocks = max_blocks;           // by default everything is taken

  memset(memory_bitmap, 0xFF, max_blocks / BLOCKS_PER_BYTE);
  init_heap(block_align((uint32)memory_bitmap + max_blocks / BLOCKS_PER_BYTE));
}

void pmm_init_region(physical_addr base, uint32 size)
{
  uint32 align = base / BLOCK_SIZE;
  uint32 blocks = block_align(size) / BLOCK_SIZE;

  for (; blocks > 0; blocks--)
  {
    unset_bit(align++);
  }

  set_bit(0); // the first block will always be considered taken
  // the place where the memory map resides also will always be considered taken
  for (uint32 i = (uint32)memory_bitmap / BLOCK_SIZE; i < ((uint32)memory_bitmap / BLOCK_SIZE) + (max_blocks / BLOCKS_PER_BYTE) / BLOCK_SIZE; i++)
  {
    set_bit(i);
  }
}

void pmm_deinit_region(physical_addr base, uint32 size)
{
  uint32 align = base / BLOCK_SIZE;
  uint32 blocks = block_align(size) / BLOCK_SIZE;

  for (; blocks > 0; blocks--)
  {
    set_bit(align++);
  }
}

void *pmm_alloc_block()
{
  if (max_blocks - used_blocks <= 0)
  {
    return 0;
  }

  sint32 frame = first_free_bit();
  if (frame == -1)
  {
    return 0;
  }

  set_bit(frame);

  physical_addr addr = frame * BLOCK_SIZE;
  used_blocks++;

  return (void *)addr;
}

void pmm_free_block(void *ptr)
{
  physical_addr addr = (physical_addr)ptr;
  uint32 frame = addr / BLOCK_SIZE;

  unset_bit(frame);
  used_blocks--;
}

void *pmm_alloc_blocks(uint32 num)
{
  if (max_blocks - used_blocks <= num)
  {
    return 0;
  }

  sint32 frame = first_free_bits(num);
  if (frame == -1)
  {
    return 0;
  }

  for (uint32 i = 0; i < num; i++)
  {
    set_bit(frame + i);
  }

  physical_addr addr = frame * BLOCK_SIZE;
  used_blocks += num;

  return (void *)addr;
}

void pmm_free_blocks(void *ptr, uint32 num)
{
  physical_addr addr = (physical_addr)ptr;
  sint32 frame = addr / BLOCK_SIZE;

  for (uint32 i = 0; i < num; i++)
  {
    unset_bit(frame + i);
  }

  used_blocks -= num;
}

void pmm_print_info()
{
  printf("max blocks: %d; used or reserved blocks: %d;\n", max_blocks, used_blocks);
}

void pmm_load_PDBR(physical_addr addr)
{
  printf("%x, %x\n", addr, vmm_virtual_to_physical(addr, 0x80001fa3));
  asm volatile(
      "mov %0, %%eax\n\t"
      "mov %%eax, %%cr3\n\t"
      :
      : "r"(addr)
      : "%eax");
}

void pmm_enable_paging()
{
  // for some reason it always jumps to disable even though enable is 1 so i changed this method from being a toggle to an activate
  // asm volatile(
  //     "mov %%cr0, %%eax\n\t"
  //     "cmp $1, %[enable]\n\t"
  //     "je enable\n\t"
  //     "jmp disable\n\t"
  //     "enable:\n\t"
  //     "or $0x80000000, %%eax\n\t"
  //     "mov %%eax, %%cr0\n\t"
  //     "jmp done\n\t"
  //     "disable:\n\t"
  //     "and $0x7FFFFFFF, %%eax\n\t"
  //     "mov %%eax, %%cr0\n\t"
  //     "done:\n\t"
  //     :
  //     : [enable] "m"(enable)
  //     : "%eax");

  asm volatile(
      "mov %%cr0, %%eax\n\t"
      "or $0x80000000, %%eax\n\t"
      "mov %%eax, %%cr0\n\t"
      :
      :
      : "%eax");
}