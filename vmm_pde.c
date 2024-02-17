#include "vmm_pde.h"

void pde_add_attribute(pde* entry, uint32 attribute)
{
  *entry |= attribute;
}

void pde_delete_attribute(pde* entry, uint32 attribute)
{
  *entry &= ~attribute;
}

void pde_set_frame(pde* entry, phsyical_addr addr)
{
  *entry = (*entry & ~PDE_FRAME) | addr;
}

phsyical_addr pde_get_frame(pde entry)
{
  return entry & PDE_FRAME;
}

uint8 pde_is_present(pde entry)
{
  return entry & PDE_PRESENT;
}

uint8 pde_is_writable(pde entry)
{
  return entry & PDE_WRITABLE;
}

uint8 pde_is_user(pde entry)
{
  return entry & PDE_USER;
}

uint8 pde_is_4mb(pde entry)
{
  return entry & PDE_4MB;
}