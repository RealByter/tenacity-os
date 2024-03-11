#pragma once
#include "types.h"
#include "vmm.h"

#define IOREGSEL 0
#define IOREGWIN 0x10
#define LOCAL_APIC_TYPE 0
#define IO_APIC_TYPE 1
#define INTERRUPT_SOURCE_OVERRIDE_TYPE 2

typedef struct apic_sdt_header_t
{
  char signature[4];
  uint32 length;
  uint8 revision;
  uint8 checksum;
  char oem_id[6];
  char oem_table_id[8];
  uint32 oem_revision;
  uint32 creator_id;
  uint32 creator_revision;
} __attribute__((packed)) apic_sdt_header_t;

typedef struct rsdp_t
{
  char signature[8];
  uint8 checksum;
  char oem_id[6];
  uint8 revision;
  uint32 rsdt_addr;
} __attribute__((packed)) rsdp_t;

typedef struct madt_t
{
  apic_sdt_header_t header;
  uint32 lapic_addr;
  uint32 flags;
} __attribute__((packed)) madt_t;

typedef struct madt_entry_t
{
  uint8 type;
  uint8 length;
} __attribute__((packed)) madt_entry_t;

typedef struct io_apic_entry_t
{
  madt_entry_t header;
  uint8 io_apic_id;
  uint8 reserved;
  uint32 io_apic_address;
  uint32 global_system_interrupt_base;
} __attribute__((packed)) io_apic_entry_t;

// TODO: Activate only active cores using this entry
typedef struct local_apic_entry_t 
{
  madt_entry_t header;
  uint8 acpi_processor_id;
  uint8 apic_id;
  uint32 flags;
} __attribute__((packed)) local_apic_entry_t;

typedef struct interrupt_source_override_entry_t
{
  madt_entry_t header;
  uint8 bus;
  uint8 source;
  uint32 global_system_interrupt;
  uint16 flags;
} __attribute__((packed)) interrupt_source_override_entry_t;

rsdp_t *findRSDP();
void detect_ioapic(uint8 *rsdt);
void init_ioapic();
void ioapic_write(uint32 index, uint32 low, uint32 high);
void ioapic_map_to_virtual(page_directory_t *directory);
uint32 ioapic_get_cores_num();