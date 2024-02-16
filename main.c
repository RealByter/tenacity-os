#include "multiboot.h"
#include "frame_buffer.h"
#include "serial_port.h"
#include "gdt.h"
#include "keyboard.h"
#include "user_interface.h"
#include "isr.h"
#include "ext2.h"
#include "lapic.h"
#include "ioapic.h"
#include "keyboard.h"
#include "semaphore.h"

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
  printf("print <file_path> - print the file\n");
  printf("rm <path> - deletes a file or a folder\n");
  printf("cp <source_file_path> <destination_file_path> - copies the file\n");
  printf("cd <folder_path> - change directory\n");
  printf("ls - print current directory\n");
  printf("help - print this menu\n");
}

char *remove_quotes(char *str)
{
  char quotes = '\0';
  if (str[0] == '\'')
  {
    str++;
    quotes = '\'';
  }
  else if(str[0] == '"')
  {
    str++;
    quotes = '"';
  }

  uint32 i = 0;
  while (str[i])
  {
    if (str[i] == quotes)
    {
      str[i] = 0;
    }
    i++;
  }

  return str;
}

char *get_next_part(char *str)
{
  return str + strlen(str) + 1;
}

void process_command(char *command)
{
  strsplit(command, ' ');
  char *arg1 = get_next_part(command);

  if (strcmp(command, "ls") && strcmp(command, "help") && !strlen(arg1))
  {
    printf("First argument cannot be empty\n");
    return;
  }

  if (!strcmp(command, "touch"))
  {
    char *file_name = strrchr(arg1, '/');
    arg1 = remove_quotes(arg1);
    sint32 error_code = 0;
    if (file_name == NULL) // meaning the path was only the file name so the actual part of the name is arg1
    {
      error_code = create_file("", arg1); // "" indicates the active dir
    }
    else
    {
      // to discard the '/'
      file_name[0] = 0;
      file_name++;
      file_name = remove_quotes(file_name);
      if (!strlen(arg1)) // meaning it was originally '/file_name' - from the root
      {
        error_code = create_file("/", file_name);
      }
      else
      {
        error_code = create_file(arg1, file_name);
      }
    }

    if (error_code == DIRECTORY_NOT_CREATED)
    {
      printf("Path to file doesn't exist\n");
    }
    else if(error_code == INVALID_NAME)
    {
      printf("File name cannot contain /, ', or \"\n");
    }
    else if(error_code == ALREADY_EXISTS)
    {
      printf("A file or folder with this name already exists in the specified directory\n");
    }
  }
  else if (!strcmp(command, "mkdir"))
  {
    char *folder_name = strrchr(arg1, '/');
    arg1 = remove_quotes(arg1);
    sint32 error_code = 0;
    if (folder_name == NULL) // meaning the path was only the folder name so the actual part of the name is arg1
    {
      error_code = create_directory("", arg1); // "" indicates the active dir
    }
    else
    {
      // to discard the '/'
      folder_name[0] = 0;
      folder_name++;
      folder_name = remove_quotes(folder_name);
      if (!strlen(arg1)) // meaning it was originally '/file_name' - relative to the root
      {
        error_code = create_directory("/", folder_name);
      }
      else
      {
        error_code = create_directory(arg1, folder_name);
      }
    }

    if (error_code == DIRECTORY_NOT_CREATED)
    {
      printf("Path to folder doesn't exist\n");
    }
    else if(error_code == INVALID_NAME)
    {
      printf("Folder name cannot contain /, ', or \"\n");
    }
    else if(error_code == ALREADY_EXISTS)
    {
      printf("A file or folder with this name already exists in the specified directory\n");
    }
  }
  else if (!strcmp(command, "write"))
  {
    char *arg2 = get_next_part(arg1);
    if (!strlen(arg2))
    {
      printf("Second argument cannot be empty\n");
      return;
    }

    sint32 error_code = write_to_file(remove_quotes(arg1), remove_quotes(arg2), strlen(arg2));
    if (error_code == INCORRECT_TYPE)
    {
      printf("You can't write to a folder\n");
    }
    else if (error_code == INODE_NOT_FOUND)
    {
      printf("File doesn't exist\n");
    }
  }
  else if (!strcmp(command, "print"))
  {
    sint32 data = get_file_content(remove_quotes(arg1));

    if (data == INCORRECT_TYPE)
    {
      printf("You can't print a folder\n");
    }
    else if(data == INODE_NOT_FOUND)
    {
      printf("File doesn't exist\n");
    }
    else if(data == ORIGINAL_DESTROYED)
    {
      printf("The original file was deleted\n");
    }
    else if(data == NULL)
    {
      printf("This file doesn't have any data\n");
    }
    else
    {
      printf("%s\n", data);
      free(data);
    }
  }
  else if (!strcmp(command, "rm"))
  {
    char *inode_name = strrchr(arg1, '/');
    arg1 = remove_quotes(arg1);
    sint32 error_code = 0;
    if (inode_name == NULL) // meaning the path was only the folder name so the actual part of the name is arg1
    {
      error_code = delete_from_folder("", arg1); // "" indicates the active dir
    }
    else
    {
      // to discard the '/'
      inode_name[0] = 0;
      inode_name++;
      inode_name = remove_quotes(inode_name);
      if (!strlen(arg1)) // meaning it was originally '/file_name' - relative to the root
      {
        error_code = delete_from_folder("/", inode_name);
      }
      else
      {
        error_code = delete_from_folder(arg1, inode_name);
      }
    }

    if (error_code == DIRECTORY_NOT_CREATED)
    {
      printf("Path to file or folder doesn't exist\n");
    }
  }
  else if (!strcmp(command, "cp"))
  {
    char *arg2 = get_next_part(arg1);
    if (!strlen(arg2))
    {
      printf("Second argument cannot be empty\n");
      return;
    }

    sint32 error_code = 0;
    char* destination_inode_name = strrchr(arg2, '/');
    arg1 = remove_quotes(arg1);
    arg2 = remove_quotes(arg2);
    if(destination_inode_name == NULL) // meaning the path was only the new file name so the actual part of the name is arg2
    {
      error_code = copy_file(arg1, "", arg2); // "" indicates the active dir
    }
    else
    {
      // to discard the '/'
      destination_inode_name[0] = 0;
      destination_inode_name++;
      destination_inode_name = remove_quotes(destination_inode_name);
      if (!strlen(arg2)) // meaning it was originally '/file_name' - relative to the root
      {
        printf("here2");
        error_code = copy_file(arg1, "/", destination_inode_name);
      }
      else
      {
        printf("here");
        error_code = copy_file(arg1, arg2, destination_inode_name);
      }
    }

    if (error_code == INCORRECT_TYPE)
    {
      printf("You can't copy a folder\n");
    }
    else if (error_code == INODE_NOT_FOUND)
    {
      printf("File doesn't exist\n");
    }
    else if(error_code == INVALID_NAME)
    {
      printf("Destination file name cannot contain /, ', or \"\n");
    }
    else if(error_code == ALREADY_EXISTS)
    {
      printf("A file or folder with this name already exists in the specified directory\n");
    }
  }
  else if (!strcmp(command, "cd"))
  {
    sint32 error_code = change_directory(remove_quotes(arg1));
    if(error_code == INCORRECT_TYPE)
    {
      printf("You can't change directory to a file\n");
    }
  }
  else if (!strcmp(command, "ls"))
  {
    print_current_directory();
  }
  else if (!strcmp(command, "help"))
  {
    print_menu();
  }
  else
  {
    printf("Invalid command, please try again\n");
  }
}

