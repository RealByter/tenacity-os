#define BUFFER_LEN 128
#include "filesystem_menu.h"
#include "ext2.h"
#include "vfs.h"
#include "types.h"
#include "string.h"
#include "scheduler.h"
#include "ipc.h"
#include "system_api.h"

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
  printf("load <file_path> <size> - load a program from the disk into the file system\n");
  printf("run <file_path> - run a program\n");
  printf("create <file_path> - create a process\n");
  printf("setmode <mode> - set the debug mode\n");
  printf("exit - stop interacting with the menu\n");
  printf("help - print this menu\n");
}

char *get_next_part(char *str)
{
  return str + strlen(str) + 1;
}

void process_command(char *command)
{
  if (command == NULL || strlen(command) == 0)
  {
    return;
  }
  uint8 non_empty = 0;
  for (uint32 i = 0; i < strlen(command); i++)
  {
    if (command[i] != ' ')
    {
      non_empty = 1;
      break;
    }
  }
  if (!non_empty)
  {
    return;
  }

  strsplit(command, ' ');
  char *arg1 = get_next_part(command);

  if (!strcmp(command, "touch"))
  {
    if (!strlen(arg1))
    {
      printf("First argument cannot be empty\n");
      return;
    }

    // sint32 fd = vfs_open_file(arg1, "r");
    sint32 fd = 0;
    asm volatile("mov $1, %%eax\n\t"
                 "push %0\n\t"
                 "push %1\n\t"
                 "int $128\n\t" : : "r"("w"), "r"(arg1) : "%eax");
    asm volatile("add $8, %%esp" : : : "%esp");
    asm volatile("mov %%eax, %0" : "=r"(fd) : : "%eax");

    switch (fd)
    {
    case FS_INVALID_PARAMETER:
      printf("Can't create a file with an empty name\n");
      return;
    case FS_NON_EXISTENT_PATH:
      printf("Device doesn't exist\n");
      return;
    case FS_RAN_OUT_OF_SPACE:
      printf("Can't open more files\n");
      return;
    case GENERAL_ERROR:
      printf("An unknown error ocurred\n");
      return;
    case INVALID_NAME:
      printf("File name cannot contain /, ', or \"\n");
      return;
    case ALREADY_EXISTS:
      printf("A file or folder with this name already exists in the specified directory\n");
      return;
    case PATH_DOESNT_EXIST:
      printf("Path to file doesn't exist\n");
      return;
    }
    // vfs_close_file(fd);
    asm volatile("mov $4, %%eax\n\t"
                 "push %0\n\t"
                 "int $128\n\t" : : "r"(fd) : "%eax");
    asm volatile("add $4, %%esp" : : : "%esp");
  }
  else if (!strcmp(command, "mkdir"))
  {
    if (!strlen(arg1))
    {
      printf("First argument cannot be empty\n");
      return;
    }

    // sint32 result = vfs_mkdir(arg1);
    sint32 result = 0;
    asm volatile("mov $6, %%eax\n\t"
                 "push %0\n\t"
                 "int $128\n\t" : : "r"(arg1) : "%eax");
    asm volatile("add $4, %%esp" : : : "%esp");
    asm volatile("mov %%eax, %0" : "=r"(result));

    switch (result)
    {
    case INVALID_NAME:
      printf("Folder name cannot contain /, ', or \"\n");
      return;
    case PATH_DOESNT_EXIST:
      printf("Path to file doesn't exist\n");
      return;
    case GENERAL_ERROR:
      printf("An unknown error ocurred\n");
      return;
    case ALREADY_EXISTS:
      printf("A file or folder with this name already exists in the specified directory\n");
      return;
    case FS_INVALID_PARAMETER:
      printf("Can't create a file with an empty name\n");
      return;
    case FS_NON_EXISTENT_PATH:
      printf("Device doesn't exist\n");
      return;
    }
  }
  else if (!strcmp(command, "write"))
  {
    if (!strlen(arg1))
    {
      printf("First argument cannot be empty\n");
      return;
    }

    char *arg2 = get_next_part(arg1);
    if (!strlen(arg2))
    {
      printf("Second argument cannot be empty\n");
      return;
    }
    arg2 = remove_quotes(arg2);

    // sint32 fd = vfs_open_file(arg1, "w");
    sint32 fd = 0;
    asm volatile("mov $1, %%eax\n\t"
                 "push %0\n\t"
                 "push %1\n\t"
                 "int $128\n\t" : : "r"("w"), "r"(arg1) : "%eax");
    asm volatile("add $8, %%esp" : : : "%esp");
    asm volatile("mov %%eax, %0" : "=r"(fd));
    switch (fd)
    {
    case FS_INVALID_PARAMETER:
      printf("Can't create a file with an empty name\n");
      return;
    case FS_NON_EXISTENT_PATH:
      printf("Device doesn't exist\n");
      return;
    case FS_RAN_OUT_OF_SPACE:
      printf("Can't open more files\n");
      return;
    case GENERAL_ERROR:
      printf("An unknown error ocurred\n");
      return;
    case INVALID_NAME:
      printf("File name cannot contain /, ', or \"\n");
      return;
    case ALREADY_EXISTS:
      printf("A file or folder with this name already exists in the specified directory\n");
      return;
    case PATH_DOESNT_EXIST:
      printf("Path to file doesn't exist\n");
      return;
    case INCORRECT_TYPE:
      printf("Can't open folder for write\n");
      return;
    }

    // sint32 result = vfs_write_file(fd, arg2, strlen(arg2));
    sint32 result = 0;
    asm volatile("mov $3, %%eax\n\t"
                 "push %0\n\t"
                 "push %1\n\t"
                 "push %2\n\t"
                 "int $128\n\t" : : "r"(strlen(arg2)), "r"(arg2), "r"(fd) : "%eax");
    asm volatile("add $12, %%esp" : : : "%esp");
    asm volatile("mov %%eax, %0" : "=r"(result));
    switch (result)
    {
    case FS_INVALID_FD:
      printf("Invalid file descriptor. Not user's fault\n");
      return;
    case FS_INVALID_MODE:
      printf("Opened file in wrong mode\n");
      return;
    case FS_INVALID_OPERATION:
      printf("Can't write to a folder\n");
      return;
    }

    vfs_close_file(fd);
    asm volatile("mov $4, %%eax\n\t"
                 "push %0\n\t"
                 "int $128\n\t" : : "r"(fd) : "%eax");
    asm volatile("add $4, %%esp" : : : "%esp");
  }
  else if (!strcmp(command, "print"))
  {
    if (!strlen(arg1))
    {
      printf("First argument cannot be empty\n");
      return;
    }

    uint8 buffer[1024];
    sint32 bytes_read = 0;
    // sint32 fd = vfs_open_file(arg1, "r");
    sint32 fd = 0;
    asm volatile("mov $1, %%eax\n\t"
                 "push %0\n\t"
                 "push %1\n\t"
                 "int $128\n\t" : : "r"("r"), "r"(arg1) : "%eax");
    asm volatile("add $8, %%esp" : : : "%esp");
    asm volatile("mov %%eax, %0" : "=r"(fd) : : "%eax");
    switch (fd)
    {
    case FS_INVALID_PARAMETER:
      printf("Can't open a file with an empty name\n");
      return;
    case FS_NON_EXISTENT_PATH:
      printf("Device doesn't exist\n");
      return;
    case FS_RAN_OUT_OF_SPACE:
      printf("Can't open more files\n");
      return;
    case GENERAL_ERROR:
      printf("An unknown error ocurred\n");
      return;
    case INVALID_NAME:
      printf("File name cannot contain /, ', or \"\n");
      return;
    case ALREADY_EXISTS:
      printf("A file or folder with this name already exists in the specified directory\n");
      return;
    case PATH_DOESNT_EXIST:
      printf("Path to file doesn't exist\n");
      return;
    case INODE_NOT_FOUND:
      printf("File not found\n");
      return;
    case INCORRECT_TYPE:
      printf("Can't open a folder for read\n");
      return;
    }

    do
    {
      // bytes_read = vfs_read_file(fd, buffer, 1023);
      asm volatile("mov $2, %%eax\n\t"
                   "push %0\n\t"
                   "push %1\n\t"
                   "push %2\n\t"
                   "int $128\n\t" : : "r"(1023), "r"(buffer), "r"(fd) : "%eax");
      asm volatile("add $12, %%esp" : : : "%esp");
      asm volatile("mov %%eax, %0" : "=r"(bytes_read));
      if (bytes_read < 0)
      {
        switch (bytes_read)
        {
        case FS_INVALID_FD:
          printf("Invalid file descriptor. Not user's fault\n");
          break;
        case FS_INVALID_MODE:
          printf("Opened file in wrong mode\n");
          break;
        case FS_INVALID_OPERATION:
          printf("Can't print a folder\n");
          break;
        }
        vfs_close_file(fd);
        return;
      }
      buffer[bytes_read] = 0;
      printf("%s", buffer);
    } while (bytes_read > 0);

    // vfs_close_file(fd);
    asm volatile("mov $4, %%eax\n\t"
                 "push %0\n\t"
                 "int $128\n\t" : : "r"(fd) : "%eax");
    asm volatile("add $4, %%esp" : : : "%esp");
    printf("\n");
  }
  else if (!strcmp(command, "rm"))
  {
    if (!strlen(arg1))
    {
      printf("First argument cannot be empty\n");
      return;
    }

    // sint8 error = vfs_unlink(arg1);
    sint8 error = 0;
    asm volatile("mov $7, %%eax\n\t"
                 "push %0\n\t"
                 "int $128\n\t" : : "r"(arg1) : "%eax");
    asm volatile("add $4, %%esp" : : : "%esp");
    asm volatile("mov %%al, %0" : "=r"(error));
    switch (error) // the rest of the errors mean that the file doesn't exist either way so it doesn't matter
    {
    case FS_NON_EXISTENT_PATH:
      printf("Device doesn't exist\n");
      return;
    case GENERAL_ERROR:
      printf("An unknown error ocurred\n");
      return;
    }
  }
  else if (!strcmp(command, "cp"))
  {
    if (!strlen(arg1))
    {
      printf("First argument cannot be empty\n");
      return;
    }

    char *arg2 = get_next_part(arg1);
    if (!strlen(arg2))
    {
      printf("Second argument cannot be empty\n");
      return;
    }

    char *first_name = strrchr(arg1, '/');
    char *second_name = strrchr(arg2, '/');
    if (!strcmp(first_name == NULL ? arg1 : first_name + 1, second_name == NULL ? arg2 : second_name + 1))
    {
      printf("'%s' and '%s' are the same file\n", arg1, arg2);
      return;
    }

    // sint32 orig_fd = vfs_open_file(arg1, "r");
    sint32 orig_fd = 0;
    asm volatile("mov $1, %%eax\n\t"
                 "push %0\n\t"
                 "push %1\n\t"
                 "int $128\n\t" : : "r"("r"), "r"(arg1) : "%eax");
    asm volatile("add $8, %%esp" : : : "%esp");
    asm volatile("mov %%eax, %0" : "=r"(orig_fd) : : "%eax");
    switch (orig_fd)
    {
    case FS_INVALID_PARAMETER:
      printf("Can't open a file with an empty name\n");
      return;
    case FS_NON_EXISTENT_PATH:
      printf("Device doesn't exist\n");
      return;
    case FS_RAN_OUT_OF_SPACE:
      printf("Can't open more files\n");
      return;
    case GENERAL_ERROR:
      printf("An unknown error ocurred\n");
      return;
    case INVALID_NAME:
      printf("File name cannot contain /, ', or \"\n");
      return;
    case ALREADY_EXISTS:
      printf("A file or folder with this name already exists in the specified directory\n");
      return;
    case PATH_DOESNT_EXIST:
      printf("Path to file doesn't exist\n");
      return;
    case INODE_NOT_FOUND:
      printf("File not found\n");
      return;
    }

    // sint32 copy_fd = vfs_open_file(arg2, "w");
    sint32 copy_fd = 0;
    asm volatile("mov $1, %%eax\n\t"
                 "push %0\n\t"
                 "push %1\n\t"
                 "int $128\n\t" : : "r"("w"), "r"(arg2) : "%eax");
    asm volatile("add $8, %%esp" : : : "%esp");
    asm volatile("mov %%eax, %0" : "=r"(copy_fd) : : "%eax");
    switch (copy_fd)
    {
    case FS_INVALID_PARAMETER:
      printf("Can't create a file with an empty name\n");
      return;
    case FS_NON_EXISTENT_PATH:
      printf("Device doesn't exist\n");
      return;
    case FS_RAN_OUT_OF_SPACE:
      printf("Can't open more files\n");
      return;
    case GENERAL_ERROR:
      printf("An unknown error ocurred\n");
      return;
    case INVALID_NAME:
      printf("File name cannot contain /, ', or \"\n");
      return;
    case ALREADY_EXISTS:
      printf("A file or folder with this name already exists in the specified directory\n");
      return;
    case PATH_DOESNT_EXIST:
      printf("Path to file doesn't exist\n");
      return;
    }

    uint8 buffer[1024];
    sint32 bytes_read = 0;
    sint32 result = 0;

    do
    {
      // bytes_read = vfs_read_file(orig_fd, buffer, 1024);
      asm volatile("mov $2, %%eax\n\t"
                   "push %0\n\t"
                   "push %1\n\t"
                   "push %2\n\t"
                   "int $128\n\t" : : "r"(1024), "r"(buffer), "r"(orig_fd) : "%eax");
      asm volatile("add $12, %%esp" : : : "%esp");
      asm volatile("mov %%eax, %0" : "=r"(bytes_read));
      if (bytes_read < 0)
      {
        switch (bytes_read)
        {
        case FS_INVALID_FD:
          printf("Invalid file descriptor. Not user's fault\n");
          break;
        case FS_INVALID_MODE:
          printf("Opened file in wrong mode\n");
          break;
        case FS_INVALID_OPERATION:
          printf("Can't write to a folder\n");
          break;
        }

        break;
      }

      // sint32 result = vfs_write_file(copy_fd, buffer, bytes_read);
      asm volatile("mov $3, %%eax\n\t"
                   "push %0\n\t"
                   "push %1\n\t"
                   "push %2\n\t"
                   "int $128\n\t" : : "r"(bytes_read), "r"(buffer), "r"(copy_fd) : "%eax");
      asm volatile("add $12, %%esp" : : : "%esp");
      asm volatile("mov %%eax, %0" : "=r"(result));
      if (result)
      {
        switch (result)
        {
        case FS_INVALID_FD:
          printf("Invalid file descriptor. Not user's fault\n");
          break;
        case FS_INVALID_MODE:
          printf("Opened file in wrong mode\n");
          break;
        case FS_INVALID_OPERATION:
          printf("Can't write to a folder\n");
          break;
        }

        break;
      }

    } while (bytes_read > 0);

    // vfs_close_file(orig_fd);
    asm volatile("mov $4, %%eax\n\t"
                 "push %0\n\t"
                 "int $128\n\t" : : "r"(orig_fd) : "%eax");
    asm volatile("add $4, %%esp" : : : "%esp");
    // vfs_close_file(copy_fd);
    asm volatile("mov $4, %%eax\n\t"
                 "push %0\n\t"
                 "int $128\n\t" : : "r"(copy_fd) : "%eax");
    asm volatile("add $4, %%esp" : : : "%esp");
  }
  else if (!strcmp(command, "cd"))
  {
    if (!strlen(arg1))
    {
      printf("First argument cannot be empty\n");
      return;
    }

    sint32 error_code = change_directory(remove_quotes(arg1));
    if (error_code == INCORRECT_TYPE)
    {
      printf("You can't change directory to a file\n");
    }
  }
  else if (!strcmp(command, "ls"))
  {
    print_current_directory();
  }
  else if (!strcmp(command, "load"))
  {
    if (!strlen(arg1))
    {
      printf("First argument cannot be empty\n");
      return;
    }

    char *arg2 = get_next_part(arg1);
    if (!strlen(arg2))
    {
      printf("Second argument cannot be empty\n");
      return;
    }

    sint32 size = string_to_int(arg2);
    if (size == ERROR_NEGATIVE_VALUE)
    {
      printf("Size must be positive\n");
      return;
    }
    else if (size == ERROR_INVALID_CHARACTER)
    {
      printf("Invalid number\n");
      return;
    }
    else if (size == ERROR_OVERFLOW)
    {
      printf("Size too large\n");
      return;
    }

    uint8 *program = malloc(size);
    ide_read(0xA00000, size, program);

    sint32 fd = 0;
    asm volatile("mov $1, %%eax\n\t"
                 "push %0\n\t"
                 "push %1\n\t"
                 "int $128\n\t" : : "r"("w"), "r"(arg1) : "%eax");
    asm volatile("add $8, %%esp" : : : "%esp");
    asm volatile("mov %%eax, %0" : "=r"(fd) : : "%eax");
    switch (fd)
    {
    case FS_INVALID_PARAMETER:
      printf("Can't open a file with an empty name\n");
      return;
    case FS_NON_EXISTENT_PATH:
      printf("Device doesn't exist\n");
      return;
    case FS_RAN_OUT_OF_SPACE:
      printf("Can't open more files\n");
      return;
    case GENERAL_ERROR:
      printf("An unknown error ocurred\n");
      return;
    case INVALID_NAME:
      printf("File name cannot contain /, ', or \"\n");
      return;
    case ALREADY_EXISTS:
      printf("A file or folder with this name already exists in the specified directory\n");
      return;
    case PATH_DOESNT_EXIST:
      printf("Path to file doesn't exist\n");
      return;
    case INODE_NOT_FOUND:
      printf("File not found\n");
      return;
    }

    // result = vfs_write_file(fd, program, size);
    // asm volatile("mov $3, %%eax\n\t"
    //              "push %0\n\t"
    //              "push %1\n\t"
    //              "push %2\n\t"
    //              "int $128\n\t" : : "r"(size), "r"(program), "r"(fd) : "%eax");
    // asm volatile("add $12, %%esp" : : : "%esp");
    // asm volatile("mov %%eax, %0" : "=r"(result));
    sint32 result = 0;
    asm volatile("mov $3, %%eax\n\t"
                 "push %0\n\t"
                 "push %1\n\t"
                 "push %2\n\t"
                 "int $128\n\t" : : "r"(size), "r"(program), "r"(fd) : "%eax");
    asm volatile("add $12, %%esp" : : : "%esp");
    asm volatile("mov %%eax, %0" : "=r"(result));
    switch (result)
    {
    case FS_INVALID_FD:
      printf("Invalid file descriptor. Not user's fault\n");
      return;
    case FS_INVALID_MODE:
      printf("Opened file in wrong mode\n");
      return;
    case FS_INVALID_OPERATION:
      printf("Can't write to a folder\n");
      return;
    }

    asm volatile("mov $4, %%eax\n\t"
                 "push %0\n\t"
                 "int $128\n\t" : : "r"(fd) : "%eax");
    asm volatile("add $4, %%esp" : : : "%esp");
  }
  else if (!strcmp(command, "run"))
  {
    if (!strlen(arg1))
    {
      printf("First argument cannot be empty\n");
      return;
    }

    sint32 result = create_process(arg1);
    switch (result)
    {
    case FS_INVALID_PARAMETER:
      printf("Can't open a file with an empty name\n");
      return;
    case FS_NON_EXISTENT_PATH:
      printf("Device doesn't exist\n");
      return;
    case FS_RAN_OUT_OF_SPACE:
      printf("Can't open more files\n");
      return;
    case GENERAL_ERROR:
      printf("An unknown error ocurred\n");
      return;
    case INVALID_NAME:
      printf("File name cannot contain /, ', or \"\n");
      return;
    case PATH_DOESNT_EXIST:
      printf("Path to file doesn't exist\n");
      return;
    case INODE_NOT_FOUND:
      printf("File not found\n");
    }
    execute_process(result);
  }
  else if (!strcmp(command, "create"))
  {
    if (!strlen(arg1))
    {
      printf("First argument cannot be empty\n");
      return;
    }

    sint32 id = create_process(arg1);
    printf("Created a process with pid: %d\n", id);
  }
  else if (!strcmp(command, "setmode"))
  {
    if (!strlen(arg1))
    {
      printf("First argument cannot be empty\n");
      return;
    }

    sint32 mode = string_to_int(arg1);
    if (mode < 0 || mode > 3)
    {
      printf("Mode must be a number between 0 and 3\n");
      return;
    }

    switch (mode)
    {
    case 0:
      ipc_toggle_debug(0);
      sysapi_toggle_debug(0);
      return;
    case 1:
      ipc_toggle_debug(1);
      sysapi_toggle_debug(0);
      return;
    case 2:
      ipc_toggle_debug(0);
      sysapi_toggle_debug(1);
      return;
    case 3:
      ipc_toggle_debug(1);
      sysapi_toggle_debug(1);
      return;
    }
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

void run_filesystem_menu()
{
  char input[BUFFER_LEN];
  while (1)
  {
    printf("Enter your command: ");
    memset(input, 0, BUFFER_LEN);
    scanf("%s", input);
    if (!strcmp(input, "exit"))
    {
      break;
    }
    process_command(input);
  }
}