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

volatile uint32 aprunning = 0;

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
  printf("tramp: %d", &ap_trampoline_start);
  // big issue
  // uint32* str1 = malloc(10 * sizeof(uint32));
  // for(int i = 0; i < 10; i++)
  // {
  //   str1[i] = i;
  //   printf("%d\n", str1[i]);
  // }
  // printf("----\n");
  // uint32* str2 = malloc(10 * sizeof(uint32));
  // printf("str1: %d, str2: %d\n", str1, str2);
  // memcpy(str2, str1, 10 * sizeof(uint32));
  // for(int i = 0; i < 10; i++)
  // {
  //   printf("%d\n", str2[i]);
  // }
  memcpy((void *)0x10000, (void *)&ap_trampoline_start, 4096);
  // for(int i = 0; i < 32; i++)
  // {
  //   printf("%d,", ((uint32*)ap_trampoline_start)[i]);
  // }
  init_lapic();

  // ext2_firstInit();
  ext2_init();

  while (!aprunning)
  {
  };
  while (1)
  {
    printf("here %d", aprunning);
  }
  // asm volatile ("int $33");

  return 0;
}

extern void ap_startup();
void ap_startup()
{
  aprunning++;
  // printf("here");
  while (1)
  {
    printf("here");
  }
}