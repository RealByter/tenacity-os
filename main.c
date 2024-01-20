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
  int i = 0;
  while(i < 20)
  {
    printf("main1 %d-", i);
    i++;
    // yield();
  }
}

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
  init((void*)0x001012000, (void*)0x001020000);
  ata_init();
  // init_timer(50, actual_main);
  initialize_multitasking();
  uint32 checksum = 1234;
  create_kernel_task(main1, 0);
  create_kernel_task(main2, 2, checksum, checksum + 1234);
  init_timer(50);
  int i = 0;
  while(i < 20)
  {
    printf("main0 %d-", i);
    i++;
    // yield();
  }
  // ext2_firstInit();
  // ext2_init();

  // Create directories
  //uint32 folder1 = create_directory("/", "folder1");
  //uint32 folder4 = create_directory("/", "folder4");
  //uint32 folder5 = create_directory("/", "folder5");
  //uint32 folder6 = create_directory("/", "folder6");
  //uint32 folder2 = create_directory("/folder1", "folder2");
  //uint32 folder3 = create_directory("/folder1/folder2", "folder3");

  // Print created directories
  //printf("Created directories:\n");
  //printf("Folder1: %d\n", folder1);
  //printf("Folder2: %d\n", folder2);
  //printf("Folder3: %d\n", folder3);

  // Get inode number by path
  // const char* path = "/folder1/folder2/folder3";
  // uint32 target_inode_number = get_inode_number_by_path(path);

  // // Print the result
  // if (target_inode_number == INODE_NOT_FOUND) {
  //   printf("Path not found: %s\n", path);
  // } else if (target_inode_number == NOT_FULL_PATH) {
  //   printf("Invalid path: %s\n", path);
  // } else {
  //   printf("Inode number for %s: %d\n", path, target_inode_number);
  // }

  for(;;)
  {
    asm("hlt");
  }
  //asm volatile ("int $33");

  return 0;
}