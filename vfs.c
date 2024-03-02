#include "vfs.h"
#include "string.h"
#include "vmm.h"

#define DEFAULT_DEVICE 0

#define MAX_DEVICES 26
PFILESYSTEM file_systems[MAX_DEVICES] = {0};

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

sint32 vfs_open_file(char *path, const char *mode)
{
  if (!path || !strlen(path))
  {
    return FS_INVALID_PARAMETER;
  }
  char device_id = DEFAULT_DEVICE;
  char *filepath = (char *)path;

  // if it's true then the first character must be device letter
  if (filepath[1] == ':')
  {
    device_id = filepath[0] - 'a';
    filepath += 2; // skip the device letter
  }

  if (!file_systems[device_id])
  {
    return FS_NON_EXISTENT_PATH;
  }

  sint32 fd = vfs_fd_get(0); // a free file descriptor
  if (fd == -1)
  {
    return FS_RAN_OUT_OF_SPACE;
  }

  PFILE file = &file_descriptors[fd];
  memset(file, 0, sizeof(FILE));

  if (!strcmp(mode, "r"))
  {
    file->flags |= (FS_MODE_READ << FS_MODE);
  }
  else if (!strcmp(mode, "w"))
  {
    file->flags |= (FS_MODE_WRITE << FS_MODE);
  }
  else if (!strcmp(mode, "a"))
  {
    file->flags |= (FS_MODE_APPEND << FS_MODE);
  }
  else if (!strcmp(mode, "r+"))
  {
    file->flags |= (FS_MODE_RW << FS_MODE);
  }

  sint8 error = file_systems[device_id]->Open(filepath, file, mode);
  if (error)
  {
    return error;
  }
  file->device_id = device_id;
  file->id = fd_id++;

  return fd;
}

sint32 vfs_read_file(sint32 fd, uint8 *buffer, uint32 count)
{
  printf("fds: %x, %x\n", file_descriptors, vmm_virtual_to_physical(vmm_get_current_directory(), file_descriptors));
  if (fd < 0 || fd >= MAX_OPENED_FILES)
  {
    return FS_INVALID_FD;
  }

  PFILE file = &file_descriptors[fd];
  if (!file->id)
  {
    return FS_INVALID_FD;
  }

  if ((file->flags >> FS_MODE) & 0b11 != FS_MODE_READ && (file->flags >> FS_MODE) & 0b11 != FS_MODE_RW)
  {
    return FS_INVALID_MODE;
  }

  if (file->flags & 1 != FS_FILE)
  {
    return FS_INVALID_OPERATION;
  }

  sint32 result = file_systems[file->device_id]->Read(file->fs_priv, buffer, count);

  return result;
}

sint32 vfs_write_file(sint32 fd, uint8 *buffer, uint32 count)
{
  if (fd < 0 || fd >= MAX_OPENED_FILES)
  {
    return FS_INVALID_FD;
  }

  PFILE file = &file_descriptors[fd];
  if (!file->id)
  {
    return FS_INVALID_FD;
  }

  if ((file->flags >> FS_MODE) & 0b11 == FS_MODE_READ)
  {
    FS_INVALID_MODE;
  }

  if (file->flags & 1 != FS_FILE)
  {
    return FS_INVALID_OPERATION;
  }

  sint32 result = file_systems[file->device_id]->Write(file->fs_priv, buffer, count);
  if (result >= 0)
  {
    file->size = count;
  }

  return result;
}

sint32 vfs_seek_file(sint32 fd, uint32 offset, uint8 whence)
{
  if (fd < 0 || fd >= MAX_OPENED_FILES)
  {
    return FS_INVALID_FD;
  }

  PFILE file = &file_descriptors[fd];
  if (!file->id)
  {
    return FS_INVALID_FD;
  }

  if (!file_systems[file->device_id]->seekable)
  {
    return FS_INVALID_OPERATION;
  }

  if (file->flags & 1 != FS_FILE)
  {
    return FS_INVALID_OPERATION;
  }

  if ((file->flags >> FS_MODE) & 0b11 == FS_MODE_APPEND)
  {
    return FS_INVALID_MODE;
  }

  sint32 result = file_systems[file->device_id]->Seek(file->fs_priv, offset, whence);

  return result;
}

sint8 vfs_unlink(char *path)
{
  if (!path || !strlen(path))
  {
    return FS_INVALID_PARAMETER;
  }

  char device_id = DEFAULT_DEVICE;
  char *instance_path = (char *)path;

  // if it's true then the first character must be device letter
  if (instance_path[1] == ':')
  {
    device_id = instance_path[0] - 'a';
    instance_path += 2; // skip the device letter
  }

  if (!file_systems[device_id])
  {
    return FS_NON_EXISTENT_PATH;
  }

  sint8 result = file_systems[device_id]->Unlink(instance_path);
  return result;
}

sint8 vfs_close_file(sint32 fd)
{
  if (fd < 0 || fd > MAX_OPENED_FILES)
  {
    return FS_INVALID_FD;
  }

  PFILE file = &file_descriptors[fd];
  if (!file->id)
  {
    return FS_INVALID_FD;
  }

  sint8 error = file_systems[file->device_id]->Close(file->fs_priv);
  if (error)
  {
    return error;
  }

  file->id = 0;
  file->device_id = 0;

  return 0;
}

sint8 vfs_mkdir(char *path)
{
  if (!path || !strlen(path))
  {
    return FS_INVALID_PARAMETER;
  }
  char device_id = DEFAULT_DEVICE;

  char *folderpath = (char *)path;

  // if it's true then the first character must be device letter
  if (folderpath[1] == ':')
  {
    device_id = folderpath[0] - 'a';
    folderpath += 2; // skip the device letter
  }

  if (!file_systems[device_id])
  {
    return FS_NON_EXISTENT_PATH;
  }

  sint8 error = file_systems[device_id]->Directory(folderpath);
  return error;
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
  for (uint32 i = 0; i < MAX_DEVICES; i++)
  {
    if (file_systems[i] == fs)
    {
      file_systems[i] = NULL;
      return 0;
    }
  }

  return 1;
}

uint8 vfs_unregister_file_system_by_id(uint32 device_id)
{
  if (device_id < MAX_DEVICES)
  {
    file_systems[device_id] = NULL;
    return 0;
  }
  else
  {
    return 1;
  }
}