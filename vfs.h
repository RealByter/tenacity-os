#pragma once
#include "types.h"

#define FS_TYPE_OF_FD 0
#define FS_FILE 0
#define FS_DIRECTORY 1
#define FS_INVALID 2

#define FS_MODE 2
#define FS_MODE_READ 0
#define FS_MODE_WRITE 1
#define FS_MODE_APPEND 2
#define FS_MODE_RW 3

#define FS_SEEK_SET 0
#define FS_SEEK_CUR 1
#define FS_SEEK_END 2

#define FS_INVALID_PARAMETER -11
#define FS_NON_EXISTENT_PATH -12
#define FS_RAN_OUT_OF_SPACE -13
#define FS_INVALID_MODE -14

#define FS_INVALID_FD -11
#define FS_SIZE_TOO_LARGE -12
#define FS_INVALID_OPERATION -13

typedef struct FILE
{
  uint32 flags;
  uint32 size;
  uint32 id;
  uint32 device_id;
  uint32 mode;
  void* fs_priv;
} FILE, *PFILE;

typedef struct FILESYSTEM
{
  char name[8];
  uint8 seekable;
  sint8 (*Open)(char* file_path, PFILE file, const char *mode);
  sint32 (*Read)(void* file_data, uint8* buffer, uint32 count);
  sint32 (*Write)(void* file_data, uint8* buffer, uint32 count);
  sint32 (*Seek)(void* file_data, uint32 offset, uint8 whence);
  sint8 (*Directory)(char* directory_path);
  sint8 (*Unlink)(char* path);
  sint8 (*Close)(void* file_data);  
} FILESYSTEM, *PFILESYSTEM;

sint32 vfs_open_file(char* path, const char* mode);
sint32 vfs_read_file(sint32 fd, uint8* buffer, uint32 count);
sint32 vfs_write_file(sint32 fd, uint8* buffer, uint32 count);
sint32 vfs_seek_file(sint32 fd, uint32 offset, uint32 whence);
sint8 vfs_close_file(sint32 fd);
sint8 vfs_unlink(char* path);
sint8 vfs_mkdir(char* path);
uint8 vfs_register_file_system(PFILESYSTEM fs, uint32 device_id);
uint8 vfs_unregister_file_system(PFILESYSTEM fs);
uint8 vfs_unregister_file_system_by_id(uint32 device_id);