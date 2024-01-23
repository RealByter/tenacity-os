#include "frame_buffer.h"
#include "serial_port.h"
#include "gdt.h"
#include "keyboard.h"
#include "user_interface.h"
#include "isr.h"
#include "timer.h"
#include "ext2.h"
#include "scheduler.h"
#include "lapic.h"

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
void main2(uint32 num, uint32 num1)
{
  // uint32 checksum = *((uint32*)parameter);
  printf("Checksum: %d", num);
  printf("Second checksum: %d", num1);
  int i = 0;
  while(i < 20)
  {
    printf("main2 %d-", i);
    i++;
  }
}

void main1(uint32 num, uint32 num1)
{
  int i = 0;
  while(i < 20)
  {
    printf("main1 %d-", i);
    i++;
  }
}

uint32 get_core_id()
{
  uint32 core_id;

  asm volatile (
    "mov $1, %%eax\n"
    "cpuid\n"
    "shr $24, %%ebx\n"
    "mov %%ebx, %0\n"
    : "=r"(core_id)
    :
    : "%eax", "%ebx"
  );

  return core_id;
}

int main()
{
  init_gdt();
  // init_idt();
  clear_screen();
  isr_install();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  clear_screen();
  init();
  ata_init();
  memcpy((void *)0x8000, (void *)&ap_trampoline_start, 4096);
  init_lapic();

  // init_timer(50, actual_main);
  // initialize_multitasking();
  // uint32 checksum = 1234;
  // create_kernel_task(main1, 0);
  // create_kernel_task(main2, 2, checksum, checksum + 1234);
  // init_timer(50);
  // int i = 0;
  // while(i < 20)
  // {
    // printf("main0 %d-", i);
    // i++;
    // yield();
  // }
  // ext2_firstInit();
  ext2_init();

  // printf("one processor\n");
  // while (!aprunning)
  // {
  // };
  // printf("two processors\n");
  while(!aprunning);
  // while(!second_core_id);
  // printf("second core id: %d\n", second_core_id);
  printf("first core id: %d\n", get_core_id());
  printf("hello");
  while(1);
  // asm volatile ("int $33");

  return 0;
}

extern void ap_startup();
void ap_startup()
{
  aprunning++;
  set_idt();
  printf("check");
  // printf("core id: %d\n", get_core_id());
  printf("second core id: %d\n", get_core_id());
  while (1)
  {
  }
}