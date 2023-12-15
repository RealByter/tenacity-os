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

char* remove_quotes(char* str)
{
  if(str[0] == '\'')
  {
    str++;
  }

  uint32 i = 0;
  while(str[i])
  {
    if(str[i] == '\'')
    {
      str[i] = 0;
    }
    i++;
  }

  return str;
}

char* get_next_part(char* str)
{
  char* next_part = str + strlen(str) + 1;
  next_part = remove_quotes(next_part);
  return next_part;
}

void process_command(char* command)
{
  strsplit(command, ' ');
  char* arg1 = get_next_part(command);

  if(!strlen(arg1))
  {
    printf("First argument cannot be empty\n");
    return;
  }

  if(!strcmp(command, "touch"))
  {
    // create file
  }
  else if(!strcmp(command, "mkdir"))
  {
    // create folder
  } 
  else if(!strcmp(command, "write"))
  {
    char* arg2 = get_next_part(arg1);
    if(!strlen(arg2))
    {
      printf("Second argument cannot be empty\n");
      return;
    }

    // write to file
  }
  else if(!strcmp(command, "rm"))
  {
    // delete file/folder
  }
  else
  {
    printf("Invalid command, please try again\n");
  }
}

int main()
{
  init_gdt();
  init_idt();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  ata_init();
  init_timer(50);
  init((void*)0x001012000, (void*)0x001020000);
  clear_screen();

  // ext2_firstInit();
  ext2_init();

  // char input[BUFFER_LEN];
  // while(1)
  // {
  //   print_menu();
  //   scanf("%s", input);
  //   process_command(input);
  // }
  
  // Create directories
  // uint32 folder1 = create_directory("/", "folder1");
  // uint32 folder4 = create_directory("/", "folder4");
  // uint32 folder5 = create_directory("/", "folder5");
  // uint32 folder6 = create_directory("/", "folder6");
  // uint32 folder2 = create_directory("/folder1", "folder2");
  // uint32 folder3 = create_directory("/folder1/folder2", "folder3");



  // Print created directories
  // printf("Created directories:\n");
  // printf("Folder1: %d\n", folder1);
  // printf("Folder2: %d\n", folder2);
  // printf("Folder3: %d\n", folder3);
  printDirectories(0);
  delete_from_folder("/", "folder4");
  printDirectories(0);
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


  //asm volatile ("int $33");

  return 0;
}