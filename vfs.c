#include "vfs.h"

#define DEFAULT_DEVICE 0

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
    char device_id = DEFAULT_DEVICE;

    char *filepath = (char *)path;

    // if it's true then the first character must be device letter
    if (filepath[1] == ':')
    {
      device_id = filepath[0] - 'a';
      filepath += 2; // skip the device letter
    }

    if (file_systems[device_id])
    {
      sint32 fd = vfs_fd_get(0); // a free file descriptor
      if (fd == -1)
      {
        return RAN_OUT_OF_SPACE;
      }

      PFILE file = &file_descriptors[fd];

      sint32 error = file_systems[device_id]->Open(filepath, file);
      if(error)
      {
        return error;
      }
      file_descriptors[fd].device_id = device_id;
      file_descriptors[fd].id = fd_id++;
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

uint8 vfs_register_file_system(PFILESYSTEM fs, uint32 device_id)
{
  if (device_id < MAX_DEVICES && fs)
  {
    file_systems[device_id] = fs;
  }
  else
  {
    return 1;
  }
}

uint8 vfs_unregister_file_system(PFILESYSTEM fs)
{
  for(uint32 i = 0; i < MAX_DEVICES; i++)
  {
    if(file_systems[i] == fs)
    {
      file_systems[i] =  NULL;
      return 0;
    }
  }

  return 1;
}

uint8 vfs_unregister_file_system_by_id(uint32 device_id)
{
  if(device_id < MAX_DEVICES)
  {
    file_systems[device_id] = NULL;
    return 0;
  }
  else
  {
    return 1;
  }
}