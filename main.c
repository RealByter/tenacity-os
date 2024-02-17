#include "multiboot.h"
#include "frame_buffer.h"
#include "serial_port.h"
#include "gdt.h"
#include "keyboard.h"
#include "user_interface.h"
#include "isr.h"
#include "ext2.h"
#include "lapic.h"
#include "ioapic.h"
#include "keyboard.h"
#include "semaphore.h"
#include "filesystem_menu.h"
#include "pmm.h"
#include "vmm.h"

extern uint32 _KERNEL_START_;
extern uint32 _KERNEL_END_;
extern uint8 ap_trampoline_start;
extern uint8 ap_trampoline_end;
uint32 aprunning = 0;

int main(multiboot_info_t *mbd, uint32 magic)
{
  init_gdt();
  clear_screen();
  isr_install();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  init();
  ata_init();
  // memcpy((void *)0x8000, (void *)&ap_trampoline_start, 4096);
  init_lapic();
  // initialize_cores();
  // activate_timer();
  // initialize_multitasking();
  init_ioapic();
  init_keyboard();
  printf("kend: %d\n", &_KERNEL_END_);
  init_pmm(0xFFFFFFFF, &_KERNEL_END_);
  ext2_init();
  asm volatile("sti");
  // run_filesystem_menu();

  for (uint8 i = sizeof(multiboot_memory_map_t); i < mbd->mmap_length - 1; i += sizeof(multiboot_memory_map_t))
  {
    multiboot_memory_map_t *mmmt = (multiboot_memory_map_t *)(mbd->mmap_addr + i);
    if (mmmt->type == MULTIBOOT_MEMORY_AVAILABLE)
    {
      pmm_init_region(mmmt->addr_low, mmmt->len_low);
    }
  }

  pmm_deinit_region(&_KERNEL_START_, ((uint32)&_KERNEL_END_) - ((uint32)&_KERNEL_START_));
  pmm_print_info();

  init_vmm();

  uint32* p1 = pmm_alloc_block();
  printf("alloc1: %d\n",p1);

  uint32* p2 = pmm_alloc_block();
  printf("alloc2: %d\n", p2);

  uint32* p3 = pmm_alloc_block();
  printf("alloc3: %d\n", p3);

  pmm_free_block(p2);
  printf("free2\n");

  p2 = pmm_alloc_block();
  printf("alloc2: %d\n", p2);

  pmm_free_block(p2);
  printf("free2\n");

  uint32* p4 = pmm_alloc_blocks(2);
  printf("alloc4: %d\n", p4);
  uint32* p5 = pmm_alloc_block();
  printf("alloc5: %d\n", p5);
  uint32* p6 = pmm_alloc_block();
  printf("alloc6: %d\n", p6);


  pmm_free_block(p1);
  pmm_free_blocks(p4, 2);
  pmm_free_block(p3);
  pmm_free_block(p5);
  pmm_free_block(p6);

  
  // printf("free p2");

  // int i;
  // for (i = 0; i < mbd->mmap_length;
  //      i += sizeof(multiboot_memory_map_t))
  // {
  //   multiboot_memory_map_t *mmmt =
  //       (multiboot_memory_map_t *)(mbd->mmap_addr + i);

  //   printf("Start Addr Low: %x | Start Addr High: %x | Length Low: %x | Length High: %x | Size: %x | Type: %d\n",
  //          mmmt->addr_low, mmmt->addr_high, mmmt->len_low, mmmt->len_high, mmmt->size, mmmt->type);

  //   if (mmmt->type == MULTIBOOT_MEMORY_AVAILABLE)
  //   {
  //     /*
  //      * Do something with this memory block!
  //      * BE WARNED that some of memory shown as availiable is actually
  //      * actively being used by the kernel! You'll need to take that
  //      * into account before writing to memory!
  //      */
  //   }
  // }

  return 0;
}

extern void ap_startup();

void ap_startup()
{
  set_idt();
  activate_lapic();
  // activate_timer();
  // initialize_multitasking();
  printf("woke up");
  asm volatile("sti");
  aprunning++;
  while (1)
  {
  }
}
