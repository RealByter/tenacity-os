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

#define BUFFER_LEN 128

void print_menu()
{
  printf("Welcome to our file system!\n");
  printf("Here are your possible commands:\n");
  printf("touch <file_path> - creates a file\n");
  printf("mkdir <folder_path> - creates a folder\n");
  printf("write <file_path> <data> - writes to a file\n");
  printf("rm <path> - deletes a file or a folder\n");
  printf("Enter your command: ");
}

void process_command(char* command)
{
  strsplit(command, ' ');
  char* arg1 = command + strlen(command) + 1;
  if(arg1[0] == '\'')
  {
    arg1++;
    uint32 i = 0;
    while(arg1[i])
    {
      if(arg1[i] == '\'')
      {
        arg1[i] = 0;
        if(i == 0)
        {
          // invalid name
        }
      }
      i++;
    }
  }

  if(!strcmp(command, "touch"))
  {
    printf("touched");
    printf(arg1);
    if(!strlen(arg1))
    {
      printf(" no args");
    }
  }
  else
  {
    printf("is not a child predetor");
  }
}

int main()
{
  init_gdt();
  init_idt();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  ata_init();
  init_timer(50);
  init((void*)0x001012000, (void*)0x001016000);
  clear_screen();

  // ext2_firstInit();
  ext2_init();
  print_menu();
  char input[BUFFER_LEN];
  scanf("%s", input);
  process_command(input);

  //asm volatile ("int $33");

  return 0;
}