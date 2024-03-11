#include "gdt.h"
#include "string.h"
#include "heap.h"
#include "lapic.h"
#include "scheduler.h"

/* Access ASM function from C code. */
extern void gdt_flush(uint32, uint32);

/* Define number of segments, including null segment */
#define NUM_OF_SEGMENTS 6

/* Define number of kernel segments */
#define NUM_OF_KERNEL_SEGMENTS 4

/* Define 3 entries each for null, kernel code and kernel data */
gdt_entry_t gdt_entries[NUM_OF_SEGMENTS];
tss_entry *tss_list = NULL;
#define TSS_ENTRY 5

/* Set the value of GDT entry. */
static void gdt_set_gate(sint32 num, uint32 base, uint32 limit, uint8 access,
                         uint8 gran)
{
  gdt_entries[num].base_low = (base & 0xFFFF);
  gdt_entries[num].base_middle = (base >> 16) & 0xFF;
  gdt_entries[num].base_high = (base >> 24) & 0xFF;

  gdt_entries[num].limit_low = (limit & 0xFFFF);

  /*
   * name | value | size | desc
   * ---------------------------
   * P    |     1 |    1 | segment present in memory
   * DPL  |    pl |    2 | privilege level
   * S    |     1 |    1 | descriptor type, 0 = system, 1 = code or data
   * Type |  type |    4 | segment type, how the segment can be accessed
   * Access = 0x9A privilege 0 code segment, Access = 0x92 for privilege 0 data
   * segment
   */
  gdt_entries[num].access = access;

  /*
   * name | value | size | desc
   * ---------------------------
   * G    |     1 |    1 | granularity, size of segment unit, 1 = 4kB
   * D/B  |     1 |    1 | size of operation size, 0 = 16 bits, 1 = 32 bits
   * L    |     0 |    1 | 1 = 64 bit code
   * AVL  |     0 |    1 | "available for use by system software"
   * LIM  |   0xF |    4 | the four highest bits of segment limit
   * Granularity = 0xCF as far as highest bits of segment limit is 0xFFFFFFFF
   */
  gdt_entries[num].granularity = gran;
}

void install_tss()
{
  if (tss_list == NULL)
  {
    heap_acquire_lock();
    tss_list = malloc(sizeof(tss_entry) * lapic_get_cores_num());
    heap_release_lock();
  }

  uint32 core_id = get_core_id();
  uint32 base = (uint32)&tss_list[core_id];
  gdt_set_gate(TSS_ENTRY, base, base + sizeof(tss_entry), 0xE9, 0);

  memset((void *)&tss_list[core_id], 0, sizeof(tss_entry));
  printf("%d:%x\n", core_id, &tss_list[core_id].esp0);
  asm volatile("jmp breakp");
  asm volatile("breakp:");

  tss_list[core_id].ss0 = 0x10;
  // tss.esp0 = kernelESP;

  tss_list[core_id].cs = 0x0b;
  tss_list[core_id].ss = 0x13;
  tss_list[core_id].es = 0x13;
  tss_list[core_id].ds = 0x13;
  tss_list[core_id].fs = 0x13;
  tss_list[core_id].gs = 0x13;

  uint16 sel = TSS_ENTRY * sizeof(gdt_entry_t);
  asm volatile("ltr %0" : : "r"(sel));
}

void init_gdt()
{
  gdt_ptr_t gdt_ptr;

  /* Define array to hold kernel segment offset address, excluding null entry */
  uint32 gdt_kernel_segments_offset[NUM_OF_KERNEL_SEGMENTS];

  gdt_ptr.limit = (sizeof(gdt_entry_t) * NUM_OF_SEGMENTS) - 1;
  gdt_ptr.base = (uint32)&gdt_entries;

  gdt_set_gate(0, 0, 0, 0, 0);                // Null segment
  gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9B, 0xCF); // Kernel Code segment
  gdt_set_gate(2, 0, 0xFFFFFFFF, 0x93, 0xCF); // Kernel Data segment
  gdt_set_gate(3, 0, 0xFFFFFFFF, 0xFB, 0xCF); // User Code segment
  gdt_set_gate(4, 0, 0xFFFFFFFF, 0xF3, 0xCF); // User Data segment

  for (uint32 i = 0, j = 8; i < NUM_OF_KERNEL_SEGMENTS; i++)
  {
    gdt_kernel_segments_offset[i] = j;
    j += 8;
  }
  gdt_flush((uint32)&gdt_ptr, (uint32)&gdt_kernel_segments_offset);
}