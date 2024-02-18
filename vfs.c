#include "vfs.h"

#define DEFAULT_DEVICE 'a'

#define MAX_DEVICES 26
PFILESYSTEM file_systems[MAX_DEVICES];

#define MAX_OPENED_FILES 10
FILE file_descriptors[MAX_OPENED_FILES];
uint32 fd_id = 1;

sint32 vfs_fd_get(uint32 id)
{
  for (uint32 i = 0; i < MAX_OPENED_FILES; i++)
  {
    if (file_descriptors[i].id == id)
    {
      return i;
    }
  }
  return -1;
}

sint32 vfs_open_file(const char *path)
{
  if (path)
  {
    char device = DEFAULT_DEVICE;

    char *filepath = (char *)path;

    // if it's true then the first character must be device letter
    if (filepath[1] == ':')
    {
      device = filepath[0];
      filepath += 2; // skip the device letter
    }

    if (file_systems[device - 'a'])
    {
      sint32 fd = vfs_fd_get(0); // a free file descriptor
      if(fd == -1)
      {
        return RAN_OUT_OF_SPACE;
      }

      file_descriptors[fd] = file_systems[device - 'a']->Open(filepath);
      file_descriptors[fd].device_id = device;
      return fd;
    }
    else
    {
      return NON_EXISTENT_PATH;
    }
  }
  else
  {
    return FS_INVALID_PARAMETER;
  }
}
