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

/* The I/O ports */
#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT 0x3D5

/* The I/O port commands */
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND 15

#define FB_GREEN 2
#define FB_BLACK 0

#define BUFFER_LEN 64

extern uint8 ap_trampoline_start;
extern uint8 ap_trampoline_end;
semaphore *print_semaphore = NULL;
uint32 aprunning = 0;

void main3()
{
  int i = 0;
  while (i < 20)
  {
    fb_write("starting to wait", 16);
    semaphore_wait(print_semaphore, current_tasks_TCB[get_core_id()]);
    printf("main3 %d-", i);
    semaphore_signal(print_semaphore);
    i++;
  }
}

void main2()
{
  int i = 0;
  semaphore_wait(print_semaphore, current_tasks_TCB[BSP_ID]);
  while (i < 100)
  {
    // if(i == 10)
    // {
    //   create_kernel_task(HIGH_PRIORITY, main3, 0);
    // }
    // if(i == 11)
    // {
    //   semaphore_wait(print_semaphore, current_tasks_TCB[get_core_id()]);
    //   printf("waiting losers");
    //   wait_ticks(1);
    //   printf("you're free to go");
    //   semaphore_signal(print_semaphore);
    // }
    printf("main2 %d-", i);

    i++;
  }
  semaphore_signal(print_semaphore);
}

void main1()
{
  int i = 0;
  semaphore_wait(print_semaphore, current_tasks_TCB[BSP_ID]);
  while (i < 100)
  {
    // if(i == 10)
    // {
    //   create_kernel_task(LOW_PRIORITY, main2, 0);
    // }

    printf("main1 %d-", i);
    i++;
  }
  semaphore_signal(print_semaphore);
}

void main4()
{
  int i = 0;
  while (i < 20)
  {
    printf("main4 %d-", i);
    i++;
  }
}

// void ipi_check()
// {
//   printf("Received the ipi in %d!\n", get_core_id());
// }

void check()
{
  uint32 scan_code = inb(0x60);
  // printf("%x ", scan_code, scan_code);
  // printf("");
}

void actual_main()
{
}

int main(multiboot_info_t *mbd, uint32 magic)
{
  init_gdt();
  clear_screen();
  isr_install();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  init();
  ata_init();
  memcpy((void *)0x8000, (void *)&ap_trampoline_start, 4096);
  init_lapic();
  print_semaphore = malloc(sizeof(semaphore));
  semaphore_init(print_semaphore, 1);
  // init_timer(50, actual_main);
  // uint32 checksum = 1234;
  printf("%d, %x, %x, %x", mbd, magic, (mbd->flags >> 6 & 0x1));

  int i;
  for (i = 0; i < mbd->mmap_length;
       i += sizeof(multiboot_memory_map_t))
  {
    multiboot_memory_map_t *mmmt =
        (multiboot_memory_map_t *)(mbd->mmap_addr + i);

    printf("Start Addr Low: %x | Start Addr High: %x | Length Low: %x | Length High: %x | Size: %x | Type: %d\n",
           mmmt->addr_low, mmmt->addr_high, mmmt->len_low, mmmt->len_high, mmmt->size, mmmt->type);

    if (mmmt->type == MULTIBOOT_MEMORY_AVAILABLE)
    {
      /*
       * Do something with this memory block!
       * BE WARNED that some of memory shown as availiable is actually
       * actively being used by the kernel! You'll need to take that
       * into account before writing to memory!
       */
    }
  }

  create_kernel_task(LOW_PRIORITY, main1, 0);
  create_kernel_task(LOW_PRIORITY, main2, 0);
  // create_kernel_task(HIGH_PRIORITY, main3, 0);
  // create_kernel_task(HIGH_PRIORITY, main4, 0);
  activate_timer();
  // initialize_cores();
  // semaphore_wait(print_semaphore, current_tasks_TCB[get_core_id()]);
  printf("passed");
  // semaphore_signal(print_semaphore);
  initialize_multitasking();
  while (1)
  {
    // printf("main");
  }
  // init_timer(50);
  // int i = 0;
  // while(i < 20)
  // {
  // printf("main0 %d-", i);
  // i++;
  // yield();
  // }
  // ext2_firstInit();
  // ext2_init();

  // printf("one processor\n");
  // while (!aprunning)
  // {
  // };
  // printf("two processors\n");
  while (!aprunning)
  {
    // printf("waiting");
  }
  // while(!second_core_id);
  // printf("second core id: %d\n", second_core_id);
  // printf("first core id: %d\n", get_core_id());
  // printf("hello");
  while (1)
    ;
  // asm volatile ("int $33");

  return 0;
}

extern void ap_startup();

void ap_startup()
{
  set_idt();
  activate_lapic();
  printf("woke up");
  initialize_multitasking();
  printf("woke up1");
  asm volatile("sti");
  aprunning++;
  while (1)
  {
  }
}