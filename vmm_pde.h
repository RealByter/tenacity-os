#pragma once
#include "types.h"
#include "pmm.h"

enum PDE_FLAGS
{
  PDE_PRESENT = 0x1,
  PDE_WRITABLE = 0x2,
  PDE_USER = 0x4,
  PDE_PWT = 0x8,
  PDE_PCD = 0x10,
  PDE_ACCESSED = 0x20,
  PDE_DIRTY = 0x40,
  PDE_4MB = 0x80,
  PDE_CPU_GLOBAL = 0x100,
  PDE_LV4_GLOBAL = 0x200,
  PDE_DONT_UNMAP = 0x800,
  PDE_FRAME = 0xFFFFF000
};

typedef uint32 pde;

void pde_add_attribute(pde* entry, uint32 attribute);
void pde_delete_attribute(pde* entry, uint32 attribute);
void pde_set_frame(pde* entry, physical_addr addr);
physical_addr pde_get_frame(pde entry);
uint8 pde_is_present(pde entry);
uint8 pde_is_writable(pde entry);
uint8 pde_is_user(pde entry);
uint8 pde_is_4mb(pde entry);
