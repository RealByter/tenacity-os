#include "ioapic.h"
#include "string.h"

uint32 ioapic_ptr = 0;
volatile uint32 *ioregsel = 0;
volatile uint32 *ioregwin = 0;
uint8 numcore = 0;
uint32 lapic_ptr = 0;
uint8 lapic_ids[256] = {0};

RSDP *findRSDP()
{
  for (uint32 addr = 0xE0000; addr < 0x100000; addr += 16)
  {
    if (memcmp(addr, "RSD PTR ", 8)) // without the null terminator
    {
      RSDP *rsdp = (RSDP *)addr;

      uint8 sum = 0;
      for (uint32 i = 0; i < sizeof(RSDP); i++)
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

MADT *findMADT(uint32 rsdt)
{
  uint8* entry_ptr = (uint8*)(rsdt + sizeof(APICSDTHeader));

  for (; entry_ptr < rsdt + ((APICSDTHeader*)rsdt)->length; entry_ptr += sizeof(uint32))
  {
    APICSDTHeader* table = *((APICSDTHeader**)entry_ptr);

    if (memcmp(table->signature, "APIC", 4))
    {
      return table;
    }
  }
}

void detect_ioapic(uint8 *rsdt)
{
  uint8 *ptr;
  uint8 *ptr2;
  uint32 len;

  for (len = *((uint32 *)(rsdt + 4)), ptr2 = rsdt + 36; ptr2 < rsdt + len; ptr2 += 4)
  {
    ptr = (uint8 *)(*((uint32 *)ptr2));
    if (memcmp(ptr, "APIC", 4)) // without the null terminator
    {
      lapic_ptr = (uint32)(*((uint32 *)(ptr + 0x24)));
      ptr2 = ptr + *((uint32 *)(ptr + 4));

      for (ptr += 44; ptr < ptr2; ptr += ptr[1])
      {
        switch (ptr[0])
        {
        case 0:
          if (ptr[4] & 1)
            lapic_ids[numcore++] = ptr[3];
          break; // Processor Local APIC
        case 1:
          ioapic_ptr = (uint32) * ((uint32 *)(ptr + 4));
          break;
          // case 2: lapic_ptr = *((uint32*)(ptr + 4)); break;
        }
      }
      break;
    }
  }
}

void init_ioapic()
{
  RSDP *rsdp = findRSDP();
  MADT *madt = findMADT(rsdp->rsdt_addr);
  printf("lapic address: %d",madt->lapic_addr);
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
  *ioregsel = high;
}