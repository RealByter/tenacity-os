#include "vmm.h"

page_directory *current_directory = (void *)0;

uint8 vmm_alloc_page(pte *entry)
{
  void *ptr = pmm_alloc_block();
  if (!ptr)
  {
    return 0;
  }

  pte_set_frame(entry, (phsyical_addr)ptr);
  pte_add_attribute(entry, PTE_PRESENT);

  return 1;
}

void vmm_free_page(pte *entry)
{
  void *ptr = (void *)pte_get_frame(*entry);

  if (ptr)
  {
    pmm_free_block(ptr);
  }

  pte_delete_attribute(entry, PTE_PRESENT);
}

pte *vmm_page_table_lookup_entry(page_table *pt, virtual_addr addr)
{
  if (pt)
  {
    return &(pt->entries[PAGE_TABLE_INDEX(addr)]);
  }
  return 0;
}

pde *vmm_page_directory_lookup_entry(page_directory *pd, virtual_addr addr)
{
  if (pd)
  {
    return &(pd->entries[PAGE_DIRECTORY_INDEX(addr)]);
  }
  return 0;
}

uint8 vmm_switch_page_directory(page_directory *directory)
{
  if (!directory)
  {
    return 0;
  }

  current_directory = directory;
  pmm_load_PDBR(directory);
  return 1;
}

void vmm_flush_tlb_entry(virtual_addr addr)
{
  asm volatile(
      "cli\n\t"
      "invlpg %[addr]\n\t"
      "sti\n\t"
      :
      : [addr] "m"(addr));
}