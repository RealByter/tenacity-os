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

uint8 vmm_alloc_page(pte* entry);
void vmm_free_page(pte* entry);
pte* vmm_pte_lookup(page_table_t* pt, virtual_addr addr);
pde* vmm_pde_lookup(page_directory_t* pd, virtual_addr addr);
uint8 vmm_switch_page_directory(page_directory_t* directory);
void vmm_flush_tlb_entry(virtual_addr addr);
void vmm_map_page_with_flags(page_directory_t* page_directory, void* physical, void* virtual, uint32 pde_flags, uint32 pte_flags);
void vmm_map_page(page_directory_t* page_directory, void* physical, void* virtual);
void* vmm_virtual_to_physical(page_directory_t* directory, void* virtual);
uint8 vmm_create_page_table(page_directory_t* directory, virtual_addr virtual, uint32 flags);
void vmm_map_physical_address(page_directory_t* directory, virtual_addr virtual, physical_addr physical, uint32 flags);
void* vmm_get_physical_address(page_directory_t* directory, virtual_addr virtual);
page_directory_t* vmm_create_address_space();
page_directory_t* vmm_get_current_directory();
void vmm_free_physical_from_directory(page_directory_t* directory);
void vmm_copy_kernel(page_directory_t *directory);
void init_vmm();