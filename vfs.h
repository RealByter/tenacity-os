#pragma once
#include "types.h"

#define FS_FILE 0
#define FS_DIRECTORY 1
#define FS_INVALID 2

typedef struct FILE
{
  char name[32];
  uint32 flags;
  uint32 size;
  uint32 id;
  uint32 offset;
  void* fs_priv;
} FILE, *PFILE;

typedef struct FILESYSTEM
{
  char name[8];
  FILE (*Directory)(const char* directory_name);
  uint8 (*Mount)();
  FILE (*Open)(const char* file_name);
  uint32 (*Read)(PFILE file, uint8 buffer, uint32 count);
  uint32 (*Write)(PFILE file, uint8 buffer, uint32 count);
  uint8 (*Close)(PFILE file);  
} FILESYSTEM, *PFILESYSTEM;

FILE vfs_open_file(const char* path);
uint32 vfs_read_file(PFILE fd, uint8* buf, uint32 count);
uint32 vfs_write_file(PFILE fd, uint8* buf, uint32 count);
uint8 vfs_close_file(PFILE* fd);
uint8 vfs_register_file_system(PFILESYSTEM fs, uint32 device_id);
uint8 vfs_unregister_file_system(PFILESYSTEM fs);
uint8 vfs_unregister_file_system_by_id(uint32 device_id);