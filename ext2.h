#ifndef INCLUDE_EXT2_H
#define INCLUDE_EXT2_H

#pragma once
#include "types.h"
#include "heap.h"
#include "string.h"
#include "ide.h"
#include "user_interface.h"

#define AMOUNT_OF_DATA_BLOCKS 3
#define MAX_NAME_SIZE 255;

#define EXT2_FT_DIR 2
#define EXT2_ROOT_INODE 0

#define INODE_NOT_FOUND -1
#define NOT_FULL_PATH -2
#define DIRECTORY_NOT_CREATED -1

typedef struct inode {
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
  uint32 direct_block_pointers[12];
  uint32 single_indirect_block_pointer;
  uint32 double_indirect_block_pointer;
  uint32 triple_indirect_block_pointer;
} __attribute__((packed)) inode_t;

typedef struct superblock {
  uint32 inodesCount;
  uint32 blocksCount;
  uint32 rBlocksCount;
  uint32 freeBlocksCount;
  uint32 freeInodesCount;
  uint32 firstDataBlock;
  uint8 blockSize;
  uint8 fragmentSize;
  uint32 blocksPerGroup;
  uint32 fragsPerGroup;
  uint32 inodesPerGroup;
  uint16 magic;
  uint16 state;
  uint16 blockGroupNum;
} __attribute__((packed)) superblock_t;

typedef struct {
  uint32 blockBitmap;
  uint32 inodeBitmap;
  uint32 inodeTable;
  uint16 freeBlocksCount;
  uint16 freeInodesCount;
  uint16 usedDirsCount;
  uint16 pad[7];
} __attribute__((packed)) group_descriptor_t;

typedef struct dirent
{
	uint32 inode;
	uint16 dirent_size;
	uint16 name_len;
	uint8 type;
	uint8* name;
} __attribute__((packed)) dirent_t;

superblock_t* readSuperblock();
group_descriptor_t* parseGroupDescriptor(uint32 block_group);

uint32 find_free_bit(char* bitmap, uint32 size);
uint8 get_bit(uint32 address, unsigned char* bitmap);
void mark_bit(uint32 address, char* bitmap, uint8 state); // state is either 0 or 1 

uint32 create_inode(inode_t* inode_data);
inode_t read_inode(uint32 inode_number);
void write_inode(uint32 inode_number, const inode_t* inode);
uint8 append_inode_data(uint32 inode_number, uint32 new_data_size, uint32 data);
uint32 get_inode_number_by_path(const char* path);
uint32 getInodeData(inode_t inode);

uint32 create_directory(const char* parent_path, const char* folder_name);
uint32 search_directory_entry(const inode_t* directory_inode, const char* name);

void ext2_init();
void ext2_firstInit();

#endif /* INCLUDE_EXT2_H */