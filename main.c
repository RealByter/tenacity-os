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
#include "ipc.h"
#include "hhdm.h"

extern uint32 _KERNEL_START_;
extern uint32 _KERNEL_END_;
extern uint8 ap_trampoline_start;
extern uint8 ap_trampoline_end;
uint32 aprunning = 0;

uint32 streak_lock = 0;

void main4()
{
  while (1)
  {
    for (int i = 0; i < 10000; i++)
      ;

    acquire_spinlock(&streak_lock);
    for (int i = 0; i < 15; i++)
    {
      printf("main4:%d\n", get_core_id());
    }
    release_spinlock(&streak_lock);
  }
}

void main3()
{
  while (1)
  {
    for (int i = 0; i < 10000; i++)
      ;

    acquire_spinlock(&streak_lock);
    for (int i = 0; i < 15; i++)
    {
      printf("main3:%d\n", get_core_id());
    }
    release_spinlock(&streak_lock);
  }
}

void main2()
{
  // char c = 'a';
  // while (1)
  // {
  //   for (int i = 0; i < 10000; i++)
  //     ;
  //   // asm volatile("cli");
  //   // printf_acquire_lock();
  //   acquire_spinlock(&streak_lock);
  //   for (c = 'a'; c <= 'z'; c++)
  //   {
  //     printf("main2:%d", get_core_id());
  //     // printf("%c", c);
  //   }
  //   release_spinlock(&streak_lock);
  //   // printf_release_lock();
  //   // asm volatile("sti");
  // }

  sint32 msgq_id = ipc_msgget("key");
  if (msgq_id < 0)
  {
    printf("no free msgqs for main2\n");
    return;
  }

  heap_acquire_lock();
  char *data = malloc(7);
  heap_release_lock();
  ipc_msgsnd(msgq_id, "Hello, ", 8, 2);
  ipc_msgrcv(msgq_id, data, 7, 1);
  acquire_spinlock(&streak_lock);
  printf("%s", data);
  release_spinlock(&streak_lock);
  ipc_msgdel(msgq_id);
  // while(1);
}

void main1()
{
  // uint8 n = 0;
  // while (1)
  // {
  //   for (int i = 0; i < 10000; i++)
  //     ;
  //   // asm volatile("cli");
  //   // printf_acquire_lock();
  //   acquire_spinlock(&streak_lock);
  //   for (n = 0; n <= 9; n++)
  //   {
  //     // printf("%d", n);
  //     printf("main1:%d", get_core_id());
  //   }
  //   release_spinlock(&streak_lock);
  //   // printf_release_lock();
  //   // asm volatile("sti");
  // }

  sint32 msgq_id = ipc_msgget("key");
  if (msgq_id < 0)
  {
    printf("no free msgqs for main1\n");
    return;
  }

  heap_acquire_lock();
  char *data = malloc(8);
  heap_release_lock();
  ipc_msgsnd(msgq_id, "World!", 7, 1);
  ipc_msgrcv(msgq_id, data, 8, 2);
  acquire_spinlock(&streak_lock);
  printf("%s");
  release_spinlock(&streak_lock);
  ipc_msgdel(msgq_id);
  // while(1);
}

void welcome_screen()
{
  printf("\n\n\n\n");
  printf("      _____                                                         _____ \n");
  printf("     ( ___ )-------------------------------------------------------( ___ )\n");
  printf("      |   |                                                         |   | \n");
  printf("      |   |    ______                      _ __        ____  _____  |   | \n");
  printf("      |   |   /_  __/__  ____  ____ ______(_) /___  __/ __ \\/ ___/  |   | \n");
  printf("      |   |    / / / _ \\/ __ \\/ __ `/ ___/ / __/ / / / / / /\\__ \\   |   | \n");
  printf("      |   |   / / /  __/ / / / /_/ / /__/ / /_/ /_/ / /_/ /___/ /   |   | \n");
  printf("      |   |  /_/  \\___/_/ /_/\\__,_/\\___/_/\\__/\\__, /\\____//____/    |   | \n");
  printf("      |   |                                  /____/                 |   | \n");
  printf("      |___|                                                         |___| \n");
  printf("     (_____)-------------------------------------------------------(_____)\n");
  printf("\n\n                          Press any key to continue");

  while (is_buffer_empty())
    ;
  pop_key();
  clear_screen();
}

void print_current()
{
  while(1)
  {
    for(int i = 0; i < 10000; i++);
    printf_acquire_lock();
    printf("[cid:%d;pid:%d]", get_core_id(), current_threads[get_core_id()]->pid);
    printf_release_lock();
  }
}

uint32 *global_variable = 0;

int main(multiboot_info_t *mbd, uint32 magic)
{
  init_gdt();
  clear_screen();
  isr_install();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  ata_init();
  memcpy((void *)0x8000, (void *)&ap_trampoline_start, 4096);
  // activate_timer();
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
  lapic_get_base_address();
  lapic_disable_pic();
  activate_lapic();
  uint32 num_of_cores = init_ioapic();
  init_vmm(num_of_cores);
  ioapic_map_to_virtual(vmm_get_current_directory());
  lapic_map_to_virtual(vmm_get_current_directory());
  fb_map_to_virtual(vmm_get_current_directory());
  init_keyboard(0);
  lapic_setup_ipi(num_of_cores);
  welcome_screen();

  init_system_api();
  lapic_activate_timer();
  lapic_initialize_cores(num_of_cores);
  install_tss();

  // uint8 proc[13000];
  // ide_read(0xA00000, 13000, proc);
  ext2_init();
  // sint32 fd = vfs_open_file("proc", "w");
  // vfs_write_file(fd, proc, 13000);
  // vfs_close_file(fd);

  // create_task(print_current, 0, 0);
  // create_task(print_current, 0, 0);
  // create_task(print_current, 0, 0);

  // uint32 main4_id = create_task(main4, 10, 0);
  // uint32 main3_id = create_task(main3, 10, 0);
  // printf("pid: %d\n", main3_id);
  // uint32 main2_id = create_task(main2, 10, 0);
  // uint32 cleanup_id = create_task(cleanup_terminated_threads, 100, 0);
  // uint32 main1_id = create_task(main1, 10, 0);
  run_filesystem_menu();
  // uint32 process_id = create_process("echo_chamber");
  // uint32 process_id = 0;
  // printf("1id: %d, 2id: %d, cleaupid: %d, pid: %d\n", main1_id, main2_id, cleanup_id, main4_id);
  initialize_multithreading();

  // while (!aprunning)
  // {
  //   //   for(uint32 i = 0; i < 10000; i++);
  //   // printf("main0:%d", get_core_id());
  // }
  // printf("global: %x\n", *global_variable);
  while (1)
  {
    // printf("main0:%d", get_core_id());
    // printf("main0\n");
  }

  return 0;
}

extern void ap_startup();

void ap_startup()
{
  init_gdt();
  set_idt();
  init_vmm_for_ap();
  activate_lapic();

  hhdm_acquire_lock();
  uint32 esp = hhdm_alloc_page();
  hhdm_release_lock();
  esp += 4096;
  asm volatile("mov %0, %%esp" : : "r"(esp) : "%esp");

  // printf("esp%d: %x;%x\n", get_core_id(), esp, &core_id);
  // if (core_id == 1)
  // {
  //   init_keyboard(1);
  // }
  install_tss();
  initialize_multithreading();
  lapic_activate_timer();
  lapic_set_ap_as_awaken();

  aprunning++;
  // terminate_process();
  while (1)
  {
    // printf("ap%d", get_core_id());
  }
}
