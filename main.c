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
#include "system_api.h"
#include "vfs.h"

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
  ata_init();
  // memcpy((void *)0x8000, (void *)&ap_trampoline_start, 4096);
  // initialize_cores();
  // activate_timer();
  // initialize_multitasking();
  
  init_pmm(0xFFFFFFFF, &_KERNEL_END_);
  asm volatile("sti");

  for (uint8 i = sizeof(multiboot_memory_map_t); i < mbd->mmap_length - sizeof(multiboot_memory_map_t); i += sizeof(multiboot_memory_map_t))
  {
    multiboot_memory_map_t *mmmt = (multiboot_memory_map_t *)(mbd->mmap_addr + i);
    if (mmmt->type == MULTIBOOT_MEMORY_AVAILABLE)
    {
      pmm_init_region(mmmt->addr_low, mmmt->len_low);
    }
  }

  pmm_deinit_region(&_KERNEL_START_, ((uint32)&_KERNEL_END_) - ((uint32)&_KERNEL_START_));
  pmm_print_info();

  init_lapic();
  init_ioapic();
  init_vmm();
  // ioapic_map_to_virtual(vmm_get_current_directory());
  // lapic_map_to_virtual(vmm_get_current_directory());
  // fb_map_to_virtual();
  // vmm_map_page(vmm_get_current_directory(), 0xb8000, 0xb8000);
  printf("printingn\n");
  // init_keyboard();
  // uint8 proc[5124];
  // ide_read(0, 5124, proc);
  // ext2_init();
  // sint32 fd = vfs_open_file("proc", "w");
  // vfs_write_file(fd, proc, 5124);
  // vfs_close_file(fd);


  // uint32 *p1 = pmm_alloc_block();
  // printf("alloc1: %d\n", p1);

  // uint32 *p2 = pmm_alloc_block();
  // printf("alloc2: %d\n", p2);

  // uint32 *p3 = pmm_alloc_block();
  // printf("alloc3: %d\n", p3);

  // pmm_free_block(p2);
  // printf("free2\n");

  // p2 = pmm_alloc_block();
  // printf("alloc2: %d\n", p2);

  // pmm_free_block(p2);
  // printf("free2\n");

  // uint32 *p4 = pmm_alloc_blocks(2);
  // printf("alloc4: %d\n", p4);
  // uint32 *p5 = pmm_alloc_block();
  // printf("alloc5: %d\n", p5);
  // uint32 *p6 = pmm_alloc_block();
  // printf("alloc6: %d\n", p6);

  // pmm_free_block(p1);
  // pmm_free_blocks(p4, 2);
  // pmm_free_block(p3);
  // pmm_free_block(p5);
  // pmm_free_block(p6);

  // // intentionally causing a page fault
  // uint32 *ptr = 0x70000005;
  // printf("virt prev: %x\n", vmm_virtual_to_physical(ptr));
  // *ptr = 0xCAFEBABE;
  // printf("ptr: %x, value: %x\n", ptr, *ptr);
  // printf("virt after: %x\n", vmm_virtual_to_physical(ptr));

  // install_tss(5, 0x10, 0);
  // init_system_api();
  // asm volatile("mov $0, %%eax\n\t"
  //              "int $128" : : : "%eax");

  // uint32 allocated1 = malloc(128);
  // uint32 allocated2 = malloc(36);
  // uint32 allocated3 = malloc(48);
  // free(allocated2);
  // free(allocated1);
  // allocated1 = malloc(24);
  // allocated2 = malloc(300);
  // free(allocated3);
  // free(allocated1);
  // free(allocated2);
  // allocated1 = malloc(5000);
  // free(allocated1);
  // heap_print_blocks();
  // run_filesystem_menu();
  while(1);
  return 0;
}

void return_to_main()
{
  printf("returned!\n");
  while (1)
    ;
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
