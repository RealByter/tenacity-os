#pragma once
#include "types.h"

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