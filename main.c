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
#include "scheduler.h"
#include "spinlock.h"

extern uint32 _KERNEL_START_;
extern uint32 _KERNEL_END_;
extern uint8 ap_trampoline_start;
extern uint8 ap_trampoline_end;
uint32 aprunning = 0;

uint32 streak_lock = 0;

void main2()
{
  char c = 'a';
  printf("c: %x,", &c);
  while (1)
  {
    for (int i = 0; i < 10000; i++)
      ;
    acquire_spinlock(&streak_lock);
    for(c = 'a'; c <= 'z'; c++)
    {
      printf("%c", c);
    }
    release_spinlock(&streak_lock);
  }
}

void main1()
{
  uint8 n = 0;
  printf("n: %x,", &n);
  while (1)
  {
    for (int i = 0; i < 10000; i++)
      ;
    acquire_spinlock(&streak_lock);
    for(n = 0; n <= 9; n++)
    {
      printf("%d", n);
    }
    release_spinlock(&streak_lock);
  }
}

int main(multiboot_info_t *mbd, uint32 magic)
{
  init_gdt();
  clear_screen();
  isr_install();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  ata_init();
  // memcpy((void *)0x8000, (void *)&ap_trampoline_start, 4096);
  init_lapic();
  // initialize_cores();
  // activate_timer();
  // initialize_multitasking();
  init_ioapic();
  init_pmm(0xFFFFFFFF, &_KERNEL_END_);
  asm volatile("sti");

  for (uint8 i = sizeof(multiboot_memory_map_t); i < mbd->mmap_length - sizeof(multiboot_memory_map_t); i += sizeof(multiboot_memory_map_t))
  {
    multiboot_memory_map_t *mmmt = (multiboot_memory_map_t *)(mbd->mmap_addr + i);
    // printf("Addr Low: %x, Addr High: %x, Length Low: %x, Length High: %x, Type: %d\n", mmmt->addr_low, mmmt->addr_high, mmmt->len_low, mmmt->len_high, mmmt->type);
    if (mmmt->type == MULTIBOOT_MEMORY_AVAILABLE)
    {
      pmm_init_region(mmmt->addr_low, mmmt->len_low);
    }
  }

  pmm_deinit_region(&_KERNEL_START_, ((uint32)&_KERNEL_END_) - ((uint32)&_KERNEL_START_));
  init_vmm();
  ioapic_map_to_virtual(vmm_get_current_directory());
  lapic_map_to_virtual(vmm_get_current_directory());
  fb_map_to_virtual(vmm_get_current_directory());
  init_keyboard();

  // uint8 proc[11000];
  // ide_read(0, 11000, proc);
  ext2_init();
  // sint32 fd = vfs_open_file("proc", "w");
  // vfs_write_file(fd, proc, 11000);
  // vfs_close_file(fd);

  // // intentionally causing a page fault
  // uint32 *ptr = 0x70000005;
  // printf("virt prev: %x\n", vmm_virtual_to_physical(ptr));
  // *ptr = 0xCAFEBABE;
  // printf("ptr: %x, value: %x\n", ptr, *ptr);
  // printf("virt after: %x\n", vmm_virtual_to_physical(ptr));
  // vmm_switch_page_directory(vmm_get_current_directory());
  // vmm_switch_page_directory(vmm_get_current_directory());
  install_tss(5, 0x10, 0);
  init_system_api();
  // asm volatile("mov $0, %%eax\n\t"
  //              "int $128" : : : "%eax");
  
  initialize_multiprocessing();
  sint32 ret = create_process("proc");
  // create_kernel_process(main1, 1, 0);
  // create_kernel_process(main2, 1, 0);
  printf("ret: %x\n", ret);
  // execute_process();

  activate_timer();
  while(1)
  {
    for(uint32 i = 0; i < 10000; i++);
    printf("main0");
  }

  // // create_kernel_process(kernel_process);
  // // execute_process();
  
  run_filesystem_menu();

  // sint32 ret = create_process("proc");
  // printf("%x\n", ret);
  // execute_process();
  // vmm_switch_page_directory(vmm_get_current_directory());


  // initialize_multiprocessing();
  // activate_timer();
  // // execute_process();
  // while (1)
  // {
  //   // printf("main0");
  // }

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
  while (1)
    ;
  return 0;
}

void return_to_main()
{
  printf("Returned!\n");
  run_filesystem_menu();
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
