#include "pmm.h"

#define BLOCKS_PER_BYTE 8
#define BLOCKS_PER_BIT BLOCKS_PER_BYTE * sizeof(uint32)
#define BLOCK_SIZE 4096
#define BLOCK_ALIGN BLOCK_SIZE

uint32 memory_size = 0;
uint32 used_blocks = 0;
uint32 max_blocks = 0;
uint32 *memory_bitmap = (void *)0;

inline void set_bit(uint32 bit)
{
  memory_bitmap[bit / BLOCKS_PER_BIT] |= (1 << (bit % BLOCKS_PER_BIT));
}

inline void unset_bit(uint32 bit)
{
  memory_bitmap[bit / BLOCKS_PER_BIT] &= ~(1 << (bit % BLOCKS_PER_BIT));
}

inline uint8 test_bit(uint32 bit)
{
  return memory_bitmap[bit / BLOCKS_PER_BIT] & (1 << (bit % BLOCKS_PER_BIT));
}

uint32 first_free_bit()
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
}