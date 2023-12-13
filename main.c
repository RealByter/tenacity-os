#include "frame_buffer.h"
#include "serial_port.h"
#include "gdt.h"
#include "idt.h"
#include "keyboard.h"
#include "user_interface.h"
#include "isr.h"
#include "timer.h"
#include "ext2.h"

/* The I/O ports */
#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT 0x3D5

/* The I/O port commands */
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND 15

#define FB_GREEN 2
#define FB_BLACK 0

#define BUFFER_LEN 64

int main()
{
  init_gdt();
  init_idt();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  ata_init();
  init_timer(50);
  init((void*)0x001012000, (void*)0x001020000);
  clear_screen();

  serial_write(SERIAL_COM1_BASE, "hello", 5);
  serial_write(SERIAL_COM1_BASE, "world", 5);
  // ext2_firstInit();
  ext2_init();

  //asm volatile ("int $33");

  return 0;
}