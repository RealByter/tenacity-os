#define BUFFER_LEN 128
#include "filesystem_menu.h"
#include "ext2.h"
#include "vfs.h"
#include "types.h"
#include "string.h"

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
    sint32 fd = vfs_open_file(arg1, "r");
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
    vfs_close_file(fd);
  }
  else if (!strcmp(command, "mkdir"))
  {
    sint32 result = vfs_mkdir(arg1);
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
    char *arg2 = get_next_part(arg1);
    if (!strlen(arg2))
    {
      printf("Second argument cannot be empty\n");
      return;
    }

    // sint32 error_code = write_to_file(remove_quotes(arg1), remove_quotes(arg2), strlen(arg2));
    // if (error_code == INCORRECT_TYPE)
    // {
    //   printf("You can't write to a folder\n");
    // }
    // else if (error_code == INODE_NOT_FOUND)
    // {
    //   printf("File doesn't exist\n");
    // }
    sint32 fd = vfs_open_file(arg1, "w");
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

    sint32 result = vfs_write_file(fd, arg2, strlen(arg2));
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
  }
  else if (!strcmp(command, "print"))
  {
    uint8 buffer[1024];
    sint32 bytes_read = 0;
    sint32 fd = vfs_open_file(arg1, "r");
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

    do
    {
      bytes_read = vfs_read_file(fd, buffer, 1023);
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
        vfs_close_file(fd);
        return;
      }
      buffer[bytes_read] = 0;
      printf("%s", buffer);
    } while (bytes_read > 0);

    vfs_close_file(fd);
    printf("\n");
    // sint32 data = get_file_content(remove_quotes(arg1));

    // if (data == INCORRECT_TYPE)
    // {
    //   printf("You can't print a folder\n");
    // }
    // else if (data == INODE_NOT_FOUND)
    // {
    //   printf("File doesn't exist\n");
    // }
    // else if (data == ORIGINAL_DESTROYED)
    // {
    //   printf("The original file was deleted\n");
    // }
    // else if (data == NULL)
    // {
    //   printf("This file doesn't have any data\n");
    // }
    // else
    // {
    //   printf("%s\n", data);
    //   free(data);
    // }
  }
  else if (!strcmp(command, "rm"))
  {
    sint8 error = vfs_unlink(arg1);
    printf("error: %x\n", error);
    // char *inode_name = strrchr(arg1, '/');
    // arg1 = remove_quotes(arg1);
    // sint32 error_code = 0;
    // if (inode_name == NULL) // meaning the path was only the folder name so the actual part of the name is arg1
    // {
    //   error_code = delete_from_folder("", arg1); // "" indicates the active dir
    // }
    // else
    // {
    //   // to discard the '/'
    //   inode_name[0] = 0;
    //   inode_name++;
    //   inode_name = remove_quotes(inode_name);
    //   if (!strlen(arg1)) // meaning it was originally '/file_name' - relative to the root
    //   {
    //     error_code = delete_from_folder("/", inode_name);
    //   }
    //   else
    //   {
    //     error_code = delete_from_folder(arg1, inode_name);
    //   }
    // }

    // if (error_code == DIRECTORY_NOT_CREATED)
    // {
    //   printf("Path to file or folder doesn't exist\n");
    // }
  }
  else if (!strcmp(command, "cp"))
  {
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

    sint32 orig_fd = vfs_open_file(arg1, "r");
    sint32 copy_fd = vfs_open_file(arg2, "w");
    uint8 buffer[1024];
    sint32 bytes_read = 0;

    do
    {
      bytes_read = vfs_read_file(orig_fd, buffer, 1024);
      sint32 result = vfs_write_file(copy_fd, buffer, bytes_read);
    } while (bytes_read > 0);

    vfs_close_file(orig_fd);
    vfs_close_file(copy_fd);

    // sint32 error_code = 0;
    // char *destination_inode_name = strrchr(arg2, '/');
    // arg1 = remove_quotes(arg1);
    // arg2 = remove_quotes(arg2);
    // if (destination_inode_name == NULL) // meaning the path was only the new file name so the actual part of the name is arg2
    // {
    //   error_code = copy_file(arg1, "", arg2); // "" indicates the active dir
    // }
    // else
    // {
    //   // to discard the '/'
    //   destination_inode_name[0] = 0;
    //   destination_inode_name++;
    //   destination_inode_name = remove_quotes(destination_inode_name);
    //   if (!strlen(arg2)) // meaning it was originally '/file_name' - relative to the root
    //   {
    //     printf("here2");
    //     error_code = copy_file(arg1, "/", destination_inode_name);
    //   }
    //   else
    //   {
    //     printf("here");
    //     error_code = copy_file(arg1, arg2, destination_inode_name);
    //   }
    // }

    // if (error_code == INCORRECT_TYPE)
    // {
    //   printf("You can't copy a folder\n");
    // }
    // else if (error_code == INODE_NOT_FOUND)
    // {
    //   printf("File doesn't exist\n");
    // }
    // else if (error_code == INVALID_NAME)
    // {
    //   printf("Destination file name cannot contain /, ', or \"\n");
    // }
    // else if (error_code == ALREADY_EXISTS)
    // {
    //   printf("A file or folder with this name already exists in the specified directory\n");
    // }
  }
  else if (!strcmp(command, "cd"))
  {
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
    process_command(input);
  }
}