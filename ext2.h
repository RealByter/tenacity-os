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
  uint32 direct_block_pointers[AMOUNT_OF_DATA_BLOCKS];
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
}__attribute__((packed)) group_descriptor_t;

superblock_t* readSuperblock();
group_descriptor_t* parseGroupDescriptor(uint32 block_group);
uint32 create_inode(inode_t* inode_data);
uint32 create_folder_inode();
void ext2_init();
uint8 write_inode_data(uint32 inode_number, uint32 size, uint32 data);
uint8 append_inode_data(uint32 inode_number, uint32 new_data_size, uint32 data);

void ext2_firstInit();

#endif /* INCLUDE_EXT2_H */