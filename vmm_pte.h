#pragma once
#include "types.h"
#include "pmm.h"

enum PTE_FLAGS
{
  PTE_PRESENT = 0x1,
  PTE_WRITABLE = 0x2,
  PTE_USER = 0x4,
  PTE_WRITETHROUGH = 0x8,
  PTE_NOT_CACHEABLE = 0x10,
  PTE_ACCESSED = 0x20,
  PTE_DIRTY = 0x40,
  PTE_PAT = 0x80,
  PTE_CPU_GLOBAL = 0x100,
  PTE_LV4_GLOBAL = 0x200,
  PTE_DONT_UNMAP = 0x800,
  PTE_FRAME = 0xFFFFF000 
};

typedef uint32 pte;

void pte_add_attribute(pte* entry, uint32 attribute);
void pte_delete_attribute(pte* entry, uint32 attribute);
void pte_set_frame(pte* entry, physical_addr addr);
physical_addr pte_get_frame(pte entry);
uint8 pte_is_present(pte entry);
uint8 pte_is_writable(pte entry);