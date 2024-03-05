#include "hhdm.h"

#define PAGES_PER_BYTE 8
#define PAGES_PER_BIT 32
#define PAGE_ALIGN PAGE_SIZE

const uint32* hhdm_start = 0x80000000;
uint32* hhdm_bitmap = NULL;
uint32 hhdm_size = 0;
uint32 hhdm_max_pages = 0;
uint32 hhdm_used_pages = 0; 

void init_hhdm(uint32 size, virtual_addr bitmap)
{
  hhdm_size = size;
  hhdm_bitmap = bitmap;
  hhdm_max_pages = size / PAGE_SIZE + 1; // to be sure
  memset(hhdm_bitmap, 0, hhdm_max_pages / PAGES_PER_BYTE);
}

void hhdm_deinit_region(virtual_addr base, uint32 size)
{

}