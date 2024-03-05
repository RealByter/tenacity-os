#include "bitmap.h"

#define BITS_PER_UINT32 32

void set_bit(uint32* bitmap, uint32 bit)
{
  bitmap[bit / BITS_PER_UINT32] |= (1 << (bit % BITS_PER_UINT32));
}

void unset_bit(uint32* bitmap, uint32 bit)
{
  bitmap[bit / BITS_PER_UINT32] &= ~(1 << (bit % BITS_PER_UINT32));
}

uint8 test_bit(uint32* bitmap, uint32 bit)
{
  return bitmap[bit / BITS_PER_UINT32] & (1 << (bit % BITS_PER_UINT32));
}

sint32 first_free_bit(uint32* bitmap, uint32 max_bits)
{
  for (uint32 i = 0; i < max_bits / BITS_PER_UINT32; i++)
  {
    if (bitmap[i] != 0xFFFFFFFF)
    {
      for (uint8 j = 0; j < BITS_PER_UINT32; j++)
      {
        if (!(bitmap[i] & (1 << j)))
        {
          return i * BITS_PER_UINT32 + j;
        }
      }
    }
  }

  return -1;
}

sint32 first_free_bits(uint32* bitmap, uint32 num, uint32 max_bits)
{
  if (num == 0)
  {
    return -1;
  }

  if (num == 1)
  {
    return first_free_bit(bitmap, max_bits);
  }

  for (uint32 i = 0; i < max_bits; i++)
  {
    if (bitmap[i] != 0xffffffff)
    {
      for (uint8 j = 0; j < BITS_PER_UINT32; j++)
      {
        uint32 bit = 1 << j;
        if (!(bitmap[i] & bit))
        {
          uint32 starting_bit = i * BITS_PER_UINT32 + j;
          uint32 free = 0;

          for (uint32 count = 0; count < num; count++)
          {
            if (!test_bit(bitmap, starting_bit + count))
            {
              free++;
            }

            if (free == num)
            {
              return i * BITS_PER_UINT32 + j;
            }
          }
        }
      }
    }
  }

  return -1;
}