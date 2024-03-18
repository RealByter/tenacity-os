#pragma once
#include "types.h"
#include "vmm_pte.h"
#include "vmm_pde.h"

typedef uint32 virtual_addr;

#define PAGES_PER_TABLE 1024
#define PAGES_PER_DIRECTORY 1024

#define PAGE_DIRECTORY_INDEX(x) (((x) >> 22) & 0x3ff)
#define PAGE_TABLE_INDEX(x) (((x) >> 12) & 0x3ff)
#define PAGE_GET_PHYSICAL_ADDRESS(x) (x & ~0xfff)

#define PAGE_TABLE_ADDR_SPACE_SIZE  0x400000
#define DIRECTORY_TABLE_ADDR_SPACE_SIZE 0x100000000
#define PAGE_SIZE 4096

typedef struct page_table_t
{
  pte entries[PAGES_PER_TABLE];
} page_table_t;

typedef struct page_directory_t
{
  pde entries[PAGES_PER_DIRECTORY];
} page_directory_t;

typedef struct 
{
  uint32* addr;
  uint32 entry;
  virtual_addr virt;
} IPI_map_page;

pde* vmm_pde_lookup(virtual_addr addr);
uint8 vmm_switch_page_directory(physical_addr directory);
void vmm_flush_tlb_entry(virtual_addr addr);
void vmm_map_page_with_flags(void* physical, void* virtual, uint32 pde_flags, uint32 pte_flags);
void vmm_map_page(void* physical, void* virtual);
void vmm_unmap_page(void* virtual);
uint8 vmm_alloc_page(physical_addr physical);
void* vmm_virtual_to_physical(void* virtual);
page_directory_t* vmm_create_address_space();
page_directory_t* vmm_get_current_directory();
void vmm_free_physical_from_directory();
void vmm_copy_kernel(page_directory_t *directory);
void vmm_print_current_directory();
void init_vmm(uint32 num_of_cores);
void init_vmm_for_ap();
uint8 vmm_scheduler_switch_page_directory(physical_addr directory);