extern uint8 ap_trampoline_start;
extern uint8 ap_trampoline_end;
semaphore *print_semaphore = NULL;
uint32 aprunning = 0;

void main3()
{
  int i = 0;
  while (i < 20)
  {
    fb_write("starting to wait", 16);
    semaphore_wait(print_semaphore, current_tasks_TCB[get_core_id()]);
    printf("main3 %d-", i);
    semaphore_signal(print_semaphore);
    i++;
  }
}

void main2()
{
  int i = 0;
  semaphore_wait(print_semaphore, current_tasks_TCB[BSP_ID]);
  while (i < 100)
  {
    // if(i == 10)
    // {
    //   create_kernel_task(HIGH_PRIORITY, main3, 0);
    // }
    // if(i == 11)
    // {
    //   semaphore_wait(print_semaphore, current_tasks_TCB[get_core_id()]);
    //   printf("waiting losers");
    //   wait_ticks(1);
    //   printf("you're free to go");
    //   semaphore_signal(print_semaphore);
    // }
    printf("main2 %d-", i);

    i++;
  }
  semaphore_signal(print_semaphore);
}

void main1()
{
  int i = 0;
  semaphore_wait(print_semaphore, current_tasks_TCB[BSP_ID]);
  while (i < 100)
  {
    // if(i == 10)
    // {
    //   create_kernel_task(LOW_PRIORITY, main2, 0);
    // }

    printf("main1 %d-", i);
    i++;
  }
  semaphore_signal(print_semaphore);
}

