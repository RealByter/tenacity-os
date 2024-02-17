#pragma once
#include "types.h"
#include "vmm_pte.h"
#include "vmm_pde.h"

typedef uint32 virtual_addr;

#define PAGES_PER_TABLE 1024
#define PAGES_PER_DIRECTORY 1024

#define PAGE_DIRECTORY_INDEX(x) (((x) >> 22) & 0x3ff)
#define PAGE_TABLE_INDEX(x) (((x) >> 12) & 0x3ff)
#define PAGE_GET_PHYSICAL_ADDRESS(x) (*x & ~0xfff)

#define PAGE_TABLE_ADDR_SPACE_SIZE  0x400000
#define DIRECTORY_TABLE_ADDR_SPACE_SIZE 0x100000000
#define PAGE_SIZE 4096

typedef struct page_table
{
  pte entries[PAGES_PER_TABLE];
} page_table;

typedef struct page_directory
{
  pde entries[PAGES_PER_DIRECTORY];
} page_directory;

uint8 vmm_alloc_page(pte* entry);
void vmm_free_page(pte* entry);
pte* vmm_page_table_lookup_entry(page_table* pt, virtual_addr addr);
pde* vmm_page_directory_lookup_entry(page_directory* pd, virtual_addr addr);
uint8 vmm_switch_page_directory(page_directory* directory);
void vmm_flush_tlb_entry(virtual_addr addr);