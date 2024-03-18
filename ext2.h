#ifndef INCLUDE_EXT2_H
#define INCLUDE_EXT2_H

#pragma once
#include "types.h"
#include "heap.h"
#include "string.h"
#include "ide.h"
#include "user_interface.h"
#include "serial_port.h"

#define AMOUNT_OF_DATA_BLOCKS 12
#define MAX_NAME_SIZE 255;

#define EXT2_FT_DIR 2
#define EXT2_FT_FILE 1
#define EXT2_ROOT_INODE 0

#define INODE_NOT_FOUND -1
#define NOT_FULL_PATH -2
#define DIRECTORY_NOT_CREATED -1
#define INCORRECT_TYPE -3
#define ORIGINAL_DESTROYED -4
#define INVALID_NAME -5
#define ALREADY_EXISTS -6
#define GENERAL_ERROR -7
#define VFS_INODE_NOT_FOUND -8
#define PATH_DOESNT_EXIST -9
#define OPERATION_SUCCESSFULL 0

#define FOLDER_MODE 0xdb20
#define FILE_MODE 0xdb40

typedef struct inode
{
  uint16 mode;
  uint16 user_id;
  uint32 size;
  uint32 atime;
  uint32 ctime;
  uint32 mtime;
  uint32 dtime;
  uint16 gid;
  uint16 hard_links;
  uint32 flags;
  uint32 direct_block_pointers[AMOUNT_OF_DATA_BLOCKS];
  uint32 single_indirect_block_pointer;
  uint32 double_indirect_block_pointer;
  uint32 triple_indirect_block_pointer;
} __attribute__((packed)) inode_t;

typedef struct superblock
{
  uint32 inodes_count;
  uint32 blocksCount;
  uint32 rblocks_count;
  uint32 free_blocks_count;
  uint32 free_inodes_count;
  uint32 first_data_block;
  uint8 block_size;
  uint8 fragment_size;
  uint32 blocks_per_group;
  uint32 frags_per_group;
  uint32 inodes_per_group;
  uint16 magic;
  uint16 state;
  uint16 block_group_num;
} __attribute__((packed)) superblock_t;

typedef struct
{
  uint32 block_bitmap;
  uint32 inode_bitmap;
  uint32 inode_table;
  uint16 free_blocks_count;
  uint16 free_inodes_count;
  uint16 used_dirs_count;
  uint16 pad[7];
} __attribute__((packed)) group_descriptor_t;

typedef struct dirent
{
  uint32 inode;
  uint16 dirent_size;
  uint16 name_len;
  uint8 type;
  uint8 name[32];
} __attribute__((packed)) dirent_t;

void ext2_init();

#endif /* INCLUDE_EXT2_H */