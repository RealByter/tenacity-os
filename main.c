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

extern uint32 ap_trampoline_start;
extern uint32 ap_trampoline_end;

void main1()
{
  int i = 10;
  while (1)
  {
    printf("main %d", i);
    i++;
    // yield();
  }
}

void main2()
{
  int i = 20;
  while (1)
  {
    printf("main %d", i);
    i++;
    // yield();
  }
}

volatile uint32 aprunning = 0;

int main()
{
  init_gdt();
  // init_idt();
  clear_screen();
  isr_install();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  init();
  ata_init();
  clear_screen();
  memcpy((void *)0x8000, (void *)ap_trampoline_start, 4096);
  init_lapic();

  // ext2_firstInit();
  ext2_init();

  while (1)
  {
    // printf("here %d", aprunning);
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