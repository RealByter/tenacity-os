#include "ioapic.h"
#include "string.h"
#include "hhdm.h"

uint32 ioapic_ptr = 0;
volatile uint32 *ioregsel = 0;
volatile uint32 *ioregwin = 0;
uint8 numcore = 0;
uint32 lapic_ptr = 0;
local_apic_entry_t *lapics[256] = {0};

rsdp_t *findRSDP()
{
  for (uint32 addr = 0xE0000; addr < 0x100000; addr += 16)
  {
    if (memcmp(addr, "RSD PTR ", 8)) // without the null terminator
    {
      rsdp_t *rsdp = (rsdp_t *)addr;

      uint8 sum = 0;
      for (uint32 i = 0; i < sizeof(rsdp_t); i++)
      {
        sum += ((uint8 *)rsdp)[i];
      }

      if (sum == 0)
      {
        return rsdp;
      }
    }
  }

  return 0;
}

madt_t *findMADT(uint32 rsdt)
{
  uint8 *entry_ptr = (uint8 *)(rsdt + sizeof(apic_sdt_header_t));

  for (; entry_ptr < rsdt + ((apic_sdt_header_t *)rsdt)->length; entry_ptr += sizeof(uint32))
  {
    apic_sdt_header_t *table = *((apic_sdt_header_t **)entry_ptr);

    if (memcmp(table->signature, "APIC", 4))
    {
      return table;
    }
  }
}

void parse_madt(uint32 madt_ptr)
{
  madt_t *madt = (madt_t *)madt_ptr;
  uint32 current_entry_ptr = madt_ptr + sizeof(madt_t);

  while (current_entry_ptr < madt_ptr + madt->header.length)
  {
    madt_entry_t *entry = (madt_entry_t *)current_entry_ptr;

    switch (entry->type)
    {
    case IO_APIC_TYPE:
      io_apic_entry_t *io_apic_entry = (io_apic_entry_t *)entry;
      ioapic_ptr = io_apic_entry->io_apic_address;
      break;
    case LOCAL_APIC_TYPE:
      local_apic_entry_t *local_apic_entry = (local_apic_entry_t *)entry;
      lapics[numcore++] = local_apic_entry;
      break;
    case INTERRUPT_SOURCE_OVERRIDE_TYPE:
      interrupt_source_override_entry_t *interrupt_source_override_entry = (interrupt_source_override_entry_t *)entry;
      if (interrupt_source_override_entry->source == 1)
      {
        printf("different source for the keyboard interrupt\n"); // if this gets printed, create a mechanism to use the override interrupt vector
      }
      break;
    }

    current_entry_ptr += entry->length;
  }
}

void init_ioapic()
{
  rsdp_t *rsdp = findRSDP();
  madt_t *madt = findMADT(rsdp->rsdt_addr);
  parse_madt(madt);
  // detect_ioapic(rsdp->);
  // printf("%d, %d, %d;", ioapic_ptr, lapic_ptr, numcore);
  ioregsel = (volatile uint32 *)(ioapic_ptr + IOREGSEL);
  ioregwin = (volatile uint32 *)(ioapic_ptr + IOREGWIN);
}

void ioapic_write(uint32 index, uint32 low, uint32 high)
{
  *ioregsel = index;
  *ioregwin = low;
  *ioregsel = index + 1;
  *ioregwin = high;
}

void ioapic_map_to_virtual(page_directory_t *directory)
{
  uint32 general_flags = PTE_PRESENT | PTE_WRITABLE | PTE_DONT_UNMAP;
  // vmm_map_page_with_flags(ioregsel, ioregsel, general_flags, general_flags); // no need to map ioregwin since it's coming after ioregsel within the next 4096 bytes
  hhdm_map_page_with_flags(ioregsel, ioregsel, general_flags, general_flags); // no need to map ioregwin since it's coming after ioregsel within the next 4096 bytes
}

uint32 ioapic_get_cores_num()
{
  return numcore;
}