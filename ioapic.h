#pragma once
#include "types.h"

#define IOREGSEL 0
#define IOREGWIN 0x10

typedef struct APICSDTHeader
{
  char signature[4];
  uint32 length;
  uint8 revision;
  uint8 checksum;
  char OEMID[6];
  char OEMTableID[8];
  uint32 OEMRevision;
  uint32 creatorID;
  uint32 creatorRevision;
} __attribute__((packed)) APICSDTHeader;

typedef struct RSDP
{
  char signature[8];
  uint8 checksum;
  char oem_id[6];
  uint8 revision;
  uint32 rsdt_addr;
} __attribute__((packed)) RSDP;

typedef struct MADT
{
  APICSDTHeader header;
  uint32 lapic_addr;
  uint32 flags;
} __attribute__((packed)) MADT;

typedef struct MADT_entry
{
  uint8 type;
  uint8 length;
} __attribute__((packed)) MADT_entry;

RSDP *findRSDP();
void detect_ioapic(uint8 *rsdt);
void init_ioapic();
void ioapic_write(uint32 index, uint32 low, uint32 high);
