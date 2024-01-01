#include "frame_buffer.h"
#include "serial_port.h"
#include "gdt.h"
#include "keyboard.h"
#include "user_interface.h"
#include "isr.h"
#include "timer.h"
#include "ext2.h"
#include "scheduler.h"

/* The I/O ports */
#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT 0x3D5

/* The I/O port commands */
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND 15

#define FB_GREEN 2
#define FB_BLACK 0

#define BUFFER_LEN 64

void main1()
{
  int i = 10;
  while(1)
  {
    printf("main %d", i);
    i++;
    // yield();
  }
}

void main2()
{
  int i = 20;
  while(1)
  {
    printf("main %d", i);
    i++;
    // yield();
  }
}

int main()
{
  init_gdt();
  // init_idt();
  clear_screen();
  isr_install();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  init_heap();
  ata_init();
  // init_timer(50, actual_main);
  // initialize_multitasking();
  // create_kernel_task(main1);
  // create_kernel_task(main2);
  // init_timer(50);
  clear_screen();

  // ext2_firstInit();
  ext2_init();

  // uint32 eax, edx;
  // uint32 ecx = 0x1B;
  // asm volatile("rdmsr" : "=a" (eax), "=d" (edx) : "c" (ecx));

  // // uint32 lapic_base_address = (eax >> 12);
  // // uint32* lapic_id = lapic_base_address + 0x20;
  // // printf("%d", *lapic_id);

  // uint32 bsp_flag = (eax >> 8) & 0x01;
  // printf("%d", bsp_flag);

  // ext2_firstInit();
  // ext2_init();


  for(;;)
  {
    asm("hlt");
  }
  //asm volatile ("int $33");

  return 0;
}