void main4()
{
  int i = 0;
  while (i < 20)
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

int main(multiboot_info_t *mbd, uint32 magic)
{
  init_gdt();
  clear_screen();
  isr_install();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  init();
  ata_init();
  memcpy((void *)0x8000, (void *)&ap_trampoline_start, 4096);
  init_lapic();
  init_ioapic();
  init_keyboard();

  ext2_firstInit();
  // ext2_init();
  asm volatile("sti");

  // char* str = "../folder1/folder2/file";
  // char* file = strrchr(str, '/');
  // file[0] = 0;
  // file++;
  // printf("%s\n", str);
  // printf("%s\n", file);

  char input[BUFFER_LEN];
  while (1)
  {
    printf("Enter your command: ");
    memset(input, 0, BUFFER_LEN);
    scanf("%s", input);
    process_command(input);
  }

  // ext2_firstInit();
  ext2_init();
  asm volatile("sti");
  char str[BUFFER_LEN];
  sint32 number = 0;
  char c = ' ';
  scanf("%s", str);
  scanf("%c", &c);
  scanf("%d", &number);
  printf("%s, %c, %d", str, c, number);
  // register_interrupt_handler(IRQ1, check);
      // printf("one processor\n");
  while (!aprunning)
  print_semaphore = malloc(sizeof(semaphore));
  semaphore_init(print_semaphore, 1);
  // init_timer(50, actual_main);
  // uint32 checksum = 1234;
  printf("%d, %x, %x, %x", mbd, magic, (mbd->flags >> 6 & 0x1));

  int i;
  for (i = 0; i < mbd->mmap_length;
       i += sizeof(multiboot_memory_map_t))
  {
    multiboot_memory_map_t *mmmt =
        (multiboot_memory_map_t *)(mbd->mmap_addr + i);

    printf("Start Addr Low: %x | Start Addr High: %x | Length Low: %x | Length High: %x | Size: %x | Type: %d\n",
           mmmt->addr_low, mmmt->addr_high, mmmt->len_low, mmmt->len_high, mmmt->size, mmmt->type);

    if (mmmt->type == MULTIBOOT_MEMORY_AVAILABLE)
    {
      /*
       * Do something with this memory block!
       * BE WARNED that some of memory shown as availiable is actually
       * actively being used by the kernel! You'll need to take that
       * into account before writing to memory!
       */
    }
  }

  create_kernel_task(LOW_PRIORITY, main1, 0);
  create_kernel_task(LOW_PRIORITY, main2, 0);
  // create_kernel_task(HIGH_PRIORITY, main3, 0);
  // create_kernel_task(HIGH_PRIORITY, main4, 0);
  activate_timer();
  // initialize_cores();
  // semaphore_wait(print_semaphore, current_tasks_TCB[get_core_id()]);
  printf("passed");
  // semaphore_signal(print_semaphore);
  initialize_multitasking();
  while (1)
  {
    // printf("main");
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
  while (!aprunning)
  {
    // printf("waiting");
  }
  // while(!second_core_id);
  // printf("second core id: %d\n", second_core_id);
  // printf("first core id: %d\n", get_core_id());
  // printf("hello");
  while (1)
    ;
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