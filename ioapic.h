#pragma once
#include "types.h"

#define IOREGSEL 0
#define IOREGWIN 0x10

typedef struct RSDP
{
  char signature[8];
  uint8 checksum;
  char oem_id[6];
  uint8 revision;
  uint32 rsdt_address;
} __attribute__((packed)) RSDP;

RSDP* findRSDP();
void detect_ioapic(uint8* rsdt);
void init_ioapic();
void ioapic_write(uint32 index, uint32 low, uint32 high);
