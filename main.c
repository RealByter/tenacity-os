#include "frame_buffer.h"
#include "serial_port.h"
#include "gdt.h"
#include "keyboard.h"
#include "user_interface.h"
#include "isr.h"
#include "ext2.h"
#include "scheduler.h"
#include "lapic.h"
#include "ioapic.h"
#include "keyboard.h"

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
uint32 second_core_id = 0;

uint32 aprunning = 0;
void main3()
{
  int i = 0;
  while(i < 20)
  {
    printf("main3 %d-", i);
    i++;
  }
}

void main2()
{
  int i = 0;
  while(i < 20)
  {
    if(i == 10)
    {
      create_kernel_task(HIGH_PRIORITY, main3, 0);
    }
    printf("main2 %d-", i);
    i++;
  }
}

void main1()
{
  int i = 0;
  while(i < 20)
  {
    if(i == 10)
    {
      create_kernel_task(HIGH_PRIORITY, main2, 0);
    }
    printf("main1 %d-", i);
    i++;
  }
}

void main4()
{
  int i = 0;
  while(i < 20)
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

int main()
{
  init_gdt();
  clear_screen();
  isr_install();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  init();
  ata_init();
  memcpy((void *)0x8000, (void *)&ap_trampoline_start, 4096);
  init_lapic();
  // init_timer(50, actual_main);
  // uint32 checksum = 1234;
  create_kernel_task(LOW_PRIORITY, main1, 0);
  // create_kernel_task(LOW_PRIORITY, main2, 0);
  // create_kernel_task(HIGH_PRIORITY, main3, 0);
  // create_kernel_task(HIGH_PRIORITY, main4, 0);
  activate_timer();
  // initialize_cores();
  printf("passed");
  initialize_multitasking();
  while(1)
  {
    printf("main");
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
  while(!aprunning)
  {
    // printf("waiting");
  }
  // while(!second_core_id);
  // printf("second core id: %d\n", second_core_id);
  // printf("first core id: %d\n", get_core_id());
  // printf("hello");
  while(1);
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