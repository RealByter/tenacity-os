#include "vmm_pte.h"

void pte_add_attribute(pte* entry, uint32 attribute)
{
  *entry |= attribute;
}

void pte_delete_attribute(pte* entry, uint32 attribute)
{
  *entry &= ~attribute;
}

void pte_set_frame(pte* entry, physical_addr addr)
{
  *entry = (*entry & ~ PTE_FRAME) | addr;
}

physical_addr pte_get_frame(pte entry)
{
  return entry & PTE_FRAME;
}

uint8 pte_is_present(pte entry)
{
  return entry & PTE_PRESENT;
}

uint8 pte_is_writable(pte entry)
{
  return entry & PTE_WRITABLE;
}