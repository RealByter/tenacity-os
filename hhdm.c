#include "hhdm.h"
#include "bitmap.h"
#include "vmm.h"
#include "spinlock.h"

#define PAGES_PER_BYTE 8
#define PAGES_PER_BIT 32
#define PAGE_ALIGN PAGE_SIZE

const uint32 *hhdm_start = 0x80000000;
uint32 *hhdm_bitmap = NULL;
uint32 hhdm_size = 0;
uint32 hhdm_max_pages = 0;
uint32 hhdm_used_pages = 0;
uint32 hhdm_lock = 0;

uint32 page_align(uint32 num)
{
  uint32 remainder = num % PAGE_ALIGN;

  if (remainder)
  {
    return num + PAGE_ALIGN - remainder;
  }

  return num;
}

void init_hhdm(uint32 size, virtual_addr bitmap)
{
  hhdm_size = size;
  hhdm_bitmap = bitmap;
  hhdm_max_pages = size / PAGE_SIZE + 1; // to be sure

  for (uint32 i = bitmap; i <= bitmap + hhdm_max_pages / PAGES_PER_BYTE; i += PAGE_SIZE)
  {
    vmm_map_page(i, i); // identity map the bitmap
  }
  memset(hhdm_bitmap, 0, hhdm_max_pages / PAGES_PER_BYTE);
  sint32 bitmap_frame = (bitmap - (uint32)hhdm_start) / PAGE_SIZE;
  for (uint32 i = bitmap_frame; i <= bitmap_frame + (hhdm_max_pages / PAGES_PER_BYTE) / PAGE_SIZE; i++)
  {
    set_bit(hhdm_bitmap, i);
    hhdm_used_pages++;
  }
}

void hhdm_deinit_region(virtual_addr base, uint32 size)
{
  uint32 align = (base - (uint32)hhdm_start) / PAGE_SIZE;
  uint32 pages = page_align(size) / PAGE_SIZE;

  for (; pages > 0; pages--)
  {
    set_bit(hhdm_bitmap, align++);
    hhdm_used_pages++;
  }
}

void *hhdm_alloc_page()
{
  physical_addr block = pmm_alloc_block();
  if (block == 0)
  {
    return 0;
  }

  virtual_addr addr = hhdm_assign_page(block);
  if (addr == 0)
  {
    pmm_free_block(block);
  }

  return addr;
}

void *hhdm_assign_page(physical_addr block)
{
  if (hhdm_max_pages - hhdm_used_pages <= 1)
  {
    return 0;
  }

  acquire_spinlock(&hhdm_lock);
  sint32 frame = first_free_bit(hhdm_bitmap, hhdm_max_pages);
  if (frame == -1)
  {
    release_spinlock(&hhdm_lock);
    return 0;
  }

  set_bit(hhdm_bitmap, frame);
  hhdm_used_pages++;

  virtual_addr addr = frame * PAGE_SIZE + (uint32)hhdm_start;
  vmm_map_page(block, addr);
  release_spinlock(&hhdm_lock);

  return addr;
}

void hhdm_free_page(virtual_addr addr)
{
  physical_addr block = vmm_virtual_to_physical(addr);
  pmm_free_block(block);
  acquire_spinlock(&hhdm_lock);
  vmm_unmap_page(addr);

  uint32 frame = (addr - (uint32)hhdm_start) / PAGE_SIZE;
  unset_bit(hhdm_bitmap, frame);
  hhdm_used_pages--;
  release_spinlock(&hhdm_lock);
}

void *hhdm_unassign_page(virtual_addr addr)
{
  physical_addr block = vmm_virtual_to_physical(addr);
  acquire_spinlock(&hhdm_lock);
  vmm_unmap_page(addr);

  uint32 frame = (addr - (uint32)hhdm_start) / PAGE_SIZE;
  unset_bit(hhdm_bitmap, frame);
  hhdm_used_pages--;

  release_spinlock(&hhdm_lock);
  return block;
}

void *hhdm_alloc_pages(uint32 num)
{
  if (hhdm_max_pages - hhdm_used_pages <= num)
  {
    return 0;
  }

  acquire_spinlock(&hhdm_lock);
  sint32 frame = first_free_bits(hhdm_bitmap, num, hhdm_max_pages);
  if (frame == -1)
  {
    release_spinlock(&hhdm_lock);
    return 0;
  }

  for (uint32 i = 0; i < num; i++)
  {
    physical_addr block = pmm_alloc_block();
    if (block == 0)
    {
      pmm_free_block(block);
      // free the previous blocks
      for (uint32 j = i - 1; j >= 0; j++)
      {
        hhdm_free_page((frame + j) * PAGE_SIZE + (uint32)hhdm_start);
      }
    }

    set_bit(hhdm_bitmap, frame + i);
    hhdm_used_pages++;

    virtual_addr addr = (frame + i) * PAGE_SIZE + (uint32)hhdm_start;
    vmm_map_page(block, addr);
  }

  release_spinlock(&hhdm_lock);
  return frame * PAGE_SIZE + (uint32)hhdm_start;
}

void *hhdm_assign_pages(physical_addr start_block, uint32 num)
{
  if (hhdm_max_pages - hhdm_used_pages <= num)
  {
    return 0;
  }

  acquire_spinlock(&hhdm_lock);
  sint32 frame = first_free_bits(hhdm_bitmap, num, hhdm_max_pages);
  if (frame == -1)
  {
    release_spinlock(&hhdm_lock);
    return 0;
  }

  for (uint32 i = 0; i < num; i++)
  {
    set_bit(hhdm_bitmap, frame + i);
    hhdm_used_pages++;

    virtual_addr addr = (frame + i) * PAGE_SIZE + (uint32)hhdm_start;
    vmm_map_page(start_block + i * PAGE_SIZE, addr);
  }

  release_spinlock(&hhdm_lock);
  return frame * PAGE_SIZE + (uint32)hhdm_start;
}

void hhdm_free_pages(virtual_addr addr, uint32 num)
{
  for (uint32 i = 0; i < num; i++)
  {
    hhdm_free_page(addr + i * PAGE_SIZE);
  }
}

void *hhdm_unassign_pages(virtual_addr addr, uint32 num)
{
  physical_addr start_block = vmm_virtual_to_physical(addr);
  for (uint32 i = 0; i < num; i++)
  {
    hhdm_unassign_page(addr + i * PAGE_SIZE);
  }
  return start_block;
}

void hhdm_map_page(void *physical, void *virtual)
{
  hhdm_map_page_with_flags(physical, virtual, PDE_PRESENT | PDE_WRITABLE, PTE_PRESENT | PTE_WRITABLE);
}

void hhdm_map_page_with_flags(void *physical, void *virtual, uint32 pde_flags, uint32 pte_flags)
{
  acquire_spinlock(&hhdm_lock);
  vmm_map_page_with_flags(physical, virtual, pde_flags, pte_flags);
  set_bit(hhdm_bitmap, ((uint32) virtual - (uint32)hhdm_start) / PAGE_SIZE);
  hhdm_used_pages++;
  release_spinlock(&hhdm_lock);
}