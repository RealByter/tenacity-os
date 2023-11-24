#include "frame_buffer.h"
#include "serial_port.h"
#include "gdt.h"
#include "idt.h"
#include "keyboard.h"
#include "user_interface.h"
#include "isr.h"
#include "ide.h"
#include "heap.h"
#include "timer.h"

/* The I/O ports */
#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT 0x3D5

/* The I/O port commands */
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND 15

#define FB_GREEN 2
#define FB_BLACK 0

#define BUFFER_LEN 64

void print_last() 
{
  fb_write("last", 4);
}

int main()
{

  init_gdt();
  init_idt();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  ata_init();
  //init_timer(50);
  init((void*)0x00101000, (void*)0x00102000);
  clear_screen();
  // int number = 1;
  // char str[BUFFER_LEN]= {0};
  // char letter;
  // scanf("%c",&letter);
  // scanf("%d",&number);
  // scanf("%s",str);
  // printf("hello %c %d %s\n", letter, number, str);
  //init_timer(50);
  //asm volatile ("int $33");
  //ide_write_sectors(0, 1, 10, (&string));
  // ide_write_sectors(0, 1, 0, (&string));
  // ide_read_sectors(1, 1, 0, (uint32)read);

  char string[1033]; // todo later: find a way to increase our heap size to more than 1000 bytes
  ide_read(0, 1032, string);
  printf(string);
  for(int i = 0; i < 1032; i++)
  {
    string[i] = 'e';
  }
  ide_write(0, 1032, string);

  // ide_read(0, 1032, string);
  // string[1032] = 0;
  // printf(string);

  // char string[513];
  // ide_read_sectors(0, 1, 2, (uint32)string);
  // string[512] = 0;
  // printf(string);
  // fb_write(string, 5);
  
  
  // uint8 data = 'a';
  // uint8 reg = 0x00;
  // uint8 channel = 0x00;

  // ide_write_register(channel, reg, data);
  // uint8 res = ide_read_register(channel, reg);

  return 0;
}